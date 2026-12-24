/* Native Competition_Menu, its input branches and menu objects. */
#include "s3k_competition_menu.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include <string.h>
#define R(a) (m->ram+((a)&65535u))
#define B(a) (*R(a))
S3kResult s3k_competition_menu_control(S3kGameHost*h,int*done){
 if(!h || !h->vdp || !h->vdp->memory || !done)return S3K_BAD_ARGUMENT;
 S3kMemory*m=h->vdp->memory;*done=0;uint8_t p1=B(S3K_RAM_CTRL_1_PRESSED),p2=B(S3K_RAM_CTRL_2_PRESSED),keys=p1|p2;
 unsigned choice=B(CM_Competition_menu_selection);if(choice>3)return S3K_BAD_STREAM;
 cpu_time(12,12,4,8,(keys&0xf0u)?12:10);                                            /* TONGARA-EXTRAS: 68000 time: move.b, or.b, move.b, andi.b, beq.w */
 if(keys&0xf0u){
    cpu_time(10,(keys&16u)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if(!(keys&16u))cpu_time(4,12,4,14);                                             /* TONGARA-EXTRAS: 68000 time: moveq, move.b, add.w, jmp */
    if((keys&16u) || choice==3)cpu_time(16,16);                                     /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    else if(choice<2)cpu_time(10,16,20,12,8,16,16,10);                              /* TONGARA-EXTRAS: 68000 time: bra.s, clr.b or move.b, move.b, move.b, andi.b, sne, move.b, bra.s */
    else cpu_time(10,12,8,(p1&0xe0u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: bra.s, move.b, andi.w, beq.s */
    if(choice==2 && !(keys&16u) && (p1&0xe0u))cpu_time(16,16,16);                   /* TONGARA-EXTRAS: 68000 time: move.w, clr.b, move.b */
  if((keys&16u) || choice==3){B(S3K_RAM_GAME_MODE)=4;*done=1;return S3K_OK;}
  if(choice<2){B(CM_Competition_type)=choice?3:0;B(CM_Competition_items)=B(CM_Competition_menu_items);B(CM_Not_ghost_flag)=(p2&0xe0u)?255:0;B(S3K_RAM_GAME_MODE)=choice?0x40:0x3c;}
  else if(p1&0xe0u){s3k_put16(R(CM_Competition_settings),0xffff);B(CM_Not_ghost_flag)=0;B(S3K_RAM_GAME_MODE)=0xc0;}
  else goto directions;
  cpu_time(12,4,4);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, moveq, moveq */
  for(unsigned i=0;i<10u;i++)cpu_time(12,i<9u?10:14);                               /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
  cpu_time(4,12);                                                                   /* TONGARA-EXTRAS: 68000 time: moveq, jmp Play_SFX */
  memset(R(CM_Competition_score),0,0x28);*done=1;return s3k_play_sfx(m,CM_sfx_Starpost,h->bus,h->bus_user);
 }
 directions:
 cpu_time(4,12,8,(keys&1u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, move.b, lsr.w, bcc.s */
 if(keys&1u){                                                                       /* TONGARA-EXTRAS: 68000 time */
     cpu_time(4,4,choice?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: moveq, subq.b, bcc.s */
     if(!choice)cpu_time(4,10);                                                     /* TONGARA-EXTRAS: 68000 time: moveq, bra.s */
 }else{                                                                             /* TONGARA-EXTRAS: 68000 time */
     cpu_time(8,(keys&2u)?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: lsr.w, bcc.s */
     if(keys&2u){                                                                   /* TONGARA-EXTRAS: 68000 time */
         cpu_time(4,4,8,choice+1u<=3u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: moveq, addq.b, cmpi.b, bls.s */
         if(choice+1u>3u)cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: moveq */
     }                                                                              /* TONGARA-EXTRAS: 68000 time */
 }                                                                                  /* TONGARA-EXTRAS: 68000 time */
 cpu_time(12,4,(keys&3u)?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.w, beq.s */
 if(keys&3u)cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Play_SFX */
 if(keys&1u)choice=choice?choice-1:3;
 else if(keys&2u)choice=(choice+1)&3u;
 else{
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w */
 return S3K_OK;}
 B(CM_Competition_menu_selection)=(uint8_t)choice;
 S3kResult e=s3k_play_sfx(m,0x5b,h->bus,h->bus_user);
 cpu_time(10);                                                                      /* TONGARA-EXTRAS: 68000 time: bra.w */
 return e;
}
#define TRY(x) do{S3kResult e=(x);if(e!=S3K_OK)return e;}while(0)
static S3kResult cm_wait(S3kGameHost*h,uint8_t id){S3kMemory*m=h->vdp->memory;B(S3K_RAM_VINT_ROUTINE)=id;return s3k_game_wait_vsync(h,m);}
static S3kResult cm_command(S3kVdp*v,uint32_t address){TRY(s3k_vdp_control_write(v,(uint16_t)(0x4000u|(address&0x3fffu))));return s3k_vdp_control_write(v,(uint16_t)(address>>14));}
static S3kResult cm_art(S3kGameHost*h,uint32_t source,uint16_t destination,size_t*offset){S3kMemory*m=h->vdp->memory;const uint8_t*p;size_t consumed,bytes;int queued;TRY(s3k_rom_slice(&m->rom,source,m->rom.size-source,&p));
 cpu_time(4,20);                                                                    /* TONGARA-EXTRAS: 68000 time: movea.l, jsr Kos_Decomp */
 TRY(s3k_kosinski(p,m->rom.size-source,m->ram+*offset,0x8000u-*offset,&consumed,&bytes));
 cpu_time(4,16,4,8,10,4,4,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, andi.l, move.l, sub.l, lsr.l, move.w, movea.l, jsr Add_To_DMA_Queue */
 TRY(s3k_dma_queue_add(m,0xff0000u+(uint32_t)*offset,destination,(uint16_t)(bytes/2),&queued));
 cpu_time(4,16);                                                                    /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
 if(!queued)return S3K_OUTPUT_FULL;
 *offset+=bytes;return S3K_OK;}
static S3kResult cm_object(void*user,S3kMemory*m,uint32_t code,uint32_t*address,uint16_t*counter){
 (void)counter;S3kGameHost*h=user;uint32_t object=*address;uint8_t*o=R(object);
 if(code==0xb9a6u||code==0xb9cau||code==0xbef8u||code==0xbf3eu)return s3k_competition_results_object(m,code,object);
 if(code==CM_Obj_Competition_AADC){
    cpu_time(12,(o[46]&128u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, bmi.s */
    if(!(o[46]&128u)){                                                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20,8,12,o[46]==B(CM_Competition_menu_selection)?8:10);             /* TONGARA-EXTRAS: 68000 time: andi.w, move.w, cmp.b, bne.s */
        if(o[46]==B(CM_Competition_menu_selection))cpu_time(8);                     /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: or.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
 if(!(o[46]&128u)){uint16_t art=s3k_be16(o+10)&0x9fffu;art|=o[46]==B(CM_Competition_menu_selection)?0x4000u:0x2000u;s3k_put16(o+10,art);}return s3k_draw_sprite(m,object);}
 if(code==CM_Obj_Competition_AB00){
    cpu_time(16,B(CM_Competition_menu_selection)>1?10:8);                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhi.s */
    if(B(CM_Competition_menu_selection)>1)cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: rts */
 if(B(CM_Competition_menu_selection)>1)return S3K_OK;
    cpu_time(12,12,8,((B(S3K_RAM_CTRL_1_PRESSED)|B(S3K_RAM_CTRL_2_PRESSED))&12u)?8:10);/* TONGARA-EXTRAS: 68000 time: move.b, or.b, andi.w, beq.s */
    if((B(S3K_RAM_CTRL_1_PRESSED)|B(S3K_RAM_CTRL_2_PRESSED))&12u)cpu_time(12,16,4,20);/* TONGARA-EXTRAS: 68000 time: tst.b, seq, moveq, jsr Play_SFX */
 if((B(S3K_RAM_CTRL_1_PRESSED)|B(S3K_RAM_CTRL_2_PRESSED))&12u){B(CM_Competition_menu_items)=B(CM_Competition_menu_items)?0:255;TRY(s3k_play_sfx(m,0x5b,h->bus,h->bus_user));}
    cpu_time(8,12,B(CM_Competition_menu_items)?8:10);                               /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, beq.s */
    if(B(CM_Competition_menu_items))cpu_time(8);                                    /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(12,16,(s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))&8u)?8:10);             /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
    cpu_time(s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))&8u?12:16);                    /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite or rts */
 s3k_put16(o+16,(uint16_t)(0x15cu+(B(CM_Competition_menu_items)?32u:0u)));return (s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))&8u)?s3k_draw_sprite(m,object):S3K_OK;}
 return s3k_competition_player_object(h,code,object);
}
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_FADE_VINT
#define CM_FADE_VINT 0x12                       /* TONGARA-EXTRAS: VInt_ID_12, as Pal_FadeFromBlack */
#else
#define CM_FADE_VINT 2
#endif
static S3kResult cm_sprites(S3kGameHost*h){S3kMemory*m=h->vdp->memory;
 cpu_time(20);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr Process_Sprites */
 TRY(s3k_process_sprites(m,cm_object,h));
 cpu_time(20);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr Render_Sprites */
 return s3k_render_sprite_queue(m);}
/* TONGARA-EXTRAS: 68000 time of the original clearRAM macro over 'passes' longwords:
 * lea (8 for a .w address), moveq, move.w, then move.l and dbf for each. */
static void clear_time(unsigned passes) {                                           /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,4,8);                                                                /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.w */
    for (unsigned i=0;i<passes;i++) cpu_time(12,i+1<passes?10:14);                  /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
}                                                                                   /* TONGARA-EXTRAS: 68000 time */
S3kResult s3k_competition_menu(S3kGameHost*h){
 if(!h || !h->vdp || !h->vdp->memory)return S3K_BAD_ARGUMENT;
 S3kVdp*v=h->vdp;S3kMemory*m=v->memory;
 cpu_time(18);                                                                      /* TONGARA-EXTRAS: 68000 time: bsr.w Pal_FadeToBlack */
 TRY(s3k_pal_fade_out(m,S3K_FADE_TO_BLACK,s3k_game_wait_vsync,h));
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: move to sr */
 cpu_mask(1);                                                                       /* TONGARA-EXTRAS: interrupts masked */
 cpu_time(12,8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, andi.b, move.w to the VDP */
 TRY(s3k_vdp_control_write(v,(uint16_t)(s3k_be16(R(S3K_RAM_VDP_REG_1_COMMAND))&0xffbfu)));
 cpu_time(20);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr Clear_DisplayData */
 TRY(s3k_clear_display_data(v,h->bus,h->bus_user));
 static const uint16_t regs[]={0x8004,0x8230,0x8407,0x8730,0x8b00,0x8c81,0x9011};
 cpu_time(12);                                                                      /* TONGARA-EXTRAS: 68000 time: lea */
 for(unsigned i=0;i<7;i++){
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
 TRY(s3k_vdp_control_write(v,regs[i]));}
 cpu_time(18,12,8,28,12);                                                           /* TONGARA-EXTRAS: 68000 time: jsr sub_C02A, move.l, move.w, move.l to the VDP, lea */
 TRY(cm_command(v,0xc000));for(unsigned i=0;i<0x1000;i++){
    if(!(i&1u))cpu_time(12);                                                        /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
 TRY(s3k_vdp_data_write(v,0x8000));
    if(i&1u)cpu_time(i<0xfffu?10:14);                                               /* TONGARA-EXTRAS: 68000 time: dbf */
 }
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
 clear_time(1024u/4u);                                                              /* TONGARA-EXTRAS: 68000 time: clearRAM Sprite_table_input */
 clear_time(0x2000u/4u);                                                            /* TONGARA-EXTRAS: 68000 time: clearRAM Object_RAM */
 cpu_time(16,24,16,16,B(CM_Competition_menu_selection)>=3?8:10);                    /* TONGARA-EXTRAS: 68000 time: clr.w, move.l, clr.w, cmpi.b, blo.s */
 if(B(CM_Competition_menu_selection)>=3)cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: clr.b */
 memset(R(S3K_RAM_SPRITE_INPUT),0,1024);memset(R(S3K_RAM_OBJECTS),0,0x2000);s3k_dma_queue_init(m);s3k_put16(R(S3K_RAM_LEVEL_FRAME_COUNTER),0);if(B(CM_Competition_menu_selection)>=3)B(CM_Competition_menu_selection)=0;
 cpu_time(12,12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, jsr Eni_Decomp */
 const uint8_t*p;size_t consumed,bytes;if(dcrsdk_wide_background_on(m))TRY(dcrsdk_wide_background_draw(v,3));else{TRY(s3k_rom_slice(&m->rom,CM_MapEni_S3MenuBG,m->rom.size-CM_MapEni_S3MenuBG,&p));TRY(s3k_enigma(p,m->rom.size-CM_MapEni_S3MenuBG,0x6001,m->ram,0x8000,&consumed,&bytes));
 cpu_time(12,12,4,4,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, move.l, moveq, moveq, jsr Plane_Map_To_VRAM */
 TRY(s3k_plane_map_to_vram(v,m->ram,bytes,0x60000003,39,27,&consumed));}   /* TONGARA-EXTRAS: WIDESCREEN Origins background */
 cpu_time(12,12,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, movea.w, jsr KosArt_To_VDP */
 size_t at=0;if(!dcrsdk_wide_background_on(m))TRY(cm_art(h,CM_ArtKos_S3MenuBG,32,&at));
 cpu_time(24,16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.b, jsr Wait_VSync */
 s3k_put32(R(S3K_RAM_VINT_1E_HOOK),0xa85c);TRY(cm_wait(h,0x1e));
 cpu_time(12,12,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, movea.w, jsr KosArt_To_VDP */
 at=0;TRY(cm_art(h,CM_ArtKos_CompetitionLevel,CM_ArtTile_Competition_LevSel*32u,&at));
 cpu_time(12,8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, movea.w, jsr KosArt_To_VDP */
 TRY(cm_art(h,CM_ArtKos_CompetitionMode,CM_ArtTile_Competition_ModeSel*32u,&at));
 cpu_time(16,20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b, jsr Wait_VSync */
 TRY(cm_wait(h,0x1e));
 cpu_time(12,8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
 for(unsigned i=0;i<24u;i++)cpu_time(20,i<23u?10:14);                               /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
 cpu_time(12,4);                                                                    /* TONGARA-EXTRAS: 68000 time: lea, moveq */
 for(unsigned i=0;i<8u;i++)cpu_time(20,i<7u?10:14);                                 /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
 TRY(s3k_rom_slice(&m->rom,CM_Pal_Competition1,0x60,&p));memcpy(R(S3K_RAM_TARGET_PALETTE),p,0x60);TRY(s3k_rom_slice(&m->rom,CM_Pal_CompetitionMenuBG,32,&p));memcpy(R(S3K_RAM_TARGET_PALETTE)+0x60,p,32);if(dcrsdk_wide_background_on(m))dcrsdk_wide_background_colours(R(S3K_RAM_TARGET_PALETTE)+0x60,1);
 cpu_time(8,8,8);                                                                   /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w */
 TRY(s3k_rom_slice(&m->rom,CM_ObjDat_AB48,72,&p));unsigned count=s3k_be16(p);p+=2;for(unsigned i=0;i<=count;i++,p+=10){
    cpu_time(20,16,24,16,16,16,16,8,i<count?10:14);                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.l, move.w, move.w, move.b, move.b, lea, dbf */
 uint8_t*o=R(S3K_RAM_OBJECTS+74u*i);s3k_put32(o,s3k_be32(p));s3k_put16(o+10,CM_ArtTile_Competition_ModeSel);s3k_put32(o+12,CM_Map_CompetitionObject);s3k_put16(o+16,s3k_be16(p+4));s3k_put16(o+20,s3k_be16(p+6));o[34]=p[8];o[46]=p[9];}
 cpu_time(20);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr Init_SpriteTable */
 TRY(s3k_init_sprite_table(m));TRY(cm_sprites(h));
 cpu_time(4,20);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_Music */
 TRY(s3k_play_music(m,CM_mus_CompetitionMenu,h->bus,h->bus_user));
 cpu_time(16,20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b, jsr Wait_VSync */
 TRY(cm_wait(h,0x1e));
 cpu_time(12,8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, ori.b, move.w to the VDP */
 TRY(s3k_vdp_control_write(v,(uint16_t)(s3k_be16(R(S3K_RAM_VDP_REG_1_COMMAND))|0x40u)));
 cpu_time(18,16,18);                                                                /* TONGARA-EXTRAS: 68000 time: bsr.w Pal_FadeFromBlack, move.w, jsr Pal_FillBlack */
 s3k_put16(R(S3K_RAM_FADE_INFO),63);TRY(s3k_pal_fill_black(m));
 cpu_time(8);                                                                       /* TONGARA-EXTRAS: 68000 time: move.w */
 for(unsigned i=0;i<22;i++){
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w Wait_VSync */
 TRY(cm_wait(h,CM_FADE_VINT));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s Pal_FromBlack */
 TRY(s3k_pal_step(m,S3K_FADE_FROM_BLACK));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Process_Nem_Queue_Init */
 TRY(s3k_nem_queue_init(m));
    cpu_time(i<21?10:14);                                                           /* TONGARA-EXTRAS: 68000 time: dbf */
 }
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
 for(;;){
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, jsr Wait_VSync */
 TRY(cm_wait(h,0x1e));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: addq.w */
 s3k_put16(R(S3K_RAM_LEVEL_FRAME_COUNTER),(uint16_t)(s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))+1u));TRY(cm_sprites(h));int done;TRY(s3k_competition_menu_control(h,&done));if(done)return S3K_OK;}
}
/* Original Competition_PlayerSelect object control/carousels. */
S3kResult s3k_competition_player_object(S3kGameHost*h,uint32_t code,uint32_t object){
 S3kMemory*m=h->vdp->memory;uint8_t*o=R(object);uint16_t scroll=s3k_be16(R(CM_H_scroll_buffer));
 if(code==CM_Obj_Competition_StaticSprite){
    cpu_time(12,12,12,12);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, jmp Draw_Sprite */
 s3k_put16(o+16,(uint16_t)(s3k_be16(o+18)+scroll));return s3k_draw_sprite(m,object);}
 if(code==CM_Obj_Competition_PRESSSTART){
    int blank=!B(CM_Not_ghost_flag) && (s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))&32u); /* TONGARA-EXTRAS: 68000 time: the frames it shows */
    cpu_time(12,B(CM_Not_ghost_flag)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(!B(CM_Not_ghost_flag))cpu_time(16,blank?8:10);                               /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    cpu_time(blank?12:16);                                                          /* TONGARA-EXTRAS: 68000 time: move.w or rts */
    if(blank)cpu_time(12,12,12);                                                    /* TONGARA-EXTRAS: 68000 time: add.w, move.w, jmp Draw_Sprite */
 if(B(CM_Not_ghost_flag) || !(s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))&32u))return S3K_OK;
 s3k_put16(o+16,(uint16_t)(s3k_be16(o+18)+scroll));return s3k_draw_sprite(m,object);}
 if(code==CM_Obj_CompetitionPlayerSprite2P){                                        /* TONGARA-EXTRAS: 68000 time */
     cpu_time(12,B(CM_Not_ghost_flag)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
     if(!B(CM_Not_ghost_flag))cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
 }                                                                                  /* TONGARA-EXTRAS: 68000 time */
 if(code==CM_Obj_CompetitionPlayerSprite2P && !B(CM_Not_ghost_flag))return S3K_OK;
 if(code==CM_Obj_CompetitionPlayerSprite || code==CM_Obj_CompetitionPlayerSprite2P){
  s3k_put32(o+12,CM_Map_CompetitionPlayerSprite);s3k_put16(o+10,CM_ArtTile_Competition_CharSel|0x2000u);
  unsigned n=o[46];uint8_t angle=(uint8_t)(R(object-74u*(n+1u))[46]+n*0x55u);int32_t sine,cosine;
  cpu_time(24,16,4,4,4,12);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, moveq, moveq, moveq, move.b */
  for(unsigned i=0;i<=n;i++)cpu_time(8,8,i<n?10:14);                                /* TONGARA-EXTRAS: 68000 time: addi.w, addi.w, dbf */
  cpu_time(4,14,4,20);                                                              /* TONGARA-EXTRAS: 68000 time: neg.w, move.b, add.b, jsr GetSineCosine */
  TRY(s3k_sine_cosine(&m->rom,angle,&sine,&cosine));
  cpu_time(14,12,12,12,16,12,12,12);                                                /* TONGARA-EXTRAS: 68000 time: asr.w, add.w, add.w, move.w, asr.w, add.w, move.w, jmp Draw_Sprite */
  s3k_put16(o+16,(uint16_t)(s3k_be16(o+18)+scroll+(cosine>=0?cosine/16:-((-cosine+15)/16))));s3k_put16(o+20,(uint16_t)(s3k_be16(o+22)+(sine>=0?sine/32:-((-sine+31)/32))));return s3k_draw_sprite(m,object);
 }
 if(code!=CM_Obj_Competition_1PSelect && code!=CM_Obj_Competition_2PSelect)return s3k_competition_stage_object(h,code,object);
 unsigned player=code==CM_Obj_Competition_2PSelect;uint8_t pressed=B(player?S3K_RAM_CTRL_2+1:S3K_RAM_CTRL_1_PRESSED);uint8_t*ready=R(CM_Events_bg+16u+player);uint8_t*character=R(player?CM_P2_character:CM_P1_character);unsigned frame;
    cpu_time(8,8,8);                                                                /* TONGARA-EXTRAS: 68000 time: lea, lea, lea */
    if(player){                                                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,B(CM_Not_ghost_flag)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(!B(CM_Not_ghost_flag)){                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,s3k_be16(R(CM_Events_bg+20))?10:8);                         /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
            if(!s3k_be16(R(CM_Events_bg+20)))cpu_time(8,16);                        /* TONGARA-EXTRAS: 68000 time: tst.b, smi */
            cpu_time(4,10);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, bra.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
 if(player && !B(CM_Not_ghost_flag)){if(!s3k_be16(R(CM_Events_bg+20)))B(CM_Not_ghost_flag)=(pressed&128u)?255:0;frame=0;goto draw;}
    cpu_time(12,scroll?10:12);                                                      /* TONGARA-EXTRAS: 68000 time: loc_B538: tst.w, bne.w */
 if(scroll)goto blink;
    cpu_time(12,o[47]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(o[47]){                                                                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,(pressed&16u)?12:10);                                           /* TONGARA-EXTRAS: 68000 time: btst, beq.w */
        if(pressed&16u)cpu_time(16,12,10);                                          /* TONGARA-EXTRAS: 68000 time: sf, st, bra.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
 if(o[47]){if(pressed&16u){o[47]=0;*ready=255;}goto blink;}
    cpu_time(12,o[48]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: loc_B558: tst.b, bne.s */
 if(!o[48]){
   cpu_time(8,8,(pressed&12u)?12:10);                                               /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, beq.w */
   if(pressed&12u)cpu_time(12,4,20);                                                /* TONGARA-EXTRAS: 68000 time: move.l, moveq, jsr Play_SFX */
  if(pressed&12u){TRY(s3k_play_sfx(m,CM_sfx_GravityTunnel,h->bus,h->bus_user));
   cpu_time(12,16,20,10,(pressed&4u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.l, clr.b, move.b, btst, bne.s */
  o[52]=0;o[53]=o[46];uint16_t target;
   if(pressed&4u){
    cpu_time(16,8,4,*character?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_B5AC: move.b, move.b, subq.b, bcc.s */
    if(!*character)cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: moveq */
   o[48]=255;*character=*character?*character-1:2;target=(uint16_t)(*character*0x55u);
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_mulu(0x55,4);                                                               /* TONGARA-EXTRAS: 68000 time: mulu.w */
    cpu_time(8,target<0x80u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if(target>=0x80u)cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: ext.w */
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: addi.w, move.w */
   if(target>=0x80u)target=(uint16_t)s3k_signed16((uint16_t)(int16_t)(int8_t)target);}
   else{
    cpu_time(16,8,4,8,*character<2u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.b, addq.b, cmpi.b, bls.s */
    if(*character>=2u)cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: moveq */
   o[48]=1;*character=(uint8_t)((*character+1u)%3u);target=(uint16_t)(*character*0x55u);
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_mulu(0x55,4);                                                               /* TONGARA-EXTRAS: 68000 time: mulu.w */
    cpu_time(target?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(!target)cpu_time(8);                                                         /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(8,12,10);                                                              /* TONGARA-EXTRAS: 68000 time: addi.w, move.w, bra.s */
   if(!target)target=0x100;}
   s3k_put16(o+50,(uint16_t)(target+0x40u));
  }else{
   cpu_time(12,(pressed&16u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_B602: btst, beq.s */
   if(pressed&16u){                                                                 /* TONGARA-EXTRAS: 68000 time */
       cpu_time(16,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
   }else{                                                                           /* TONGARA-EXTRAS: 68000 time */
       cpu_time(8,8,(pressed&0xe0u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_B610: move.b, andi.w, beq.s */
       if(pressed&0xe0u)cpu_time(16,12,4,20);                                       /* TONGARA-EXTRAS: 68000 time: st, sf, moveq, jsr Play_SFX */
   }                                                                                /* TONGARA-EXTRAS: 68000 time */
  if(pressed&16u)B(CM_Events_bg+18)=0x38;else if(pressed&0xe0u){o[47]=255;*ready=0;TRY(s3k_play_sfx(m,CM_sfx_Starpost,h->bus,h->bus_user));}goto blink;}
 }
 {uint16_t target=s3k_be16(o+50),value=s3k_be16(o+52);
    cpu_time(12,12,12,(o[48]&128u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_B5D0: move.w, move.w, tst.b, bmi.s */
    int16_t next=(int16_t)(uint16_t)(value+((o[48]&128u)?0xfffbu:5u));              /* TONGARA-EXTRAS: 68000 time: subq.w or addq.w */
    if(o[48]&128u){                                                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,4,s3k_signed16(target)<next?10:8);                               /* TONGARA-EXTRAS: 68000 time: subq.w, cmp.w, blt.s */
        if(s3k_signed16(target)>=next)cpu_time(4,16);                               /* TONGARA-EXTRAS: 68000 time: move.w, clr.b */
    }else{                                                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,4,s3k_signed16(target)>next?10:8);                               /* TONGARA-EXTRAS: 68000 time: addq.w, cmp.w, bgt.s */
        if(s3k_signed16(target)<=next)cpu_time(4,16,10);                            /* TONGARA-EXTRAS: 68000 time: move.w, clr.b, bra.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,10);                                                             /* TONGARA-EXTRAS: 68000 time: loc_B5F8: move.w, move.b, bra.s */
 if(o[48]&128u){value=(uint16_t)(value-5u);if(s3k_signed16(target)>=s3k_signed16(value)){value=target;o[48]=0;}}else{value=(uint16_t)(value+5u);if(s3k_signed16(target)<=s3k_signed16(value)){value=target;o[48]=0;}}s3k_put16(o+52,value);o[46]=(uint8_t)value;}
 blink:
    cpu_time(4,12,o[47]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: loc_B626: moveq, tst.b, bne.s */
    if(!o[47])cpu_time(12,12,8);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, lsr.w, andi.w */
 frame=o[47]?1u:(s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))>>3)&1u;
 draw:
    cpu_time(12,12,12,12,12);                                                       /* TONGARA-EXTRAS: 68000 time: loc_B638: move.b, move.w, add.w, move.w, jmp Draw_Sprite */
 o[34]=(uint8_t)frame;s3k_put16(o+16,(uint16_t)(s3k_be16(o+18)+scroll));return s3k_draw_sprite(m,object);
}
/* TONGARA-EXTRAS: 68000 time: sub_C0AE, called with jsr sub_C0AE(pc) */
void s3k_competition_player_sort(S3kMemory*m){
 for(unsigned row=0;row<2;row++){
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: lea */
    if(!row)cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.s sub_C0B8 */
    cpu_time(8,8);                                                                  /* TONGARA-EXTRAS: 68000 time: sub_C0B8: lea, lea */
 uint8_t*a=R(S3K_RAM_DYNAMIC_OBJECTS+row*370u),*b=a+74,*c=b+74,*tmp;
  for(unsigned pass=0;pass<2;pass++){
   int swap=s3k_signed16(s3k_be16(a+20))<=s3k_signed16(s3k_be16(b+20));             /* TONGARA-EXTRAS: 68000 time: the first exg */
   cpu_time(18,12,12,swap?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: bsr.s sub_C0EA, move.w, cmp.w, bgt.s */
   if(swap)cpu_time(6);                                                             /* TONGARA-EXTRAS: 68000 time: exg */
  if(s3k_signed16(s3k_be16(a+20))<=s3k_signed16(s3k_be16(b+20))){tmp=a;a=b;b=tmp;}
   swap=s3k_signed16(s3k_be16(b+20))<=s3k_signed16(s3k_be16(c+20));                 /* TONGARA-EXTRAS: 68000 time: the second exg */
   cpu_time(12,12,swap?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_C0F6: move.w, cmp.w, bgt.s */
   if(swap)cpu_time(6);                                                             /* TONGARA-EXTRAS: 68000 time: exg */
   cpu_time(16);                                                                    /* TONGARA-EXTRAS: 68000 time: rts */
  if(s3k_signed16(s3k_be16(b+20))<=s3k_signed16(s3k_be16(c+20))){tmp=b;b=c;c=tmp;}}
   cpu_time(16,16,16,20,20,20,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, bset, bclr, bclr, rts */
  s3k_put16(a+8,0x80);s3k_put16(b+8,0x100);s3k_put16(c+8,0x180);a[10]|=128;b[10]&=127;c[10]&=127;
 }
}
void s3k_competition_session_init(S3kMemory*m){
 cpu_time(16,10);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_C104: move.w, bra.s */
 cpu_time(16,16,4,12,12,12,16,16,12,16,16,12,24,24,16);                             /* TONGARA-EXTRAS: 68000 time: loc_C110: move.b, move.b, moveq, move.b, move.b, move.w, move.l, move.l, move.w, move.l, move.l, move.b, move.l, move.l, rts */
 s3k_put16(R(S3K_RAM_COMPETITION),1);B(S3K_RAM_LIFE_COUNT)=3;B(S3K_RAM_LIFE_COUNT_P2)=3;B(S3K_RAM_LAST_STAR_POST)=0;B(S3K_RAM_SPECIAL_BONUS_ENTRY)=0;s3k_put16(R(S3K_RAM_RING_COUNT),0);s3k_put32(R(S3K_RAM_TIMER),0);s3k_put32(R(S3K_RAM_SCORE),0);s3k_put16(R(S3K_RAM_RING_COUNT_P2),0);s3k_put32(R(S3K_RAM_TIMER_P2),0);s3k_put32(R(S3K_RAM_SCORE_P2),0);B(S3K_RAM_CONTINUE_COUNT)=0;s3k_put32(R(S3K_RAM_NEXT_EXTRA_LIFE_SCORE),5000);s3k_put32(R(S3K_RAM_NEXT_EXTRA_LIFE_SCORE_P2),5000);}
S3kResult s3k_competition_player_select(S3kGameHost*h){
 if(!h || !h->vdp || !h->vdp->memory)return S3K_BAD_ARGUMENT;
 S3kMemory*m=h->vdp->memory;S3kVdp*v=h->vdp;
 cpu_time(20);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr Pal_FadeToBlack */
 TRY(s3k_pal_fade_out(m,S3K_FADE_TO_BLACK,s3k_game_wait_vsync,h));
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: move to sr */
 cpu_mask(1);                                                                       /* TONGARA-EXTRAS: interrupts masked */
 cpu_time(12,8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, andi.b, move.w to the VDP */
 TRY(s3k_vdp_control_write(v,(uint16_t)(s3k_be16(R(S3K_RAM_VDP_REG_1_COMMAND))&0xffbfu)));
 cpu_time(20);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr Clear_DisplayData */
 TRY(s3k_clear_display_data(v,h->bus,h->bus_user));
 static const uint16_t regs[]={0x8004,0x8230,0x8407,0x8700,0x8b00,0x8c89,0x9011};
 cpu_time(12);                                                                      /* TONGARA-EXTRAS: 68000 time: lea */
 for(unsigned i=0;i<7;i++){
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
 TRY(s3k_vdp_control_write(v,regs[i]));}
 cpu_time(18,12,8,28,12);                                                           /* TONGARA-EXTRAS: 68000 time: jsr sub_C02A, move.l, move.w, move.l to the VDP, lea */
 TRY(cm_command(v,0xc000));for(unsigned i=0;i<0x1000;i++){
    if(!(i&1u))cpu_time(12);                                                        /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
 TRY(s3k_vdp_data_write(v,0x8000));
    if(i&1u)cpu_time(i<0xfffu?10:14);                                               /* TONGARA-EXTRAS: 68000 time: dbf */
 }
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
 for(unsigned panel=0;panel<2;panel++){uint16_t address=(uint16_t)(0xc220u+panel*0x600u);
    cpu_time(8,18,4,12,4);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, jsr sub_C04C, moveq, lea, moveq */
 for(unsigned row=0;row<8;row++){
    cpu_time(4,18,4,4,4,12,10,8,4,16);                                              /* TONGARA-EXTRAS: 68000 time: move.w, bsr.s sub_C068, swap, clr.w, swap, lsl.l, lsr.w, ori.w, swap, move.l to the VDP */
 TRY(cm_command(v,address));for(unsigned word=0;word<9;word++){
      if(!(word&1u))cpu_time(word<8u?12:8);                                         /* TONGARA-EXTRAS: 68000 time: move.l or move.w to the VDP */
 TRY(s3k_vdp_data_write(v,0));}
    cpu_time(16,8,8,row<7u?10:14);                                                  /* TONGARA-EXTRAS: 68000 time: rts, addi.w, andi.w, dbf */
 address=(uint16_t)((address+128u)&0xdfffu);}
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
 }
 clear_time(1024u/4u);                                                              /* TONGARA-EXTRAS: 68000 time: clearRAM Sprite_table_input */
 clear_time(0x2000u/4u);                                                            /* TONGARA-EXTRAS: 68000 time: clearRAM Object_RAM */
 cpu_time(16,24,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: clr.w, move.l, clr.w, move.w, clr.w */
 memset(R(S3K_RAM_SPRITE_INPUT),0,1024);memset(R(S3K_RAM_OBJECTS),0,0x2000);s3k_dma_queue_init(m);s3k_put16(R(S3K_RAM_LEVEL_FRAME_COUNTER),0);s3k_put16(R(CM_Events_bg+16),0xffff);s3k_put16(R(CM_Events_bg+18),0);
 cpu_time(12,12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, jsr Eni_Decomp */
 const uint8_t*p;size_t used,bytes;if(dcrsdk_wide_background_on(m))TRY(dcrsdk_wide_background_draw(v,0));else{TRY(s3k_rom_slice(&m->rom,CM_MapEni_S3MenuBG,m->rom.size-CM_MapEni_S3MenuBG,&p));TRY(s3k_enigma(p,m->rom.size-CM_MapEni_S3MenuBG,1,m->ram,0x8000,&used,&bytes));
 cpu_time(12,12,4,4,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, move.l, moveq, moveq, jsr Plane_Map_To_VRAM */
 TRY(s3k_plane_map_to_vram(v,m->ram,bytes,0x60000003,39,27,&used));}   /* TONGARA-EXTRAS: WIDESCREEN Origins background */
 cpu_time(12,12,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, movea.w, jsr KosArt_To_VDP */
 size_t at=0;if(!dcrsdk_wide_background_on(m))TRY(cm_art(h,CM_ArtKos_S3MenuBG,32,&at));
 cpu_time(24,16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.b, jsr Wait_VSync */
 s3k_put32(R(S3K_RAM_VINT_1E_HOOK),0xa85c);TRY(cm_wait(h,0x1e));
 cpu_time(12,12,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, movea.w, jsr KosArt_To_VDP */
 at=0;TRY(cm_art(h,CM_ArtKos_CompetitionLevel,CM_ArtTile_Competition_LevSel*32u,&at));
 cpu_time(12,8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, movea.w, jsr KosArt_To_VDP */
 TRY(cm_art(h,CM_ArtKos_CompetitionPlayer,CM_ArtTile_Competition_CharSel*32u,&at));
 cpu_time(16,20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b, jsr Wait_VSync */
 TRY(cm_wait(h,0x1e));
 cpu_time(12,8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
 for(unsigned i=0;i<8u;i++)cpu_time(20,i<7u?10:14);                                 /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
 cpu_time(12,4);                                                                    /* TONGARA-EXTRAS: 68000 time: lea, moveq */
 for(unsigned i=0;i<24u;i++)cpu_time(20,i<23u?10:14);                               /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
 TRY(s3k_rom_slice(&m->rom,CM_Pal_CompetitionMenuBG,32,&p));memcpy(R(S3K_RAM_TARGET_PALETTE),p,32);if(dcrsdk_wide_background_on(m))dcrsdk_wide_background_colours(R(S3K_RAM_TARGET_PALETTE),1);TRY(s3k_rom_slice(&m->rom,CM_Pal_Competition2,0x60,&p));memcpy(R(S3K_RAM_TARGET_PALETTE)+32,p,0x60);
 cpu_time(8,8,8);                                                                   /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w */
 TRY(s3k_rom_slice(&m->rom,CM_ObjDat_B6C8,134,&p));unsigned count=s3k_be16(p);p+=2;for(unsigned i=0;i<=count;i++,p+=12){
    cpu_time(20,24,16,16,16,16,8,8,12,16,16,8,i<count?10:14);                       /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, move.w, move.w, move.w, move.w, addi.w, move.w, move.b, move.b, lea, dbf */
 uint8_t*o=R(S3K_RAM_PLAYER_2+i*74u);s3k_put32(o,s3k_be32(p));s3k_put32(o+12,CM_Map_CompetitionSelect);s3k_put16(o+16,s3k_be16(p+4));s3k_put16(o+18,s3k_be16(p+4));s3k_put16(o+20,s3k_be16(p+6));s3k_put16(o+22,s3k_be16(p+6));s3k_put16(o+10,(uint16_t)(s3k_be16(p+8)+CM_ArtTile_Competition_LevSel+0x8000));o[34]=p[10];o[46]=p[11];}
 cpu_time(4,12);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq, move.b */
 cpu_mulu(0x55,4);                                                                  /* TONGARA-EXTRAS: 68000 time: mulu.w */
 cpu_time(8,12);                                                                    /* TONGARA-EXTRAS: 68000 time: addi.b, move.b */
 cpu_time(4,12);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq, move.b */
 cpu_mulu(0x55,4);                                                                  /* TONGARA-EXTRAS: 68000 time: mulu.w */
 cpu_time(8,12);                                                                    /* TONGARA-EXTRAS: 68000 time: addi.b, move.b */
 B(S3K_RAM_RESERVED_3+46)=(uint8_t)(B(CM_P1_character)*0x55u+0x40u);B(S3K_RAM_DYNAMIC_OBJECTS+296u+46u)=(uint8_t)(B(CM_P2_character)*0x55u+0x40u);
 cpu_time(20);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr Init_SpriteTable */
 TRY(s3k_init_sprite_table(m));TRY(cm_sprites(h));
 cpu_time(18);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr sub_C0AE */
 s3k_competition_player_sort(m);TRY(cm_sprites(h));
 cpu_time(4,20);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_Music */
 TRY(s3k_play_music(m,CM_mus_CompetitionMenu,h->bus,h->bus_user));
 cpu_time(16,20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b, jsr Wait_VSync */
 TRY(cm_wait(h,0x1e));
 cpu_time(12,8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, ori.b, move.w to the VDP */
 TRY(s3k_vdp_control_write(v,(uint16_t)(s3k_be16(R(S3K_RAM_VDP_REG_1_COMMAND))|0x40)));
 cpu_time(20,16,18);                                                                /* TONGARA-EXTRAS: 68000 time: jsr Pal_FadeFromBlack, move.w, jsr Pal_FillBlack */
 s3k_put16(R(S3K_RAM_FADE_INFO),63);TRY(s3k_pal_fill_black(m));
 cpu_time(8);                                                                       /* TONGARA-EXTRAS: 68000 time: move.w */
 for(unsigned i=0;i<22;i++){
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w Wait_VSync */
 TRY(cm_wait(h,CM_FADE_VINT));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s Pal_FromBlack */
 TRY(s3k_pal_step(m,S3K_FADE_FROM_BLACK));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Process_Nem_Queue_Init */
 TRY(s3k_nem_queue_init(m));
    cpu_time(i<21?10:14);                                                           /* TONGARA-EXTRAS: 68000 time: dbf */
 }
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
 for(;;){
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, jsr Wait_VSync */
 TRY(cm_wait(h,0x1e));
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: addq.w, jsr Process_Sprites */
 s3k_put16(R(S3K_RAM_LEVEL_FRAME_COUNTER),(uint16_t)(s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))+1u));TRY(s3k_process_sprites(m,cm_object,h));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_C0AE */
 s3k_competition_player_sort(m);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Render_Sprites */
 TRY(s3k_render_sprite_queue(m));
    cpu_time(12,B(CM_Events_bg+18)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
    if(B(CM_Events_bg+18))cpu_time(12,16);                                          /* TONGARA-EXTRAS: 68000 time: move.b, rts */
 if(B(CM_Events_bg+18)){B(S3K_RAM_GAME_MODE)=B(CM_Events_bg+18);return S3K_OK;}uint16_t ready=s3k_be16(R(CM_Events_bg+16));
    cpu_time(12,12,B(CM_Not_ghost_flag)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, bne.s */
    if(!B(CM_Not_ghost_flag))cpu_time(22);                                          /* TONGARA-EXTRAS: 68000 time: lsr.w */
 if(!B(CM_Not_ghost_flag))ready>>=8;
    cpu_time(4,ready?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(!ready)cpu_time(16,18);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, jsr sub_C104 */
 if(!ready){s3k_put16(R(S3K_RAM_ZONE_ACT),0xe00);s3k_competition_session_init(m);
  cpu_time(16,16);                                                                  /* TONGARA-EXTRAS: 68000 time: move.b, rts */
 B(S3K_RAM_GAME_MODE)=S3K_MODE_LEVEL;return S3K_OK;}}
}
/* Competition_LevelSelect stage sliding controls, loc_AE1E..loc_AEF2. */
S3kResult s3k_competition_stage_control(S3kGameHost*h,int*done){
 S3kMemory*m=h->vdp->memory;*done=0;
    cpu_time(12,B(CM_Events_bg+18)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
    if(B(CM_Events_bg+18))cpu_time(12,16);                                          /* TONGARA-EXTRAS: 68000 time: move.b, rts */
 if(B(CM_Events_bg+18)){B(S3K_RAM_GAME_MODE)=B(CM_Events_bg+18);*done=1;return S3K_OK;}
 uint16_t ready=s3k_be16(R(CM_Events_bg+16));
    cpu_time(12,12,B(CM_Not_ghost_flag)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_AE1E: move.w, tst.b, bne.s */
    if(!B(CM_Not_ghost_flag))cpu_time(22);                                          /* TONGARA-EXTRAS: 68000 time: lsr.w */
 if(!B(CM_Not_ghost_flag))ready>>=8;
 uint16_t scroll=s3k_be16(R(CM_H_scroll_buffer));
    cpu_time(4,ready?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_AE2A: tst.w, beq.s */
    if(ready){                                                                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,scroll?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if(scroll)cpu_time(8,scroll==0xffa8u?8:10);                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if(scroll==0xffa8u)cpu_time(24);                                            /* TONGARA-EXTRAS: 68000 time: move.l */
        if(scroll)cpu_time(4,12,10);                                                /* TONGARA-EXTRAS: 68000 time: loc_AE42: addq.w, move.w, bra.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
 if(ready){if(scroll){if(scroll==0xffa8u)s3k_put32(R(S3K_RAM_VINT_1E_HOOK),0xafc8);s3k_put16(R(CM_H_scroll_buffer),(uint16_t)(scroll+8u));}return S3K_OK;}
    cpu_time(16,scroll==0xffa8u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_AE4A: cmpi.w, beq.s */
    if(scroll!=0xffa8u)cpu_time(16,10);                                             /* TONGARA-EXTRAS: 68000 time: subq.w, bra.s */
 if(scroll!=0xffa8u){s3k_put16(R(CM_H_scroll_buffer),(uint16_t)(scroll-8u));return S3K_OK;}
 uint16_t delta=s3k_be16(R(CM_Events_bg+20));
    cpu_time(4,12,delta?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_AE58: moveq, move.w, beq.s */
    if(delta)cpu_time((delta&0x8000u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: bpl.s */
    if(delta&0x8000u)cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w */
    if(delta)cpu_time(16,16,10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_AE64: add.w, sub.w, bra.s */
 if(delta){int16_t step=(delta&0x8000u)?-8:8;s3k_put16(R(S3K_RAM_V_SCROLL_VALUE),(uint16_t)(s3k_be16(R(S3K_RAM_V_SCROLL_VALUE))+step));s3k_put16(R(CM_Events_bg+20),(uint16_t)(delta-step));return S3K_OK;}
 uint8_t p1=B(S3K_RAM_CTRL_1_PRESSED),p2=B(CM_Not_ghost_flag)?B(S3K_RAM_CTRL_2+1):0;
    cpu_time(12,4,12,B(CM_Not_ghost_flag)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_AE6E: move.b, moveq, tst.b, beq.s */
    if(B(CM_Not_ghost_flag))cpu_time(12);                                           /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(10,(p2&16u)?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_AE7E: btst, beq.s */
    if(p2&16u)cpu_time(16,16);                                                      /* TONGARA-EXTRAS: 68000 time: sf, st */
 if(p2&16u){B(S3K_RAM_DYNAMIC_OBJECTS+296u+47u)=0;B(CM_Events_bg+17)=255;}
    cpu_time(10,(p1&16u)?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_AE8C: btst, beq.s */
    if(p1&16u)cpu_time(16,16);                                                      /* TONGARA-EXTRAS: 68000 time: sf, st */
 if(p1&16u){B(S3K_RAM_RESERVED_3+47u)=0;B(CM_Events_bg+16)=255;}
 unsigned keys=p1|p2,zone=B(CM_Competition_menu_zone);if(zone>4)return S3K_BAD_STREAM;
    cpu_time(4,4,8,(keys&3u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_AE9A: or.b, move.b, andi.w, beq.s */
 if(keys&3u){
   cpu_time(8,8,(keys&1u)?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: lea, lsr.w, bcs.s */
   if(!(keys&1u))cpu_time(12,zone==4?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s (down) */
   if(!(keys&1u) && zone!=4)cpu_time(4,20);                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX (down) */
 if(keys&1u){
   cpu_time(8,zone?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: loc_AED2: tst.b, beq.s */
   if(zone)cpu_time(4,20);                                                          /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
 if(zone){TRY(s3k_play_sfx(m,0x5b,h->bus,h->bus_user));B(CM_Competition_menu_zone)=(uint8_t)--zone;
    cpu_time(12,zone?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: subq.b, beq.s */
    if(zone){                                                                       /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,zone==3?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if(zone!=3)cpu_time(16,10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, bra.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
 if(zone && zone!=3){s3k_put16(R(CM_Events_bg+20),0xffb8);return S3K_OK;}}}
  else if(zone!=4){TRY(s3k_play_sfx(m,0x5b,h->bus,h->bus_user));B(CM_Competition_menu_zone)=(uint8_t)++zone;
    cpu_time(12,12,zone==4?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, beq.s */
    if(zone!=4){                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,zone==1?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if(zone!=1)cpu_time(16,10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, bra.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
 if(zone!=4 && zone!=1){s3k_put16(R(CM_Events_bg+20),0x48);return S3K_OK;}}
 }
    cpu_time(8,(keys&0xe0u)?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_AEF2: andi.w, beq.w */
 if(!(keys&0xe0u))return S3K_OK;
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
 TRY(s3k_play_sfx(m,CM_sfx_Starpost,h->bus,h->bus_user));static const uint8_t order[]={14,15,17,16,18};
    cpu_time(4,12,22,16,18);                                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.b, clr.b, jsr sub_C104 */
 s3k_put16(R(S3K_RAM_ZONE_ACT),(uint16_t)(order[zone]<<8));s3k_competition_session_init(m);
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
 B(S3K_RAM_GAME_MODE)=S3K_MODE_LEVEL;*done=1;return S3K_OK;
}
S3kResult s3k_competition_stage_object(S3kGameHost*h,uint32_t code,uint32_t object){
 S3kMemory*m=h->vdp->memory;uint8_t*o=R(object);int settled=s3k_be16(R(CM_H_scroll_buffer))==0xffa8u && !s3k_be16(R(CM_Events_bg+20));
    int left=s3k_be16(R(CM_H_scroll_buffer))==0xffa8u;                              /* TONGARA-EXTRAS: 68000 time: the panels have slid in */
 if(code==CM_Obj_Competition_ZoneSelect){
    cpu_time(16,left?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if(left)cpu_time(12,settled?8:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(!settled)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
 if(!settled)return S3K_OK;
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b */
    cpu_mulu(0x48,4);                                                               /* TONGARA-EXTRAS: 68000 time: mulu.w */
    cpu_time(8,12,12,16,(s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))&8u)?8:10);        /* TONGARA-EXTRAS: 68000 time: addi.w, sub.w, move.w, btst, beq.s */
    cpu_time((s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))&8u)?12:16);                  /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite or rts */
 s3k_put16(o+20,(uint16_t)(B(CM_Competition_menu_zone)*0x48u+0xacu-s3k_be16(R(S3K_RAM_V_SCROLL_VALUE))));return (s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))&8u)?s3k_draw_sprite(m,object):S3K_OK;}
 if(code!=CM_loc_AF58)return S3K_UNMAPPED;

    cpu_time(16,left?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if(left)cpu_time(12,settled?8:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
 const uint8_t*p;uint32_t palette=CM_Pal_Competition3;
 if(settled){
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b */
    cpu_mulu(0x48,4);                                                               /* TONGARA-EXTRAS: 68000 time: mulu.w */
    cpu_time(8,12,12,12,4,12,20);                                                   /* TONGARA-EXTRAS: 68000 time: addi.w, sub.w, move.w, move.b, addq.b, move.b, jsr Draw_Sprite */
 unsigned zone=B(CM_Competition_menu_zone);s3k_put16(o+20,(uint16_t)(zone*0x48u+0xa8u-s3k_be16(R(S3K_RAM_V_SCROLL_VALUE))));o[34]=(uint8_t)(zone+6u);TRY(s3k_draw_sprite(m,object));
    cpu_time(4,12,16,12,8,10);                                                      /* TONGARA-EXTRAS: 68000 time: moveq, move.b, lsl.w, lea, adda.w, bra.s */
 palette=CM_Pal_Competition4+32u*zone;}
    if(!settled)cpu_time(12);                                                       /* TONGARA-EXTRAS: 68000 time: loc_AF9E: lea */
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: loc_AFA4: lea, moveq */
    for(unsigned i=0;i<8u;i++)cpu_time(20,i<7u?10:14);                              /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
 TRY(s3k_rom_slice(&m->rom,palette,32,&p));memcpy(R(S3K_RAM_NORMAL_PALETTE)+64,p,32);return S3K_OK;
}
static unsigned cs_offset(S3kMemory*m){unsigned zone=B(CM_Competition_menu_zone);
    cpu_time(4,12,4,zone?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: sub_AFB2: moveq, move.b, subq.w, bcc.s */
    if(!zone)cpu_time(4);                                                           /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(8,zone<=3u?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: loc_AFBE: cmpi.w, bls.s */
    if(zone>3u)cpu_time(4);                                                         /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
 return zone>3?2:zone?zone-1:0;}
/* TONGARA-EXTRAS: 68000 time: sub_C04C */
static S3kResult cs_blank_panel(S3kVdp*v,uint16_t address){
    cpu_time(4,12,4);                                                               /* TONGARA-EXTRAS: 68000 time: moveq, lea, moveq */
 for(unsigned row=0;row<8;row++){
    cpu_time(4,18,4,4,4,12,10,8,4,16);                                              /* TONGARA-EXTRAS: 68000 time: move.w, bsr.s sub_C068, swap, clr.w, swap, lsl.l, lsr.w, ori.w, swap, move.l to the VDP */
 TRY(cm_command(v,address));for(unsigned word=0;word<9;word++){
      if(!(word&1u))cpu_time(word<8u?12:8);                                         /* TONGARA-EXTRAS: 68000 time: move.l or move.w to the VDP */
 TRY(s3k_vdp_data_write(v,0));}
    cpu_time(16,8,8,row<7u?10:14);                                                  /* TONGARA-EXTRAS: 68000 time: rts, addi.w, andi.w, dbf */
 address=(uint16_t)((address+128u)&0xdfffu);}
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
 return S3K_OK;}
static S3kResult cs_panels(S3kVdp*v){S3kMemory*m=v->memory;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_B006: bsr.s sub_AFB2 */
 uint16_t address=(uint16_t)(0xc004u+((cs_offset(m)*0x48u+0x20u)<<4));
    cpu_mulu(0x48,4);                                                               /* TONGARA-EXTRAS: 68000 time: mulu.w */
    cpu_time(8,14,8,4,12,(B(S3K_RAM_GAME_MODE)&128u)?10:8);                         /* TONGARA-EXTRAS: 68000 time: addi.w, lsl.w, addi.w, move.w, tst.b, bmi.s */
    if(B(S3K_RAM_GAME_MODE)&128u)cpu_time(8,10);                                    /* TONGARA-EXTRAS: 68000 time: loc_B02E: addi.w, jmp sub_C04C */
 if(B(S3K_RAM_GAME_MODE)&128u)return cs_blank_panel(v,(uint16_t)(address+0x300u));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_C04C */
 TRY(cs_blank_panel(v,address));
    cpu_time(4,8,10);                                                               /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, jmp sub_C04C */
 return cs_blank_panel(v,(uint16_t)(address+0x600u));}
/* TONGARA-EXTRAS: 68000 time: the V-int hook loc_AFC8, which runs on into sub_B006 */
S3kResult s3k_competition_stage_vint(S3kVdp*v){S3kMemory*m=v->memory;
    cpu_time(24,12,12,12,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.l, lea, move.l, move.w to the VDP */
 s3k_put32(R(S3K_RAM_VINT_1E_HOOK),0xa85c);TRY(s3k_vdp_control_write(v,0x8f80));
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
 for(unsigned col=0;col<9;col++){
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_AFEA: moveq, move.l to the VDP */
 TRY(cm_command(v,0xc204u+2u*col));for(unsigned row=0;row<38;row++){
      if(!(row&1u))cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
 TRY(s3k_vdp_data_write(v,0x8000));
      if(row&1u)cpu_time(row<37u?10:14);                                            /* TONGARA-EXTRAS: 68000 time: dbf */
 }
    cpu_time(16,col<8u?10:14);                                                      /* TONGARA-EXTRAS: 68000 time: addi.l, dbf */
 }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
 TRY(s3k_vdp_control_write(v,0x8f02));return cs_panels(v);}
/* TONGARA-EXTRAS: 68000 time of LevResults_GetDecimalScore for a byte value, after its jsr */
static void cs_decimal_time(unsigned value){(void)value;                            /* TONGARA-EXTRAS: 68000 time */
    cpu_time(24,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: clr.l, lea, moveq */
 for(unsigned bit=0;bit<16u;bit++){                                                 /* TONGARA-EXTRAS: 68000 time */
     unsigned carry=(value>>bit)&1u;(void)carry;                                    /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,carry?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: loc_2DE5A: ror.w, bcs.s */
    if(!carry)cpu_time(8,10);                                                       /* TONGARA-EXTRAS: 68000 time: subq.w, bra.s */
    else cpu_time(8,8,18,18,18);                                                    /* TONGARA-EXTRAS: 68000 time: loc_2DE62: lea, addi.w, abcd, abcd, abcd */
    cpu_time(bit<15u?10:14);                                                        /* TONGARA-EXTRAS: 68000 time: loc_2DE70: dbf */
 }                                                                                  /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, rts */
}                                                                                   /* TONGARA-EXTRAS: 68000 time */
/* TONGARA-EXTRAS: 68000 time: sub_B036, which runs on into sub_B066 for the last stage */
/* TONGARA-EXTRAS: 68000 time of sub_B066 for a time (minutes, seconds and hundredths in its
 * low three bytes), drawn as eight digits through sub_B0A6, up to its jmp Plane_Map_To_VRAM */
static void cs_time_digits(uint32_t time){(void)time;                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,24,4);                                                               /* TONGARA-EXTRAS: 68000 time: sub_B066: moveq, lsl.l, moveq */
 for(unsigned i=0;i<3;i++){unsigned value=(time>>(16u-8u*i))&255u;(void)value;      /* TONGARA-EXTRAS: 68000 time */
    cpu_time(24,4,4,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_B06C: rol.l, moveq, move.b, jsr LevResults_GetDecimalScore */
    cs_decimal_time(value);                                                         /* TONGARA-EXTRAS: 68000 time: LevResults_GetDecimalScore */
    cpu_time(4,24,i<2u?10:14);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, lsl.l, dbf */
 }                                                                                  /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,12,4);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
 for(unsigned i=0;i<8;i++){unsigned value=(time>>(16u-8u*(i/3u)))&255u;             /* TONGARA-EXTRAS: 68000 time */
     int zero=(i%3u?value%10u:value/10u%10u)==0,digit=i!=2u && i!=5u;(void)zero;(void)digit; /* TONGARA-EXTRAS: 68000 time */
    if(i==1u)cpu_time(6);                                                           /* TONGARA-EXTRAS: 68000 time: st */
    if(!digit){                                                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,18);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, bsr.s sub_B0D4 */
    }else{                                                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(18,16,4,8,zero?8:10);                                              /* TONGARA-EXTRAS: 68000 time: bsr.s sub_B0C2, rol.l, move.w, andi.w, bne.s */
        if(zero)cpu_time(4,i?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(!i && zero)cpu_time(4,6);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, st */
    cpu_time(4,4,18,22,16);                                                         /* TONGARA-EXTRAS: 68000 time: sub_B0D4: add.w, add.w, move.w, move.w, rts */
 }                                                                                  /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(4,4,4,4,12,10,8,4,4,4,12);                                             /* TONGARA-EXTRAS: 68000 time: sub_B0A6: move.w, swap, clr.w, swap, lsl.l, lsr.w, ori.w, swap, moveq, moveq, jmp Plane_Map_To_VRAM */
}                                                                                   /* TONGARA-EXTRAS: 68000 time */
S3kResult s3k_competition_stage_best_times(S3kVdp*v){S3kMemory*m=v->memory;static const unsigned offsets[]={0,16,48,32,64};
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
 for(unsigned zone=0;zone<5;zone++){
    if(zone)cpu_time(8);                                                            /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    if(zone<4u)cpu_time(18);                                                        /* TONGARA-EXTRAS: 68000 time: bsr.s sub_B066 */
 uint8_t digits[8];const uint8_t*record=R(CM_Competition_saved_data+offsets[zone]);for(unsigned i=0;i<3;i++){unsigned value=record[i+1];
 uint32_t bcd=(value/100u<<8)|((value/10u%10u)<<4)|(value%10u);s3k_put32(R(CM__unkEF40_1),bcd);digits[i*3]=(uint8_t)((bcd>>4)&15u);digits[i*3+1]=(uint8_t)(bcd&15u);}digits[2]=10;digits[5]=11;if(!digits[0])digits[0]=12;
 for(unsigned i=0;i<8;i++){
 const uint8_t*p;TRY(s3k_rom_slice(&m->rom,CM_MapUnc_CompetitionNumbers+digits[i]*4u,4,&p));s3k_put16(R(CM_Plane_buffer)+2u*i,s3k_be16(p));s3k_put16(R(CM_Plane_buffer)+16u+2u*i,s3k_be16(p+2));}
    cs_time_digits(s3k_be32(record));                                               /* TONGARA-EXTRAS: 68000 time: sub_B066 */
 size_t used;uint32_t address=0xc2d2u+zone*0x480u;uint32_t command=((address&0x3fffu)<<16)|(address>>14)|0x40000000u;TRY(s3k_plane_map_to_vram(v,R(CM_Plane_buffer),32,command,7,1,&used));
 }return S3K_OK;}
static S3kResult cs_map(S3kVdp*v,uint32_t source,size_t offset,uint16_t base){S3kMemory*m=v->memory;const uint8_t*p;size_t used,bytes;TRY(s3k_rom_slice(&m->rom,source,m->rom.size-source,&p));return s3k_enigma(p,m->rom.size-source,base,m->ram+offset,0x8000u-offset,&used,&bytes);}
/* TONGARA-EXTRAS: 68000 time: Copy_Listed_Data_To_VRAM */
static S3kResult cs_copy_maps(S3kVdp*v){S3kMemory*m=v->memory;const uint8_t*p;TRY(s3k_rom_slice(&m->rom,CM_VRAMDatList_CompetitionLevelSelect,252,&p));unsigned count=s3k_be16(p);p+=2;
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
 for(unsigned i=0;i<=count;i++,p+=10){uint32_t source=s3k_be32(p),address=s3k_be16(p+4);unsigned width=s3k_be16(p+6),height=s3k_be16(p+8);const uint8_t*data;size_t capacity,used;
  if((source&0xffffffu)>=0xff0000u){data=R(source);capacity=65536u-(source&65535u);}else{capacity=m->rom.size-source;TRY(s3k_rom_slice(&m->rom,source,capacity,&data));}
   cpu_time(12,8,4,4,4,12,10,8,4,8,8,20);                                           /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, swap, clr.w, swap, lsl.l, lsr.w, ori.w, swap, move.w, move.w, jsr Plane_Map_To_VRAM */
  uint32_t command=((address&0x3fffu)<<16)|(address>>14)|0x40000000u;TRY(s3k_plane_map_to_vram(v,data,capacity,command,(uint16_t)width,(uint16_t)height,&used));
   cpu_time(i<count?10:14);                                                         /* TONGARA-EXTRAS: 68000 time: dbf */
 }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
 return S3K_OK;}
S3kResult s3k_competition_stage_select(S3kGameHost*h){
 if(!h || !h->vdp || !h->vdp->memory)return S3K_BAD_ARGUMENT;
 S3kMemory*m=h->vdp->memory;S3kVdp*v=h->vdp;int time_attack=(B(S3K_RAM_GAME_MODE)&128u)!=0;
 cpu_time(18);                                                                      /* TONGARA-EXTRAS: 68000 time: bsr.w Pal_FadeToBlack */
 TRY(s3k_pal_fade_out(m,S3K_FADE_TO_BLACK,s3k_game_wait_vsync,h));
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: move to sr */
 cpu_mask(1);                                                                       /* TONGARA-EXTRAS: interrupts masked */
 cpu_time(12,8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, andi.b, move.w to the VDP */
 TRY(s3k_vdp_control_write(v,(uint16_t)(s3k_be16(R(S3K_RAM_VDP_REG_1_COMMAND))&0xffbfu)));
 cpu_time(20);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr Clear_DisplayData */
 TRY(s3k_clear_display_data(v,h->bus,h->bus_user));
 static const uint16_t regs[]={0x8004,0x8230,0x8407,0x8700,0x8b00,0x8c89,0x9011};
 cpu_time(12);                                                                      /* TONGARA-EXTRAS: 68000 time: lea */
 for(unsigned i=0;i<7;i++){
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
 TRY(s3k_vdp_control_write(v,regs[i]));}
 cpu_time(18,12,8,28,12);                                                           /* TONGARA-EXTRAS: 68000 time: jsr sub_C02A, move.l, move.w, move.l to the VDP, lea */
 TRY(cm_command(v,0xc000));for(unsigned i=0;i<0x1000;i++){
    if(!(i&1u))cpu_time(12);                                                        /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
 TRY(s3k_vdp_data_write(v,0x8000));
    if(i&1u)cpu_time(i<0xfffu?10:14);                                               /* TONGARA-EXTRAS: 68000 time: dbf */
 }
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
 clear_time(1024u/4u);                                                              /* TONGARA-EXTRAS: 68000 time: clearRAM Sprite_table_input */
 clear_time(0x2000u/4u);                                                            /* TONGARA-EXTRAS: 68000 time: clearRAM Object_RAM */
 cpu_time(16,24,16,16,16,16,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: clr.w, move.l, clr.w, clr.w, clr.b, move.w, clr.w, clr.w */
 memset(R(S3K_RAM_SPRITE_INPUT),0,1024);memset(R(S3K_RAM_OBJECTS),0,0x2000);s3k_dma_queue_init(m);s3k_put16(R(S3K_RAM_LEVEL_FRAME_COUNTER),0);s3k_put16(R(S3K_RAM_COMPETITION),0);B(S3K_RAM_LEVEL_STARTED)=0;s3k_put16(R(CM_Events_bg+16),0xffff);s3k_put16(R(CM_Events_bg+18),0);s3k_put16(R(CM_Events_bg+20),0);
 cpu_time(12,12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, jsr Eni_Decomp */
 const uint8_t*p;size_t used,bytes;if(dcrsdk_wide_background_on(m))TRY(dcrsdk_wide_background_draw(v,0));else{TRY(s3k_rom_slice(&m->rom,CM_MapEni_S3MenuBG,m->rom.size-CM_MapEni_S3MenuBG,&p));TRY(s3k_enigma(p,m->rom.size-CM_MapEni_S3MenuBG,1,m->ram,0x8000,&used,&bytes));
 cpu_time(12,12,4,4,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, move.l, moveq, moveq, jsr Plane_Map_To_VRAM */
 TRY(s3k_plane_map_to_vram(v,m->ram,bytes,0x60000003,39,27,&used));}   /* TONGARA-EXTRAS: WIDESCREEN Origins background */
 cpu_time(12,12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, jsr Eni_Decomp */
 TRY(cs_map(v,CM_MapEni_CompetitionLevBorder,0,(uint16_t)(0x8000u|CM_ArtTile_Competition_LevSel)));
 cpu_time(12,12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, jsr Eni_Decomp */
 TRY(cs_map(v,CM_MapEni_CompetitionLevImage,0x1000,(uint16_t)(0xe000u|CM_ArtTile_Competition_LevSel)));
 cpu_time(12,12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, jsr Eni_Decomp */
 TRY(cs_map(v,CM_MapEni_CompetitionLevName,0x2000,(uint16_t)(0xa000u|CM_ArtTile_Competition_LevSel)));
 cpu_time(8,18);                                                                    /* TONGARA-EXTRAS: 68000 time: lea, jsr Copy_Listed_Data_To_VRAM */
 TRY(cs_copy_maps(v));
 cpu_time(18);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr sub_AFB2 */
 s3k_put16(R(S3K_RAM_V_SCROLL_VALUE),(uint16_t)(cs_offset(m)*0x48u));
 cpu_mulu(0x48,4);                                                                  /* TONGARA-EXTRAS: 68000 time: mulu.w */
 cpu_time(12,18);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w, jsr sub_B006 */
 TRY(cs_panels(v));
 cpu_time(18);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr sub_B036 */
 TRY(s3k_competition_stage_best_times(v));
 cpu_time(12,12,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, movea.w, jsr KosArt_To_VDP */
 size_t at=0;if(!dcrsdk_wide_background_on(m))TRY(cm_art(h,CM_ArtKos_S3MenuBG,32,&at));
 cpu_time(24,16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.b, jsr Wait_VSync */
 s3k_put32(R(S3K_RAM_VINT_1E_HOOK),0xa85c);TRY(cm_wait(h,0x1e));
 cpu_time(12,12,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, movea.w, jsr KosArt_To_VDP */
 at=0;TRY(cm_art(h,CM_ArtKos_CompetitionLevel,CM_ArtTile_Competition_LevSel*32u,&at));
 cpu_time(12,8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, movea.w, jsr KosArt_To_VDP */
 TRY(cm_art(h,CM_ArtKos_CompetitionPlayer,CM_ArtTile_Competition_CharSel*32u,&at));
 cpu_time(16,20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b, jsr Wait_VSync */
 TRY(cm_wait(h,0x1e));
 cpu_time(12,8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
 for(unsigned i=0;i<8u;i++)cpu_time(20,i<7u?10:14);                                 /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
 cpu_time(12,4);                                                                    /* TONGARA-EXTRAS: 68000 time: lea, moveq */
 for(unsigned i=0;i<24u;i++)cpu_time(20,i<23u?10:14);                               /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
 TRY(s3k_rom_slice(&m->rom,CM_Pal_CompetitionMenuBG,32,&p));memcpy(R(S3K_RAM_TARGET_PALETTE),p,32);if(dcrsdk_wide_background_on(m))dcrsdk_wide_background_colours(R(S3K_RAM_TARGET_PALETTE),1);TRY(s3k_rom_slice(&m->rom,CM_Pal_Competition2,0x60,&p));memcpy(R(S3K_RAM_TARGET_PALETTE)+32,p,0x60);
 cpu_time(8,8,12,time_attack?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: lea, lea, tst.b, bpl.s */
 if(time_attack)cpu_time(8);                                                        /* TONGARA-EXTRAS: 68000 time: lea */
 cpu_time(8);                                                                       /* TONGARA-EXTRAS: 68000 time: loc_AD2A: move.w */
 uint32_t objects=time_attack?CM_ObjDat_CompetitionTimeAttack:CM_ObjDat_CompetitionMatchRace;TRY(s3k_rom_slice(&m->rom,objects,time_attack?74:146,&p));unsigned count=s3k_be16(p);p+=2;for(unsigned i=0;i<=count;i++,p+=12){
    cpu_time(20,24,16,16,16,16,8,8,12,16,16,8,i<count?10:14);                       /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, move.w, move.w, move.w, move.w, addi.w, move.w, move.b, move.b, lea, dbf */
 uint8_t*o=R(S3K_RAM_OBJECTS+i*74u);s3k_put32(o,s3k_be32(p));s3k_put32(o+12,CM_Map_CompetitionSelect);s3k_put16(o+16,s3k_be16(p+4));s3k_put16(o+18,s3k_be16(p+4));s3k_put16(o+20,s3k_be16(p+6));s3k_put16(o+22,s3k_be16(p+6));s3k_put16(o+10,(uint16_t)(s3k_be16(p+8)+CM_ArtTile_Competition_LevSel+0x8000));o[34]=p[10];o[46]=p[11];}
 cpu_time(4,12);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq, move.b */
 cpu_mulu(0x55,4);                                                                  /* TONGARA-EXTRAS: 68000 time: mulu.w */
 cpu_time(8,12,12,time_attack?10:8);                                                /* TONGARA-EXTRAS: 68000 time: addi.b, move.b, tst.b, bmi.s */
 if(!time_attack){                                                                  /* TONGARA-EXTRAS: 68000 time */
     cpu_time(4,12);                                                                /* TONGARA-EXTRAS: 68000 time: moveq, move.b */
     cpu_mulu(0x55,4);                                                              /* TONGARA-EXTRAS: 68000 time: mulu.w */
     cpu_time(8,12);                                                                /* TONGARA-EXTRAS: 68000 time: addi.b, move.b */
 }                                                                                  /* TONGARA-EXTRAS: 68000 time */
 B(S3K_RAM_RESERVED_3+46)=(uint8_t)(B(CM_P1_character)*0x55u+0x40u);if(!time_attack)B(S3K_RAM_DYNAMIC_OBJECTS+296u+46u)=(uint8_t)(B(CM_P2_character)*0x55u+0x40u);
 cpu_time(20);                                                                      /* TONGARA-EXTRAS: 68000 time: loc_AD8A: jsr Init_SpriteTable */
 TRY(s3k_init_sprite_table(m));TRY(cm_sprites(h));
 cpu_time(18);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr sub_C0AE */
 s3k_competition_player_sort(m);TRY(cm_sprites(h));
 cpu_time(8,20,24,20,16);                                                           /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.l, addi.w, move.w */
 uint8_t*o=R(S3K_RAM_DYNAMIC_OBJECTS+666u);s3k_put32(o,CM_loc_AF58);s3k_put32(o+12,CM_Map_CompetitionSelect);s3k_put16(o+10,(uint16_t)(s3k_be16(o+10)+CM_ArtTile_Competition_LevSel+0xc000u));s3k_put16(o+16,0xb0);
 cpu_time(4,20);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_Music */
 TRY(s3k_play_music(m,CM_mus_CompetitionMenu,h->bus,h->bus_user));
 cpu_time(16,20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b, jsr Wait_VSync */
 TRY(cm_wait(h,0x1e));
 cpu_time(12,8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, ori.b, move.w to the VDP */
 TRY(s3k_vdp_control_write(v,(uint16_t)(s3k_be16(R(S3K_RAM_VDP_REG_1_COMMAND))|0x40)));
 cpu_time(20,16,18);                                                                /* TONGARA-EXTRAS: 68000 time: jsr Pal_FadeFromBlack, move.w, jsr Pal_FillBlack */
 s3k_put16(R(S3K_RAM_FADE_INFO),63);TRY(s3k_pal_fill_black(m));
 cpu_time(8);                                                                       /* TONGARA-EXTRAS: 68000 time: move.w */
 for(unsigned i=0;i<22;i++){
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w Wait_VSync */
 TRY(cm_wait(h,CM_FADE_VINT));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s Pal_FromBlack */
 TRY(s3k_pal_step(m,S3K_FADE_FROM_BLACK));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Process_Nem_Queue_Init */
 TRY(s3k_nem_queue_init(m));
    cpu_time(i<21?10:14);                                                           /* TONGARA-EXTRAS: 68000 time: dbf */
 }
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
 for(;;){
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_ADF2: move.b, jsr Wait_VSync */
 TRY(cm_wait(h,0x1e));
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: addq.w, jsr Process_Sprites */
 s3k_put16(R(S3K_RAM_LEVEL_FRAME_COUNTER),(uint16_t)(s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))+1u));TRY(s3k_process_sprites(m,cm_object,h));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_C0AE */
 s3k_competition_player_sort(m);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Render_Sprites */
 TRY(s3k_render_sprite_queue(m));int done;TRY(s3k_competition_stage_control(h,&done));if(done)return S3K_OK;}
}

/* Competition_Results: original ROM-backed score panels and menu handoff. */
static S3kResult cr_plane(S3kVdp*v,const uint8_t*data,size_t bytes,uint16_t address,uint16_t width,uint16_t height){size_t used;uint32_t command=((uint32_t)(address&0x3fffu)<<16)|(address>>14)|0x40000000u;return s3k_plane_map_to_vram(v,data,bytes,command,width,height,&used);}
static S3kResult cr_time(S3kVdp*v,uint32_t time,uint16_t address){S3kMemory*m=v->memory;
    cs_time_digits(time);                                                           /* TONGARA-EXTRAS: 68000 time: sub_B066 */
 uint8_t digits[8];for(unsigned i=0;i<3;i++){unsigned value=(time>>(16u-8u*i))&255u;uint32_t bcd=(value/100u<<8)|(value/10u%10u<<4)|(value%10u);s3k_put32(R(CM__unkEF40_1),bcd);digits[3*i]=(uint8_t)((bcd>>4)&15);digits[3*i+1]=(uint8_t)(bcd&15);}digits[2]=10;digits[5]=11;if(!digits[0])digits[0]=12;for(unsigned i=0;i<8;i++){const uint8_t*p;TRY(s3k_rom_slice(&m->rom,CM_MapUnc_CompetitionNumbers+4u*digits[i],4,&p));s3k_put16(R(CM_Plane_buffer)+2u*i,s3k_be16(p));s3k_put16(R(CM_Plane_buffer)+16u+2u*i,s3k_be16(p+2));}return cr_plane(v,R(CM_Plane_buffer),32,address,7,1);}
/* TONGARA-EXTRAS: 68000 time: sub_BA04 */
static S3kResult cr_scores(S3kVdp*v){S3kMemory*m=v->memory;for(unsigned player=0;player<2;player++){
    if(!player)cpu_time(12);                                                        /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(8,18,4);                                                               /* TONGARA-EXTRAS: 68000 time: move.w, jsr sub_BAEE, moveq */
 for(unsigned stage=0;stage<5;stage++){
  cpu_time(8,12,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_BAF0: move.w, move.l, jsr sub_B066 */
 TRY(cr_time(v,s3k_be32(R(0xff7800u+20u*player+4u*stage)),(uint16_t)((player?0xc7da:0xc15a)+stage*256u)));
  cpu_time(8,8,stage<4u?10:14);                                                     /* TONGARA-EXTRAS: 68000 time: addi.w, move.w, dbf */
 }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
 }
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr sub_BB04 */
 uint32_t a,b;TRY(s3k_competition_results_total(m,0xff7800,&a));
    cpu_time(8,16,12,18);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.w, jsr sub_B066 */
 s3k_put32(R(0xffffee98u),a);s3k_put16(R(0xffffeea0u),0xc65a);TRY(cr_time(v,a,0xc65a));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_BB04 */
 TRY(s3k_competition_results_total(m,0xff7814,&b));
    cpu_time(8,18,b>a?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, cmp.l, bhi.s */
    if(b<=a)cpu_time(b!=a?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(b==a)cpu_time(16,10);                                                        /* TONGARA-EXTRAS: 68000 time: clr.w, bra.s */
    if(b<a)cpu_time(16,12);                                                         /* TONGARA-EXTRAS: 68000 time: loc_BA4A: move.l, move.w */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_BA52: jsr sub_B066 */
 if(b>a){/* P1 has the lower total; preserve its blink panel. */}else if(b==a)s3k_put16(R(0xffffeea0u),0);else{s3k_put32(R(0xffffee98u),b);s3k_put16(R(0xffffeea0u),0xccda);}TRY(cr_time(v,b,0xccda));
    cpu_time(16,12,12,4);                                                           /* TONGARA-EXTRAS: 68000 time: clr.w, lea, move.l, moveq */
 s3k_put16(R(0xffffeea2u),0);
 for(unsigned stage=0;stage<5;stage++){uint32_t p1=s3k_be32(R(0xff7800u+stage*4u)),p2=s3k_be32(R(0xff7814u+stage*4u));
  cpu_time(12,12,16,12,18,p1==p2?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_BA68: lea, lea, addq.b, move.l, cmp.l, beq.s */
  if(p1!=p2)cpu_time(p1<p2?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: bcs.s */
  if(p1>p2)cpu_time(6,16,16,10);                                                    /* TONGARA-EXTRAS: 68000 time: exg, subq.b, addq.b, bra.s */
  if(p1==p2)cpu_time(12,4,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_BA8E: lea, movea.l, subq.b */
  cpu_time(4,4,4,20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_BA9A: move.l, moveq, moveq, jsr Plane_Map_To_VRAM */
 uint32_t map1=p1<p2?0x20af08u:p1>p2?0x20af10u:0x20af18u,map2=p1<p2?0x20af10u:p1>p2?0x20af08u:0x20af18u;if(p1<p2)B(0xffffeea2u)++;if(p1>p2)B(0xffffeea3u)++;const uint8_t*p;TRY(s3k_rom_slice(&m->rom,map1,8,&p));TRY(cr_plane(v,p,8,(uint16_t)(0xc148u+stage*256u),1,1));
  cpu_time(4,4,16,4,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: movea.l, move.l, addi.l, moveq, moveq, jsr Plane_Map_To_VRAM */
 TRY(s3k_rom_slice(&m->rom,map2,8,&p));TRY(cr_plane(v,p,8,(uint16_t)(0xc7c8u+stage*256u),1,1));
  cpu_time(16,stage<4u?10:14);                                                      /* TONGARA-EXTRAS: 68000 time: addi.l, dbf */
 }
 uint16_t best=s3k_be16(R(0xffffeea0u));
    cpu_time(12,best?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if(best)cpu_time(16,18);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, jsr sub_B066 */
 if(best){TRY(cr_time(v,s3k_be32(R(0xffffee98u)),best));
  cpu_time(8,8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
 for(unsigned i=0;i<16;i++){
  cpu_time(8,8,8,8,i<15u?10:14);                                                    /* TONGARA-EXTRAS: 68000 time: loc_BADC: move.w, andi.w, ori.w, move.w, dbf */
 s3k_put16(R(CM_Plane_buffer)+32u+2u*i,(uint16_t)((s3k_be16(R(CM_Plane_buffer)+2u*i)&0x9fffu)|0x6000u));}}
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_BAEC: rts */
 return S3K_OK;}
/* TONGARA-EXTRAS: 68000 time: the level name in TimeAttack_Records, then sub_BEB2 */
static S3kResult cr_records(S3kVdp*v){S3kMemory*m=v->memory;
    cpu_time(4,12,8,10,8,18,12,4,4,20);                                             /* TONGARA-EXTRAS: 68000 time: moveq, move.b, subi.w, lsl.w, lea, movea.l, move.l, moveq, moveq, jsr Plane_Map_To_VRAM */
 unsigned zone=(uint16_t)((uint16_t)B(S3K_RAM_CURRENT_ZONE)-14u);const uint8_t*p;TRY(s3k_rom_slice(&m->rom,0xbff2u+zone*4u,4,&p));uint32_t name=s3k_be32(p);TRY(s3k_rom_slice(&m->rom,name,52,&p));TRY(cr_plane(v,p,52,0xc826,12,1));
    cpu_time(18,12,8,4,18);                                                         /* TONGARA-EXTRAS: 68000 time: jsr sub_BEB2, lea, move.w, moveq, jsr loc_BAF0 */
 for(unsigned lap=0;lap<6;lap++){
  cpu_time(8,12,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_BAF0: move.w, move.l, jsr sub_B066 */
 TRY(cr_time(v,s3k_be32(R(0xff7828u+4u*lap)),(uint16_t)(0xc15au+256u*lap)));
  cpu_time(8,8,lap<5u?10:14);                                                       /* TONGARA-EXTRAS: 68000 time: addi.w, move.w, dbf */
 }
    cpu_time(16,4,12,8,14,8,8,8);                                                   /* TONGARA-EXTRAS: 68000 time: rts, moveq, move.b, subi.w, lsl.w, lea, adda.w, move.w */
 for(unsigned rank=0;rank<3;rank++){
  if(rank)cpu_time(8);                                                              /* TONGARA-EXTRAS: 68000 time: addi.w */
  cpu_time(12,18);                                                                  /* TONGARA-EXTRAS: 68000 time: move.l, jsr sub_B066 */
 TRY(cr_time(v,s3k_be32(R(CM_Competition_saved_data+16u*zone+4u*rank)),(uint16_t)(0xc95au+384u*rank)));}
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: clr.w, rts */
 s3k_put16(R(0xffffeea0u),0);return S3K_OK;}
#if S3K_TONGARA_EXTRAS
static S3kResult cr_nem(S3kVdp*v,uint32_t source,unsigned tile){const uint8_t*p;uint8_t data[32768];size_t used,bytes; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(28,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.l to the VDP, lea, jsr Nem_Decomp */
 TRY(s3k_rom_slice(&v->memory->rom,source,v->memory->rom.size-source,&p));          /* TONGARA-EXTRAS: 68000 time */
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_NEMESIS_CODE_TABLE
 TRY(s3k_nemesis_shared(v->memory,p,v->memory->rom.size-source,data,sizeof data,&used,&bytes));   /* TONGARA-EXTRAS: the code table in Nem_code_table, as Nem_Decomp builds it */
#else
 TRY(s3k_nemesis(p,v->memory->rom.size-source,data,sizeof data,&used,&bytes));      /* TONGARA-EXTRAS: 68000 time */
#endif
 TRY(cm_command(v,tile*32u));                                                       /* TONGARA-EXTRAS: 68000 time */
    cpu_nemesis_rows(1);for(size_t i=0;i<bytes;i+=2)TRY(s3k_vdp_data_write(v,s3k_be16(data+i)));cpu_nemesis_rows(0);   /* TONGARA-EXTRAS: written row by row on the console */
    return S3K_OK;}                                                                 /* TONGARA-EXTRAS: 68000 time */
#else
static S3kResult cr_nem(S3kVdp*v,uint32_t source,unsigned tile){const uint8_t*p;uint8_t data[32768];size_t used,bytes;TRY(s3k_rom_slice(&v->memory->rom,source,v->memory->rom.size-source,&p));TRY(s3k_nemesis(p,v->memory->rom.size-source,data,sizeof data,&used,&bytes));TRY(cm_command(v,tile*32u));for(size_t i=0;i<bytes;i+=2)TRY(s3k_vdp_data_write(v,s3k_be16(data+i)));return S3K_OK;}
#endif
static S3kResult cr_icons(S3kVdp*v){S3kMemory*m=v->memory;const uint8_t*p;size_t used,bytes,at=32;
    cpu_time(12,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Kos_Decomp */
 TRY(s3k_rom_slice(&m->rom,0x15bac0,m->rom.size-0x15bac0,&p));TRY(s3k_kosinski(p,m->rom.size-0x15bac0,m->ram+at,32768u-at,&used,&bytes));at+=bytes;
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Kos_Decomp */
 TRY(s3k_rom_slice(&m->rom,0x15c130,m->rom.size-0x15c130,&p));TRY(s3k_kosinski(p,m->rom.size-0x15c130,m->ram+at,32768u-at,&used,&bytes));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move to sr */
    cpu_mask(1);                                                                    /* TONGARA-EXTRAS: interrupts masked */
    cpu_time(28);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
 TRY(cm_command(v,0x572u*32u));
    cpu_time(12,12,8);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w */
 for(unsigned i=0;i<27u*32u;i+=2){
  if(!(i&2u))cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_BDAA: move.l to the VDP */
 TRY(s3k_vdp_data_write(v,s3k_be16(m->ram+0xf60u+i)));
  if(i&2u)cpu_time(i+2u<27u*32u?10:14);                                             /* TONGARA-EXTRAS: 68000 time: dbf */
 }return S3K_OK;}
static S3kResult cr_screen(S3kGameHost*h,int records){
 if(!h||!h->vdp||!h->vdp->memory)return S3K_BAD_ARGUMENT;
 S3kVdp*v=h->vdp;S3kMemory*m=v->memory;
 cpu_time(20);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr Pal_FadeToBlack */
 TRY(s3k_pal_fade_out(m,S3K_FADE_TO_BLACK,s3k_game_wait_vsync,h));
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: move to sr */
 cpu_mask(1);                                                                       /* TONGARA-EXTRAS: interrupts masked */
 cpu_time(12,8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, andi.b, move.w to the VDP */
 TRY(s3k_vdp_control_write(v,(uint16_t)(s3k_be16(R(S3K_RAM_VDP_REG_1_COMMAND))&0xffbfu)));
 cpu_time(20);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr Clear_DisplayData */
 TRY(s3k_clear_display_data(v,h->bus,h->bus_user));
 static const uint16_t regs[]={0x8004,0x8230,0x8407,0x8700,0x8b00,0x8c89,0x9011};
 cpu_time(12);                                                                      /* TONGARA-EXTRAS: 68000 time: lea */
 for(unsigned i=0;i<7;i++){
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
 TRY(s3k_vdp_control_write(v,regs[i]));}
 cpu_time(18,12,8,28,12);                                                           /* TONGARA-EXTRAS: 68000 time: jsr sub_C02A, move.l, move.w, move.l to the VDP, lea */
 TRY(cm_command(v,0xc000));for(unsigned i=0;i<0x1000;i++){
    if(!(i&1u))cpu_time(12);                                                        /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
 TRY(s3k_vdp_data_write(v,0x8000));
    if(i&1u)cpu_time(i<0xfffu?10:14);                                               /* TONGARA-EXTRAS: 68000 time: dbf */
 }
 cpu_time(16,8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: rts, move.w, jsr sub_C04C */
 TRY(cs_blank_panel(v,0xc1aa));
 if(!records)cpu_time(8,18);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, jsr sub_C04C */
 if(!records)TRY(cs_blank_panel(v,0xc82a));
 clear_time(1024u/4u);                                                              /* TONGARA-EXTRAS: 68000 time: clearRAM Sprite_table_input */
 clear_time(0x2000u/4u);                                                            /* TONGARA-EXTRAS: 68000 time: clearRAM Object_RAM */
 cpu_time(16,24,16,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: clr.w, move.l, clr.w, clr.w, clr.b, move.w */
 if(records)cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: move.w */
 memset(R(S3K_RAM_SPRITE_INPUT),0,1024);memset(R(S3K_RAM_OBJECTS),0,0x2000);s3k_dma_queue_init(m);s3k_put16(R(S3K_RAM_LEVEL_FRAME_COUNTER),0);s3k_put16(R(S3K_RAM_COMPETITION),0);B(S3K_RAM_LEVEL_STARTED)=0;s3k_put16(R(CM_Events_bg+22),30);if(records)s3k_put16(R(CM_H_scroll_buffer),0xff78);
 cpu_time(12,12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, jsr Eni_Decomp */
 TRY(cs_map(v,CM_MapEni_S3MenuBG,0,1));if(dcrsdk_wide_background_on(m))TRY(dcrsdk_wide_background_draw(v,0));   /* TONGARA-EXTRAS: WIDESCREEN */
 if(!records)cpu_time(12,12,8,20);                                                  /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, jsr Eni_Decomp */
 if(!records)TRY(cs_map(v,0x20ae62,0x1000,0xa34a));
 const uint8_t*p;TRY(s3k_rom_slice(&m->rom,records?0xbf96:0xbbac,92,&p));unsigned count=s3k_be16(p);p+=2;
 cpu_time(8,18,8);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, jsr Copy_Listed_Data_To_VRAM, move.w */
 for(unsigned i=0;i<=count;i++,p+=10){uint32_t source=s3k_be32(p);uint16_t address=s3k_be16(p+4);const uint8_t*data;size_t capacity;if((source&0xffffffu)>=0xff0000u){data=R(source);capacity=65536u-(source&65535u);}else{capacity=m->rom.size-source;TRY(s3k_rom_slice(&m->rom,source,capacity,&data));}
   cpu_time(12,8,4,4,4,12,10,8,4,8,8,20);                                           /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, swap, clr.w, swap, lsl.l, lsr.w, ori.w, swap, move.w, move.w, jsr Plane_Map_To_VRAM */
 if((source&0xffffffu)==0xff0000u&&dcrsdk_wide_background_on(m)){continue;}
  TRY(cr_plane(v,data,capacity,address,s3k_be16(p+6),s3k_be16(p+8)));
   cpu_time(i<count?10:14);                                                         /* TONGARA-EXTRAS: 68000 time: dbf */
 }
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
 if(records){TRY(cr_records(v));TRY(cr_nem(v,0x5d788,0x58d));TRY(cr_nem(v,0x38d3e0,0x5a1));}else{
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: jsr sub_BA04 */
 TRY(cr_scores(v));}
 cpu_time(12,12,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, movea.w, jsr KosArt_To_VDP */
 size_t at=0;if(!dcrsdk_wide_background_on(m))TRY(cm_art(h,CM_ArtKos_S3MenuBG,32,&at));
 cpu_time(24,16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.b, jsr Wait_VSync */
 s3k_put32(R(S3K_RAM_VINT_1E_HOOK),0xa85c);TRY(cm_wait(h,0x1e));
 cpu_time(12,12,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, movea.w, jsr KosArt_To_VDP */
 at=0;TRY(cm_art(h,CM_ArtKos_CompetitionLevel,CM_ArtTile_Competition_LevSel*32u,&at));
 cpu_time(12,8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, movea.w, jsr KosArt_To_VDP */
 TRY(cm_art(h,0x3a16be,0x34a*32u,&at));
 cpu_time(12,8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, movea.w, jsr KosArt_To_VDP */
 TRY(cm_art(h,CM_ArtKos_CompetitionPlayer,CM_ArtTile_Competition_CharSel*32u,&at));
 cpu_time(16,20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b, jsr Wait_VSync */
 TRY(cm_wait(h,0x1e));if(records)TRY(cr_icons(v));
 cpu_time(12,8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
 for(unsigned i=0;i<8u;i++)cpu_time(20,i<7u?10:14);                                 /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
 cpu_time(12,4);                                                                    /* TONGARA-EXTRAS: 68000 time: lea, moveq */
 for(unsigned i=0;i<16u;i++)cpu_time(20,i<15u?10:14);                               /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
 cpu_time(12,4);                                                                    /* TONGARA-EXTRAS: 68000 time: lea, moveq */
 for(unsigned i=0;i<8u;i++)cpu_time(20,i<7u?10:14);                                 /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
 TRY(s3k_rom_slice(&m->rom,CM_Pal_CompetitionMenuBG,32,&p));memcpy(R(S3K_RAM_TARGET_PALETTE),p,32);if(dcrsdk_wide_background_on(m))dcrsdk_wide_background_colours(R(S3K_RAM_TARGET_PALETTE),1);TRY(s3k_rom_slice(&m->rom,CM_Pal_Competition2,64,&p));memcpy(R(S3K_RAM_TARGET_PALETTE)+32,p,64);TRY(s3k_rom_slice(&m->rom,records?0x20b26c:0x20ad84,32,&p));memcpy(R(S3K_RAM_TARGET_PALETTE)+96,p,32);
 cpu_time(8,8,8);                                                                   /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w */
 TRY(s3k_rom_slice(&m->rom,records?0xbf58:0xbb4a,records?62:98,&p));count=s3k_be16(p);p+=2;for(unsigned i=0;i<=count;i++,p+=12){
    cpu_time(20,24,16,16,16,16,8,8,12,16,16,8,i<count?10:14);                       /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, move.w, move.w, move.w, move.w, addi.w, move.w, move.b, move.b, lea, dbf */
 uint8_t*o=R(S3K_RAM_OBJECTS+74u*i);s3k_put32(o,s3k_be32(p));s3k_put32(o+12,CM_Map_CompetitionSelect);s3k_put16(o+16,s3k_be16(p+4));s3k_put16(o+18,s3k_be16(p+4));s3k_put16(o+20,s3k_be16(p+6));s3k_put16(o+22,s3k_be16(p+6));s3k_put16(o+10,(uint16_t)(s3k_be16(p+8)+CM_ArtTile_Competition_LevSel+0x8000u));o[34]=p[10];o[46]=p[11];}
 cpu_time(20);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr Init_SpriteTable */
 TRY(s3k_init_sprite_table(m));TRY(cm_sprites(h));
 cpu_time(4,20);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_Music */
 TRY(s3k_play_music(m,0x28,h->bus,h->bus_user));
 cpu_time(16,20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b, jsr Wait_VSync */
 TRY(cm_wait(h,0x1e));
 cpu_time(12,8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, ori.b, move.w to the VDP */
 TRY(s3k_vdp_control_write(v,(uint16_t)(s3k_be16(R(S3K_RAM_VDP_REG_1_COMMAND))|0x40)));
 cpu_time(20,16,18);                                                                /* TONGARA-EXTRAS: 68000 time: jsr Pal_FadeFromBlack, move.w, jsr Pal_FillBlack */
 s3k_put16(R(S3K_RAM_FADE_INFO),63);TRY(s3k_pal_fill_black(m));
 cpu_time(8);                                                                       /* TONGARA-EXTRAS: 68000 time: move.w */
 for(unsigned i=0;i<22;i++){
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w Wait_VSync */
 TRY(cm_wait(h,CM_FADE_VINT));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s Pal_FromBlack */
 TRY(s3k_pal_step(m,S3K_FADE_FROM_BLACK));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Process_Nem_Queue_Init */
 TRY(s3k_nem_queue_init(m));
    cpu_time(i<21?10:14);                                                           /* TONGARA-EXTRAS: 68000 time: dbf */
 }
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
 for(;;){
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, jsr Wait_VSync */
 TRY(cm_wait(h,0x1e));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: addq.w */
 s3k_put16(R(S3K_RAM_LEVEL_FRAME_COUNTER),(uint16_t)(s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))+1u));uint16_t best=s3k_be16(R(0xffffeea0u));
    cpu_time(12,best?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if(best){                                                                       /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,(s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))&8u)?10:8);            /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if(s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))&8u)cpu_time(16,18);             /* TONGARA-EXTRAS: 68000 time: move.l, jsr sub_B066 */
        else cpu_time(8,18,4,4,4,4,12,10,8,4,4,4,12);                               /* TONGARA-EXTRAS: 68000 time: lea, jsr sub_B0A6, move.w, swap, clr.w, swap, lsl.l, lsr.w, ori.w, swap, moveq, moveq, jmp Plane_Map_To_VRAM */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
 if(best){if(s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))&8u)TRY(cr_time(v,s3k_be32(R(0xffffee98u)),best));else TRY(cr_plane(v,R(CM_Plane_buffer)+32,32,best,7,1));
  if(!(s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))&8u))cpu_time(10);                   /* TONGARA-EXTRAS: 68000 time: bra.s */
 }int done;TRY(records?s3k_competition_records_control(m,&done):s3k_competition_results_control(m,&done));if(done)return S3K_OK;TRY(cm_sprites(h));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w or bra.s */
 }
}

S3kResult s3k_competition_results_times(S3kVdp*v){if(!v||!v->memory)return S3K_BAD_ARGUMENT;return cr_scores(v);}
S3kResult s3k_competition_draw_time(S3kVdp*v,uint32_t time,uint16_t address){if(!v||!v->memory)return S3K_BAD_ARGUMENT;return cr_time(v,time,address);}
S3kResult s3k_competition_results(S3kGameHost*h){return cr_screen(h,0);}
S3kResult s3k_competition_records(S3kGameHost*h){return cr_screen(h,1);}

