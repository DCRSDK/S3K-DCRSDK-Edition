/* Original standalone S&K title sequence, actors and deformation.
 * Source tables/art are read from the supplied cartridge. FixBugs=0. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_lbz.h"
#include "s3k_lbz_ending.h"
#include "dcrsdk_lbz_escape.h"
#include "s3k_sk_title_symbols.h"
#include <string.h>
#define R(a) (m->ram+((a)&65535u))
#define B(a) (*R(a))
#define W(a) s3k_be16(R(a))
#define L(a) s3k_be32(R(a))
#define P(a,v) s3k_put16(R(a),(uint16_t)(v))
#define Q(a,v) s3k_put32(R(a),(uint32_t)(v))
#define TRY(x) do {S3kResult e_=(x);if(e_!=S3K_OK)return e_;} while(0)
static S3kResult rom(S3kMemory*m,uint32_t a,size_t n,const uint8_t**p){return s3k_rom_slice(&m->rom,a,n,p);}
static S3kResult command(S3kVdp*v,uint16_t a){TRY(s3k_vdp_control_write(v,(uint16_t)(0x4000u|(a&0x3fffu))));return s3k_vdp_control_write(v,a>>14);}
static S3kResult upload(S3kMemory*m,uint32_t src,uint16_t dest,uint16_t words){int queued;TRY(s3k_dma_queue_add(m,src,dest,words,&queued));return queued?S3K_OK:S3K_OUTPUT_FULL;}
static S3kResult kos(S3kMemory*m,uint32_t src,uint32_t*dest){const uint8_t*p;size_t used,n;TRY(rom(m,src,m->rom.size-src,&p));TRY(s3k_kosinski(p,m->rom.size-src,R(*dest),65536u-(*dest&65535u),&used,&n));*dest+=(uint32_t)n;return S3K_OK;}
static S3kResult enigma(S3kMemory*m,uint32_t src,uint32_t dest,uint16_t tile){const uint8_t*p;size_t used,n;TRY(rom(m,src,m->rom.size-src,&p));return s3k_enigma(p,m->rom.size-src,tile,R(dest),65536u-(dest&65535u),&used,&n);}
static S3kResult map(S3kVdp*v,uint32_t src,uint16_t dest){S3kMemory*m=v->memory;size_t used;uint32_t cmd=0x40000000u|((uint32_t)(dest&0x3fffu)<<16)|(dest>>14);return s3k_plane_map_to_vram(v,R(src),2240,cmd,39,27,&used);}
/* Copy_Map_Line_To_VRAM: update the wrapped row uncovered by vertical scrolling. */
S3kResult s3k_sk_title_map_line(S3kVdp*v,uint32_t src,uint16_t plane,uint16_t y){S3kMemory*m=v->memory;
 cpu_time(8,y<16?10:8);                                                             /* TONGARA-EXTRAS: 68000 time: subi.w, bcs.s */
 if(y<16)cpu_time(16);                                                              /* TONGARA-EXTRAS: 68000 time: rts */
if(y<16)return S3K_OK;
y=(uint16_t)(y-16u);
 cpu_time(4,8,y&7u?10:8);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, bne.s */
 if(y&7u)cpu_time(16);                                                              /* TONGARA-EXTRAS: 68000 time: rts */
if(y&7u)return S3K_OK;
y&=0xf8u;src+=10u*y;
 cpu_time(8,4,4,4,10,4,12,14,4,4,4,4,12);                                           /* TONGARA-EXTRAS: 68000 time: andi.w, move.w, add.w, move.w, lsl.w, add.w, lea, lsl.w, swap, add.w, swap, moveq, lea */
 cpu_time(16);cpu_mask(1);                                                          /* TONGARA-EXTRAS: 68000 time: interrupts masked */
 cpu_time(18,16);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s sub_5D42, move.l to the VDP */
TRY(command(v,(uint16_t)(plane+16u*y)));for(unsigned i=0;i<40;i++){
  cpu_time(12);                                                                     /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
TRY(s3k_vdp_data_write(v,W(src+2u*i)));
  cpu_time(i<39u?10:14);                                                            /* TONGARA-EXTRAS: 68000 time: dbf */
}
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
 cpu_time(16);cpu_mask(0);                                                          /* TONGARA-EXTRAS: 68000 time: interrupts unmasked */
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
return S3K_OK;}
static S3kResult palette(S3kMemory*m,uint32_t src,uint32_t dest,size_t n){const uint8_t*p;TRY(rom(m,src,n,&p));memcpy(R(dest),p,n);return S3K_OK;}
static S3kResult wait(S3kGameHost*h,uint8_t id){S3kMemory*m=h->vdp->memory;B(S3K_RAM_VINT_ROUTINE)=id;return s3k_game_wait_vsync(h,m);}
static void setup(S3kMemory*m,uint32_t a,uint32_t maps,uint16_t tile,uint16_t priority,uint8_t width,uint8_t height){Q(a+12,maps);P(a+10,tile);P(a+8,priority);B(a+7)=width;B(a+6)=height;}
static void shake(S3kMemory*m){uint16_t t=W(SKT_Screen_shake_flag);
 cpu_time(12,t?8:10);                                                               /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
 if(!t)cpu_time(16);                                                                /* TONGARA-EXTRAS: 68000 time: rts */
 if(t)cpu_time(16,t!=1u?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
 if(t==1u)cpu_time(16);                                                             /* TONGARA-EXTRAS: 68000 time: addq.w */
 if(t)cpu_time(12,8,12,12,4,8,12,8,12,16);                                          /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, lea, lea, moveq, move.b, move.w, move.b, move.w, rts */
if(!t)return;
P(SKT_Screen_shake_flag,--t);if(!t)P(SKT_Events_routine_fg,W(SKT_Events_routine_fg)+1u);const uint8_t*p;if(rom(m,SKT_SKTitle_ShakeOffsets+(W(SKT_V_int_run_count+2u)&63u),2,&p)==S3K_OK){P(SKT_Camera_Y_pos_P2_copy,p[0]);P(SKT_Camera_X_pos_P2_copy,p[1]);}}
static uint32_t random_value(S3kMemory*m){uint32_t seed=L(SKT_RNG_seed),r=s3k_random_number(&seed);Q(SKT_RNG_seed,seed);return r;}
S3kResult s3k_sk_title_deform(S3kVdp*v){S3kMemory*m=v->memory;P(SKT_V_scroll_value,W(SKT_Camera_Y_pos));P(SKT_V_scroll_value_BG,W(SKT_Camera_Y_pos_P2));uint16_t dx=0;
 cpu_time(20,20,4,12,W(SKT_Screen_shake_flag)?8:10);                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, tst.w, beq.s */
 if(W(SKT_Screen_shake_flag))cpu_time(12,16,16,12);                                 /* TONGARA-EXTRAS: 68000 time: move.w, add.w, add.w, move.w */
if(W(SKT_Screen_shake_flag)){P(SKT_V_scroll_value,W(SKT_V_scroll_value)+W(SKT_Camera_Y_pos_P2_copy));P(SKT_V_scroll_value_BG,W(SKT_V_scroll_value_BG)+W(SKT_Camera_Y_pos_P2_copy));dx=W(SKT_Camera_X_pos_P2_copy);}unsigned st=W(SKT_Events_routine_fg);
 cpu_time(8,12,st?10:8);                                                            /* TONGARA-EXTRAS: 68000 time: lea, move.w, bne.s */
 if(st)cpu_time(4,st!=1?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
 if(st>=2)cpu_time(4,st!=2?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
 if(st==2)cpu_time(16,W(SKT_Events_bg)!=1u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
 if(st==2){P(SKT_Events_bg,W(SKT_Events_bg)-1u);if(!W(SKT_Events_bg)){
  cpu_time(16,16);cpu_mask(1);                                                      /* TONGARA-EXTRAS: 68000 time: addq.w, interrupts masked */
  cpu_time(12,8,18,12,16);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, bsr.w ClearVRAMArea, lea, move.l to the VDP */
P(SKT_Events_routine_fg,3);TRY(command(v,0xc500));
  cpu_time(4);                                                                      /* TONGARA-EXTRAS: 68000 time: moveq */
for(unsigned i=0;i<512;i++){
  if(!(i&1u))cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
TRY(s3k_vdp_data_write(v,0));
  if(i&1u)cpu_time(i<511u?10:14);                                                   /* TONGARA-EXTRAS: 68000 time: dbf */
}
  cpu_time(16);                                                                     /* TONGARA-EXTRAS: 68000 time: rts */
  cpu_time(16);cpu_mask(0);                                                         /* TONGARA-EXTRAS: 68000 time: interrupts unmasked */
  cpu_time(12,8,4);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
  for(unsigned i=0;i<8u;i++)cpu_time(20,i<7u?10:14);                                /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
  cpu_time(24,4,10);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, moveq, bra.w */
TRY(palette(m,SKT_Pal_SKTitle_Knux,SKT_Normal_palette_line_2,32));Q(SKT_Dynamic_object_RAM+74u,SKT_Obj_SKTitle_HandAnim);dx=0;st=3;}}
 if(st==1||st==2){uint16_t bg=(uint16_t)(0u-W(SKT_Camera_X_pos_P2)-(st==1?dx:0));
  cpu_time(12,4,8);                                                                 /* TONGARA-EXTRAS: 68000 time: add.w or move.w, neg.w, move.w */
for(unsigned i=0;i<112;i++){
  cpu_time(20);                                                                     /* TONGARA-EXTRAS: 68000 time: jsr Random_Number */
uint32_t r=random_value(m);uint32_t a=SKT_H_scroll_buffer+8u*i;
  if(st==1)cpu_time(8,8,8,4,8,4,8,8);                                               /* TONGARA-EXTRAS: 68000 time: andi.w, move.w, move.w, swap, andi.w, neg.w, move.w, move.w */
if(st==1){P(a,r&7u);P(a+4u,0u-((r>>16)&7u));}else{int16_t x=(int16_t)(W(a)+8u);x=(int16_t)(x+(r&7u));
  cpu_time(12,8,12,12,x<0xfc?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: addq.w, andi.w, add.w, cmpi.w, blt.s */
  if(x>=0xfc)cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: move.w */
if(x>=0xfc)x=0xfc;
P(a,x);x=(int16_t)(W(a+4u)-8u);x=(int16_t)(x-((r>>16)&7u));
  cpu_time(8,8,12,4,8,12,12,x>-0x104?10:8);                                         /* TONGARA-EXTRAS: 68000 time: addq.w, move.w, subq.w, swap, andi.w, sub.w, cmpi.w, bgt.s */
  if(x<=-0x104)cpu_time(12);                                                        /* TONGARA-EXTRAS: 68000 time: move.w */
  cpu_time(8,8);                                                                    /* TONGARA-EXTRAS: 68000 time: addq.w, move.w */
if(x<=-0x104)x=-0x104;
P(a+4u,x);}P(a+2u,bg);P(a+6u,bg);
  cpu_time(i<111u?10:14);                                                           /* TONGARA-EXTRAS: 68000 time: dbf */
}
  cpu_time(16);                                                                     /* TONGARA-EXTRAS: 68000 time: rts */
return S3K_OK;}
 cpu_time(8,12,4,4,4,12,4,4);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, add.w, neg.w, swap, move.w, add.w, neg.w */
 for(unsigned i=0;i<224u;i++)cpu_time(12,i<223u?10:14);                             /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
 uint16_t fg=(uint16_t)(0u-W(SKT_Camera_X_pos)-dx),bg=(uint16_t)(0u-W(SKT_Camera_X_pos_P2)-dx);for(unsigned i=0;i<224;i++){P(SKT_H_scroll_buffer+4u*i,fg);P(SKT_H_scroll_buffer+4u*i+2u,bg);}return S3K_OK;}
/* SKTitle_AnimateHands; only the script's original signed control bytes loop. */
S3kResult s3k_sk_title_hand_step(S3kMemory*m,uint32_t script,uint32_t state,int16_t*offset){uint8_t old=B(state);
 cpu_time(12,old?10:8);                                                             /* TONGARA-EXTRAS: 68000 time: subq.b, bcc.s */
 if(old)cpu_time(4,16);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, rts */
--B(state);*offset=-1;if(old)return S3K_OK;const uint8_t*p;TRY(rom(m,script,1,&p));B(state)=*p;unsigned i=B(state+1u);TRY(rom(m,script+1u+i,1,&p));uint8_t f=*p;
 cpu_time(12,4,12,14,f&128u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, move.b, bmi.s */
 if(f&128u)cpu_time(4,f==255?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: addq.b, bne.s */
 if(f==255)cpu_time(16,12,10);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bra.s */
 if(f&128u && f!=255)cpu_time(4,f==254?8:10);                                       /* TONGARA-EXTRAS: 68000 time: addq.b, bne.s */
 if(f==254)cpu_time(14,16,4,14,10);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, sub.b, sub.b, move.b, bra.s */
 if(f&128u && f<254)cpu_time(4,16);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
 if(!(f&128u) || f>=254)cpu_time(16,4,16,16);                                       /* TONGARA-EXTRAS: 68000 time: addq.b, ext.w, lsl.w, rts */
if(f&128u){if(f==255){B(state+1u)=0;TRY(rom(m,script+1u,1,&p));f=*p;}else if(f==254){TRY(rom(m,script+2u+i,1,&p));B(state+1u)=(uint8_t)(B(state+1u)-*p);i=(i-*p)&255u;TRY(rom(m,script+1u+i,1,&p));f=*p;}else return S3K_OK;}++B(state+1u);*offset=(int16_t)((int16_t)(int8_t)f*32);return S3K_OK;}
static S3kResult hands(S3kMemory*m,uint32_t a){static const uint32_t scripts[]={SKT_SKTitle_AnimSmile,SKT_SKTitle_AnimFinger,SKT_SKTitle_AnimKnuckle1,SKT_SKTitle_AnimKnuckle2};static const uint32_t src[]={0xff4800,0xff4920,0xff5880,0xff6a20};static const uint16_t tiles[]={1,4,0x2d,0x5c},words[]={0x30,0x290,0x2f0,0x140};for(unsigned i=0;i<4;i++){int16_t off;
 cpu_time(12,8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, lea, bsr.w SKTitle_AnimateHands */
TRY(s3k_sk_title_hand_step(m,scripts[i],a+48u+2u*i,&off));
 cpu_time(off<0?10:8);                                                              /* TONGARA-EXTRAS: 68000 time: bmi.s */
 if(off>=0)cpu_time(12,12,4,8,8,20);                                                /* TONGARA-EXTRAS: 68000 time: lea, lea, move.l, move.w, move.w, jsr Add_To_DMA_Queue */
if(off>=0)TRY(upload(m,src[i]+(uint16_t)off,(uint16_t)((SKT_ArtTile_SKTitle_SonicKnuxStand+tiles[i])*32u),words[i]));}
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
return S3K_OK;}
static S3kResult finish_fall(S3kVdp*v,uint32_t a){S3kMemory*m=v->memory;
 cpu_time(16);cpu_mask(1);                                                          /* TONGARA-EXTRAS: 68000 time: interrupts masked */
 cpu_time(8,12,4,4,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, move.l, moveq, moveq, jsr Plane_Map_To_VRAM */
TRY(map(v,0xff9fc0,0xc000));
 cpu_time(16);cpu_mask(0);                                                          /* TONGARA-EXTRAS: 68000 time: interrupts unmasked */
 cpu_time(12,8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
TRY(s3k_queue_kos_module(m,SKT_ArtKosM_SKTitle_Banner,SKT_ArtTile_SKTitle_Banner*32u));
 cpu_time(12,8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
TRY(s3k_queue_kos_module(m,SKT_ArtKosM_SKTitle_Menu,SKT_ArtTile_SKTitle_Menu*32u));
 cpu_time(24,16,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.l, rts */
Q(SKT_Dynamic_object_RAM,SKT_Obj_SKTitle_Banner);B(SKT_Dynamic_object_RAM+36u)=30;Q(a,SKT_Obj_SKTitle_SonicFallEnd);return S3K_OK;}
S3kResult s3k_sk_title_object(S3kGameHost*h,uint32_t code,uint32_t a,int*handled){S3kVdp*v=h->vdp;S3kMemory*m=v->memory;uint8_t*o=R(a);*handled=1;switch(code){
 case SKT_Obj_SKTitle_SonicFall:
 cpu_time(24,16,16,16,16,16,16,20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, move.w, move.b, move.b, move.l */
setup(m,a,SKT_Map_SKTitle_SonicFall,SKT_ArtTile_SKTitle_SonicFall,0x80,0x68,0x70);P(a+16,0xe8);P(a+20,0x16);Q(a,SKT_Obj_SKTitle_SonicFallMain);/* fall through */
 case SKT_Obj_SKTitle_SonicFallMain:
  cpu_time(16,W(a+20)==0xf0?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
  if(W(a+20)!=0xf0)cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: addq.w */
  if(W(a+20)!=0xf0)P(a+20,W(a+20)+1u);
  cpu_time(16,W(SKT_Events_routine_fg)!=3?10:8);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
  if(W(SKT_Events_routine_fg)!=3)cpu_time(12);                                      /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
  if(W(SKT_Events_routine_fg)!=3)return s3k_draw_sprite(m,a);
  cpu_time(20,16,W(SKT_Camera_Y_pos)<0xe0?8:10);                                    /* TONGARA-EXTRAS: 68000 time: ori.w, cmpi.w, bhs.s */
  P(a+10,W(a+10)|0x8000u);
  if(W(SKT_Camera_Y_pos)<0xe0){P(SKT_Camera_Y_pos,W(SKT_Camera_Y_pos)+8u);
  cpu_time(16,16,W(SKT_Camera_Y_pos)==0xc8?8:10);                                   /* TONGARA-EXTRAS: 68000 time: addq.w, cmpi.w, bne.s */
  if(W(SKT_Camera_Y_pos)==0xc8)cpu_time(12,8,20);                                   /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
if(W(SKT_Camera_Y_pos)==0xc8)TRY(s3k_queue_kos_module(m,SKT_ArtKosM_SonicLand,(SKT_ArtTile_SKTitle_SonicKnuxStand+0x380u)*32u));
  cpu_time(8,12,12,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.w, bsr.w Copy_Map_Line_To_VRAM */
TRY(s3k_sk_title_map_line(v,0xff8580,0xc000,W(SKT_Camera_Y_pos)));
  cpu_time(12);                                                                     /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
return s3k_draw_sprite(m,a);}
  cpu_time(W(SKT_Camera_Y_pos)!=0xe0?10:8);                                         /* TONGARA-EXTRAS: 68000 time: bne.s */
  if(W(SKT_Camera_Y_pos)==0xe0){
  cpu_time(16);cpu_mask(1);                                                         /* TONGARA-EXTRAS: 68000 time: interrupts masked */
  cpu_time(8,12,4,4,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, move.l, moveq, moveq, jsr Plane_Map_To_VRAM */
TRY(map(v,0xff8e40,0xc000));
  cpu_time(16);TRY(s3k_game_unmask(h,m));                                           /* TONGARA-EXTRAS: 68000 time: interrupts unmasked */
  cpu_time(16);                                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
o[36]=6;}
  cpu_time(16,W(SKT_Camera_Y_pos)==0x100?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
  if(W(SKT_Camera_Y_pos)!=0x100)cpu_time(16,16);                                    /* TONGARA-EXTRAS: 68000 time: addq.w, rts */
  if(W(SKT_Camera_Y_pos)==0x100)cpu_time(20);                                       /* TONGARA-EXTRAS: 68000 time: move.l */
  if(W(SKT_Camera_Y_pos)!=0x100){P(SKT_Camera_Y_pos,W(SKT_Camera_Y_pos)+8u);return S3K_OK;}Q(a,SKT_Obj_SKTitle_SonicFallLand);/* fall through */
 case SKT_Obj_SKTitle_SonicFallLand:--o[36];
  cpu_time(16,o[36]&128u?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
if(o[36]&128u){
  cpu_time(16);cpu_mask(1);                                                         /* TONGARA-EXTRAS: 68000 time: interrupts masked */
  cpu_time(8,12,4,4,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, move.l, moveq, moveq, jsr Plane_Map_To_VRAM */
TRY(map(v,0xff9700,0xc000));
  cpu_time(16);TRY(s3k_game_unmask(h,m));                                           /* TONGARA-EXTRAS: 68000 time: interrupts unmasked */
  cpu_time(16,20);                                                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.l */
o[36]=4;Q(a,SKT_Obj_SKTitle_SonicFallLand_2);}
  cpu_time(16);                                                                     /* TONGARA-EXTRAS: 68000 time: rts */
return S3K_OK;
 case SKT_Obj_SKTitle_SonicFallLand_2:--o[36];
  cpu_time(16,o[36]&128u?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
  if(!(o[36]&128u))cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
return(o[36]&128u)?finish_fall(v,a):S3K_OK;
 case SKT_Obj_SKTitle_SonicFallFinish:return finish_fall(v,a);
 case SKT_Obj_SKTitle_SonicFallEnd:
  cpu_time(16);                                                                     /* TONGARA-EXTRAS: 68000 time: rts */
return S3K_OK;
 case SKT_Obj_SKTitle_DeathEgg:
  cpu_time(24,16,16,16,16,16,16,20);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, move.w, move.b, move.b, move.l */
setup(m,a,SKT_Map_SKTitle_DeathEgg,SKT_ArtTile_SKTitle_DeathEgg|0x4000u,0x180,0x40,0x40);P(a+16,0x140);P(a+20,0xb0);Q(a,SKT_Obj_SKTitle_DeathEggMain);/* fall through */
 case SKT_Obj_SKTitle_DeathEggMain:
  cpu_time(16,W(a+20)==0xf0?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
  if(W(a+20)!=0xf0){                                                                /* TONGARA-EXTRAS: 68000 time */
      cpu_time(32,16,W(SKT_Camera_Y_pos_P2)==0x100?10:8);                           /* TONGARA-EXTRAS: 68000 time: addi.l, cmpi.w, beq.s */
      if(W(SKT_Camera_Y_pos_P2)!=0x100)cpu_time(16,12,12,12,18);                    /* TONGARA-EXTRAS: 68000 time: addq.w, lea, move.l, move.w, bsr.w Copy_Map_Line_To_VRAM */
  }                                                                                 /* TONGARA-EXTRAS: 68000 time */
if(W(a+20)!=0xf0){Q(a+20,L(a+20)+0x8000u);if(W(SKT_Camera_Y_pos_P2)!=0x100){P(SKT_Camera_Y_pos_P2,W(SKT_Camera_Y_pos_P2)+1u);TRY(s3k_sk_title_map_line(v,0xff7cc0,0xe000,W(SKT_Camera_Y_pos_P2)));}
  cpu_time(12);                                                                     /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
return s3k_draw_sprite(m,a);}
  cpu_time(28,28,16,16,16,16,20);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, move.w, move.w, move.w, move.l */
Q(a+46,L(a+16));Q(a+50,L(a+20));P(SKT_Camera_Y_pos_P2+2u,0x8000);P(SKT_Events_bg,0x22);P(SKT_Events_routine_fg,1);P(SKT_Screen_shake_flag,30);Q(a,SKT_Obj_SKTitle_DeathEggShake);/* fall through */
 case SKT_Obj_SKTitle_DeathEggShake:{
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w SKTitle_ScreenShake */
shake(m);
  cpu_time(16,W(SKT_Camera_Y_pos_P2)==0x100?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
  if(W(SKT_Camera_Y_pos_P2)!=0x100)cpu_time(32,32,12,12,12,18);                     /* TONGARA-EXTRAS: 68000 time: subi.l, addi.l, lea, move.l, move.w, bsr.w Copy_Map_Line_To_VRAM */
if(W(SKT_Camera_Y_pos_P2)!=0x100){Q(a+50,L(a+50)-0x8000u);Q(SKT_Camera_Y_pos_P2,L(SKT_Camera_Y_pos_P2)+0x8000u);TRY(s3k_sk_title_map_line(v,0xff7cc0,0xe000,W(SKT_Camera_Y_pos_P2)));}uint16_t x=W(a+46),y=W(a+50);
  cpu_time(12,12,12,W(SKT_Screen_shake_flag)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, tst.w, beq.s */
  if(W(SKT_Screen_shake_flag))cpu_time(12,12);                                      /* TONGARA-EXTRAS: 68000 time: sub.w, sub.w */
  cpu_time(12,12,12);                                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jmp Draw_Sprite */
if(W(SKT_Screen_shake_flag)){x=(uint16_t)(x-W(SKT_Camera_X_pos_P2_copy));y=(uint16_t)(y-W(SKT_Camera_Y_pos_P2_copy));}P(a+16,x);P(a+20,y);return s3k_draw_sprite(m,a);}
 case SKT_Obj_SKTitle_Mountain:
  cpu_time(24,16,16,16,16,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b, move.b, move.l */
setup(m,a,SKT_Map_SKTitle_Mountain,SKT_ArtTile_SKTitle_Mountain|0x6000u,0x100,0x30,8);Q(a,SKT_Obj_SKTitle_MountainMain);/* fall through */
 case SKT_Obj_SKTitle_MountainMain:{uint16_t x=(uint16_t)(0x140u-W(SKT_Camera_X_pos_P2)),y=(uint16_t)(0x1a8u-W(SKT_Camera_Y_pos_P2));
  cpu_time(8,8,12,12,12,W(SKT_Screen_shake_flag)?8:10);                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, sub.w, sub.w, tst.w, beq.s */
  if(W(SKT_Screen_shake_flag))cpu_time(12,12);                                      /* TONGARA-EXTRAS: 68000 time: sub.w, sub.w */
  cpu_time(12,12,12);                                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jmp Draw_Sprite */
if(W(SKT_Screen_shake_flag)){x=(uint16_t)(x-W(SKT_Camera_X_pos_P2_copy));y=(uint16_t)(y-W(SKT_Camera_Y_pos_P2_copy));}P(a+16,x);P(a+20,y);return s3k_draw_sprite(m,a);}
 case SKT_Obj_SKTitle_Banner:
  cpu_time(16,o[36]==1u?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: subq.b, beq.s */
  if(o[36]!=1u)cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
  if(o[36]==1u)cpu_time(24,16,16,16,16,16,16,16,24,20);                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b, move.b, move.w, move.w, move.w, move.l, move.l */
if(--o[36])return S3K_OK;
setup(m,a,SKT_Map_SKTitle_Banner,SKT_ArtTile_SKTitle_Banner|0x8000u,0,0x7c,0x28);P(a+16,0x120);P(a+20,0x180);P(a+26,0x400);Q(a+48,0xffa00000);Q(a,SKT_Obj_SKTitle_BannerMain);/* fall through */
 case SKT_Obj_SKTitle_BannerMain:{uint8_t old=o[52];Q(a+48,L(a+48)+(uint32_t)((int32_t)(int16_t)W(a+26)*256));int16_t off=(int16_t)W(a+48);o[52]=0;int delta=0x40;
  cpu_time(12,12,4,24,24,12,16,8,8,off<0?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.w, ext.l, lsl.l, add.l, move.w, move.b, move.w, cmpi.w, blt.s */
  if(off>=0)cpu_time(off?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: bne.s */
  if(!off){                                                                         /* TONGARA-EXTRAS: 68000 time */
      cpu_time(16,W(a+26)!=0xffa5?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
      if(W(a+26)==0xffa5)cpu_time(20,24,24,24,24,10);                               /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.l, move.l, move.l, bra.s */
  }                                                                                 /* TONGARA-EXTRAS: 68000 time */
  if(off>0||(!off&&W(a+26)!=0xffa5))cpu_time(16,8);                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
#if S3K_TONGARA_EXTRAS
if(!off&&W(a+26)==0xffa5&&dcrsdk_sk_title_on(m))TRY(dcrsdk_sk_title_menu_load(v));/* TONGARA-EXTRAS: TITLE SCREEN: the menu's words */
#endif
if(off>=0){if(!off&&W(a+26)==0xffa5){Q(a,SKT_Obj_SKTitle_BannerDisplay);Q(SKT_Dynamic_object_RAM+148u,SKT_Obj_SKTitle_Icon);Q(SKT_Dynamic_object_RAM+222u,SKT_Obj_SKTitle_Icon2);Q(SKT_Dynamic_object_RAM+296u,SKT_Obj_SKTitle_TM);Q(SKT_Dynamic_object_RAM+370u,SKT_Obj_SKTitle_Copyright);goto banner_pos;}o[52]=255;delta=-0x40;}P(a+26,W(a+26)+delta);
  cpu_time(16,12,old!=o[52]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: add.w, cmp.b, beq.s */
  if(old!=o[52])cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: asr */
if(old!=o[52]){int16_t speed=(int16_t)W(a+26);P(a+26,speed>=0?speed/2:-((-speed+1)/2));}banner_pos:
  cpu_time(12,4,8,12);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, neg.w, addi.w, move.w */
#if S3K_TONGARA_EXTRAS
P(a+20,(uint16_t)(0x118-(int16_t)W(a+48)-dcrsdk_sk_title_logo_lift(m)));             /* TONGARA-EXTRAS: TITLE SCREEN: the logo higher, over the menu */
#else
P(a+20,0x118-(int16_t)W(a+48));
#endif
}/* fall through */
 case SKT_Obj_SKTitle_BannerDisplay:
  cpu_time(12);                                                                     /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
return s3k_draw_sprite(m,a);
 case SKT_Obj_SKTitle_HandAnim:
  cpu_time(12,8,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, jsr Add_To_DMA_Queue */
TRY(upload(m,0xff4800,(SKT_ArtTile_SKTitle_SonicKnuxStand+1u)*32u,0x30));
  cpu_time(12,8,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, jsr Add_To_DMA_Queue */
TRY(upload(m,0xff4e40,(SKT_ArtTile_SKTitle_SonicKnuxStand+4u)*32u,0x290));
  cpu_time(16,20);                                                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.l */
o[48]=180;Q(a,SKT_Obj_SKTitle_HandAnimMain);/* fall through */
 case SKT_Obj_SKTitle_HandAnimMain:return hands(m,a);
 case SKT_Obj_SKTitle_Icon:
#if S3K_TONGARA_EXTRAS
 if(dcrsdk_sk_title_on(m)){Q(a,SKT_Obj_SKTitle_IconDisplay);return dcrsdk_sk_title_selection(h,a);}/* TONGARA-EXTRAS: TITLE SCREEN: this game's menu */
#endif
  cpu_time(16,16,20,20,24,16,20,8,16,16,16,12,20,12,8,12,16,20);                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, move.l, move.w, bset, lea, move.w, move.w, move.w, move.w, andi.b, move.b, ror.b, move.b, move.b, move.l */
P(a+16,0x108);P(a+20,0x150);P(a+68,W(a+16));P(a+70,W(a+20));Q(a+12,SKT_Map_SKTitle_Icon);P(a+10,SKT_ArtTile_SKTitle_Menu|0x8000u);o[4]|=64;P(a+22,2);P(a+24,W(a+16));P(a+26,W(a+20));P(a+28,0);B(SKT_Title_screen_option)&=1;o[38]=(uint8_t)(B(SKT_Title_screen_option)<<7);o[39]=8;Q(a,SKT_Obj_SKTitle_IconDisplay);/* fall through */
 case SKT_Obj_SKTitle_IconDisplay:{
#if S3K_TONGARA_EXTRAS
 if(dcrsdk_sk_title_on(m))return dcrsdk_sk_title_selection(h,a);                  /* TONGARA-EXTRAS: TITLE SCREEN: this game's menu */
#endif
 unsigned choice=B(SKT_Title_screen_option);
  cpu_time(4,12,12,8,(o[38]&127u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.b, andi.b, bne.s */
if(!(o[38]&127u)){uint8_t pressed=B(SKT_Ctrl_1_pressed);
  cpu_time(12,10,pressed&1u?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, btst, beq.s */
  if(pressed&1u){                                                                   /* TONGARA-EXTRAS: 68000 time */
      cpu_time(16,16,4,choice?10:8);                                                /* TONGARA-EXTRAS: 68000 time: subq.b, move.b, subq.b, bcc.s */
      if(!choice)cpu_time(8);                                                       /* TONGARA-EXTRAS: 68000 time: move.b */
  }                                                                                 /* TONGARA-EXTRAS: 68000 time */
if(pressed&1u){o[38]-=8;o[39]=248;choice=(choice-1u)&255u;if(choice==255)choice=1;}
  cpu_time(10,pressed&2u?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
  if(pressed&2u)cpu_time(16,16,4,8,8,10);                                           /* TONGARA-EXTRAS: 68000 time: addq.b, move.b, addq.b, andi.b, cmpi.b, blo.s */
  cpu_time(12,8,pressed&3u?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
  if(pressed&3u)cpu_time(4,20);                                                     /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
if(pressed&2u){o[38]+=8;o[39]=8;choice=(choice+1u)&1u;}B(SKT_Title_screen_option)=(uint8_t)choice;if(pressed&3u)TRY(s3k_play_sfx(m,SKT_sfx_Switch,h->bus,h->bus_user));}
  cpu_time(12,8,(o[38]&127u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
  if(o[38]&127u)cpu_time(12,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, add.b */
if(o[38]&127u)o[38]+=o[39];
int32_t sine,cosine;
  cpu_time(12,8,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, jsr GetSineCosine */
TRY(s3k_sine_cosine(&m->rom,(uint8_t)(o[38]+0x98u),&sine,&cosine));
  cpu_muls(5,4);                                                                    /* TONGARA-EXTRAS: 68000 time: muls.w */
  cpu_muls(5,4);                                                                    /* TONGARA-EXTRAS: 68000 time: muls.w */
  cpu_time(24,24,4,4,12,12,4,4,12,12,4,4,12,8,(int8_t)(o[38]-0xa0u)<0?8:10);        /* TONGARA-EXTRAS: 68000 time: asr.l, asr.l, move.w, move.w, add.w, add.w, neg.w, neg.w, add.w, add.w, moveq, moveq, move.b, subi.b, bpl.s */
  if((int8_t)(o[38]-0xa0u)<0)cpu_time(6,6,6);                                       /* TONGARA-EXTRAS: 68000 time: exg, exg, exg */
  cpu_time(4,8,8,8,8,8,8,12,12);                                                    /* TONGARA-EXTRAS: 68000 time: addq.b, lea, move.w, move.w, move.w, move.w, move.w, move.b, jmp Draw_Sprite */
int x=cosine*5,y=sine*5;x=x>=0?x/256:-((-x+255)/256);y=y>=0?y/256:-((-y+255)/256);uint16_t x1=(uint16_t)(W(a+68)+x),y1=(uint16_t)(W(a+70)+y),x2=(uint16_t)(W(a+68)-x),y2=(uint16_t)(W(a+70)-y);unsigned f1=0,f2=2;if((int8_t)(o[38]-0xa0u)<0){uint16_t t=x1;x1=x2;x2=t;t=y1;y1=y2;y2=t;f1=2;f2=0;}P(a+24,x1);P(a+26,y1);P(a+28,f1);P(a+30,x2);P(a+32,y2);o[35]=(uint8_t)(f2+1u);return s3k_draw_sprite(m,a);}
 case SKT_Obj_SKTitle_Icon2:
  cpu_time(16,16,24,16,12,12,12,16,20);                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.l, move.w, move.b, move.b, move.b, move.b, move.l */
P(a+16,0xd0);P(a+20,0x14c);Q(a+12,SKT_Map_SKTitle_Icon);P(a+10,SKT_ArtTile_SKTitle_Menu|0x8000u);o[32]=o[33]=B(SKT_Title_screen_option);o[35]=1;Q(a,SKT_Obj_SKTitle_Icon2Display);/* fall through */
 case SKT_Obj_SKTitle_Icon2Display:
#if S3K_TONGARA_EXTRAS
 if(dcrsdk_sk_title_on(m))return dcrsdk_sk_title_icon(h,a);                        /* TONGARA-EXTRAS: TITLE SCREEN: S&K's icon by this game's menu */
#endif
  cpu_time(20,12,20);                                                               /* TONGARA-EXTRAS: 68000 time: move.b, lea, jsr Animate_Sprite */
o[32]=B(SKT_Title_screen_option);TRY(s3k_animate_sprite(&m->rom,(S3kObject*)(void*)o,SKT_Ani_SKTitle_Icon,0));
  cpu_time(12);                                                                     /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
return s3k_draw_sprite(m,a);
 case SKT_Obj_SKTitle_TM:
  cpu_time(24,16,16,16,16,16,16,20);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, move.w, move.b, move.b, move.l */
setup(m,a,SKT_Map_SKTitle_TM,SKT_ArtTile_SKTitle_Menu|0x8000u,0x80,8,4);P(a+16,0x1a2);P(a+20,0x11d);Q(a,SKT_Obj_SKTitle_TMDisplay);
#if S3K_TONGARA_EXTRAS
P(a+20,(uint16_t)(0x11d-dcrsdk_sk_title_logo_lift(m)));                             /* TONGARA-EXTRAS: TITLE SCREEN: the TM with the logo */
#endif
/* fall through */
 case SKT_Obj_SKTitle_TMDisplay:
  cpu_time(12,(B(SKT_Graphics_flags)&128u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
  cpu_time((B(SKT_Graphics_flags)&128u)?12:16);                                     /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite or rts */
return(B(SKT_Graphics_flags)&128u)?s3k_draw_sprite(m,a):S3K_OK;
 case SKT_Obj_SKTitle_Copyright:
  cpu_time(24,16,16,16,16,16,16,20);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, move.w, move.b, move.b, move.l */
setup(m,a,SKT_Map_SKTitle_Copyright,SKT_ArtTile_SKTitle_Menu|0x8000u,0x80,0x2c,4);P(a+16,0x17f);P(a+20,0x152);Q(a,SKT_Obj_SKTitle_CopyrightDisplay);
#if S3K_TONGARA_EXTRAS
if(dcrsdk_sk_title_on(m)){P(a+16,0x180);P(a+20,0x150);}                            /* TONGARA-EXTRAS: TITLE SCREEN: where S3&K's title has its copyright */
#endif
/* fall through */
 case SKT_Obj_SKTitle_CopyrightDisplay:
  cpu_time(12);                                                                     /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
return s3k_draw_sprite(m,a);
 default:*handled=0;return S3K_OK;
}}
static S3kResult object(void*u,S3kMemory*m,uint32_t code,uint32_t*a,uint16_t*n){S3kGameHost*h=u;int handled;TRY(s3k_sk_title_object(h,code,*a,&handled));if(handled)return S3K_OK;return h->object?h->object(h->object_user,m,code,a,n):S3K_UNMAPPED;}
static S3kResult sprites(S3kGameHost*h){
 cpu_time(20);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr Process_Sprites */
TRY(s3k_process_sprites(h->vdp->memory,object,h));
 cpu_time(20);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr Render_Sprites */
return s3k_render_sprite_queue(h->vdp->memory);}
static void reset_counters(S3kMemory*m){B(SKT_Life_count)=B(SKT_Life_count_P2)=3;P(SKT_Ring_count,0);Q(SKT_Timer,0);Q(SKT_Score,0);P(SKT_Ring_count_P2,0);Q(SKT_Timer_P2,0);Q(SKT_Score_P2,0);Q(SKT_Next_extra_life_score,5000);Q(SKT_Next_extra_life_score_P2,5000);}
S3kResult s3k_sk_title_start(S3kGameHost*h){S3kMemory*m=h->vdp->memory;
#if S3K_TONGARA_EXTRAS
if(dcrsdk_sk_title_on(m)){TRY(dcrsdk_sk_title_leave(h->vdp));return s3k_title_start_chosen(h);}/* TONGARA-EXTRAS: TITLE SCREEN: this game's choices */
#endif
B(SKT_Game_mode)=S3K_MODE_LEVEL;reset_counters(m);B(SKT_Continue_count)=0;
 cpu_time(16,16,16,4,12,16,16,12,16,16,12,24,24,4,18);                              /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, moveq, move.w, move.l, move.l, move.w, move.l, move.l, move.b, move.l, move.l, moveq, bsr.w Play_SFX */
TRY(s3k_play_sfx(m,0xe1,h->bus,h->bus_user));unsigned choice=B(SKT_Title_screen_option);
 cpu_time(4,12,8,choice>=2?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: moveq, move.b, cmpi.b, bhs.w */
 if(choice>=2)cpu_time(16,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, rts */
 if(choice<2){                                                                      /* TONGARA-EXTRAS: 68000 time */
     cpu_time(4,4,12,8,12,12,12,16,16,24,16,16,24,24,12,B(SKT_Level_select_flag)?8:10); /* TONGARA-EXTRAS: 68000 time: add.w, addq.w, move.w, move.w, move.w, move.w, move.w, clr.w, clr.w, clr.l, clr.w, clr.b, clr.l, clr.l, tst.b, beq.s */
     if(B(SKT_Level_select_flag)){                                                  /* TONGARA-EXTRAS: 68000 time */
         cpu_time(16,(B(SKT_Ctrl_1)&0x40u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
         if(B(SKT_Ctrl_1)&0x40u)cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: move.b */
     }                                                                              /* TONGARA-EXTRAS: 68000 time */
     cpu_time(16);                                                                  /* TONGARA-EXTRAS: 68000 time: rts */
 }                                                                                  /* TONGARA-EXTRAS: 68000 time */
if(choice>=2){B(SKT_Game_mode)=0x28;return S3K_OK;}P(SKT_Player_option,choice*2u+1u);P(SKT_Current_zone_and_act,0x700);P(SKT_Apparent_zone_and_act,0x700);P(SKT_Saved_zone_and_act,0x700);P(SKT_Current_special_stage,0);P(SKT_Emerald_counts,0);Q(SKT_Collected_emeralds_array,0);P(SKT_Collected_emeralds_array+4u,0);B(SKT_Collected_emeralds_array+6u)=0;Q(SKT_Collected_special_ring_array,0);Q(SKT_Save_pointer,0);if(B(SKT_Level_select_flag)&&(B(SKT_Ctrl_1)&0x40u))B(SKT_Game_mode)=0x28;return S3K_OK;}
S3kResult s3k_sk_title_demo(S3kGameHost*h){S3kMemory*m=h->vdp->memory;
#if S3K_TONGARA_EXTRAS
TRY(dcrsdk_sk_title_leave(h->vdp));                                                 /* TONGARA-EXTRAS: TITLE SCREEN: the line interrupt off */
if(dcrsdk_sk_title_on(m)&&DCRSDK_DEMOS(m)!=DCRSDK_DEMOS_SK)return s3k_title_demo_start(h);/* TONGARA-EXTRAS: DEMOS: S3&K's or Sonic 3's */
#endif
 cpu_time(4,18);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq, bsr.w Play_SFX */
TRY(s3k_play_sfx(m,0xe1,h->bus,h->bus_user));uint16_t next=W(SKT_Next_demo_number);
 cpu_time(12,8,next<3?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, bhs.s */
 if(next<3)cpu_time(4);                                                             /* TONGARA-EXTRAS: 68000 time: moveq */
if(next<3)next=3;
P(SKT_Next_demo_number,next);P(SKT_Demo_number,next);const uint8_t*p;TRY(rom(m,SKT_DemoLevels+2u*(next&7u),2,&p));uint16_t zone=s3k_be16(p);P(SKT_Current_zone_and_act,zone);P(SKT_Apparent_zone_and_act,zone);P(SKT_Saved_zone_and_act,zone);uint16_t n=(uint16_t)(next+1);
 cpu_time(12,12,8,4,8,14,12,12,12,12,4,8,n<7?10:8);                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, andi.w, add.w, lea, move.w, move.w, move.w, move.w, move.w, addq.w, cmpi.w, blo.s */
 if(n>=7)cpu_time(4);                                                               /* TONGARA-EXTRAS: 68000 time: moveq */
 cpu_time(12,4,zone&0x8000u?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, bpl.s */
 if(zone&0x8000u)cpu_time(16,16,16,16,16,24,16,16,10);                              /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.b, clr.w, clr.l, clr.w, clr.b, bra.s */
 if(!(zone&0x8000u))cpu_time(8,zone==0x700?8:10);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
 if(zone==0x700)cpu_time(18,16,16,16,16,12,12,16,16,16,16,24,16,16,16,16,16,16,16); /* TONGARA-EXTRAS: 68000 time: jsr Prep_MHZDemo, move.w, move.w, move.b, move.b, move.w, move.w, move.w, move.w, clr.w, clr.b, clr.l, clr.b, move.w, move.w, move.w, move.w, clr.b, rts */
 if(!(zone&0x8000u))cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
 cpu_time(16,16,16,4,12,16,16,12,16,16,24,24,16);                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, moveq, move.w, move.l, move.l, move.w, move.l, move.l, move.l, move.l, rts */
if(n>=7)n=3;
P(SKT_Next_demo_number,n);if(zone&0x8000u){B(SKT_Game_mode)=S3K_MODE_SPECIAL_STAGE;B(SKT_Current_special_stage)=1;B(SKT_SK_special_stage_flag)=1;B(SKT_Current_zone)=7;P(SKT_Emerald_counts,0);Q(SKT_Collected_emeralds_array,0);P(SKT_Collected_emeralds_array+4,0);B(SKT_Collected_emeralds_array+6)=0;}else{if(zone==0x700){P(SKT_Saved_X_pos,0x6f4);P(SKT_Saved_Y_pos,0x9ec);B(SKT_Last_star_post_hit)=B(SKT_Saved_last_star_post_hit)=1;P(SKT_Saved_zone_and_act,zone);P(SKT_Saved_apparent_zone_and_act,zone);P(SKT_Saved_art_tile,SKT_ArtTile_Player_1);P(SKT_Saved_solid_bits,0xc0d);P(SKT_Saved_ring_count,0);B(SKT_Saved_extra_life_flags)=0;Q(SKT_Saved_timer,0);B(SKT_Saved_dynamic_resize_routine)=0;P(SKT_Saved_camera_max_Y_pos,0xaa0);P(SKT_Saved_camera_X_pos,0x680);P(SKT_Saved_camera_Y_pos,0x98c);P(SKT_Saved_mean_water_level,0x1000);B(SKT_Saved_water_full_screen_flag)=0;}B(SKT_Game_mode)=S3K_MODE_DEMO;}P(SKT_Demo_mode_flag,1);reset_counters(m);return S3K_OK;}
/* Entry after the shared Title_Screen reset (before any combined-ROM assets). */
S3kResult s3k_sk_title_screen(S3kGameHost*h){S3kVdp*v=h->vdp;S3kMemory*m=v->memory;uint32_t dest=0xff0000;
 cpu_time(12,12,18);                                                                /* TONGARA-EXTRAS: 68000 time: lea, lea, bsr.w Kos_Decomp */
TRY(kos(m,SKT_ArtKos_SKTitleScreenBG,&dest));
 cpu_time(12,18);                                                                   /* TONGARA-EXTRAS: 68000 time: lea, bsr.w Kos_Decomp */
TRY(kos(m,SKT_ArtKos_BigSEGA,&dest));
 cpu_time(12,18);                                                                   /* TONGARA-EXTRAS: 68000 time: lea, bsr.w Kos_Decomp */
TRY(kos(m,SKT_ArtKos_SKTitle_SonicFall,&dest));
 cpu_time(4,8,12,8,8,20);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, lsr.w, move.l, move.w, move.w, jsr Add_To_DMA_Queue */
TRY(upload(m,0xff0000,0,0xe20));
 cpu_time(12,8,8,20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, jsr Add_To_DMA_Queue */
TRY(upload(m,0xff1c40,SKT_ArtTile_SKTitle_Sega*32u,0x1640));dest=0xff4e00;
 cpu_time(12,12,18);                                                                /* TONGARA-EXTRAS: 68000 time: lea, lea, bsr.w Kos_Decomp */
TRY(kos(m,SKT_ArtKos_SKTitle_DeathEgg,&dest));
 cpu_time(12,8,8,20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, jsr Add_To_DMA_Queue */
TRY(upload(m,0xff4e00,SKT_ArtTile_SKTitle_DeathEgg*32u,0x720));dest=0xff5d00;
 cpu_time(12,12,18);                                                                /* TONGARA-EXTRAS: 68000 time: lea, lea, bsr.w Kos_Decomp */
TRY(kos(m,SKT_ArtKos_SKTitle_Mountain,&dest));
 cpu_time(12,8,8,20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, jsr Add_To_DMA_Queue */
TRY(upload(m,0xff5d00,SKT_ArtTile_SKTitle_Mountain*32u,0x150));
 cpu_time(12,12,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, bsr.w Eni_Decomp */
TRY(enigma(m,SKT_MapEni_SKTitle_Sega,0xff7400,SKT_ArtTile_SKTitle_Sega|0x8000u));
 cpu_time(12,(B(SKT_Graphics_flags)&128u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
 if(!(B(SKT_Graphics_flags)&128u))cpu_time(8,16,16,16,16,16,16);                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, move.w, move.w, move.w */
if(!(B(SKT_Graphics_flags)&128u)){static const uint16_t offsets[]={0x775c,0x775e,0x7760,0x77ac,0x77ae,0x77b0};for(unsigned i=0;i<6;i++)P(0xff0000u+offsets[i],SKT_ArtTile_SKTitle_Sega|0xa000u);}
 cpu_time(12,12,4,4,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, move.l, moveq, moveq, jsr Plane_Map_To_VRAM */
TRY(map(v,0xff7400,0xc000));
 cpu_time(12,12,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, bsr.w Eni_Decomp */
TRY(enigma(m,SKT_MapEni_SKTitle_Background,0xff7cc0,0));
 cpu_time(12,12,18,12,4,4);                                                         /* TONGARA-EXTRAS: 68000 time: lea, move.l, bsr.w RAM_Map_Data_To_VDP, lea, moveq, moveq */
/* RAM_Map_Data_To_VDP deliberately repeats the first row. */for(unsigned row=0;row<32;row++){
  cpu_time(4,4,18,16);                                                              /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, bsr.s sub_5D42, move.l to the VDP */
TRY(command(v,(uint16_t)(0xe000+row*128u)));for(unsigned i=0;i<40;i++){
  cpu_time(12);                                                                     /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
TRY(s3k_vdp_data_write(v,W(0xff7cc0+2u*i)));
  cpu_time(i<39u?10:14);                                                            /* TONGARA-EXTRAS: 68000 time: dbf */
}
  cpu_time(16,4,16,row<31u?10:14);                                                  /* TONGARA-EXTRAS: 68000 time: rts, movea.l, addi.l, dbf */
}
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */

 static const uint32_t frames[]={SKT_MapEni_SKTitle_Frame1,SKT_MapEni_SKTitle_Frame2,SKT_MapEni_SKTitle_Frame3,SKT_MapEni_SKTitle_Frame4};for(unsigned i=0;i<4;i++){
  cpu_time(8,12,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, bsr.w Eni_Decomp */
TRY(enigma(m,frames[i],0xff8580+2240u*i,SKT_ArtTile_SKTitle_SonicKnuxStand|0x8000u));}
 cpu_time(12,12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
TRY(s3k_queue_kos(m,SKT_ArtKos_SKTitle_SonKnuxHand,0xff4800));
 cpu_time(8,4);                                                                     /* TONGARA-EXTRAS: 68000 time: lea, moveq */
 for(unsigned line=0;line<4u;line++){
  cpu_time(12,4);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w, moveq */
  for(unsigned i=0;i<15u;i++)cpu_time(12,i<14u?10:14);                              /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
  cpu_time(line<3u?10:14);                                                          /* TONGARA-EXTRAS: 68000 time: dbf */
 }
#if S3K_TONGARA_EXTRAS
for(unsigned line=0;line<4;line++){P(SKT_Target_palette+line*32u,0);for(unsigned i=1;i<16;i++)P(SKT_Target_palette+line*32u+2u*i,dcrsdk_bs_title_on(m)?0:0xeee);}/* TONGARA-EXTRAS: TITLE SCREEN: BLUE SPHERE: a black page */
#else
for(unsigned line=0;line<4;line++){P(SKT_Target_palette+line*32u,0);for(unsigned i=1;i<16;i++)P(SKT_Target_palette+line*32u+2u*i,0xeee);}
#endif
 cpu_time(12,8,4);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
 for(unsigned i=0;i<8u;i++)cpu_time(20,i<7u?10:14);                                 /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
TRY(palette(m,SKT_Pal_SKTitle_SegaBG,SKT_Target_palette_line_2,32));
 cpu_time(16,16,(B(SKT_Graphics_flags)&64u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
 if(B(SKT_Graphics_flags)&64u)cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: move.w */
P(SKT_Demo_timer,(B(SKT_Graphics_flags)&64u)?150:180);
 cpu_time(12,8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, ori.b, move.w to the VDP */
TRY(s3k_vdp_control_write(v,(uint16_t)(W(SKT_VDP_reg_1_command)|0x40u)));
 cpu_time(18,16,18);                                                                /* TONGARA-EXTRAS: 68000 time: bsr.w Pal_FadeFromBlack, move.w, jsr Pal_FillBlack */
P(SKT_Palette_fade_info,63);TRY(s3k_pal_fill_black(m));
 cpu_time(8);                                                                       /* TONGARA-EXTRAS: 68000 time: move.w */
#if S3K_TONGARA_EXTRAS
if(dcrsdk_bs_title_on(m))TRY(dcrsdk_bs_title_sega_fade(h));else                     /* TONGARA-EXTRAS: TITLE SCREEN: BLUE SPHERE: Blue Sphere 32Y's fade in */
#endif
for(unsigned i=0;i<22;i++){
  cpu_time(16,18);                                                                  /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w Wait_VSync */
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_FADE_VINT
TRY(wait(h,0x12));                                                                  /* TONGARA-EXTRAS: VInt_ID_12, as Pal_FadeFromBlack */
#else
TRY(wait(h,2));
#endif
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: bsr.s Pal_FromBlack */
TRY(s3k_pal_step(m,S3K_FADE_FROM_BLACK));
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w Process_Nem_Queue_Init */
TRY(s3k_nem_queue_init(m));
  cpu_time(i<21u?10:14);                                                            /* TONGARA-EXTRAS: 68000 time: dbf */
}
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */

 cpu_time(4,18);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq, bsr.w Play_Music */
TRY(s3k_play_music(m,0xff,h->bus,h->bus_user));do{
  cpu_time(16);                                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
  B(S3K_RAM_VINT_ROUTINE)=0x14;                                                    /* TONGARA-EXTRAS: set before the queue, as loc_520C does */
  cpu_time(20);                                                                     /* TONGARA-EXTRAS: 68000 time: jsr Process_Kos_Queue */
TRY(s3k_game_process_kos(h,m));
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w Wait_VSync */
TRY(wait(h,0x14));
  cpu_time(20);                                                                     /* TONGARA-EXTRAS: 68000 time: jsr Process_Kos_Module_Queue */
TRY(s3k_kos_module_queue_process(m));
  cpu_time(12,B(SKT_Kos_modules_left)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
if(B(SKT_Kos_modules_left))continue;
  cpu_time(12,8,(B(SKT_Ctrl_1_pressed)&128u)?10:12);                                /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.w */
if(B(SKT_Ctrl_1_pressed)&128u)break;
  cpu_time(12,W(SKT_Demo_timer)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
}while(W(SKT_Demo_timer)||B(SKT_Kos_modules_left));
 cpu_time(4,18);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq, bsr.w Play_Music */
TRY(s3k_play_music(m,0xfe,h->bus,h->bus_user));
#if S3K_TONGARA_EXTRAS
if(dcrsdk_bs_title_on(m))return dcrsdk_bs_title_screen(h);                          /* TONGARA-EXTRAS: TITLE SCREEN: Blue Sphere's title after the SEGA screen */
#endif
 cpu_time(12,8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
 for(unsigned i=0;i<32u;i++)cpu_time(20,i<31u?10:14);                               /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
TRY(palette(m,SKT_Pal_SKTitle_Sonic,SKT_Target_palette,128));
 cpu_time(12,8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
TRY(s3k_queue_kos_module(m,SKT_ArtKosM_SonicKnuxStand,SKT_ArtTile_SKTitle_SonicKnuxStand*32u));
 cpu_time(16,16,24,24,24);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.l, move.l, move.l */
P(SKT_Palette_fade_info,63);P(SKT_Palette_fade_timer,22);Q(SKT_Player_1,SKT_Obj_SKTitle_SonicFall);Q(SKT_Player_2,SKT_Obj_SKTitle_DeathEgg);Q(SKT_Reserved_object_3,SKT_Obj_SKTitle_Mountain);
 cpu_time(4,18);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq, bsr.w Play_Music */
TRY(s3k_play_music(m,0x25,h->bus,h->bus_user));
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_WAITS_FOR_MUSIC
dcrsdk_title_song_started(m);                                                       /* TONGARA-EXTRAS: TITLE MUSIC: BLUE SPHERE lasts as its own title */
#endif
 cpu_time(16,16,16,(B(SKT_Graphics_flags)&64u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: move.b, move.w, btst, beq.s */
 if(B(SKT_Graphics_flags)&64u)cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: move.w */
B(SKT_Life_count)=3;P(SKT_Demo_timer,(B(SKT_Graphics_flags)&64u)?900:1080);
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
 if(dcrsdk_sk_title_on(m)){TRY(dcrsdk_title_back_load(v));dcrsdk_title_back_whiten(7);}   /* TONGARA-EXTRAS: the B label, white with the screen, from the first step out of it */
#endif
 int menu=0;for(;;){
  cpu_time(16);                                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
  B(S3K_RAM_VINT_ROUTINE)=0x1a;                                                    /* TONGARA-EXTRAS: set before the queue, as loc_52A6 does */
  cpu_time(20);                                                                     /* TONGARA-EXTRAS: 68000 time: jsr Process_Kos_Queue */
TRY(s3k_game_process_kos(h,m));
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w Wait_VSync */
TRY(wait(h,0x1a));
  cpu_time(12,W(SKT_Palette_fade_timer)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
  if(W(SKT_Palette_fade_timer))cpu_time(16,18);                                     /* TONGARA-EXTRAS: 68000 time: subq.w, bsr.w Pal_FromWhite */
if(W(SKT_Palette_fade_timer)){P(SKT_Palette_fade_timer,W(SKT_Palette_fade_timer)-1u);TRY(s3k_pal_step(m,S3K_FADE_FROM_WHITE));}TRY(sprites(h));
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
 if(dcrsdk_sk_title_on(m)){                                                         /* TONGARA-EXTRAS: the B label, and B */
  TRY(dcrsdk_title_back_draw(m,0));                                                 /* TONGARA-EXTRAS */
  if(!L(SKT_Dynamic_object_RAM+148u)&&s3k_title_back_pressed(m))return s3k_title_back_chosen(h);/* TONGARA-EXTRAS: before the banner lands (the menu's B is below) */
 }                                                                                  /* TONGARA-EXTRAS */
#endif
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w SKTitle_DeformBG */
TRY(s3k_sk_title_deform(v));
  cpu_time(20);                                                                     /* TONGARA-EXTRAS: 68000 time: jsr Process_Kos_Module_Queue */
TRY(s3k_kos_module_queue_process(m));if(!menu){
  cpu_time(12,8,(B(SKT_Ctrl_1_pressed)&128u)?10:12);                                /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.w */
  if(B(SKT_Ctrl_1_pressed)&128u){                                                   /* TONGARA-EXTRAS: 68000 time */
      cpu_time(12,W(SKT_Palette_fade_timer)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
  }else{                                                                            /* TONGARA-EXTRAS: 68000 time */
      cpu_time(16,L(SKT_Dynamic_object_RAM)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: tst.l, beq.s */
      if(L(SKT_Dynamic_object_RAM))cpu_time(10);                                    /* TONGARA-EXTRAS: 68000 time: bra.w */
  }                                                                                 /* TONGARA-EXTRAS: 68000 time */
if(B(SKT_Ctrl_1_pressed)&128u){if(W(SKT_Palette_fade_timer))continue;int used;
  cpu_time(8,18);                                                                   /* TONGARA-EXTRAS: 68000 time: lea, bsr.w Obj_SKTitle_HandAnim */
TRY(s3k_sk_title_object(h,SKT_Obj_SKTitle_HandAnim,SKT_Dynamic_object_RAM+74u,&used));
  cpu_time(24,20,20,16,4,12,8,12,12,12,12);                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, moveq, move.w, move.w, move.w, move.w, move.w, move.w */
  cpu_time(12,8,4);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
  for(unsigned i=0;i<8u;i++)cpu_time(24,20,i<7u?10:14);                             /* TONGARA-EXTRAS: 68000 time: move.l, move.l, dbf */
Q(SKT_Player_2,SKT_Obj_SKTitle_DeathEggShake);P(SKT_Player_2+46u,0x140);P(SKT_Player_2+50u,0x70);P(SKT_Events_routine_fg,3);P(SKT_Screen_shake_flag,0);P(SKT_V_scroll_value_BG,0x100);P(SKT_Camera_Y_pos,0x100);P(SKT_Camera_Y_pos_P2,0x100);TRY(palette(m,SKT_Pal_SKTitle_Knux,SKT_Normal_palette_line_2,32));TRY(palette(m,SKT_Pal_SKTitle_Knux,SKT_Target_palette_line_2,32));
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w SKTitle_DeformBG */
TRY(s3k_sk_title_deform(v));
  cpu_time(16,18);                                                                  /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w Wait_VSync */
TRY(wait(h,0x1a));
  cpu_time(16);cpu_mask(1);                                                         /* TONGARA-EXTRAS: 68000 time: interrupts masked */
  cpu_time(12,12,4,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: lea, move.l, moveq, moveq, jsr Plane_Map_To_VRAM */
TRY(map(v,0xff7cc0,0xe000));
  cpu_time(8,18);                                                                   /* TONGARA-EXTRAS: 68000 time: lea, bsr.w Obj_SKTitle_SonicFallFinish */
TRY(finish_fall(v,SKT_Player_1));menu=1;continue;}if(L(SKT_Dynamic_object_RAM))menu=1;continue;}
#if S3K_TONGARA_EXTRAS
 if(dcrsdk_sk_title_on(m))TRY(dcrsdk_sk_title_frame(h));                          /* TONGARA-EXTRAS: TITLE SCREEN: the codes and the menu's second page */
#endif
 /* S3_Level_Select_Code is RTS in the original standalone cartridge. */
 cpu_time(18,16);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w S3_Level_Select_Code, rts */
 cpu_time(16,L(SKT_Dynamic_object_RAM+148u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: tst.l, beq.s */
 if(!L(SKT_Dynamic_object_RAM+148u))continue;
 cpu_time(12,W(SKT_Demo_timer)?12:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_WAITS_FOR_MUSIC
 TRY(dcrsdk_title_song_wait(h));                                                    /* TONGARA-EXTRAS: TITLE MUSIC: BLUE SPHERE: the song's own time */
#endif
 if(!W(SKT_Demo_timer))return s3k_sk_title_demo(h);
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK   /* TONGARA-EXTRAS */
 if(s3k_title_back_pressed(m)){if(dcrsdk_sk_title_on(m))TRY(dcrsdk_sk_title_leave(h->vdp));return s3k_title_back_chosen(h);}/* TONGARA-EXTRAS: B: the edition selection */
#endif   /* TONGARA-EXTRAS */
 cpu_time(12,8,(B(SKT_Ctrl_1_pressed)&128u)?12:10);                                 /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.w */
 if(B(SKT_Ctrl_1_pressed)&128u)return s3k_sk_title_start(h);
 }}
#if DCRSDK_LBZ_ESCAPE
/* TONGARA-EXTRAS: LAUNCH BASE ENDING: ORIGINS: this title's own opening without Sonic, the banner or the menu: the Death Egg comes
 * down on Angel Island's volcano, small explosions all over it, and the view goes on down over the island. Start skips it. */
#include "dcrsdk_art_small_explosion.inc"
static S3kResult scene_object(void*u,S3kMemory*m,uint32_t code,uint32_t*a,uint16_t*n){int handled;(void)m;(void)n;
 TRY(s3k_sk_title_object(u,code,*a,&handled));return handled?S3K_OK:S3K_UNMAPPED;}
/* The small explosions: a ball, then its smoke breaking up, drifting upwards; a new one somewhere on it every 8 frames.
 * They go in front, so they are put first in the finished sprite table. */
#define SMALL_TILE 0x500u
#define FALL 175u                                                                    /* frames down to the volcano */
enum{SMALL_MOST=4,SMALL_LIFE=24,SMALL_EVERY=8};
typedef struct{int x,y;unsigned age;}Small;
static void small_step(S3kMemory*m,Small*small,unsigned frame){
 for(unsigned i=0;i<SMALL_MOST;i++)if(small[i].age){small[i].y-=0x80;if(++small[i].age>SMALL_LIFE)small[i].age=0;}
 if(frame%SMALL_EVERY)return;
 Small*s=&small[frame/SMALL_EVERY%SMALL_MOST];uint32_t r=random_value(m);int x=(int)(r&127u)-64,y=(int)(r>>16&127u)-64;
 while(x*x+y*y>50*50){x=x*3/4;y=y*3/4;}
 s->x=((int)W(SKT_Player_2+16)+x)*256;s->y=((int)W(SKT_Player_2+20)+y)*256;s->age=1;}
static void small_draw(S3kMemory*m,const Small*small){static const uint8_t ends[5]={3,6,11,17,24};
 uint8_t*t=R(S3K_RAM_SPRITE_TABLE);unsigned n=0;for(unsigned i=0;i<SMALL_MOST;i++)n+=small[i].age!=0;
 if(!n)return;
 memmove(t+8u*n,t,8u*(80u-n));
 for(unsigned k=n;k<80u;k++)if(t[8u*k+3u])t[8u*k+3u]=(uint8_t)(t[8u*k+3u]+n<80u?t[8u*k+3u]+n:0u);
 for(unsigned i=0,k=0;i<SMALL_MOST;i++)if(small[i].age){unsigned f=0;while(small[i].age>ends[f])f++;
  s3k_put16(t+8u*k,(uint16_t)(small[i].y/256+small_explosion_at[f][1]));t[8u*k+2u]=5;t[8u*k+3u]=(uint8_t)(k+1u);
  s3k_put16(t+8u*k+4u,(uint16_t)(0x2000u+SMALL_TILE+4u*f));s3k_put16(t+8u*k+6u,(uint16_t)(small[i].x/256+small_explosion_at[f][0]));k++;}}
static int recorded_sound(int on){
#if DCRSDK_SPLASH_SCREEN
 return dcrsdk_fall_sound(on);
#else
 (void)on;return 0;
#endif
}
S3kResult dcrsdk_lbz_death_egg_scene(S3kGameHost*h){S3kVdp*v=h->vdp;S3kMemory*m=v->memory;uint32_t dest=0xff0000;
 recorded_sound(2);TRY(s3k_play_music(m,S3K_SOUND_CMD_FADE_OUT,h->bus,h->bus_user));
 TRY(s3k_pal_fade_out(m,S3K_FADE_TO_BLACK,s3k_game_wait_vsync,h));
 static const uint16_t setup_registers[]={0x8004,0x8230,0x8407,0x9001,0x9200,0x8b03,0x8700,0x8c81};
 TRY(s3k_vdp_control_write(v,(uint16_t)(0x8100u|(v->registers[1]&0xbfu))));
 for(unsigned i=0;i<sizeof setup_registers/sizeof *setup_registers;i++)TRY(s3k_vdp_control_write(v,setup_registers[i]));
 B(S3K_RAM_FULL_WATER)=0;B(S3K_RAM_WATER_FLAG)=0;B(S3K_RAM_LEVEL_STARTED)=0;P(S3K_RAM_KOS_COUNT,0);
 memset(&h->kos,0,sizeof h->kos);s3k_nem_queue_clear(m);
 TRY(s3k_clear_display_data(v,h->bus,h->bus_user));
 memset(R(S3K_RAM_SPRITE_INPUT),0,1024);memset(R(S3K_RAM_OBJECTS),0,(size_t)(S3K_RAM_OBJECTS_END-S3K_RAM_OBJECTS));
 TRY(s3k_init_sprite_table(m));s3k_dma_queue_init(m);
 /* (the rest of the camera's memory stays: the next level's name is in it) */
 P(SKT_Camera_X_pos_P2_copy,0);P(SKT_Camera_Y_pos_P2_copy,0);P(SKT_Camera_X_pos_P2,0);P(SKT_Camera_Y_pos_P2,0);P(SKT_Camera_X_pos,0);P(SKT_Camera_Y_pos,0);P(SKT_Events_bg,0);P(SKT_Events_routine_fg,0);P(SKT_Screen_shake_flag,0);
 TRY(kos(m,SKT_ArtKos_SKTitleScreenBG,&dest));TRY(upload(m,0xff0000,0,0xe20));dest=0xff4e00;
 TRY(kos(m,SKT_ArtKos_SKTitle_DeathEgg,&dest));TRY(upload(m,0xff4e00,SKT_ArtTile_SKTitle_DeathEgg*32u,0x720));dest=0xff5d00;
 TRY(kos(m,SKT_ArtKos_SKTitle_Mountain,&dest));TRY(upload(m,0xff5d00,SKT_ArtTile_SKTitle_Mountain*32u,0x150));
 TRY(wait(h,0x12));                                                                 /* they go to video memory */
 TRY(enigma(m,SKT_MapEni_SKTitle_Background,0xff7cc0,0));
 for(unsigned row=0;row<32;row++){TRY(command(v,(uint16_t)(0xe000+row*128u)));for(unsigned i=0;i<40;i++)TRY(s3k_vdp_data_write(v,W(0xff7cc0+2u*i)));}
 TRY(palette(m,SKT_Pal_SKTitle_Sonic,SKT_Target_palette,128));
 TRY(palette(m,LBZE_Pal_LBZEnding,SKT_Target_palette+32u,32));                      /* the explosions' colours, in a line nothing else here uses */
 P(SKT_Target_palette+32u+14u,0x00ae);                                             /* their ring, as Origins has it */
 TRY(command(v,(uint16_t)(SMALL_TILE*32u)));
 for(unsigned f=0;f<5u;f++)for(unsigned k=0;k<128u;k+=2u)TRY(s3k_vdp_data_write(v,s3k_be16(small_explosion_art[f]+k)));
 Small small[SMALL_MOST];memset(small,0,sizeof small);
 Q(SKT_Player_2,SKT_Obj_SKTitle_DeathEgg);Q(SKT_Reserved_object_3,SKT_Obj_SKTitle_Mountain);
 TRY(s3k_vdp_control_write(v,(uint16_t)(W(SKT_VDP_reg_1_command)|0x40u)));
 P(SKT_Palette_fade_info,63);TRY(s3k_pal_fill_black(m));
 unsigned landed=0;int recorded=0;
 for(unsigned frame=0,still=0;still<30u;frame++){
  TRY(wait(h,0x1a));
  if(!frame){recorded=recorded_sound(1);                                             /* with the picture, and as long as the way down */
   if(!recorded){dcrsdk_death_egg_note(1);TRY(s3k_play_sfx(m,DCRSDK_SOUND_DEATH_EGG_NOTE,h->bus,h->bus_user));}}  /* S&K's title song's first long note: the closest of the game's own */
  if(frame<22u)TRY(s3k_pal_step(m,S3K_FADE_FROM_BLACK));
  small_step(m,small,frame);
  TRY(s3k_process_sprites(m,scene_object,h));TRY(s3k_render_sprite_queue(m));small_draw(m,small);
  if(!frame)Q(SKT_Player_2+20,(uint32_t)(0xf0u-FALL/2u)<<16);                         /* from higher up than the title's, as Origins has it: */
  if(frame+128u<FALL)P(SKT_Camera_Y_pos_P2,0);                                      /* the view follows for the last part, as there */
  if(W(SKT_Events_routine_fg)==1u&&!landed)landed=frame;
  if(landed==frame&&frame&&!recorded)TRY(s3k_play_sfx(m,0x59,h->bus,h->bus_user));            /* Collapse, the same */
  P(SKT_Events_routine_fg,0);                                                       /* (1 is Sonic's streaks on the other plane) */
  TRY(s3k_sk_title_deform(v));
  if(W(SKT_Camera_Y_pos_P2)==0x100u)still++;
  if(frame>30u&&((B(SKT_Ctrl_1_pressed)|B(S3K_RAM_CTRL_2_PRESSED))&128u)){if(recorded)recorded_sound(0);break;}
 }
 const S3kResult faded=s3k_pal_fade_out(m,S3K_FADE_TO_BLACK,s3k_game_wait_vsync,h);dcrsdk_death_egg_note(0);return faded;}
#endif
