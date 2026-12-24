/* ContinueScreen and its actors, sonic3k.asm $5C2E0..$5CB88 (FixBugs=0).
 * Assets, mappings and animation scripts remain in the user's ROM. */
#include "s3k_amy.h"
#include "dcrsdk_extras.h"
#include "s3k.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#include "s3k_savescreen.h"
#include "s3k_continue_symbols.h"
#include <string.h>
#define R(a) (m->ram+((a)&65535u))
#define B(a) (*R(a))
#define W(a) s3k_be16(R(a))
#define P(a,v) s3k_put16(R(a),(uint16_t)(v))
#define CODE(a,v) s3k_put32(R(a),(v))
#define TRY(x) do{S3kResult e_=(x);if(e_!=S3K_OK)return e_;}while(0)
static S3kResult command(S3kVdp*v,uint16_t dest){TRY(s3k_vdp_control_write(v,(uint16_t)(0x4000u|(dest&0x3fffu))));return s3k_vdp_control_write(v,dest>>14);}
#if S3K_TONGARA_EXTRAS
static S3kResult nem(S3kVdp*v,uint32_t source,uint16_t dest){S3kMemory*m=v->memory;const uint8_t*p;size_t used,n; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(28,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.l to the VDP, lea, jsr Nem_Decomp */
    TRY(s3k_rom_slice(&m->rom,source,m->rom.size-source,&p));                       /* TONGARA-EXTRAS: 68000 time */
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_NEMESIS_CODE_TABLE   /* TONGARA-EXTRAS */
    TRY(s3k_nemesis_shared(m,p,m->rom.size-source,m->ram,0x8000,&used,&n));   /* TONGARA-EXTRAS: the code table in Nem_code_table, as Nem_Decomp builds it */
#else   /* TONGARA-EXTRAS */
    TRY(s3k_nemesis(p,m->rom.size-source,m->ram,0x8000,&used,&n));                  /* TONGARA-EXTRAS: 68000 time */
#endif   /* TONGARA-EXTRAS */
    TRY(command(v,dest));                                                           /* TONGARA-EXTRAS: 68000 time */
    cpu_nemesis_rows(1);for(size_t i=0;i<n;i+=2)TRY(s3k_vdp_data_write(v,s3k_be16(m->ram+i)));cpu_nemesis_rows(0);   /* TONGARA-EXTRAS: written row by row on the console */
    return S3K_OK;}                                                                 /* TONGARA-EXTRAS: 68000 time */
#else
static S3kResult nem(S3kVdp*v,uint32_t source,uint16_t dest){S3kMemory*m=v->memory;const uint8_t*p;size_t used,n;TRY(s3k_rom_slice(&m->rom,source,m->rom.size-source,&p));TRY(s3k_nemesis(p,m->rom.size-source,m->ram,0x8000,&used,&n));TRY(command(v,dest));for(size_t i=0;i<n;i+=2)TRY(s3k_vdp_data_write(v,s3k_be16(m->ram+i)));return S3K_OK;}
#endif
/* TONGARA-EXTRAS: 68000 time of the original clearRAM macro over 'passes' longwords: */
 /* TONGARA-EXTRAS: lea (8 for a .w address), moveq, move.w, then move.l and dbf for each. */
static void clear_time(unsigned passes) {                                           /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,4,8);                                                                /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.w */
    for (unsigned i=0;i<passes;i++) cpu_time(12,i+1<passes?10:14);                  /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
}                                                                                   /* TONGARA-EXTRAS: 68000 time */
static S3kResult raw(S3kMemory*m,uint32_t a,uint32_t script){uint16_t n=0;return s3k_animate_raw_no_sst(m,&a,script,&n,NULL,NULL);}
/* Animate_RawNoSSTCheckResult accepts frames >= $80; these scripts only loop. */
static S3kResult raw_check(S3kMemory*m,uint32_t a,uint32_t script){uint8_t*o=R(a);--o[36];
    cpu_time(16,(o[36]&128u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if(!(o[36]&128u))cpu_time(4,16);                                                /* TONGARA-EXTRAS: 68000 time: moveq, rts */
 if(!(o[36]&128u))return S3K_OK;
 unsigned i=(unsigned)o[35]+1u;o[35]=(uint8_t)i;const uint8_t*p;TRY(s3k_rom_slice(&m->rom,script+1u+i,1,&p));
    cpu_time(4,12,4,12,12,4,8,8,*p==255?10:8);                                      /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addq.w, move.b, lea, moveq, move.b, cmpi.b, beq.s */
    if(*p==255)cpu_time(8,4,22,10,20,16,16,16,4,16);                                /* TONGARA-EXTRAS: 68000 time: move.b, neg.b, jsr, bra.w, move.b, move.b, rts, clr.b, moveq, rts */
    else cpu_time(16,12,4,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.b, moveq, rts */
 if(*p==255){TRY(s3k_rom_slice(&m->rom,script+2u+i,1,&p));if(*p!=0xfc)return S3K_UNMAPPED;TRY(s3k_rom_slice(&m->rom,script,2,&p));o[34]=p[1];o[36]=p[0];o[35]=0;}else{o[34]=*p;TRY(s3k_rom_slice(&m->rom,script,1,&p));o[36]=*p;}return S3K_OK;}
static void sprite(S3kMemory*m,uint32_t a,uint32_t map,uint16_t art,uint16_t priority,uint8_t width,uint8_t height){CODE(a+12,map);P(a+10,art);P(a+8,priority);B(a+7)=width;B(a+6)=height;}
/* sub_5CAAE, including the source's BCD-like two-digit tile selection. */
S3kResult s3k_continue_digits(S3kVdp*v){S3kMemory*m=v->memory;unsigned d=B(CT__unkFA84);uint16_t hi=(uint16_t)(((d&0xf0u)>>3)+1u),lo=(uint16_t)(((d&15u)<<1)+1u);
    cpu_time(12,4,8,12,8,4,8,12,4,8,4,8,4,8,4,8);                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.b, andi.w, lsr.w, andi.w, add.w, move.w, lea, the 4 words: add.w, move.w, add.w, move.w, addq.w, move.w, addq.w, move.w */
 P(0xff2000,hi);P(0xff2002,lo);P(0xff2004,hi+1u);P(0xff2006,lo+1u);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move to sr */
    cpu_mask(1);                                                                    /* TONGARA-EXTRAS: interrupts masked */
    cpu_time(12,8,4,4,4,12,10,8,4,4,16,12,16);                                      /* TONGARA-EXTRAS: 68000 time: lea, move.w, swap, clr.w, swap, lsl.l, lsr.w, ori.w, swap, move.l, addi.l, lea, move.l to the VDP */
 TRY(command(v,0xc726));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
 TRY(s3k_vdp_data_write(v,hi));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
 TRY(s3k_vdp_data_write(v,lo));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
 TRY(command(v,0xc7a6));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
 TRY(s3k_vdp_data_write(v,(uint16_t)(hi+1)));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
 S3kResult last=s3k_vdp_data_write(v,(uint16_t)(lo+1));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move to sr */
    cpu_mask(0);                                                                    /* TONGARA-EXTRAS: interrupts unmasked */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
 return last;}
/* loc_5C48A: retry this act with three lives; retain source checkpoint policy. */
S3kResult s3k_continue_finish(S3kMemory*m){if(!m)return S3K_BAD_ARGUMENT;if(B(CT__unkFAA9)!=1){B(S3K_RAM_GAME_MODE)=0;return S3K_OK;}B(S3K_RAM_GAME_MODE)=S3K_MODE_LEVEL;B(S3K_RAM_LIFE_COUNT)=B(S3K_RAM_LIFE_COUNT_P2)=3;P(S3K_RAM_RING_COUNT,0);P(S3K_RAM_RING_COUNT_P2,0);CODE(S3K_RAM_TIMER,0);CODE(S3K_RAM_TIMER_P2,0);CODE(S3K_RAM_SCORE,0);CODE(S3K_RAM_SCORE_P2,0);CODE(S3K_RAM_NEXT_EXTRA_LIFE_SCORE,5000);CODE(S3K_RAM_NEXT_EXTRA_LIFE_SCORE_P2,5000);--B(S3K_RAM_CONTINUE_COUNT);B(S3K_RAM_SRAM_MASK_INTERRUPTS)=255;return s3k_save_game_lives_continues(m);}
static S3kResult sonic(S3kMemory*m,uint32_t a,int alone){uint8_t*o=R(a);unsigned st=o[5];uint32_t control=(uint32_t)(int32_t)s3k_signed16(W(CT__unkFAA4));
 cpu_time(4,12,14,22);                                                              /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
 if(alone){
  if(st==0){
    cpu_time(16,24,16,16,16,16,16,16);                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.w, move.w, move.b, move.b, move.w, move.w */
   o[5]=2;sprite(m,a,CT_Map_Sonic,CT_ArtTile_Player_1,0x280,12,20);P(a+16,0x120);P(a+20,0x120);st=2;}
  if(st==2){
    cpu_time(12,16,(B(control+56)&4u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
    if(!(B(control+56)&4u))cpu_time(8,12);                                          /* TONGARA-EXTRAS: 68000 time: lea, jmp Animate_RawNoSSTCheckResult */
    else cpu_time(16,16,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, rts */
   if(!(B(control+56)&4u))TRY(raw_check(m,a,CT_byte_5CBC5));else{o[5]=4;o[34]=0xba;P(a+46,7);}}
  else if(st==4){P(a+46,W(a+46)-1u);
    cpu_time(16,(W(a+46)&0x8000u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if(W(a+46)&0x8000u)cpu_time(16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
   if(W(a+46)&0x8000u){o[5]=6;o[34]=0x21;}}
  else if(st==6){P(a+16,W(a+16)+6u);
    cpu_time(16,16,W(a+16)>=0x1e0?10:8);                                            /* TONGARA-EXTRAS: 68000 time: addq.w, cmpi.w, bhs.s */
    if(W(a+16)>=0x1e0)cpu_time(16,16,16);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.b, rts */
    else cpu_time(8,12);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jmp Animate_RawNoSSTCheckResult */
   if(W(a+16)>=0x1e0){o[5]=8;B(CT__unkFAA9)=1;}else TRY(raw_check(m,a,CT_byte_5CBB4));}
  else{                                                                             /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
  }                                                                                 /* TONGARA-EXTRAS: 68000 time */
 }else{
  if(st==0){
    cpu_time(16,24,16,16,16,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: addq.b, move.l, move.w, clr.b, move.b, move.b, rts */
   o[5]=2;CODE(a+12,CT_Map_Sonic);P(a+10,CT_ArtTile_Player_1);B(CT_Player_prev_frame)=0;o[34]=0x5a;o[36]=6;}
  else if(st==2){--o[36];
    cpu_time(16,(o[36]&128u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if(!(o[36]&128u))cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
   if(o[36]&128u){o[36]=6;unsigned i=o[35]+2u;
    cpu_time(16,4,12,4,8,i>=10?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, addq.w, cmpi.b, bhs.s */
    if(i>=10)cpu_time(16,16,16,16,16);                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.w, rts */
   if(i>=10){o[5]=4;P(a+32,1);P(a+28,0x600);P(a+46,15);}else{const uint8_t*p;TRY(s3k_rom_slice(&m->rom,CT_RawAni_5C622+i,2,&p));
    cpu_time(12,12,16,20,8,p[1]?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.b, lea, move.b, bclr, tst.b, beq.s */
    if(p[1])cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
   o[35]=(uint8_t)i;o[34]=p[0];o[4]=(uint8_t)((o[4]&254u)|(p[1]?1:0));}}}
  else if(st==4){
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_Sonic */
   TRY(s3k_sonic_animate(m,a));P(a+46,W(a+46)-1u);
    cpu_time(16,(W(a+46)&0x8000u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
    if(W(a+46)&0x8000u)cpu_time(16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    else cpu_time(16);                                                              /* TONGARA-EXTRAS: 68000 time: rts */
   if(W(a+46)&0x8000u)o[5]=6;}
  else if(st==6){
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_Sonic */
   TRY(s3k_sonic_animate(m,a));P(a+16,W(a+16)+6u);
    cpu_time(16,16,W(a+16)>=0x1e0?10:8);                                            /* TONGARA-EXTRAS: 68000 time: addq.w, cmpi.w, bhs.s */
    if(W(a+16)>=0x1e0)cpu_time(16,16);                                              /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    else cpu_time(16);                                                              /* TONGARA-EXTRAS: 68000 time: rts */
   if(W(a+16)>=0x1e0)o[5]=8;}
  else{                                                                             /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
  }                                                                                 /* TONGARA-EXTRAS: 68000 time */
 }
 cpu_time(20);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr Sonic_Load_PLC */
 TRY(s3k_sonic_load_plc(m,a));
 cpu_time(12);                                                                      /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
 return s3k_draw_sprite(m,a);
}
static S3kResult tails(S3kMemory*m,uint32_t a){uint8_t*o=R(a);unsigned st=o[5];
 cpu_time(4,12,14,22);                                                              /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
 if(st==0){
    cpu_time(16,24,16,16,16,16,16,16,16);                                           /* TONGARA-EXTRAS: 68000 time: addq.b, move.l, move.w, move.w, clr.b, move.w, move.w, move.w, rts */
 o[5]=2;CODE(a+12,CT_Map_Tails);P(a+10,CT_ArtTile_Player_2);P(a+8,0x280);B(CT_Player_prev_frame_P2)=0;P(a+32,0x500);P(a+34,0xad00);P(a+46,39);}else if(st==2){P(a+46,W(a+46)-1u);
    cpu_time(16,(W(a+46)&0x8000u)?12:10);                                           /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
    if(W(a+46)&0x8000u)cpu_time(16,16,16,16);                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.w */
    else cpu_time(16);                                                              /* TONGARA-EXTRAS: 68000 time: rts */
 if(W(a+46)&0x8000u){o[5]=4;o[32]=0;P(a+28,0x600);P(a+46,19);st=4;}}
 if(st==4){P(a+46,W(a+46)-1u);
    cpu_time(16,(W(a+46)&0x8000u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if(W(a+46)&0x8000u)cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: jmp Animate_Tails, lea */
 if(W(a+46)&0x8000u)o[5]=6;
 TRY(s3k_tails_animate(m,a));}else if(st==6){P(a+16,W(a+16)+6u);
    cpu_time(16,16,W(a+16)>=0x1e0?8:10);                                            /* TONGARA-EXTRAS: 68000 time: addq.w, cmpi.w, blo.s */
    if(W(a+16)>=0x1e0)cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: jmp Animate_Tails, lea */
 if(W(a+16)>=0x1e0)B(CT__unkFAA9)=1;
 TRY(s3k_tails_animate(m,a));}
 cpu_time(20);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr Tails_Load_PLC */
 TRY(s3k_tails_load_plc(m,a));
 cpu_time(12);                                                                      /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
 return s3k_draw_sprite(m,a);}
static S3kResult knuckles(S3kMemory*m,uint32_t a){uint8_t*o=R(a);unsigned st=o[5];uint32_t c=(uint32_t)(int32_t)s3k_signed16(W(CT__unkFAA4));
 cpu_time(4,12,14,22);                                                              /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
 if(st==0){
    cpu_time(16,24,16,16,16,16,16,16,16,16);                                        /* TONGARA-EXTRAS: 68000 time: addq.b, move.l, move.w, move.w, move.b, move.b, move.b, clr.b, clr.b, rts */
 o[5]=2;sprite(m,a,CT_Map_Knuckles,CT_ArtTile_CutsceneKnux|0x6000u,0x80,32,48);o[34]=7;o[36]=o[35]=0;}else{
    if(st==2)cpu_time(12,16,(B(c+56)&8u)?10:8,16);                                  /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s, then rts or move.b */
    if(st==6)cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
 if(st==2&&(B(c+56)&8u)){o[5]=4;st=4;}if(st==4){P(a+16,W(a+16)+6u);
    cpu_time(12,4,12,12,8,W(a+16)>=0x120?8:10);                                     /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, move.w, movea.w, cmpi.w, blo.s */
    if(W(a+16)>=0x120)cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(8,W(a+16)>=0x1e0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if(W(a+16)>=0x1e0){                                                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,W(S3K_RAM_PLAYER_MODE)==3?8:10);                             /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.w, bne.s */
        if(W(S3K_RAM_PLAYER_MODE)==3)cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
    }else cpu_time(8,12);                                                           /* TONGARA-EXTRAS: 68000 time: lea, jmp Animate_RawNoSSTCheckResult */
 if(W(a+16)>=0x120)B(c+56)|=4;
 if(W(a+16)>=0x1e0){o[5]=6;if(W(S3K_RAM_PLAYER_MODE)==3)B(CT__unkFAA9)=1;}else TRY(raw_check(m,a,CT_byte_5CBB4));}}
 cpu_time(20);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr Knuckles_Load_PLC_661E0 */
 TRY(s3k_cutscene_knuckles_load_plc(m,a));
 cpu_time(12);                                                                      /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
 return s3k_draw_sprite(m,a);}
S3kResult s3k_continue_object(S3kGameHost*h,uint32_t code,uint32_t a,int*handled){S3kMemory*m=h->vdp->memory;uint8_t*o=R(a);*handled=1;switch(code){
 case S3K_ROM_TAILS_TAIL_OBJECT:return s3k_tails_tail_update(m,a,1);
 case S3K_ROM_TAILS_TAIL_MAIN:return s3k_tails_tail_update(m,a,0);
 case CT_loc_5C4D6:
    cpu_time(20,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, clr.w, move.b */
 CODE(a,CT_loc_5C4E6);P(CT__unkFA82,0);B(CT__unkFA84)=10;/* fall through */
 case CT_loc_5C4E6:
    cpu_time(16,(B(S3K_RAM_CTRL_1_PRESSED)&128u)?10:8);                             /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if(!(B(S3K_RAM_CTRL_1_PRESSED)&128u))cpu_time(16,(B(S3K_RAM_CTRL_2_PRESSED)&128u)?10:8);/* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if((B(S3K_RAM_CTRL_1_PRESSED)|B(S3K_RAM_CTRL_2_PRESSED))&128u)cpu_time(20,20,16);/* TONGARA-EXTRAS: 68000 time: move.l, bset, rts */
 if((B(S3K_RAM_CTRL_1_PRESSED)|B(S3K_RAM_CTRL_2_PRESSED))&128u){CODE(a,CT_locret_5C528);o[56]|=8;}else{P(CT__unkFA82,W(CT__unkFA82)-1u);
    cpu_time(16,(W(CT__unkFA82)&0x8000u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if(!(W(CT__unkFA82)&0x8000u))cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
 if(W(CT__unkFA82)&0x8000u){P(CT__unkFA82,59);uint8_t d=(uint8_t)(B(CT__unkFA84)-1u);
    cpu_time(16,12,4,(d&128u)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.b, subq.b, bmi.s */
    if(d&128u)cpu_time(16,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    else cpu_time(12,18);                                                           /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w sub_5CAAE */
 if(d&128u)B(CT__unkFAA9)=2;else{B(CT__unkFA84)=d;TRY(s3k_continue_digits(h->vdp));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
 }}}return S3K_OK;
 case CT_locret_5C528:
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
 return S3K_OK;
 case CT_Obj_Continue_SonicWTails:
    cpu_time(24,16,16,16,16,16,16,20);                                              /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b, move.b, move.w, move.w, move.l */
 sprite(m,a,CT_Map_ContinueSprites,CT_ArtTile_Continue_Misc,0x280,12,20);P(a+16,0x118);P(a+20,0x120);CODE(a,CT_loc_5C55C);/* fall through */
 case CT_loc_5C55C:
    cpu_time(12,16,(B((uint32_t)(int32_t)s3k_signed16(W(CT__unkFAA4))+56u)&8u)?10:8);/* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
 if(!(B((uint32_t)(int32_t)s3k_signed16(W(CT__unkFAA4))+56u)&8u)){
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
    uint32_t vints=B(S3K_RAM_VINT_COUNT+3u);(void)vints;                            /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,(vints&16u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(vints&16u)cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
 o[34]=(vints&16u)?1:0;return s3k_draw_sprite(m,a);}                                /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
 o[34]=(B(S3K_RAM_VINT_COUNT+3u)&16u)?1:0;return s3k_draw_sprite(m,a);}
#endif
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
 CODE(a,CT_loc_5C588);/* fall through */
 case CT_loc_5C588:return sonic(m,a,0);
 case CT_Obj_Continue_SonicAlone:return sonic(m,a,1);
 case CT_Obj_Continue_TailsWSonic:
    cpu_time(24,16,16,16,16,16,16,20);                                              /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b, move.b, move.w, move.w, move.l */
 sprite(m,a,CT_Map_ContinueSprites,CT_ArtTile_Continue_Misc,0x200,16,20);P(a+16,0x12c);P(a+20,0x120);CODE(a,CT_loc_5C74A);/* fall through */
 case CT_loc_5C74A:
    cpu_time(12,16,(B((uint32_t)(int32_t)s3k_signed16(W(CT__unkFAA4))+56u)&8u)?10:8);/* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
 if(!(B((uint32_t)(int32_t)s3k_signed16(W(CT__unkFAA4))+56u)&8u)){
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
    uint32_t vints=B(S3K_RAM_VINT_COUNT+3u);(void)vints;                            /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,(vints&32u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(vints&32u)cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
 o[34]=(vints&32u)?6:5;return s3k_draw_sprite(m,a);}                                /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
 o[34]=(B(S3K_RAM_VINT_COUNT+3u)&32u)?6:5;return s3k_draw_sprite(m,a);}
#endif
    cpu_time(20,16,8,20,12,24);                                                     /* TONGARA-EXTRAS: 68000 time: move.l, addq.w, lea, move.l, move.w, move.l */
 CODE(a,CT_loc_5C790);P(a+20,W(a+20)+4u);CODE(CT_Tails_tails,CT_Obj_Tails_Tail);P(CT_Tails_tails+48,a);CODE(CT_Dust,CT_loc_5C82C);/* fall through */
 case CT_loc_5C790:return tails(m,a);
 case CT_loc_5C82C:
    cpu_time(20,12);                                                                /* TONGARA-EXTRAS: 68000 time: bclr, jmp Delete_Current_Sprite */
 B(CT_Tails_tails+4)&=251u;return s3k_delete_sprite(m,a);
 case CT_loc_5C838:
    cpu_time(16,W(S3K_RAM_PLAYER_MODE)==3?10:8);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
    if(W(S3K_RAM_PLAYER_MODE)==3)cpu_time(8,12);                                    /* TONGARA-EXTRAS: 68000 time: lea, move.l */
    else cpu_time(8,12,16,16,8);                                                    /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.w, move.w, jmp */
 if(W(S3K_RAM_PLAYER_MODE)==3){CODE(a,CT_loc_5C85A);return s3k_continue_object(h,CT_loc_5C85A,a,handled);}CODE(a,CT_loc_5C8C8);P(a+16,0x40);P(a+20,0x120);return knuckles(m,a);
 case CT_loc_5C85A:
    cpu_time(24,16,16,16,16,16,16,20);                                              /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b, move.b, move.w, move.w, move.l */
 sprite(m,a,CT_Map_ContinueSprites,CT_ArtTile_Continue_Misc|0x6000u,0x200,16,24);P(a+16,0x11c);P(a+20,0x120);CODE(a,CT_loc_5C88C);/* fall through */
 case CT_loc_5C88C:
    cpu_time(16,12,16,(B((uint32_t)(int32_t)s3k_signed16(W(CT__unkFAA4))+56u)&8u)?8:10);/* TONGARA-EXTRAS: 68000 time: move.w, movea.w, btst, beq.s */
    if(B((uint32_t)(int32_t)s3k_signed16(W(CT__unkFAA4))+56u)&8u)cpu_time(20,24);   /* TONGARA-EXTRAS: 68000 time: move.l, move.l */
 P(a+46,47);if(B((uint32_t)(int32_t)s3k_signed16(W(CT__unkFAA4))+56u)&8u){CODE(a,CT_loc_5C8AC);CODE(CT_Dynamic_object_RAM+13u*74u,CT_loc_5C972);}/* fall through */
 case CT_loc_5C8AC:P(a+46,W(a+46)-1u);
    cpu_time(16,(W(a+46)&0x8000u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if(W(a+46)&0x8000u)cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSST */
 if(W(a+46)&0x8000u)CODE(a,CT_loc_5C8C8);
 TRY(raw(m,a,CT_byte_5CBC0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
 return s3k_draw_sprite(m,a);
 case CT_loc_5C8C8:return knuckles(m,a);
 case CT_loc_5C972:{uint32_t t=CT_ObjDat3_919A6;unsigned n;
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
 TRY(s3k_set_up_obj_attributes(m,a,&t,1));
    cpu_time(20,20,20,16,16,16,20);                                                 /* TONGARA-EXTRAS: 68000 time: bclr, bset, move.l, move.w, move.w, move.w, jsr Swing_Setup1 */
 o[4]=(uint8_t)((o[4]&251u)|1u);CODE(a,CT_Obj_Continue_EggRobo_5C9C4);P(a+16,0x60);P(a+20,0xf0);P(a+24,0x600);TRY(s3k_swing_setup1(m,a));t=CT_ChildObjDat_919D0;
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
 TRY(s3k_create_child1_normal(m,a,&t,&n));
    cpu_time(12,8,12);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jmp Queue_Kos_Module */
 return s3k_queue_kos_module(m,CT_ArtKosM_EggRoboBadnik,CT_ArtTile_EggRoboBadnik*32u);}
 case CT_Obj_Continue_EggRobo_5C9C4:{int turn;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
 TRY(s3k_swing(m,a,0,&turn));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
 s3k_move_sprite2((S3kObject*)(void*)o);
    cpu_time(20,4);                                                                 /* TONGARA-EXTRAS: 68000 time: jsr sub_91988, moveq */
    uint32_t vints=B(S3K_RAM_VINT_COUNT+3u);(void)vints;                            /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,(vints&1u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(vints&1u)cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,16,12);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, rts, jmp Draw_Sprite */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
 o[34]=(vints&1u)?3:1;return s3k_draw_sprite(m,a);}                                 /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
 o[34]=(B(S3K_RAM_VINT_COUNT+3u)&1u)?3:1;return s3k_draw_sprite(m,a);}
#endif
 case CT_loc_5C9DC:
    cpu_time(24,16,16,16,16,16,16,16,20);                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b, move.b, move.b, move.w, move.w, move.l */
 sprite(m,a,CT_Map_ContinueSprites,CT_ArtTile_Continue_Misc|0x4000u,0x380,8,8);o[34]=7;P(a+16,0x120);P(a+20,0xf5);CODE(a,CT_loc_5CA14);/* fall through */
 case CT_loc_5CA14:
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
 return s3k_draw_sprite(m,a);
 case CT_loc_5CA1A:{
    cpu_time(24,16,16,W(S3K_RAM_PLAYER_MODE)==3?8:10);                              /* TONGARA-EXTRAS: 68000 time: move.l, move.w, cmpi.w, bne.s */
    if(W(S3K_RAM_PLAYER_MODE)==3)cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16,16,16,18,4,12,22,16,16,20,18);                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, bsr.w sub_5CB4A: moveq, move.b, move.w, rts, move.w, move.l, bsr.w sub_5CB6A */
    cpu_time(12,8,(W(S3K_RAM_PLAYER_MODE)&255u)==2?8:10);                           /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.b, bne.s */
    if((W(S3K_RAM_PLAYER_MODE)&255u)==2)cpu_time(8,20);                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
 sprite(m,a,CT_Map_ContinueIcons,(uint16_t)(CT_ArtTile_Continue_Icons|(W(S3K_RAM_PLAYER_MODE)==3?0x6000u:0)),0x380,8,8);const uint8_t*p;TRY(s3k_rom_slice(&m->rom,CT_word_5CB58+o[44],2,&p));P(a+16,s3k_be16(p));P(a+20,0xd8);CODE(a,CT_loc_5CA5C);unsigned mode=W(S3K_RAM_PLAYER_MODE);if(mode==2){uint32_t t=CT_ChildObjDat_5CB88;unsigned n;TRY(s3k_create_child6_simple(m,a,&t,&n));}
    cpu_time(10,30,16);                                                             /* TONGARA-EXTRAS: 68000 time: lsl.w, move.l, rts */
 TRY(s3k_rom_slice(&m->rom,CT_off_5CB8E+4u*mode,4,&p));CODE(a+48,s3k_be32(p));}/* fall through */
 case CT_loc_5CA5C:{
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
    uint32_t vints=B(S3K_RAM_VINT_COUNT+3u);(void)vints;                            /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,(vints&16u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(vints&16u)cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(16,22,12);                                                             /* TONGARA-EXTRAS: 68000 time: movea.l, move.b, jmp Draw_Sprite */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
 const uint8_t*p;TRY(s3k_rom_slice(&m->rom,s3k_be32(o+48)+((vints&16u)?1:0),1,&p));o[34]=*p;return s3k_draw_sprite(m,a);} /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
 const uint8_t*p;TRY(s3k_rom_slice(&m->rom,s3k_be32(o+48)+((B(S3K_RAM_VINT_COUNT+3u)&16u)?1:0),1,&p));o[34]=*p;return s3k_draw_sprite(m,a);}
#endif
 case CT_Obj_5CA78:
    cpu_time(24,16,16,16,16,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b, move.b, move.l */
 sprite(m,a,CT_Map_ContinueIcons,CT_ArtTile_Continue_Icons,0x280,8,8);CODE(a,CT_loc_5CA9E);/* fall through */
 case CT_loc_5CA9E:
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSST */
 TRY(raw(m,a,CT_byte_5CBBB));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
 return s3k_draw_sprite(m,a);
 default:*handled=0;return S3K_OK;
}}
static S3kResult object(void*u,S3kMemory*m,uint32_t code,uint32_t*a,uint16_t*n){S3kGameHost*h=u;int handled;TRY(s3k_continue_object(h,code,*a,&handled));if(handled)return S3K_OK;TRY(s3k_level_object_call(m,code,*a,h->bus,h->bus_user,&handled));if(handled)return S3K_OK;return h->object?h->object(h->object_user,m,code,a,n):S3K_UNMAPPED;}
static S3kResult sprites(S3kGameHost*h){
 cpu_time(20);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr Process_Sprites */
 TRY(s3k_process_sprites(h->vdp->memory,object,h));
 cpu_time(20);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr Render_Sprites */
 return s3k_render_sprite_queue(h->vdp->memory);}
static S3kResult wait(S3kGameHost*h,uint8_t id){S3kMemory*m=h->vdp->memory;B(S3K_RAM_VINT_ROUTINE)=id;return s3k_game_wait_vsync(h,m);}
/* Only the CONTINUE string is required here; tile glyphs are the original table. */
static S3kResult text(S3kVdp*v){S3kMemory*m=v->memory;const uint8_t*p;unsigned width=0;
 cpu_time(18,12,12,4);                                                              /* TONGARA-EXTRAS: 68000 time: bsr.w sub_5B36C, lea, lea, moveq */
 for(unsigned i=0;;i++){TRY(s3k_rom_slice(&m->rom,CT_aCONTINUE+i,1,&p));unsigned ch=*p;
    cpu_time(4,8,ch?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: moveq, move.b, beq.s */
    if(!ch)cpu_time(16);                                                            /* TONGARA-EXTRAS: 68000 time: rts */
    if(ch==32)cpu_time(8,10,4,12,12,10);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w, addq.w, clr.w, clr.w, bra.w */
    else if(ch)cpu_time(8,12,8,12,8,8,8,8,8,8,8,8,8,8,8,ch==73?10:8);               /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w, cmpi.b, beq.w, cmpi.b, beq.s, cmpi.b, beq.s, cmpi.b, beq.s, cmpi.b, beq.s, cmpi.b, beq.s, cmpi.b, beq.s */
    if(ch==73)cpu_time(4,8,8,4,8,8,4,8,10);                                         /* TONGARA-EXTRAS: 68000 time: addq.w, lea, move.w, add.w, move.w, move.w, add.w, move.w, bra.s */
    else if(ch&&ch!=32)cpu_time(4,8,12,8,8,8,4,8,8,4,8,8,4,8,8,4,8,10);             /* TONGARA-EXTRAS: 68000 time: addq.w, subi.b, lsl.w, lea, adda.w, 4 words: move.w, add.w, move.w, bra.s */
 if(!ch)break;
 if(ch==' '){P(0xff7000+2u*width,0);P(0xff7080+2u*width,0);width++;continue;}unsigned n=ch=='I'?1:2;uint32_t glyph=ch=='I'?CT_CreditsText_PlaneMap_LetterI:CT_CreditsText_PlaneMap+8u*(ch-'A');TRY(s3k_rom_slice(&m->rom,glyph,4u*n,&p));for(unsigned j=0;j<n;j++){P(0xff7000+2u*(width+j),s3k_be16(p+2u*j)+CT_ArtTile_Continue_Text+0x8000u);P(0xff7080+2u*(width+j),s3k_be16(p+2u*(n+j))+CT_ArtTile_Continue_Text+0x8000u);}width+=n;}
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: move to sr */
 cpu_mask(1);                                                                       /* TONGARA-EXTRAS: interrupts masked */
 cpu_time(12,8,4,4,4,12,10,8,4,4,16,12);                                            /* TONGARA-EXTRAS: 68000 time: lea, addi.w, swap, clr.w, swap, lsl.l, lsr.w, ori.w, swap, move.l, addi.l, lea */
 for(unsigned row=0;row<2;row++){
    if(row)cpu_time(12);                                                            /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
 TRY(command(v,(uint16_t)(0xc292+row*128u)));
    if(!row)cpu_time(4,4);                                                          /* TONGARA-EXTRAS: 68000 time: subq.w, move.w */
 for(unsigned i=0;i<width;i++){
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
 TRY(s3k_vdp_data_write(v,W(0xff7000+row*128u+2u*i)));
    cpu_time(i+1<width?10:14);                                                      /* TONGARA-EXTRAS: 68000 time: dbf */
 }}
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: move to sr */
 cpu_mask(0);                                                                       /* TONGARA-EXTRAS: interrupts unmasked */
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
 return S3K_OK;}
S3kResult s3k_continue_screen(S3kGameHost*h){if(!h||!h->vdp||!h->vdp->memory)return S3K_BAD_ARGUMENT;S3kVdp*v=h->vdp;S3kMemory*m=v->memory;
 cpu_time(20);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr Pal_FadeToBlack */
 TRY(s3k_pal_fade_out(m,S3K_FADE_TO_BLACK,s3k_game_wait_vsync,h));
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: move to sr */
 cpu_mask(1);                                                                       /* TONGARA-EXTRAS: interrupts masked */
 cpu_time(12,8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, andi.b, move.w to the VDP */
 TRY(s3k_vdp_control_write(v,(uint16_t)(W(S3K_RAM_VDP_REG_1_COMMAND)&0xffbfu)));
 cpu_time(12,12);                                                                   /* TONGARA-EXTRAS: 68000 time: lea, move.w to the VDP */
 TRY(s3k_vdp_control_write(v,0x8004));
 cpu_time(12);                                                                      /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
 TRY(s3k_vdp_control_write(v,0x8700));
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: clr.w */
 P(S3K_RAM_KOS_COUNT,0);
 clear_time((S3K_LEVEL_KOS_MODULE_END-S3K_LEVEL_KOS_STORED_REGISTERS)/4u);          /* TONGARA-EXTRAS: 68000 time: clearRAM Kos_decomp_stored_registers */
 memset(R(S3K_LEVEL_KOS_STORED_REGISTERS),0,S3K_LEVEL_KOS_MODULE_END-S3K_LEVEL_KOS_STORED_REGISTERS);memset(&h->kos,0,sizeof h->kos);
 cpu_time(20,8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: jsr Clear_Nem_Queue: lea, moveq */
 for(unsigned i=0;i<32u;i++)cpu_time(20,i<31u?10:14);                               /* TONGARA-EXTRAS: 68000 time: clr.l, dbf */
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
 cpu_uncounted(1);                                                                  /* TONGARA-EXTRAS: Clear_Nem_Queue is counted above */
 S3kResult e=s3k_nem_queue_init(m);
 cpu_uncounted(0);                                                                  /* TONGARA-EXTRAS: counted again */
 TRY(e);
 cpu_time(20);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr Clear_DisplayData */
 TRY(s3k_clear_display_data(v,h->bus,h->bus_user));
 TRY(nem(v,CT_ArtNem_ContinueDigits,CT_ArtTile_Continue_Digits*32u));TRY(nem(v,CT_ArtNem_CreditsText,CT_ArtTile_Continue_Text*32u));TRY(nem(v,CT_ArtNem_ContinueSprites,CT_ArtTile_Continue_Misc*32u));TRY(nem(v,CT_ArtNem_ContinueIcons,CT_ArtTile_Continue_Icons*32u));
 cpu_time(16,16,16);                                                                /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, clr.b */
 B(CT_Level_started_flag)=B(CT__unkFAA9)=B(CT__unkFA88)=0;
 clear_time((CT_Kos_decomp_buffer-CT_Player_1)/4u);                                 /* TONGARA-EXTRAS: 68000 time: clearRAM Player_1 */
 memset(R(CT_Player_1),0,(CT_Kos_decomp_buffer-CT_Player_1));
 cpu_time(4,16,16,20);                                                              /* TONGARA-EXTRAS: 68000 time: moveq, move.l, move.l, jsr Init_SpriteTable */
 CODE(CT_LRZ_rocks_addr_front,0);CODE(CT_LRZ_rocks_addr_back,0);TRY(s3k_init_sprite_table(m));
 cpu_time(16,12,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: move.w, lea, lea, moveq */
 for(unsigned i=0;i<32u;i++)cpu_time(20,i<31u?10:14);                               /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
 cpu_time(8,8,8,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, jsr sub_5B318 */
 P(CT_Demo_timer,659);const uint8_t*p;TRY(s3k_rom_slice(&m->rom,CT_Pal_ContinueScreen,128,&p));memcpy(R(S3K_RAM_TARGET_PALETTE),p,128);dcrsdk_amy_continue(v);TRY(text(v));   /* AMY */
 cpu_time(16,W(S3K_RAM_PLAYER_MODE)==3?10:8);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
 if(W(S3K_RAM_PLAYER_MODE)!=3)cpu_time(12,W(S3K_RAM_SK_ALONE_FLAG)?8:10);           /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
 if(W(S3K_RAM_PLAYER_MODE)!=3&&W(S3K_RAM_SK_ALONE_FLAG))cpu_time(24,10);            /* TONGARA-EXTRAS: 68000 time: move.l, bra.w */
 else if(W(S3K_RAM_PLAYER_MODE)!=3)cpu_time(24,24);                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.l */
 cpu_time(24,8,20,12,24,18);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, lea, move.l, move.w, move.l, bsr.w sub_5CB1C */
 if(W(S3K_RAM_PLAYER_MODE)!=3){if(W(S3K_RAM_SK_ALONE_FLAG)||m->amy||m->metal)CODE(CT_Player_1,CT_Obj_Continue_SonicAlone);   /* AMY, METAL SONIC: alone */else{CODE(CT_Player_1,CT_Obj_Continue_SonicWTails);CODE(CT_Player_2,CT_Obj_Continue_TailsWSonic);}}CODE(CT_Reserved_object_3,CT_loc_5C838);CODE(CT_Dynamic_object_RAM,CT_loc_5C4D6);P(CT__unkFAA4,CT_Dynamic_object_RAM);CODE(CT_Dynamic_object_RAM+74,CT_loc_5C9DC);unsigned count=B(S3K_RAM_CONTINUE_COUNT);
 cpu_time(4,12,count?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, move.b, beq.s */
 if(count)cpu_time(8,count<=10?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, bls.s */
 if(!count||count>10)cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: moveq */
 cpu_time(8,4);                                                                     /* TONGARA-EXTRAS: 68000 time: lea, moveq */
 if(!count||count>10)count=10;
 for(unsigned i=0;i+1<count;i++){
    cpu_time(4,12,20,12,4,8,10);                                                    /* TONGARA-EXTRAS: 68000 time: subq.b, beq.w, move.l, move.b, addq.w, lea, bra.s */
 CODE(CT_Dynamic_object_RAM+(i+2u)*74u,CT_loc_5CA1A);B(CT_Dynamic_object_RAM+(i+2u)*74u+44u)=(uint8_t)(2u*i);}
 cpu_time(4,10,16);                                                                 /* TONGARA-EXTRAS: 68000 time: subq.b, beq.w, rts */
 TRY(sprites(h));
 cpu_time(16,20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b, jsr Wait_VSync */
 TRY(wait(h,0x16));
 cpu_time(12,8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, ori.b, move.w to the VDP */
 TRY(s3k_vdp_control_write(v,(uint16_t)(W(S3K_RAM_VDP_REG_1_COMMAND)|0x40u)));
 cpu_time(4,20);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_Music */
 TRY(s3k_play_music(m,CT_mus_Continue,h->bus,h->bus_user));
 cpu_time(20,16,18);                                                                /* TONGARA-EXTRAS: 68000 time: jsr Pal_FadeFromBlack, move.w, jsr Pal_FillBlack */
 P(S3K_RAM_FADE_INFO,63);TRY(s3k_pal_fill_black(m));
 cpu_time(8);                                                                       /* TONGARA-EXTRAS: 68000 time: move.w */
 for(unsigned i=0;i<22;i++){
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w Wait_VSync */
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_FADE_VINT   /* TONGARA-EXTRAS */
 TRY(wait(h,0x12));                                                                 /* TONGARA-EXTRAS: VInt_ID_12, as Pal_FadeFromBlack sets it */
#else   /* TONGARA-EXTRAS */
 TRY(wait(h,2));
#endif   /* TONGARA-EXTRAS */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s Pal_FromBlack */
 TRY(s3k_pal_step(m,S3K_FADE_FROM_BLACK));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Process_Nem_Queue_Init */
 TRY(s3k_nem_queue_init(m));
    cpu_time(i<21?10:14);                                                           /* TONGARA-EXTRAS: 68000 time: dbf */
 }
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
 do{
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
    B(S3K_RAM_VINT_ROUTINE)=0x16;                                                   /* TONGARA-EXTRAS: set before the queue, as the original does */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Process_Kos_Queue */
 TRY(s3k_game_process_kos(h,m));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Wait_VSync */
 TRY(wait(h,0x16));TRY(sprites(h));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Process_Kos_Module_Queue */
 TRY(s3k_kos_module_queue_process(m));
    cpu_time(12,B(CT__unkFAA9)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
 }while(!B(CT__unkFAA9));
 int saved=B(CT__unkFAA9)==1;                                                       /* TONGARA-EXTRAS: 68000 time */
 cpu_time(4,saved?10:8);                                                            /* TONGARA-EXTRAS: 68000 time: subq.b, beq.s */
 if(!saved)cpu_time(16,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, rts */
 else cpu_time(16,16,16,4,12,16,16,12,16,16,24,24,16,16,20);                        /* TONGARA-EXTRAS: 68000 time: loc_5C48A: move.b, move.b, move.b, moveq, move.w, move.l, move.l, move.w, move.l, move.l, move.l, move.l, subq.b, st, jsr SaveGame_LivesContinues */
 S3kResult finished=s3k_continue_finish(m);
 if(saved)cpu_time(16);                                                             /* TONGARA-EXTRAS: 68000 time: rts */
 return finished;}
