/* Ending level ($D01) events, staff credits and the SSZ2 ending screen states (group "ea").  See include/s3k_ending_ea.h for
   the covered sonic3k.asm ranges.  68k data registers are typed locals sized by the opcode suffix; a3 is draw->layout; every
   condition-code branch is evaluated explicitly.  Palettes, deformation arrays, PLC lists, credit texts and their tables are
   read from the supplied ROM; nothing from the ROM is stored here.  FixBugs=0 behaviour is kept. */
#include "s3k_ending_ea.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#if S3K_TONGARA_EXTRAS
#include "s3k_ending_ee.h"                                                          /* TONGARA-EXTRAS: the level select's CREDITS */
#endif
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t gw(S3kMemory *m,uint32_t a){return s3k_be16(RAM(m,a));}
static void pw(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
static uint32_t gl(S3kMemory *m,uint32_t a){return s3k_be32(RAM(m,a));}
static void pl(S3kMemory *m,uint32_t a,uint32_t v){s3k_put32(RAM(m,a),v);}
static uint8_t gb(S3kMemory *m,uint32_t a){return *RAM(m,a);}
static void pb(S3kMemory *m,uint32_t a,uint8_t v){*RAM(m,a)=v;}
static void addw(S3kMemory *m,uint32_t a,uint16_t n){pw(m,a,(uint16_t)(gw(m,a)+n));}
static uint32_t sx(uint16_t v){return (uint32_t)(int32_t)(int16_t)v;}              /* movea.w / adda.w sign extension */
/* byte store through a movea.w pointer: a store below $FF0000 would hit the read-only cartridge and is dropped */
static void store_byte(S3kMemory *m,uint32_t a,uint8_t v){if((a&0xffffffu)>=0xff0000u)pb(m,a,v);}
/* bus reads (ROM or RAM) */
static S3kResult rd16(S3kMemory *m,uint32_t a,uint16_t *v){
    uint8_t h,l;TRY(s3k_read8(m,a,&h));TRY(s3k_read8(m,a+1u,&l));*v=(uint16_t)((h<<8)|l);return S3K_OK;
}
static S3kResult rd32(S3kMemory *m,uint32_t a,uint32_t *v){
    uint16_t h,l;TRY(rd16(m,a,&h));TRY(rd16(m,a+2u,&l));*v=((uint32_t)h<<16)|l;return S3K_OK;
}
/* move.l (a1)+,(a2)+ / dbf: copy bytes ROM->RAM */
static S3kResult copy_rom(S3kMemory *m,uint32_t src,uint32_t dst,unsigned bytes){
    const uint8_t *p;TRY(s3k_rom_slice(&m->rom,src,bytes,&p));
    for(unsigned i=0;i<bytes;i++)pb(m,dst+i,p[i]);
    return S3K_OK;
}
/* clearRAM addr,length */
static void clear_ram(S3kMemory *m,uint32_t a,uint32_t length){for(uint32_t i=0;i<length;i++)pb(m,a+i,0);}
/* TONGARA-EXTRAS: 68000 time: clearRAM over length bytes, a long at a time */
static void clear_ram_time(uint32_t length){                                        /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,4,8);                                                                /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.w */
    for(uint32_t i=0;i<length/4u;i++)cpu_time(12,i+1u<length/4u?10:14);             /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
}                                                                                   /* TONGARA-EXTRAS: 68000 time */
static S3kResult allocate(S3kMemory *m,uint32_t code){
    uint32_t a1;uint16_t counter;int found;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    TRY(s3k_allocate_object(m,&a1,&counter,&found));                                 /* jsr AllocateObject / bne.s skip */
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found)cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l */
    if(found)pl(m,a1,code);
    return S3K_OK;
}
/* vdpComm(d2.w,VRAM,WRITE) as built by swap/clr.w/swap/lsl.l #2/lsr.w #2/ori.w #$4000/swap */
static uint32_t vram_write_command(uint16_t address){
    uint32_t d2=address;d2<<=2;
    d2=(d2&0xffff0000u)|(((d2&0xffffu)>>2)|0x4000u);
    return (d2<<16)|(d2>>16);
}
static S3kResult control_long(S3kVdp *v,uint32_t value){
    TRY(s3k_vdp_control_write(v,(uint16_t)(value>>16)));return s3k_vdp_control_write(v,(uint16_t)value);
}

/* ======================================================================================================================
   Ending level events
   ====================================================================================================================== */

/* loc_5B120 (sub_5B116 / sub_5B11C): sky palette Pal_5B16E then Pal_SSZ2+$20 into Target_palette_line_2 and a6 */
static S3kResult sky_palette(S3kMemory *m,uint32_t a6){
    uint32_t a5=EA_TARGET_PALETTE_LINE_2;
    cpu_time(8,8,4);                                                                /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    for(unsigned i=0;i<0x20u;i+=4)cpu_time(20,20,i==0x1cu?14:10);                   /* TONGARA-EXTRAS: 68000 time: move.l, move.l, dbf */
    cpu_time(12,4);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    for(unsigned i=0;i<0x20u;i+=4)cpu_time(20,20,i==0x1cu?14:10);                   /* TONGARA-EXTRAS: 68000 time: move.l, move.l, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    const uint8_t *p;TRY(s3k_rom_slice(&m->rom,EA_PAL_5B16E,0x20,&p));
    for(unsigned i=0;i<0x20u;i+=4){uint32_t n=s3k_be32(p+i);pl(m,a5,n);a5+=4;pl(m,a6,n);a6+=4;}   /* loc_5B12A */
    TRY(s3k_rom_slice(&m->rom,EA_PAL_SSZ2+0x20u,0x20,&p));
    for(unsigned i=0;i<0x20u;i+=4){uint32_t n=s3k_be32(p+i);pl(m,a5,n);a5+=4;pl(m,a6,n);a6+=4;}   /* loc_5B13A */
    return S3K_OK;
}

/* Ending_ScreenInit ($5AAA2) */
S3kResult s3k_ending_ea_screen_init(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t x,y;
#if S3K_TONGARA_EXTRAS && DCRSDK_CREDITS_SCREEN
    dcrsdk_completion_ending(m,dcrsdk_level_select_started());   /* TONGARA-EXTRAS: all 14 Emeralds: the screen after the ending is due */
#endif
#if S3K_TONGARA_EXTRAS
    TRY(dcrsdk_level_select_ending_art(v));                                          /* TONGARA-EXTRAS: the Master Emerald's art, as The Doomsday leaves it */
#endif
    TRY(allocate(m,EA_OBJ_5D86A));                                                   /* move.l #Obj_5D86A,(a1) */
    cpu_time(16,16,16,12,16,16,16,16,24,24,16,18,8);                                /* TONGARA-EXTRAS: 68000 time: st, st, move.b, move.l, move.l x4, clr.l, clr.l, move.w, jsr sub_5B11C, lea */
    pb(m,EA_ENDING_RUNNING_FLAG,0xff);pb(m,EA_SCROLL_LOCK,0xff);                     /* loc_5AAB0 */
    pb(m,EA_PLAYER_1+EA_OBJECT_CONTROL,3);
    pl(m,EA_CAMERA_X_POS,0x2000000u);pl(m,EA_CAMERA_X_POS_COPY,0x2000000u);
    pl(m,EA_CAMERA_Y_POS,0x2000000u);pl(m,EA_CAMERA_Y_POS_COPY,0x2000000u);
    pl(m,EA_UNKEE98,0);pl(m,EA_UNKEE9C,0);
    pw(m,EA_EVENTS_BG+2u,0x2b4);
    TRY(sky_palette(m,EA_TARGET_PALETTE_LINE_2));                                    /* jsr sub_5B11C */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionActual */
    TRY(s3k_reset_tile_position_actual(m,&x,&y));                                    /* d1 = Camera_X_pos_copy, d0 = rounded y */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);
}

/* sub_5AEEA: camera copy from the scene offsets */
static void scene_camera(S3kMemory *m){
    cpu_time(12,12,8,12,12,12,12,16);                                               /* TONGARA-EXTRAS: 68000 time: sub_5AEEA: move.w, sub.w, addi.w, move.w, move.w, sub.w, move.w, rts */
    pw(m,EA_CAMERA_X_POS_COPY,(uint16_t)(gw(m,EA_UNKEE98)-gw(m,EA_EVENTS_BG)+0x140u));
    pw(m,EA_CAMERA_Y_POS_COPY,(uint16_t)(gw(m,EA_UNKEE9C)-gw(m,EA_EVENTS_BG+2u)));
}
/* reset + Draw_delayed setup shared by loc_5AC70 / loc_5AE0A (d0 from Reset_TileOffsetPositionActual) */
static S3kResult delayed_from_reset(S3kMemory *m){
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionActual */
    uint16_t x,y;TRY(s3k_reset_tile_position_actual(m,&x,&y));
    cpu_time(8,12,12,16,16);                                                        /* TONGARA-EXTRAS: 68000 time: addi.w, and.w, move.w, move.w, addq.w */
    pw(m,EA_DRAW_DELAYED_POSITION,(uint16_t)((uint16_t)(y+0xe0u)&gw(m,EA_CAMERA_Y_POS_MASK)));   /* addi.w #$E0,d0 / and.w mask */
    pw(m,EA_DRAW_DELAYED_ROWCOUNT,0xf);
    return S3K_OK;
}
/* clearRAM Sprite_table_input / clearRAM Player_2..Kos_decomp_buffer-2 */
static void clear_scene(S3kMemory *m){
    clear_ram_time(EA_SPRITE_TABLE_INPUT_END-EA_SPRITE_TABLE_INPUT);                /* TONGARA-EXTRAS: 68000 time: clearRAM Sprite_table_input */
    clear_ram_time(EA_KOS_DECOMP_BUFFER-EA_PLAYER_2-2u);                            /* TONGARA-EXTRAS: 68000 time: clearRAM Player_2 */
    clear_ram(m,EA_SPRITE_TABLE_INPUT,EA_SPRITE_TABLE_INPUT_END-EA_SPRITE_TABLE_INPUT);
    clear_ram(m,EA_PLAYER_2,EA_KOS_DECOMP_BUFFER-EA_PLAYER_2-2u);
}
static void fade_setup(S3kMemory *m){
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    pw(m,EA_PALETTE_FADE_INFO,0x40-1);pw(m,EA_EVENTS_BG+8u,0x15);
}
static void fade_done(S3kMemory *m){
    cpu_time(16,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: clr.w, clr.b, clr.w, clr.w */
    pw(m,EA_PALETTE_FADE_TIMER,0);pb(m,EA_PALETTE_CYCLE_COUNTERS,0);pw(m,EA_PALETTE_CYCLE_COUNTER1,0);pw(m,EA_PALETTE_CYCLE_COUNTER0,0);
}
/* subq.w #1,(Events_bg+$08).w : returns 1 when the result is negative (bpl not taken) */
static int fade_count(S3kMemory *m){
    uint16_t n=(uint16_t)(gw(m,EA_EVENTS_BG+8u)-1u);pw(m,EA_EVENTS_BG+8u,n);return (n&0x8000u)!=0;
}

#if S3K_TONGARA_EXTRAS
static void bg_bands(S3kMemory *m);                                                 /* TONGARA-EXTRAS: the level select's CREDITS */
static int credits_black,credits_fast,credits_now;                                  /* TONGARA-EXTRAS: the level select's CREDITS, as it starts */
#define PLANE_B 0xe000u
#define DRAW_STEPS 64u
/* TONGARA-EXTRAS: the level select's CREDITS: the scene's planes drawn whole at once, as a level's are before
 * it starts, so it fades in on its first frame as ENDING's scene does. The foreground is drawn to the end, then
 * the background events run until theirs is. Each pass is sent to the planes at once, as the V-int sends them,
 * so the plane buffer, which holds one frame's rows, never runs over. */
static S3kResult credits_flush(S3kVdp *v,S3kTileDraw *draw){
    TRY(s3k_vint_draw_level_buffer(v,S3K_RAM_PLANE_BUFFER));
    draw->buffer=S3K_RAM_PLANE_BUFFER;
    return S3K_OK;
}
static S3kResult credits_draw_now(S3kVdp *v,S3kTileDraw *draw,uint16_t x,uint16_t y){
    uint16_t remaining=0;
    TRY(credits_flush(v,draw));
    for(unsigned i=0;i<DRAW_STEPS && !(remaining&0x8000u);i++){
        TRY(s3k_draw_plane_vert_bottom_up(v->memory,draw,x,y,&remaining));
        TRY(credits_flush(v,draw));
    }
    return S3K_OK;
}
static S3kResult credits_background_now(S3kVdp *v,S3kTileDraw *draw,int super){
    S3kMemory *m=v->memory;
    S3kTileDraw b=*draw;b.layout+=2u;b.plane=PLANE_B;                                /* as s3k_screen_events_bus sets it for the background */
    TRY(credits_flush(v,&b));
    for(unsigned i=0;i<DRAW_STEPS;i++){
        uint16_t bg=gw(m,EA_EVENTS_ROUTINE_BG);
        if(super?bg>=0x10u:bg<=4u)break;
        TRY(s3k_ending_ea_background_event(m,&b));
        TRY(credits_flush(v,&b));
    }
    draw->buffer=S3K_RAM_PLANE_BUFFER;
    return S3K_OK;
}
#define SONG_FADE_FRAMES 90u                                                        /* TONGARA-EXTRAS: Obj_Song_Fade_Transition's wait */
#define PAL_SONIC_TAILS 0xa8a3cu                                                    /* Pal_SonicTails */
#define PAL_KNUCKLES 0xa8afcu                                                       /* Pal_Knuckles */
#endif
/* Ending_ScreenEvent ($5AAF2) */
S3kResult s3k_ending_ea_screen_event(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t remaining;
#if S3K_TONGARA_EXTRAS
    /* TONGARA-EXTRAS: the level select's CREDITS skip the fall and go straight to the fade into the plane
       scene, set up as loc_5AB96 does. The background is put where the fall leaves it (the sky palette as
       loc_5AF5A loads it, the sky and sea's position, the plane redrawn as Ending_BackgroundInit draws it),
       and the colours are kept black while the fade runs. A Super or Hyper player is turned back as on the
       way down (loc_5DA96, loc_5E9E2). With seven Super Emeralds, once the fade ends and the fall's object
       is gone, the player gets animation 5 and object control $83 as the landing gives them (loc_5DB1C) and
       rests out of sight where the fall leaves him (x $5F, y $104); with fewer, the plane scene (loc_5ABC0)
       seats him on the plane. */
    if(credits_black && gw(m,EA_EVENTS_ROUTINE_FG)!=0x0c){
        credits_black=0;
        if(gb(m,EA_SUPER_EMERALD_COUNT)>=7u){
            pb(m,S3K_ENDEE_PLAYER_1+0x20u,5);pb(m,S3K_ENDEE_PLAYER_1+0x22u,0);pb(m,S3K_ENDEE_PLAYER_1+0x2eu,0x83);   /* anim, mapping_frame, object_control */
            pl(m,S3K_ENDEE_PLAYER_1+0x10u,0x5f0000u);pl(m,S3K_ENDEE_PLAYER_1+0x14u,0x1040000u);   /* x_pos, y_pos */
            pw(m,S3K_ENDEE_PLAYER_1+0x18u,0);pw(m,S3K_ENDEE_PLAYER_1+0x1au,0);pw(m,S3K_ENDEE_PLAYER_1+0x1cu,0);   /* x_vel, y_vel, ground_vel */
        }
    }
    if(gw(m,EA_EVENTS_ROUTINE_FG)==0)credits_fast=credits_now=0;                     /* an ending's start: none of this unless CREDITS asks */
    if(gw(m,EA_EVENTS_ROUTINE_FG)==0 && dcrsdk_credits_only()){
        uint16_t x,y;
        TRY(copy_rom(m,EA_PAL_ENDING1,EA_NORMAL_PALETTE_LINE_2,0x60));
        TRY(sky_palette(m,EA_NORMAL_PALETTE_LINE_2));
        pw(m,EA_EVENTS_FG_5,0);pw(m,EA_EVENTS_ROUTINE_BG,4);
        pw(m,EA_UNKEE98,0x618);pw(m,EA_UNKEE9C,0x2e0);pw(m,EA_CAMERA_Y_POS_BG_ROUNDED,0x2e0);
        pw(m,EA_EVENTS_BG,0x4f8);pw(m,EA_EVENTS_BG+2u,0x2b4);
        bg_bands(m);
        TRY(s3k_reset_tile_position_eff(m,&x,&y));
        TRY(s3k_refresh_plane_full(v,draw,0x200,y));
        credits_fast=1;credits_now=1;
        pw(m,EA_EVENTS_FG_4,0);fade_setup(m);
        if(!gb(m,EA_KOS_MODULES_LEFT))pw(m,EA_EVENTS_BG+8u,0);                       /* the fall's art wasn't queued: no fade to wait through, the screen is black */
        pb(m,EA_PALETTE_FADE_TIMER,0xff);pb(m,EA_PALETTE_CYCLE_COUNTERS,0xff);
        pw(m,EA_EVENTS_ROUTINE_FG,0x0c);
        if(gb(m,S3K_ENDEE_SUPER_SONIC_KNUX_FLAG)||gb(m,S3K_ENDEE_SUPER_TAILS_FLAG)){
            pb(m,S3K_ENDEE_SUPER_PALETTE_STATUS,0);pw(m,S3K_ENDEE_PALETTE_FRAME,0);
            pb(m,S3K_ENDEE_SUPER_SONIC_KNUX_FLAG,0);pb(m,S3K_ENDEE_SUPER_TAILS_FLAG,0);
            if(gw(m,EA_PLAYER_MODE)!=3u)pl(m,S3K_ENDEE_PLAYER_1+0x0cu,gw(m,EA_PLAYER_MODE)==2u?S3K_ENDEE_MAP_TAILS:S3K_ENDEE_MAP_SONIC);
        }
        {   /* the player's own colours at once, where the fall's fade back takes longer than the fade */
            uint32_t own=gw(m,EA_PLAYER_MODE)==3u?PAL_KNUCKLES:PAL_SONIC_TAILS;
            TRY(copy_rom(m,own,EA_NORMAL_PALETTE,0x20));TRY(copy_rom(m,own,EA_NORMAL_PALETTE+0x80u,0x20));
        }
        credits_black=1;
    }
    if(credits_black)clear_ram(m,EA_NORMAL_PALETTE,0x80);
#endif
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    switch(gw(m,EA_EVENTS_ROUTINE_FG)){                                              /* jmp Ending_ScreenEvent_Index(pc,d0.w) */
    case 0x00:goto loc_5AB36;
    case 0x04:goto loc_5AB58;
    case 0x08:goto loc_5AB6E;
    case 0x0c:goto loc_5ABBC;
    case 0x10:goto loc_5AC70;
    case 0x14:goto loc_5ACFC;
    case 0x18:goto loc_5AD16;
    case 0x1c:goto loc_5AD30;
    case 0x20:goto loc_5AD56;
    case 0x24:goto loc_5AD8E;
    case 0x28:goto loc_5AE0A;
    case 0x2c:goto loc_5AE76;
    case 0x30:goto loc_5AE90;
    case 0x34:goto loc_5AEA8;
    case 0x38:goto loc_5AED4;
    default:return S3K_UNMAPPED;
    }
loc_5AB36:
    cpu_time(12,gw(m,EA_EVENTS_FG_4)==0?10:12);                                     /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
    if(gw(m,EA_EVENTS_FG_4)==0)goto loc_5AEE4;
    pw(m,EA_EVENTS_FG_4,0);
    pw(m,EA_EVENTS_BG,gw(m,EA_UNKEE98));
    cpu_time(16,20,18);                                                             /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, jsr sub_5AEEA */
    scene_camera(m);                                                                 /* jsr sub_5AEEA */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionActual */
    {uint16_t x,y;TRY(s3k_reset_tile_position_actual(m,&x,&y));}
    cpu_time(16,10,10);                                                             /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s, bra.w */
    addw(m,EA_EVENTS_ROUTINE_FG,4);
    goto loc_5AEE4;                                                                  /* bra.s loc_5AB62 */
loc_5AB58:
    cpu_time(12,gw(m,EA_EVENTS_FG_4)!=0?10:8);                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(gw(m,EA_EVENTS_FG_4)==0)cpu_time(18);                                        /* TONGARA-EXTRAS: 68000 time: jsr sub_5AEEA */
    if(gw(m,EA_EVENTS_FG_4)!=0)goto loc_5AB66;
    scene_camera(m);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w */
    goto loc_5AEE4;                                                                  /* loc_5AB62 */
loc_5AB66:
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: clr.w, addq.w */
    pw(m,EA_EVENTS_FG_4,0);
    addw(m,EA_EVENTS_ROUTINE_FG,4);
loc_5AB6E:
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_5AEEA */
    scene_camera(m);
    cpu_time(16,gb(m,EA_CHAOS_EMERALD_COUNT)<7u?10:8);                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    if(gb(m,EA_CHAOS_EMERALD_COUNT)>=7u){                                            /* cmpi.b #7 / blo.s loc_5AB96 */
        uint32_t d0=(uint16_t)(gw(m,EA_EVENTS_BG+6u)+0x10u);                         /* moveq #0 / move.w / addi.w #$10 */
        cpu_time(4,12,8,8,d0>=0x8000u?8:10);                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.w, addi.w, cmpi.w, blo.s */
        if(d0>=0x8000u)cpu_time(8);                                                 /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,24);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, sub.l */
        if(d0>=0x8000u)d0=0x8000u;                                                   /* cmpi.w #$8000 / blo.s */
        pw(m,EA_EVENTS_BG+6u,(uint16_t)d0);                                          /* loc_5AB8E */
        pl(m,EA_EVENTS_BG+2u,gl(m,EA_EVENTS_BG+2u)-d0);
    }
    /* loc_5AB96 */
    cpu_time(12,gw(m,EA_EVENTS_FG_4)==0?10:12);                                     /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
    if(gw(m,EA_EVENTS_FG_4)==0)goto loc_5AEE4;
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: clr.w */
    pw(m,EA_EVENTS_FG_4,0);
    fade_setup(m);
    cpu_time(16,16,16,10);                                                          /* TONGARA-EXTRAS: 68000 time: st, st, addq.w, bra.s */
    pb(m,EA_PALETTE_FADE_TIMER,0xff);pb(m,EA_PALETTE_CYCLE_COUNTERS,0xff);
    addw(m,EA_EVENTS_ROUTINE_FG,4);
    goto loc_5ABC0;
loc_5ABBC:
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_5AEEA */
    scene_camera(m);
loc_5ABC0:
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, jsr Pal_ToBlack */
    TRY(s3k_pal_step(m,S3K_FADE_TO_BLACK));                                          /* jsr Pal_ToBlack */
    cpu_time(12,16,((uint16_t)(gw(m,EA_EVENTS_BG+8u)-1u)&0x8000u)?12:10);           /* TONGARA-EXTRAS: 68000 time: movea.l, subq.w, bpl.w */
    if(!fade_count(m))goto loc_5AEE4;
    clear_scene(m);
    cpu_time(16,gb(m,EA_SUPER_EMERALD_COUNT)>=7u?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if(gb(m,EA_SUPER_EMERALD_COUNT)<7u){                                             /* bhs.s loc_5AC04 */
        cpu_time(16,10);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, bra.w */
        pw(m,EA_EVENTS_ROUTINE_FG,0x24);
        goto loc_5ADC0;
    }
    /* loc_5AC04 */
    TRY(allocate(m,EA_OBJ_5DFEE));
    cpu_movem_l(4,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(12,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
    TRY(s3k_queue_kos(m,EA_AIZ1_128X128_KOS,EA_RAM_START));
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
    TRY(s3k_queue_kos(m,EA_AIZ1_16X16_PRIMARY_KOS,EA_BLOCK_TABLE));
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
    TRY(s3k_queue_kos(m,EA_AIZ1_16X16_MAINLEVEL_KOS,EA_BLOCK_TABLE+0x268u));
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,EA_AIZ1_8X8_PRIMARY_KOSM,0x000*32u));
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,EA_AIZ1_8X8_MAINLEVEL_KOSM,0x0be*32u));
#if S3K_TONGARA_EXTRAS
    if(credits_fast)TRY(dcrsdk_load_queued_art_now(v));                             /* TONGARA-EXTRAS: the level select's CREDITS: the scene's art at once */
#endif
    cpu_movem_l(4,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: addq.w */
    addw(m,EA_EVENTS_ROUTINE_FG,4);
loc_5AC70:
    cpu_time(12,gb(m,EA_KOS_MODULES_LEFT)!=0?10:12);                                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if(gb(m,EA_KOS_MODULES_LEFT)!=0)goto loc_5AEE4;
    cpu_movem_l(4,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(16,16,20);                                                             /* TONGARA-EXTRAS: 68000 time: clr.w, move.b, jsr Load_Level */
    pw(m,EA_CURRENT_ZONE_AND_ACT,0);
    pb(m,EA_LAST_STAR_POST_HIT,1);
    TRY(s3k_load_level_layout(m));                                                   /* Load_Level */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr LoadSolids */
    TRY(s3k_load_solids(m));
    cpu_time(16,16,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, clr.b, moveq, jsr LoadPalette */
    pw(m,EA_CURRENT_ZONE_AND_ACT,0xd01);
    pb(m,EA_LAST_STAR_POST_HIT,0);
    TRY(s3k_load_palette(m,EA_PALID_SONICTAILS,0));                                  /* LoadPalette -> Target_palette */
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr LoadPalette */
    TRY(s3k_load_palette(m,EA_PALID_AIZ,0));
    cpu_time(12,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    for(unsigned i=0;i<8u;i++)cpu_time(20,i==7u?14:10);                             /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Adjust_AIZ1Chunks2 */
    TRY(copy_rom(m,EA_PAL_SSZ2+0x20u,EA_TARGET_PALETTE_LINE_2,0x20));               /* loc_5ACB8 */
    TRY(s3k_adjust_aiz1_chunks2(m));
    cpu_movem_l(4,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(8,12,12,8,12,12);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, move.w, move.w */
    pw(m,EA_CAMERA_X_POS,0x1eb8);pw(m,EA_CAMERA_X_POS_COPY,0x1eb8);
    pw(m,EA_CAMERA_Y_POS,0x1e0);pw(m,EA_CAMERA_Y_POS_COPY,0x1e0);
    TRY(delayed_from_reset(m));
    addw(m,EA_EVENTS_ROUTINE_FG,4);
loc_5ACFC:
    cpu_time(12,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr Draw_PlaneVertBottomUp */
    /* TONGARA-EXTRAS: WIDESCREEN the rows start 64 left of the camera, so the 16:9 left margin shows the AIZ1 level
     * carrying on from the 4:3 picture (32 blocks still reach past the right margin). */
#if S3K_TONGARA_EXTRAS
    if(credits_now)TRY(credits_draw_now(v,draw,(uint16_t)(gw(m,EA_CAMERA_X_POS_COPY)-(dcrsdk_view_margin(m)?0x40u:0u)),gw(m,EA_CAMERA_Y_POS_COPY)));   /* TONGARA-EXTRAS: CREDITS, at once */
#endif
    TRY(s3k_draw_plane_vert_bottom_up(m,draw,(uint16_t)(gw(m,EA_CAMERA_X_POS_COPY)-(dcrsdk_view_margin(m)?0x40u:0u)),gw(m,EA_CAMERA_Y_POS_COPY),&remaining));
    cpu_time((remaining&0x8000u)?12:10);                                            /* TONGARA-EXTRAS: 68000 time: bpl.w */
    if(!(remaining&0x8000u))goto loc_5AEE4;                                          /* bpl.w loc_5AEE4 */
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: addq.w, addq.w */
    addw(m,EA_EVENTS_ROUTINE_BG,4);
    addw(m,EA_EVENTS_ROUTINE_FG,4);
loc_5AD16:
#if S3K_TONGARA_EXTRAS
    if(credits_now){credits_now=0;TRY(credits_background_now(v,draw,1));}           /* TONGARA-EXTRAS: CREDITS, at once */
#endif
    cpu_time(16,gw(m,EA_EVENTS_ROUTINE_BG)<0x10u?10:12);                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
    if(gw(m,EA_EVENTS_ROUTINE_BG)<0x10u)goto loc_5AEE4;                              /* blo.w */
    fade_setup(m);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: addq.w */
    addw(m,EA_EVENTS_ROUTINE_FG,4);
loc_5AD30:
#if S3K_TONGARA_EXTRAS
    if(credits_fast)TRY(dcrsdk_load_queued_art_now(v));                             /* TONGARA-EXTRAS: CREDITS: what the scene's objects queue, at once too */
#endif
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, jsr Pal_FromBlack */
    TRY(s3k_pal_step(m,S3K_FADE_FROM_BLACK));                                        /* jsr Pal_FromBlack */
    cpu_time(12,16,((uint16_t)(gw(m,EA_EVENTS_BG+8u)-1u)&0x8000u)?12:10);           /* TONGARA-EXTRAS: 68000 time: movea.l, subq.w, bpl.w */
    if(!fade_count(m))goto loc_5AEE4;
    fade_done(m);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: addq.w */
    addw(m,EA_EVENTS_ROUTINE_FG,4);
loc_5AD56:
    cpu_time(12,gw(m,EA_EVENTS_FG_4)!=0?10:8);                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(gw(m,EA_EVENTS_FG_4)==0){
        cpu_time(32,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: addi.l, move.l, jsr AnPal_AIZ1 */
        pl(m,EA_EVENTS_BG+0xau,gl(m,EA_EVENTS_BG+0xau)+0x1000u);
        TRY(s3k_anpal_aiz1(m));
        cpu_time(12,10);                                                            /* TONGARA-EXTRAS: 68000 time: movea.l, bra.w */
        goto loc_5AEE4;
    }
    /* loc_5AD72 */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: clr.w */
    pw(m,EA_EVENTS_FG_4,0);
    fade_setup(m);
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: st, st, addq.w */
    pb(m,EA_PALETTE_FADE_TIMER,0xff);pb(m,EA_PALETTE_CYCLE_COUNTERS,0xff);
    addw(m,EA_EVENTS_ROUTINE_FG,4);
loc_5AD8E:
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, jsr Pal_ToBlack */
    TRY(s3k_pal_step(m,S3K_FADE_TO_BLACK));
    cpu_time(12,16,((uint16_t)(gw(m,EA_EVENTS_BG+8u)-1u)&0x8000u)?12:10);           /* TONGARA-EXTRAS: 68000 time: movea.l, subq.w, bpl.w */
    if(!fade_count(m))goto loc_5AEE4;
    clear_scene(m);
loc_5ADC0:
    TRY(allocate(m,EA_OBJ_ENDING));
    cpu_movem_l(4,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(12,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
    TRY(s3k_queue_kos(m,EA_SSZ2_128X128_KOS,EA_RAM_START));
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
    TRY(s3k_queue_kos(m,EA_SSZ2_16X16_KOS,EA_BLOCK_TABLE));
    cpu_time(12,4,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, moveq, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,EA_ARTKOSM_SSZ2,0x000*32u));
#if S3K_TONGARA_EXTRAS
    if(credits_fast)TRY(dcrsdk_load_queued_art_now(v));                             /* TONGARA-EXTRAS: the level select's CREDITS: the scene's art at once */
#endif
    cpu_movem_l(4,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: addq.w */
    addw(m,EA_EVENTS_ROUTINE_FG,4);
loc_5AE0A:
    cpu_time(12,gb(m,EA_KOS_MODULES_LEFT)!=0?10:12);                                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if(gb(m,EA_KOS_MODULES_LEFT)!=0)goto loc_5AEE4;
    cpu_movem_l(4,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Load_Level */
    TRY(s3k_load_level_layout(m));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr LoadSolids */
    TRY(s3k_load_solids(m));
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr LoadPalette */
    TRY(s3k_load_palette(m,EA_PALID_SONICTAILS,0));
    cpu_time(12,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    for(unsigned i=0;i<0x18u;i++)cpu_time(20,i==0x17u?14:10);                       /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_5B11C */
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: sub_5B11C: lea */
    TRY(copy_rom(m,EA_PAL_ENDING1,EA_TARGET_PALETTE_LINE_2,0x60));                  /* loc_5AE36 */
    TRY(sky_palette(m,EA_TARGET_PALETTE_LINE_2));                                    /* jsr sub_5B11C */
    cpu_movem_l(4,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(12,16,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.l, move.l, move.l */
    pl(m,EA_CAMERA_X_POS,0x2000000u);pl(m,EA_CAMERA_X_POS_COPY,0x2000000u);
    pl(m,EA_CAMERA_Y_POS,0x2000000u);pl(m,EA_CAMERA_Y_POS_COPY,0x2000000u);
    TRY(delayed_from_reset(m));
    addw(m,EA_EVENTS_ROUTINE_FG,4);
loc_5AE76:
#if S3K_TONGARA_EXTRAS
    if(credits_now)TRY(credits_draw_now(v,draw,gw(m,EA_CAMERA_X_POS_COPY),gw(m,EA_CAMERA_Y_POS_COPY)));   /* TONGARA-EXTRAS: CREDITS, at once */
#endif
    cpu_time(12,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr Draw_PlaneVertBottomUp */
    TRY(s3k_draw_plane_vert_bottom_up(m,draw,gw(m,EA_CAMERA_X_POS_COPY),gw(m,EA_CAMERA_Y_POS_COPY),&remaining));
    cpu_time((remaining&0x8000u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: bpl.s */
    if(!(remaining&0x8000u))goto loc_5AEE4;
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, addq.w */
    pw(m,EA_EVENTS_ROUTINE_BG,0x14);
    addw(m,EA_EVENTS_ROUTINE_FG,4);
loc_5AE90:
#if S3K_TONGARA_EXTRAS
    if(credits_now){credits_now=0;TRY(credits_background_now(v,draw,0));}           /* TONGARA-EXTRAS: CREDITS, at once */
#endif
    cpu_time(16,gw(m,EA_EVENTS_ROUTINE_BG)>4u?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhi.s */
    if(gw(m,EA_EVENTS_ROUTINE_BG)>4u)goto loc_5AEE4;                                 /* bhi.s */
    fade_setup(m);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: addq.w */
    addw(m,EA_EVENTS_ROUTINE_FG,4);
loc_5AEA8:
#if S3K_TONGARA_EXTRAS
    if(credits_fast)TRY(dcrsdk_load_queued_art_now(v));                             /* TONGARA-EXTRAS: CREDITS: what the scene's objects queue, at once too */
#endif
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, jsr Pal_FromBlack */
    TRY(s3k_pal_step(m,S3K_FADE_FROM_BLACK));
    cpu_time(12,16,((uint16_t)(gw(m,EA_EVENTS_BG+8u)-1u)&0x8000u)?8:10);            /* TONGARA-EXTRAS: 68000 time: movea.l, subq.w, bpl.s */
    if(!fade_count(m))goto loc_5AEE4;
    fade_done(m);
    cpu_time(24,24,16);                                                             /* TONGARA-EXTRAS: 68000 time: clr.l, clr.l, addq.w */
    pl(m,EA_CAMERA_Y_POS,0);pl(m,EA_CAMERA_Y_POS_COPY,0);
    addw(m,EA_EVENTS_ROUTINE_FG,4);
loc_5AED4:
    cpu_movem_l(4,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_5B18E */
    TRY(s3k_ending_ea_credits(v));                                                   /* jsr sub_5B18E / rts */
    cpu_movem_l(4,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
loc_5AEE4:
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp DrawTilesAsYouMove */
#if DCRSDK_WIDESCREEN
    {   /* TONGARA-EXTRAS: WIDESCREEN - the island scrolls in from the right. DrawTilesAsYouMove only draws the column
         * at the 4:3 edge (camera+$140), so the right margin is filled in late. Each time a new column is drawn, the
         * three columns of the margin are drawn as well. They stay clear of the left side of the 512 pixel plane. */
        uint16_t before=s3k_be16(RAM(m,S3K_RAM_CAMERA_X_ROUNDED));
        TRY(s3k_draw_tiles_as_you_move(m,draw));
        if(dcrsdk_view_margin(m) && s3k_be16(RAM(m,S3K_RAM_CAMERA_X_ROUNDED))!=before){
            uint16_t x=s3k_be16(RAM(m,S3K_RAM_CAMERA_COPY)),y=s3k_be16(RAM(m,S3K_RAM_CAMERA_Y_COPY));
            for(uint16_t o=0x150u;o<=0x180u;o=(uint16_t)(o+16u))TRY(s3k_setup_tile_column_draw(m,draw,(uint16_t)(x+o),y,15));
        }
        return S3K_OK;
    }
#else
    return s3k_draw_tiles_as_you_move(m,draw);
#endif
}

/* loc_58D44: HScroll_table scroll accumulator and eight background speeds */
static void bg_speeds(S3kMemory *m){
    uint32_t a1=EA_HSCROLL_TABLE;
    cpu_time(8,12,28,8,12,4,4,14,4);                                                /* TONGARA-EXTRAS: 68000 time: loc_58D44: lea, move.l, addi.l, lea, move.w, clr.w, move.l, asr.l, moveq */
    for(int d2=8-1;d2>=0;d2--)cpu_time(4,8,4,8,d2?10:14);                           /* TONGARA-EXTRAS: 68000 time: swap, move.w, swap, sub.l, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    uint32_t d0=gl(m,a1);pl(m,a1,d0+0x8000u);a1+=4u;
    a1+=0x16u;
    a1-=2u;pw(m,a1,0x5e);
    d0&=0xffff0000u;                                                                 /* clr.w d0 */
    uint32_t d1=(uint32_t)((int32_t)d0>>3);                                          /* asr.l #3 */
    for(int d2=8-1;d2>=0;d2--){a1-=2u;pw(m,a1,(uint16_t)(d0>>16));d0-=d1;}           /* loc_58D60 */
}
/* sub_5B092 */
static void bg_y_clamped(S3kMemory *m){
    uint16_t d0=gw(m,EA_UNKEE9C);
    cpu_time(12,8,d0>0x120u?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: sub_5B092: move.w, cmpi.w, bls.s */
    if(d0>0x120u)cpu_time(8);                                                       /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,10);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jmp loc_58D44 */
    if(d0>0x120u)d0=0x120u;                                                          /* bls.s loc_5B0A0 */
    pw(m,EA_CAMERA_Y_POS_BG_COPY,d0);
    bg_speeds(m);                                                                    /* jmp loc_58D44 */
}
/* sub_5B0A8: 32 bands of four parallax words plus the seven shuffled cloud rows */
static void bg_bands(S3kMemory *m){
    cpu_time(20,12,4,4,4,16,8,14,28,8,4);                                           /* TONGARA-EXTRAS: 68000 time: sub_5B0A8: move.w, move.w, swap, clr.w, move.l, asr.l, lea, add.l, addi.l, lea, moveq */
    for(int d2=0x20-1;d2>=0;d2--)cpu_time(4,8,8,8,8,4,8,d2?10:14);                  /* TONGARA-EXTRAS: 68000 time: swap, move.w x4, swap, add.l, dbf */
    cpu_time(8,8,12,12,12,12,12,12,12,12,12,12,12,12,16);                           /* TONGARA-EXTRAS: 68000 time: lea, move.w, then the six move.w pairs, rts */
    pw(m,EA_CAMERA_Y_POS_BG_COPY,gw(m,EA_UNKEE9C));
    uint32_t d0=(uint32_t)gw(m,EA_UNKEE98)<<16;                                      /* swap d0 / clr.w d0 */
    uint32_t d1=(uint32_t)((int32_t)d0>>4);                                          /* asr.l #4 */
    uint32_t a1=EA_HSCROLL_TABLE;
    d1+=gl(m,a1);
    pl(m,a1,gl(m,a1)+0x800u);a1+=4u;
    a1+=0x10u;
    for(int d2=0x20-1;d2>=0;d2--){                                                   /* loc_5B0CC */
        uint16_t w=(uint16_t)(d0>>16);
        for(int k=0;k<4;k++){pw(m,a1,w);a1+=2u;}
        d0+=d1;
    }
    a1=EA_HSCROLL_TABLE+0x14u;
    uint16_t w=gw(m,a1);pw(m,a1-4u,w);pw(m,a1-0xcu,w);
    pw(m,a1-8u,gw(m,a1+8u));
    pw(m,a1-2u,gw(m,a1+0x10u));
    pw(m,a1-0xeu,gw(m,a1+0x18u));
    pw(m,a1-0xau,gw(m,a1+0x20u));
    pw(m,a1-6u,gw(m,a1+0x28u));
}
static S3kResult deform(S3kMemory *m,uint32_t array){
    S3kDeformation d={array,EA_HSCROLL_TABLE+4u,0,0,0,0};
    return s3k_apply_deformation(m,&d);
}

/* Ending_BackgroundInit ($5AF08) */
S3kResult s3k_ending_ea_background_init(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t x,y;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_5B092 */
    bg_y_clamped(m);                                                                 /* jsr sub_5B092 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, jsr Refresh_PlaneFull */
    TRY(s3k_refresh_plane_full(v,draw,0x200,y));                                     /* move.w #$200,d1 */
    cpu_time(8,8,12);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp ApplyDeformation */
    return deform(m,EA_ENDING_BGDEFORMARRAY1);
}

/* Ending_BackgroundEvent ($5AF2A) */
S3kResult s3k_ending_ea_background_event(S3kMemory *m,S3kTileDraw *draw){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    uint16_t remaining,x,y;
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    switch(gw(m,EA_EVENTS_ROUTINE_BG)){                                              /* jmp Ending_BackgroundEvent_Index(pc,d0.w) */
    case 0x00:goto loc_5AF4E;
    case 0x04:goto loc_5AF84;
    case 0x08:goto loc_5AFC4;
    case 0x0c:goto loc_5AFF0;
    case 0x10:goto loc_5B012;
    case 0x14:goto loc_5B03A;
    case 0x18:goto loc_5B072;
    default:return S3K_UNMAPPED;
    }
loc_5AF4E:
    cpu_time(12,gw(m,EA_EVENTS_FG_5)!=0?10:8);                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(gw(m,EA_EVENTS_FG_5)==0)cpu_time(18);                                        /* TONGARA-EXTRAS: 68000 time: jsr sub_5B092 */
    if(gw(m,EA_EVENTS_FG_5)==0){
        bg_y_clamped(m);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
        goto loc_5AF88;}                                                             /* bne.s loc_5AF5A */
    /* loc_5AF5A */
    cpu_time(16,12,8,4);                                                            /* TONGARA-EXTRAS: 68000 time: clr.w, lea, lea, moveq */
    for(unsigned i=0;i<0x18u;i++)cpu_time(20,i==0x17u?14:10);                       /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    cpu_time(18,8,10);                                                              /* TONGARA-EXTRAS: 68000 time: jsr sub_5B116, lea, bra.s */
    pw(m,EA_EVENTS_FG_5,0);
    TRY(copy_rom(m,EA_PAL_ENDING1,EA_NORMAL_PALETTE_LINE_2,0x60));                  /* loc_5AF6A */
    TRY(sky_palette(m,EA_NORMAL_PALETTE_LINE_2));                                    /* jsr sub_5B116 */
    cpu_time(8,12,12,16);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, addq.w */
    pw(m,EA_UNKEE9C,0x220);pw(m,EA_CAMERA_Y_POS_BG_ROUNDED,0x220);
    addw(m,EA_EVENTS_ROUTINE_BG,4);
loc_5AF84:
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_5B0A8 */
    bg_bands(m);                                                                     /* jsr sub_5B0A8 */
loc_5AF88:
    cpu_time(8,8,8,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, moveq, jsr Draw_TileRow */
    TRY(s3k_draw_tile_row(m,draw,EA_CAMERA_Y_POS_BG_COPY,EA_CAMERA_Y_POS_BG_ROUNDED,0x200,0x20));
    {
        int first=gw(m,EA_EVENTS_ROUTINE_BG)==0;                                     /* tst.w / beq.s loc_5AFAA */
        cpu_time(8,12,first?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: lea, tst.w, beq.s */
        if(!first)cpu_time(8);                                                      /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr ApplyDeformation */
        TRY(deform(m,first?EA_ENDING_BGDEFORMARRAY1:EA_ENDING_BGDEFORMARRAY2));
        first=gw(m,EA_EVENTS_ROUTINE_BG)==0;                                         /* tst.w / beq.s loc_5AFC2 */
        cpu_time(8,12,first?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: lea, tst.w, beq.s */
        if(!first)cpu_time(8);                                                      /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: jmp (a1) */
        return s3k_ssz2_ending_palette(m,first);                                     /* jmp (a1): sub_592EE (1) / sub_5928C (0) */
    }
loc_5AFC4:
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AIZ1_Deform */
    TRY(s3k_aiz1_deform(m));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(24,12,8,12,12,16,16,10);                                               /* TONGARA-EXTRAS: 68000 time: clr.l, move.w, addi.w, and.w, move.w, move.w, addq.w, bra.s */
    pl(m,EA_HSCROLL_TABLE,0);
    pw(m,EA_HSCROLL_TABLE+6u,(uint16_t)(x&0xfff0u));                                 /* move.w d2,(HScroll_table+$006) */
    pw(m,EA_DRAW_DELAYED_POSITION,(uint16_t)((uint16_t)(y+0xe0u)&gw(m,EA_CAMERA_Y_POS_MASK)));
    pw(m,EA_DRAW_DELAYED_ROWCOUNT,0xf);
    addw(m,EA_EVENTS_ROUTINE_BG,4);
    goto loc_5AFF6;
loc_5AFF0:
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AIZ1_Deform */
    TRY(s3k_aiz1_deform(m));
loc_5AFF6:
    cpu_time(12,8,12,20);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, jsr Draw_PlaneVertBottomUpComplex */
    TRY(s3k_draw_plane_vert_bottom_up_complex(m,draw,EA_AIZ1_BGDRAWARRAY,EA_HSCROLL_TABLE-4u,gw(m,EA_CAMERA_Y_POS_BG_COPY),&remaining));
    cpu_time((remaining&0x8000u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: bpl.s */
    if(remaining&0x8000u)cpu_time(16,10);                                           /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
    if(remaining&0x8000u)addw(m,EA_EVENTS_ROUTINE_BG,4);                             /* bpl.s loc_5B020 */
    goto loc_5B020;
loc_5B012:
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AIZ1_Deform */
    TRY(s3k_aiz1_deform(m));
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, sub.w */
    pw(m,EA_CAMERA_Y_POS_BG_COPY,(uint16_t)(gw(m,EA_CAMERA_Y_POS_BG_COPY)-gw(m,EA_EVENTS_BG+0xau)));
loc_5B020:
    cpu_time(12,8,4,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jsr Draw_BG */
    TRY(s3k_draw_bg(m,draw,EA_AIZ1_BGDRAWARRAY,EA_HSCROLL_TABLE,0x20,2));            /* moveq #$20,d6 / moveq #2,d5 */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp AIZ1_ApplyDeformWater */
    return s3k_aiz1_apply_deform_water(m);
loc_5B03A:
    {
        cpu_time(12,8,12,12,12,12,18);                                              /* TONGARA-EXTRAS: 68000 time: movea.w, addq.w, move.b x4, jsr sub_5B0A8 */
        uint32_t a1=sx(gw(m,draw->layout+0x1cu))+4u;                                 /* movea.w $1C(a3),a1 / addq.w #4,a1 */
        store_byte(m,a1,0x1a);store_byte(m,a1+1u,0x1b);store_byte(m,a1+2u,0x1a);store_byte(m,a1+3u,0x1b);
    }
    bg_bands(m);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(8,12,12,16,16,10);                                                     /* TONGARA-EXTRAS: 68000 time: addi.w, and.w, move.w, move.w, addq.w, bra.s */
    pw(m,EA_DRAW_DELAYED_POSITION,(uint16_t)((uint16_t)(y+0xe0u)&gw(m,EA_CAMERA_Y_POS_MASK)));
    pw(m,EA_DRAW_DELAYED_ROWCOUNT,0xf);
    addw(m,EA_EVENTS_ROUTINE_BG,4);
    goto loc_5B076;
loc_5B072:
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_5B0A8 */
    bg_bands(m);
loc_5B076:
    cpu_time(8,12,20);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr Draw_PlaneVertBottomUp */
    TRY(s3k_draw_plane_vert_bottom_up(m,draw,0x200,gw(m,EA_CAMERA_Y_POS_BG_COPY),&remaining));
    cpu_time((remaining&0x8000u)?12:10);                                            /* TONGARA-EXTRAS: 68000 time: bpl.w */
    if(remaining&0x8000u)cpu_time(16,10);                                           /* TONGARA-EXTRAS: 68000 time: move.w, bpl.w */
    if(remaining&0x8000u)pw(m,EA_EVENTS_ROUTINE_BG,4);                               /* bpl.w loc_5AF88 (both paths) */
    goto loc_5AF88;
}

/* ======================================================================================================================
   Staff credits (sub_5B18E)
   ====================================================================================================================== */

/* sub_5B514: scroll speed (_unkFAC8) and start delay (_unkF660) from CreditsText_ScrollSpeed/Delay */
static S3kResult credits_timing(S3kMemory *m){
    cpu_time(4,12,gw(m,EA_SK_ALONE_FLAG)!=0?10:8);                                  /* TONGARA-EXTRAS: 68000 time: sub_5B514: moveq, tst.w, bne.s */
    if(gw(m,EA_SK_ALONE_FLAG)==0)cpu_time(8);                                       /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(16,(gb(m,EA_GRAPHICS_FLAGS)&0x40u)?8:10);                              /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(gb(m,EA_GRAPHICS_FLAGS)&0x40u)cpu_time(8);                                   /* TONGARA-EXTRAS: 68000 time: addi.w */
    uint16_t d1=0;
    if(gw(m,EA_SK_ALONE_FLAG)==0)d1=(uint16_t)(d1+0x24u);                            /* bne.s loc_5B520 */
    if(gb(m,EA_GRAPHICS_FLAGS)&0x40u)d1=(uint16_t)(d1+0x12u);                        /* btst #6 / beq.s loc_5B52C */
    uint16_t d0=(uint16_t)(gw(m,EA_PLAYER_MODE)-2u);                                 /* subq.w #2,d0 */
    cpu_time(12,4,(d0&0x8000u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, bmi.s */
    if(!(d0&0x8000u))cpu_time(d0?8:10);                                             /* TONGARA-EXTRAS: 68000 time: beq.s */
    if(!(d0&0x8000u) && d0)cpu_time(8);                                             /* TONGARA-EXTRAS: 68000 time: addi.w */
    if(!(d0&0x8000u))cpu_time(8);                                                   /* TONGARA-EXTRAS: 68000 time: addi.w */
    if(!(d0&0x8000u)){                                                               /* bmi.s loc_5B53E */
        if(d0!=0)d1=(uint16_t)(d1+6u);                                               /* beq.s loc_5B53A */
        d1=(uint16_t)(d1+6u);
    }
    uint8_t f=gb(m,EA_UNKFA88);                                                      /* loc_5B53E: tst.b */
    cpu_time(12,(f&0x80u)?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if(!(f&0x80u))cpu_time(f?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: beq.s */
    if(!(f&0x80u) && f)cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: addq.w */
    if(!(f&0x80u))cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(8,4,14,24,16,8,22,16);                                                 /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.w, lsl.l, move.l, lea, move.w, rts */
    if(!(f&0x80u)){
        if(f!=0)d1=(uint16_t)(d1+2u);
        d1=(uint16_t)(d1+2u);
    }
    uint16_t speed,delay;
    TRY(rd16(m,EA_CREDITSTEXT_SCROLLSPEED+sx(d1),&speed));
    pl(m,EA_UNKFAC8,(uint32_t)speed<<8);                                             /* lsl.l #8,d0 */
    TRY(rd16(m,EA_CREDITSTEXT_SCROLLDELAY+sx(d1),&delay));
    pw(m,EA_UNKF660,delay);
    return S3K_OK;
}

/* sub_5B42A: "& KNUCKLES" art and the end-pose art selected through off_5B472 */
static S3kResult credits_pose_art(S3kMemory *m){
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: sub_5B42A: lea, move.w, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,EA_ARTKOSM_ANDKNUCKLES,(uint16_t)(EA_ARTTILE_ENDING_ANDKNUCKLES*32u)));
    uint16_t d0=(uint16_t)((gw(m,EA_PLAYER_MODE)&3u)-2u),d1=0;
    cpu_time(12,4,8,4,(d0&0x8000u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.w, moveq, andi.w, subq.w, bmi.s */
    if(!(d0&0x8000u))cpu_time(d0?8:10);                                             /* TONGARA-EXTRAS: 68000 time: beq.s */
    if(!(d0&0x8000u) && d0)cpu_time(8);                                             /* TONGARA-EXTRAS: 68000 time: addi.w */
    if(!(d0&0x8000u))cpu_time(8);                                                   /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(12,gw(m,EA_SK_ALONE_FLAG)!=0?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(gw(m,EA_SK_ALONE_FLAG)==0)cpu_time(8);                                       /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(12,(gb(m,EA_UNKFA88)&0x80u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if(!(gb(m,EA_UNKFA88)&0x80u))cpu_time(gb(m,EA_UNKFA88)?8:10);                   /* TONGARA-EXTRAS: 68000 time: beq.s */
    if(!(gb(m,EA_UNKFA88)&0x80u) && gb(m,EA_UNKFA88))cpu_time(8);                   /* TONGARA-EXTRAS: 68000 time: addi.w */
    if(!(gb(m,EA_UNKFA88)&0x80u))cpu_time(8);                                       /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(18,8);                                                                 /* TONGARA-EXTRAS: 68000 time: movea.l, jmp (a2) */

    if(!(d0&0x8000u)){                                                               /* bmi.s loc_5B452 */
        if(d0!=0)d1=(uint16_t)(d1+0x18u);                                            /* beq.s loc_5B44E */
        d1=(uint16_t)(d1+0x18u);
    }
    if(gw(m,EA_SK_ALONE_FLAG)==0)d1=(uint16_t)(d1+0xcu);                             /* loc_5B452 */
    uint8_t f=gb(m,EA_UNKFA88);                                                      /* loc_5B45C */
    if(!(f&0x80u)){
        if(f!=0)d1=(uint16_t)(d1+4u);
        d1=(uint16_t)(d1+4u);
    }
    uint32_t a2;TRY(rd32(m,EA_OFF_5B472+sx(d1),&a2));                                 /* movea.l off_5B472(pc,d1.w),a2 */
    a2&=0xffffffu;
    if(a2==EA_LOC_5B4BA)cpu_time(8,20);                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Load_PLC_Raw */
    if(a2==EA_LOC_5B4BA){TRY(s3k_load_plc_raw(m,EA_PLC_CREDITSKNUXPOSE));a2=EA_LOC_5B4C4;}
    if(a2==EA_LOC_5B4C4)cpu_time(12,8,12);                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jmp Queue_Kos_Module */
    if(a2==EA_LOC_5B4C4)                                                             /* loc_5B4C4 */
        return s3k_queue_kos_module(m,EA_ARTKOSM_SKPOSEBANNER,(uint16_t)(EA_ARTTILE_ENDING_LOGO*32u));
    if(a2==EA_LOC_5B4D4)cpu_time(8,20);                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Load_PLC_Raw */
    if(a2==EA_LOC_5B4D4){TRY(s3k_load_plc_raw(m,EA_PLC_S3ENDINGGRAPHICS));a2=EA_LOC_5B4DE;}
    if(a2==EA_LOC_5B4DE)cpu_time(8,20);                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Load_PLC_Raw */
    if(a2==EA_LOC_5B4DE){TRY(s3k_load_plc_raw(m,EA_PLC_CREDITSKNUXPOSE));a2=EA_SUB_5B4E8;}
    if(a2==EA_SUB_5B4E8)cpu_time(12,8,12);                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jmp Queue_Kos_Module */
    if(a2==EA_SUB_5B4E8)
        return s3k_queue_kos_module(m,EA_ARTKOSM_S3POSEBANNER,(uint16_t)(EA_ARTTILE_ENDING_LOGO*32u));
    if(a2==EA_LOC_5B4F8)cpu_time(18,12,8,12);                                       /* TONGARA-EXTRAS: 68000 time: bsr.s sub_5B4E8, lea, move.w, jmp Queue_Kos_Module */
    if(a2==EA_LOC_5B4F8){                                                            /* bsr.s sub_5B4E8 / PLC_S3EndingGraphics */
        TRY(s3k_queue_kos_module(m,EA_ARTKOSM_S3POSEBANNER,(uint16_t)(EA_ARTTILE_ENDING_LOGO*32u)));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp Load_PLC_Raw */
        return s3k_load_plc_raw(m,EA_PLC_S3ENDINGGRAPHICS);
    }
    return S3K_UNMAPPED;
}

/* sub_5B2D6: blank two plane-A rows (40 words each) at plane offset d1 */
static S3kResult clear_rows(S3kVdp *v,uint16_t d1){
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move to sr */
    cpu_mask(1);                                                                    /* TONGARA-EXTRAS: 68000 time: interrupts masked */
    cpu_time(12,4,8,4,4,4,12,10,8,4,12,4,4);                                        /* TONGARA-EXTRAS: 68000 time: lea, move.w, addi.w, swap, clr.w, swap, lsl.l, lsr.w, ori.w, swap, move.l, moveq, moveq */
    uint32_t d2=vram_write_command((uint16_t)(d1+EA_VRAM_PLANE_A_NAME_TABLE));
    for(int d5=2-1;d5>=0;d5--){                                                      /* loc_5B300 */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        TRY(control_long(v,d2));
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: moveq */
        for(int d6=0x28-1;d6>=0;d6--){
            cpu_time(8);                                                            /* TONGARA-EXTRAS: 68000 time: move.w */
            TRY(s3k_vdp_data_write(v,0));                                            /* loc_5B306 */
            cpu_time(d6?10:14);                                                     /* TONGARA-EXTRAS: 68000 time: dbf */
        }
        cpu_time(8,d5?10:14);                                                       /* TONGARA-EXTRAS: 68000 time: add.l, dbf */
        d2+=0x80u<<16;
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move to sr */
    cpu_mask(0);                                                                    /* TONGARA-EXTRAS: 68000 time: interrupts unmasked */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

/* sub_5B36C: builds the two mapping rows at Chunk_table+$7000 / +$7080; returns the column count (d0) */
/* ---- DCRSDK credits addition (not in the original game) ------------------------------------------------------
 * The credits font has no digits, so 4 and 6 are drawn here as 16x16 glyphs in the same style as the font
 * (3-pixel strokes, colour 1, built on the font's O). They go into the 8 tiles just after the 65-tile credits
 * text art, so the font's palette line and priority still select yellow or white. No ROM bytes are copied. */
#define DCRSDK_DIGIT_TILE 0x41u
static const char *const dcrsdk_digit_rows[2][16]={
#if S3K_TONGARA_EXTRAS
    /* TONGARA-EXTRAS: 8 in place of 6 (JNMARTIN84), its lower loop the 6's own */
    {"................","................","....11111111....","...1111111111...","..1111....1111..","..111......111..",
     "..1111....1111..","...1111111111...","...1111111111...",".1111......1111.",".111........111.",".111........111.",
     ".1111......1111.","..1111....1111..","...1111111111...","....11111111...."},                      /* 8 */
#else
    {"................","................","....11111111....","...1111111111...","..1111....1111..",".1111......111..",
     ".111............",".111............",".111.1111111....",".1111111111111..",".1111......1111.",".111........111.",
     ".1111......1111.","..1111....1111..","...1111111111...","....11111111...."},                      /* 6 */
#endif
    {"................","................",".........1111...","........11111...",".......111111...","......111.111...",
     ".....111..111...","....111...111...","...111....111...","..111.....111...",".111......111...","11111111111111..",
     "11111111111111..","..........111...","..........111...","..........111..."},                      /* 4 */
};
static S3kResult dcrsdk_load_digits(S3kVdp *v){
    uint16_t address=(uint16_t)((EA_ARTTILE_ENDING_CREDITSTEXT+DCRSDK_DIGIT_TILE)*32u);
    TRY(control_long(v,vram_write_command(address)));
    for(unsigned g=0;g<2;g++)for(unsigned quadrant=0;quadrant<4;quadrant++)       /* tiles: top-left, top-right, bottom-left, bottom-right */
        for(unsigned row=0;row<8;row++)for(unsigned half=0;half<2;half++){
            const char *s=dcrsdk_digit_rows[g][(quadrant>>1)*8+row]+(quadrant&1u)*8+half*4;uint16_t word=0;
            for(unsigned k=0;k<4;k++)word=(uint16_t)((word<<4)|(s[k]=='1'?1u:0u));
            TRY(s3k_vdp_data_write(v,word));
        }
    return S3K_OK;
}
/* The lines added before PRESENTED BY. Rows are relative to that entry's original row, in the format of the ROM
 * tables: high byte = row, low byte = column*2, bit 0 = yellow title palette. Columns are centred the way the
 * original lines are. The original PRESENTED BY, SEGA and blank lines follow, moved down DCRSDK_ROW_SHIFT rows. */
typedef struct { uint16_t row; int title; const char *text; } DcrsdkLine;
static const DcrsdkLine dcrsdk_lines[]={
    {0x0000u,1,"C TRANSLATION BY"},
    {0x0200u,0,"DCRSDK"},
    {0x1200u,1,"C TRANSLATION"},                     /* "C TRANSLATION SPECIAL THANKS" is 51 columns, wider than */
    {0x1300u,1,"SPECIAL THANKS"},                    /* the 40-column screen, so the title is split over two rows */
#if S3K_TONGARA_EXTRAS
    {0x1500u,0,"AEROSOL"},                           /* TONGARA-EXTRAS: two names more, in alphabetical order */
    {0x1600u,0,"GOLD LIGHTNING"},
    {0x1700u,0,"ICLOUDIUS"},
    {0x1800u,0,"JNMARTIN84"},
    {0x1900u,0,"TONGARA"},
    {0x1b00u,0,"...AND YOU!"},                       /* TONGARA-EXTRAS: the player, after a blank row */
#else
    {0x1500u,0,"JNMARTIN64"},
    {0x1600u,0,"TONGARA"},
    {0x1700u,0,"GOLD LIGHTNING"},
#endif
};
#define DCRSDK_LINES (sizeof dcrsdk_lines/sizeof *dcrsdk_lines)
#define DCRSDK_ROW_SHIFT 0x2bu                       /* PRESENTED BY keeps its original 0x14-row gap after GOLD LIGHTNING */
/* TONGARA-EXTRAS: the lines added since are in that gap (0x10 rows left): more rows would scroll the text faster (below), and
 * SPECIAL THANKS, PRESENTED BY and the end would no longer come where the credits' songs have them */
static unsigned dcrsdk_state;                        /* 0 = before, 1..N = next added line, N+1 = original lines shifted */
static uint16_t dcrsdk_base;                         /* PRESENTED BY's original row */
static uint16_t dcrsdk_width(const char *s){
    uint16_t w=0;for(;*s;s++)w=(uint16_t)(w+((*s==' '||*s=='I'||*s=='!'||*s==')'||*s=='('||*s=='.')?1u:2u));return w;
}
static uint16_t dcrsdk_position(const DcrsdkLine *l,int title){
    uint16_t column=(uint16_t)((40u-dcrsdk_width(l->text)+1u)/2u);
    return (uint16_t)(((dcrsdk_base+l->row)&0xff00u)|(column*2u)|(title?1u:0u));
}
/* Speed-up applied to the credits scroll so the longer list still ends with the music: the S3K list scrolls
 * 459 rows before its end marker and the added block adds DCRSDK_ROW_SHIFT rows. */
#define DCRSDK_ROWS_ORIGINAL 459u
#define DCRSDK_ROWS_ADDED DCRSDK_ROW_SHIFT

/* TONGARA-EXTRAS: 68000 time of sub_5B36C for one character: the tests, then the plane map words or the blank */
static void credit_char_time(uint8_t d1){                                           /* TONGARA-EXTRAS: 68000 time */
    static const uint8_t tests[8]={' ','?','!','&',')','(','.','I'};                /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,8,d1?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: moveq, move.b, beq.s */
    if(!d1){cpu_time(16);return;}                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    unsigned k=0;                                                                   /* TONGARA-EXTRAS: 68000 time: for the costs */
    while(k<8u && tests[k]!=d1){cpu_time(8,k<2u?12:8);k++;}                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq not taken */
    if(k==0u){cpu_time(8,10,4,12,12,10);return;}                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w, loc_5B420: addq.w, clr.w, clr.w, bra.w */
    if(k>=1u && k<=6u)cpu_time(8,10,4,8,10);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq taken, addq.w, lea, bra.s */
    if(k==7u)cpu_time(8,10,4,8);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s, addq.w, lea */
    if(k==8u)cpu_time(4,8,12,8,8);                                                  /* TONGARA-EXTRAS: 68000 time: addq.w, subi.b, lsl.w, lea, adda.w */
    if(k==1u || k==3u || k==8u)cpu_time(8,4,8,8,4,8,8,4,8,8,4,8,10);                /* TONGARA-EXTRAS: 68000 time: loc_5B3C2: four move.w, add.w, move.w, bra.s */
    else cpu_time(8,4,8,8,4,8,10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_5B3E2: two move.w, add.w, move.w, bra.s */
}                                                                                   /* TONGARA-EXTRAS: 68000 time */
static S3kResult build_text_from(S3kMemory *m,uint32_t *a1,const char *host,uint16_t d6,uint16_t *count);
static S3kResult build_text(S3kMemory *m,uint32_t *a1,uint16_t d6,uint16_t *count){return build_text_from(m,a1,NULL,d6,count);}
static S3kResult build_text_from(S3kMemory *m,uint32_t *a1,const char *host,uint16_t d6,uint16_t *count){
    uint32_t a2=EA_CHUNK_TABLE+0x7000u,a3=EA_CHUNK_TABLE+0x7080u,a4;uint16_t d0=0;
    if(!host)cpu_time(12,12,4);                                                     /* TONGARA-EXTRAS: 68000 time: sub_5B36C: lea, lea, moveq */
    for(;;){                                                                         /* loc_5B37A */
        uint8_t d1;if(host)d1=(uint8_t)*host++;else{TRY(s3k_read8(m,*a1,&d1));*a1+=1u;}
        if(!host)credit_char_time(d1);                                              /* TONGARA-EXTRAS: 68000 time: the character tests */
        if(d1==0)break;                                                              /* beq.s locret_5B316 */
        int wide;
        switch(d1){
        case ' ':d0=(uint16_t)(d0+1u);pw(m,a2,0);a2+=2u;pw(m,a3,0);a3+=2u;continue;   /* loc_5B420 */
        case '?':d0=(uint16_t)(d0+2u);a4=EA_CREDITSTEXT_PLANEMAP_QUESTIONMARK;wide=1;break;   /* loc_5B418 */
        case '!':d0=(uint16_t)(d0+1u);a4=EA_CREDITSTEXT_PLANEMAP_EXCLAMATION;wide=0;break;    /* loc_5B410 */
        case '&':d0=(uint16_t)(d0+2u);a4=EA_CREDITSTEXT_PLANEMAP_AMPERSAND;wide=1;break;      /* loc_5B408 */
        case ')':d0=(uint16_t)(d0+1u);a4=EA_CREDITSTEXT_PLANEMAP_RIGHTBRACKET;wide=0;break;   /* loc_5B400 */
        case '(':d0=(uint16_t)(d0+1u);a4=EA_CREDITSTEXT_PLANEMAP_LEFTBRACKET;wide=0;break;    /* loc_5B3F8 */
        case '.':d0=(uint16_t)(d0+1u);a4=EA_CREDITSTEXT_PLANEMAP_PERIOD;wide=0;break;         /* loc_5B3F0 */
        case 'I':d0=(uint16_t)(d0+1u);a4=EA_CREDITSTEXT_PLANEMAP_LETTERI;wide=0;break;        /* loc_5B3DC */
#if S3K_TONGARA_EXTRAS
        case '8':                                                                    /* TONGARA-EXTRAS */
#endif
        case '4':case '6':{                                                           /* DCRSDK addition: digit glyphs */
            uint16_t tile=(uint16_t)(DCRSDK_DIGIT_TILE+(d1=='4'?4u:0u)+d6);d0=(uint16_t)(d0+2u);
            pw(m,a2,tile);pw(m,a2+2u,(uint16_t)(tile+1u));a2+=4u;pw(m,a3,(uint16_t)(tile+2u));pw(m,a3+2u,(uint16_t)(tile+3u));a3+=4u;
            continue;}
        default:
            d0=(uint16_t)(d0+2u);
            a4=EA_CREDITSTEXT_PLANEMAP+sx((uint16_t)((uint8_t)(d1-'A')<<3));         /* subi.b #"A" / lsl.w #3 / adda.w */
            wide=1;break;
        }
        uint16_t w;
        if(wide){                                                                    /* loc_5B3C2 */
            TRY(rd16(m,a4,&w));pw(m,a2,(uint16_t)(w+d6));a2+=2u;
            TRY(rd16(m,a4+2u,&w));pw(m,a2,(uint16_t)(w+d6));a2+=2u;
            TRY(rd16(m,a4+4u,&w));pw(m,a3,(uint16_t)(w+d6));a3+=2u;
            TRY(rd16(m,a4+6u,&w));pw(m,a3,(uint16_t)(w+d6));a3+=2u;
        }else{                                                                       /* loc_5B3E2 */
            TRY(rd16(m,a4,&w));pw(m,a2,(uint16_t)(w+d6));a2+=2u;
            TRY(rd16(m,a4+2u,&w));pw(m,a3,(uint16_t)(w+d6));a3+=2u;
        }
    }
    *count=d0;return S3K_OK;
}

/* sub_5B318 */
S3kResult s3k_ending_ea_draw_text(S3kVdp *v,uint32_t text,uint16_t d2,uint16_t d6,uint32_t *text_end){
    if(!v||!v->memory)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t d0;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_5B36C */
    TRY(build_text(m,&text,d6,&d0));                                                 /* bsr.w sub_5B36C */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move to sr */
    cpu_mask(1);                                                                    /* TONGARA-EXTRAS: 68000 time: interrupts masked */
    cpu_time(12,8,4,4,4,12,10,8,4,4,16,12,16);                                      /* TONGARA-EXTRAS: 68000 time: lea, addi.w, swap, clr.w, swap, lsl.l, lsr.w, ori.w, swap, move.l, addi.l, lea, move.l */
    if(text_end)*text_end=text;
    uint32_t c2=vram_write_command((uint16_t)(d2+EA_VRAM_PLANE_A_NAME_TABLE));
    uint32_t c3=c2+(0x80u<<16);
    uint32_t a1=EA_CHUNK_TABLE+0x7000u;
    TRY(control_long(v,c2));
    d0=(uint16_t)(d0-1u);uint16_t d1=d0;
    cpu_time(4,4);                                                                  /* TONGARA-EXTRAS: 68000 time: subq.w, move.w */
    for(;;){
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        TRY(s3k_vdp_data_write(v,gw(m,a1)));a1+=2u;
        cpu_time(d0?10:14);                                                         /* TONGARA-EXTRAS: 68000 time: dbf */
        if(d0--==0)break;}                                                           /* loc_5B350 dbf */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: lea, move.l */
    a1=EA_CHUNK_TABLE+0x7080u;
    TRY(control_long(v,c3));
    for(;;){
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        TRY(s3k_vdp_data_write(v,gw(m,a1)));a1+=2u;
        cpu_time(d1?10:14);                                                         /* TONGARA-EXTRAS: 68000 time: dbf */
        if(d1--==0)break;}                                                           /* loc_5B360 dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move to sr */
    cpu_mask(0);                                                                    /* TONGARA-EXTRAS: 68000 time: interrupts unmasked */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

static S3kResult dcrsdk_draw_line(S3kVdp *v,const char *text,uint16_t d2,uint16_t d6){
    S3kMemory *m=v->memory;uint16_t d0;uint32_t unused=0;
    TRY(build_text_from(m,&unused,text,d6,&d0));
    uint32_t c2=vram_write_command((uint16_t)(d2+EA_VRAM_PLANE_A_NAME_TABLE)),c3=c2+(0x80u<<16),a1=EA_CHUNK_TABLE+0x7000u;
    TRY(control_long(v,c2));for(uint16_t i=0;i<d0;i++){TRY(s3k_vdp_data_write(v,gw(m,a1)));a1+=2u;}
    a1=EA_CHUNK_TABLE+0x7080u;
    TRY(control_long(v,c3));for(uint16_t i=0;i<d0;i++){TRY(s3k_vdp_data_write(v,gw(m,a1)));a1+=2u;}
    return S3K_OK;
}
static int dcrsdk_is_presented_by(S3kMemory *m,uint32_t text){
    static const char want[]="PRESENTED BY";
    for(unsigned i=0;i<sizeof want;i++){uint8_t c;if(s3k_read8(m,text+i,&c)!=S3K_OK||c!=(uint8_t)want[i])return 0;}
    return 1;
}
/* loc_5B204: scroll the credits and draw the next due line */
static S3kResult credits_scroll(S3kVdp *v){
    S3kMemory *m=v->memory;
    uint32_t d0=gl(m,EA_CAMERA_Y_POS),d1=d0;
    d0+=gl(m,EA_UNKFAC8);
    pl(m,EA_CAMERA_Y_POS,d0);
    d0=(d0<<16)|(d0>>16);d1=(d1<<16)|(d1>>16);                                       /* swap d0 / swap d1 */
    d1=(d1&0xffff0000u)|((d1^d0)&0xffffu);                                           /* eor.w d0,d1 */
    cpu_time(16,4,18,16,4,4,4,10,(d1&0x10u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.l, add.l, move.l, swap, swap, eor.w, btst, beq.s */
    if(!(d1&0x10u))cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if(!(d1&0x10u))return S3K_OK;                                                    /* btst #4 / beq.s locret_5B282 */
    uint16_t y=(uint16_t)((uint16_t)(d0<<4)+0xe00u);                                 /* lsl.w #4 / addi.w #$E00 */
    cpu_time(14,8,4,8,18);                                                          /* TONGARA-EXTRAS: 68000 time: lsl.w, addi.w, move.w, andi.w, bsr.w sub_5B2D6 */
    TRY(clear_rows(v,(uint16_t)(y&0xf00u)));                                         /* bsr.w sub_5B2D6 */
    uint16_t d2=0;
    cpu_time(4,12,gw(m,EA_SK_ALONE_FLAG)!=0?8:10);                                  /* TONGARA-EXTRAS: 68000 time: moveq, tst.w, beq.s */
    if(gw(m,EA_SK_ALONE_FLAG)!=0)cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,18,12,14,12,8);                                                     /* TONGARA-EXTRAS: 68000 time: add.w, movea.l, move.w, move.w, lea, move.w */
    if(gw(m,EA_SK_ALONE_FLAG)!=0)d2=8;                                               /* loc_5B238 */
    d2=(uint16_t)(d2+gw(m,EA_UNKFAAE));
    uint32_t a1;TRY(rd32(m,EA_OFF_5B284+sx(d2),&a1));                                /* movea.l off_5B284(pc,d2.w),a1 */
    uint16_t off;TRY(rd16(m,a1+sx(gw(m,EA_UNKFA84)),&off));
    a1+=sx(off);                                                                     /* lea (a1,d2.w),a1 */
    TRY(rd16(m,a1,&d2));a1+=2u;
    cpu_time(8,d2==0xfff8u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
    if(d2==0xfff8u)cpu_time(16,16,16);                                              /* TONGARA-EXTRAS: 68000 time: addq.w, clr.w, rts */
    if(d2==0xfff8u){                                                                 /* loc_5B294 */
        addw(m,EA_UNKFAAE,4);pw(m,EA_UNKFA84,0);return S3K_OK;
    }
    cpu_time(8,d2==0xfff4u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
    if(d2==0xfff4u){                                                                 /* loc_5B29E */
        cpu_time(16,24,16,16,16,gw(m,EA_PLAYER_MODE)==3u?10:8);                     /* TONGARA-EXTRAS: 68000 time: addq.w, clr.l, st, st, cmpi.w, beq.s */
        if(gw(m,EA_PLAYER_MODE)!=3u)cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: rts */
        if(gw(m,EA_PLAYER_MODE)==3u)cpu_time(12,(gb(m,EA_UNKFA88)&0x80u)?10:8);     /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
        if(gw(m,EA_PLAYER_MODE)==3u && (gb(m,EA_UNKFA88)&0x80u))cpu_time(16,16);    /* TONGARA-EXTRAS: 68000 time: clr.b, rts */
        addw(m,EA_UNKFA86,2);
        pl(m,EA_TIMER,0);
        pb(m,EA_EVENTS_FG_4,0xff);
        pb(m,EA_UNKFACC,0xff);
        if(gw(m,EA_PLAYER_MODE)!=3u)return S3K_OK;
        if(gb(m,EA_UNKFA88)&0x80u){pb(m,EA_UNKFAB9,0);return S3K_OK;}                /* loc_5B2B8 bmi.s loc_5B2CE */
        TRY(allocate(m,EA_OBJ_5EF68));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    }
    /* DCRSDK addition: the added lines go in before PRESENTED BY, and the rest of the list moves down. */
    if(!m->vanilla_mode && dcrsdk_state==0 && dcrsdk_is_presented_by(m,a1)){dcrsdk_state=1;dcrsdk_base=(uint16_t)(d2&0xff00u);}
    if(!m->vanilla_mode && dcrsdk_state>=1 && dcrsdk_state<=DCRSDK_LINES){
        const DcrsdkLine *l=&dcrsdk_lines[dcrsdk_state-1];int title=l->title;
        uint16_t at=dcrsdk_position(l,title);
        if((y&0xff00u)!=(at&0xff00u))return S3K_OK;
        uint16_t d6=(uint16_t)(0x8000u|(title?0x2000u:0u)|EA_ARTTILE_ENDING_CREDITSTEXT);
        TRY(dcrsdk_draw_line(v,l->text,(uint16_t)(at&0xffeu),d6));
        dcrsdk_state++;return S3K_OK;
    }
    if(!m->vanilla_mode && dcrsdk_state>DCRSDK_LINES){
        /* Rows past $FF wrap round to $00, as the row of the scroll position (y) does: lines are only ever
         * compared one at a time, in order, so a wrapped row comes due once y has wrapped too. Clamping them to $FF
         * instead brought the end marker in early and stopped the scroll with SEGA's line still on plane A. */
        uint16_t row=(uint16_t)(((d2>>8)+DCRSDK_ROW_SHIFT)&0xffu);
        d2=(uint16_t)((row<<8)|(d2&0xffu));
    }
    cpu_time(4,8,8,4,(y&0xff00u)!=(d2&0xff00u)?10:8);                               /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, andi.w, cmp.w, bne.s */
    if((y&0xff00u)!=(d2&0xff00u))cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if((y&0xff00u)!=(d2&0xff00u))return S3K_OK;                                      /* cmp.w d0,d3 / bne.s locret_5B282 */
    cpu_time(8,12,(d2&1u)?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, bclr, beq.s */
    if(d2&1u)cpu_time(8);                                                           /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: andi.w, bsr.w sub_5B318 */
    uint16_t d6=(uint16_t)(0x8000u|EA_ARTTILE_ENDING_CREDITSTEXT);                   /* make_art_tile(...,0,1) */
    if(d2&1u){d2&=0xfffeu;d6=(uint16_t)(0x8000u|0x2000u|EA_ARTTILE_ENDING_CREDITSTEXT);}   /* bclr #0 / make_art_tile(...,1,1) */
    d2&=0xffeu;                                                                      /* loc_5B276 */
    TRY(s3k_ending_ea_draw_text(v,a1,d2,d6,NULL));
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: addq.w, rts */
    addw(m,EA_UNKFA84,2);
    return S3K_OK;
}

/* sub_5B18E */
S3kResult s3k_ending_ea_credits(S3kVdp *v){
    if(!v||!v->memory)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    cpu_time(12,14,14);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jmp */
    switch(gw(m,EA_UNKFA86)){                                                        /* off_5B19A */
    case 0:                                                                          /* loc_5B1A2 */
        cpu_time(16,16,24,24,16,16,gw(m,EA_PLAYER_MODE)==3u?8:10);                  /* TONGARA-EXTRAS: 68000 time: addq.w, clr.b, clr.l, clr.l, clr.w, cmpi.w, bne.s */
        addw(m,EA_UNKFA86,2);
        pb(m,EA_UNKFACC,0);
        pl(m,EA_CAMERA_Y_POS,0);
        pl(m,EA_V_SCROLL_VALUE,0);
        pw(m,EA_UNKFAAE,0);
        if(gw(m,EA_PLAYER_MODE)==3u){
            uint32_t a1;uint16_t counter;int found;
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
            TRY(s3k_allocate_object(m,&a1,&counter,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found)cpu_time(20,16);                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
            if(found){pl(m,a1,EA_OBJ_SONG_FADE_TRANSITION);pb(m,a1+EA_SUBTYPE,(uint8_t)EA_MUS_CREDITSK);}
#if S3K_TONGARA_EXTRAS
            /* TONGARA-EXTRAS: from the level select there is no song to fade out first: past that wait, it starts at once */
            if(found&&dcrsdk_knuckles_scene()==DCRSDK_KNUCKLES_SCENE_CREDITS)pl(m,a1,S3K_ROM_SONG_FADE_TRANSITION_UPDATE);
#endif
        }
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_5B514 */
        TRY(credits_timing(m));                                                      /* loc_5B1D2: bsr.w sub_5B514 */
#if S3K_TONGARA_EXTRAS
        if(dcrsdk_knuckles_scene()==DCRSDK_KNUCKLES_SCENE_CREDITS)                   /* TONGARA-EXTRAS: and the text comes as much sooner, in time with it */
            pw(m,EA_UNKF660,(uint16_t)(gw(m,EA_UNKF660)-SONG_FADE_FRAMES));
#endif
#if S3K_TONGARA_EXTRAS && DCRSDK_CREDITS_SCREEN
        if(gw(m,EA_PLAYER_MODE)==3u)
            dcrsdk_completion_ending(m,dcrsdk_knuckles_scene()==DCRSDK_KNUCKLES_SCENE_CREDITS);                                          /* TONGARA-EXTRAS: Knuckles' ending, which is not in that zone */
#endif
        dcrsdk_state=0;if (!m->vanilla_mode) TRY(dcrsdk_load_digits(v));                                   /* DCRSDK addition */
        if (!m->vanilla_mode) pl(m,EA_UNKFAC8,(uint32_t)((uint64_t)gl(m,EA_UNKFAC8)*(DCRSDK_ROWS_ORIGINAL+DCRSDK_ROWS_ADDED)/DCRSDK_ROWS_ORIGINAL));
#if S3K_TONGARA_EXTRAS && DCRSDK_SOUNDTRACK
        if (!m->vanilla_mode) pl(m,EA_UNKFAC8,dcrsdk_credits_scroll(m,gl(m,EA_UNKFAC8)));   /* TONGARA-EXTRAS: SOUNDTRACK, the credits song's timing */
#endif
        cpu_time(16,16,8,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, lea, jmp Load_PLC_Raw */
        pw(m,EA_NORMAL_PALETTE+2u,0xeee);
        pw(m,EA_NORMAL_PALETTE_LINE_2+2u,0xee);
        return s3k_load_plc_raw(m,EA_PLC_SKCREDITS);
    case 2:{                                                                         /* loc_5B1F4 */
        uint16_t n=(uint16_t)(gw(m,EA_UNKF660)-1u);pw(m,EA_UNKF660,n);
        cpu_time(16,(n&0x8000u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if(!(n&0x8000u))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(n&0x8000u))return S3K_OK;                                               /* bpl.s locret_5B202 */
        cpu_time(16,18);                                                            /* TONGARA-EXTRAS: 68000 time: addq.w, bsr.w sub_5B42A */
        addw(m,EA_UNKFA86,2);
        TRY(credits_pose_art(m));                                                    /* bsr.w sub_5B42A */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    }
    case 4:return credits_scroll(v);                                                 /* loc_5B204 */
    case 6:                                                                          /* locret_5B2D4 */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    default:return S3K_UNMAPPED;
    }
}

/* ======================================================================================================================
   SSZ2_ScreenEvent ending states
   ====================================================================================================================== */

/* Refresh_PlaneFullDirect ($4ED54): 15 immediate rows of 32 tiles from the camera copy, draw cursor preserved */
static S3kResult refresh_plane_full_direct(S3kVdp *v,const S3kTileDraw *draw){
    S3kMemory *m=v->memory;uint16_t x=gw(m,EA_CAMERA_X_POS_COPY),y=gw(m,EA_CAMERA_Y_POS_COPY);
    cpu_time(4,10,12,12,16);                                                        /* TONGARA-EXTRAS: 68000 time: Refresh_PlaneFullDirect: moveq, bra.s, move.w, move.w, move to sr */
    cpu_mask(1);                                                                    /* TONGARA-EXTRAS: 68000 time: interrupts masked */
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
    for(int d2=0xf-1;d2>=0;d2--){                                                    /* loc_4ED72 */
        cpu_movem_l(5,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Setup_TileRowDraw */
        S3kTileDraw cur=*draw;TRY(s3k_setup_tile_row_draw(m,&cur,x,y,0x20));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr VInt_DrawLevel */
        TRY(s3k_vint_draw_level(v));y=(uint16_t)(y+0x10u);
        cpu_movem_l(5,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(8,d2?10:14);                                                       /* TONGARA-EXTRAS: 68000 time: addi.w, dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move to sr */
    cpu_mask(0);                                                                    /* TONGARA-EXTRAS: 68000 time: interrupts unmasked */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* loc_58C68: sub_5928C water cycle and Draw_TileRow */
static S3kResult ssz2_foreground(S3kMemory *m,S3kTileDraw *draw){
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_5928C */
    TRY(s3k_ssz2_ending_palette(m,0));
    cpu_time(8,8,4,4,12);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jmp Draw_TileRow */
    return s3k_draw_tile_row(m,draw,EA_CAMERA_Y_POS_COPY,EA_CAMERA_Y_POS_ROUNDED,0,0x20);
}

S3kResult s3k_ending_ea_ssz2_screen_ending(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t remaining;
    switch(gw(m,EA_EVENTS_ROUTINE_FG)){                                              /* SSZ2_ScreenEvent_Index */
    case 0x04:goto loc_58AE0;
    case 0x08:goto loc_58B20;
    case 0x0c:goto loc_58B7C;
    case 0x10:goto loc_58B9E;
    case 0x14:goto loc_58C42;
    case 0x18:goto loc_58C68;
    default:return S3K_UNMAPPED;
    }
loc_58AE0:
    cpu_time(12,gw(m,EA_EVENTS_FG_4)==0?10:12);                                     /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
    if(gw(m,EA_EVENTS_FG_4)==0)goto loc_58C68;
    pw(m,EA_EVENTS_FG_4,0);
    cpu_time(16,12,12,4);                                                           /* TONGARA-EXTRAS: 68000 time: clr.w, movea.w, movea.w, moveq */
    {
        uint32_t a1=sx(gw(m,draw->layout+0x24u)),a5=sx(gw(m,draw->layout+0x28u));  /* movea.w $24(a3),a1 / $28(a3),a5 */
        for(int d0=4-1;d0>=0;d0--){                                                  /* loc_58AF6 */
            cpu_time(12,12,12,12,d0?10:14);                                         /* TONGARA-EXTRAS: 68000 time: move.b x4, dbf */

            store_byte(m,a1,0x17);a1++;store_byte(m,a1,0x18);a1++;
            store_byte(m,a5,0x19);a5++;store_byte(m,a5,0x19);a5++;
        }
        store_byte(m,a1,0x17);store_byte(m,a5,0x19);
    }
    cpu_time(12,12,16,16,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.b, st, addq.w, jmp Refresh_PlaneFullDirect */
    pb(m,EA_ENDING_RUNNING_FLAG,0xff);
    addw(m,EA_EVENTS_ROUTINE_FG,4);
    return refresh_plane_full_direct(v,draw);
loc_58B20:
    {
        uint16_t f=gw(m,EA_EVENTS_FG_4);
        cpu_time(12,f==0?10:12);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
        if(f!=0)cpu_time((f&0x8000u)?10:12);                                        /* TONGARA-EXTRAS: 68000 time: bmi.w */
        if(f==0||(f&0x8000u))goto loc_58C68;                                         /* beq.w / bmi.w loc_58C68 */
    }
    pw(m,EA_EVENTS_FG_4,0);
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: clr.w, move to sr */
    cpu_mask(1);                                                                    /* TONGARA-EXTRAS: 68000 time: interrupts masked */
    cpu_time(12,28);                                                                /* TONGARA-EXTRAS: 68000 time: lea, move.l */
    TRY(control_long(v,vram_write_command(0x7f0*32u)));                              /* vdpComm(tiles_to_bytes($7F0),VRAM,WRITE) */
    cpu_time(12,4);                                                                 /* TONGARA-EXTRAS: 68000 time: move.l, moveq */
    for(int d1=0x10*32/4-1;d1>=0;d1--){                                              /* loc_58B4C: move.l #$66666666,(a6) */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        TRY(s3k_vdp_data_write(v,0x6666));TRY(s3k_vdp_data_write(v,0x6666));
        cpu_time(d1?10:14);                                                         /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move to sr */
    cpu_mask(0);                                                                    /* TONGARA-EXTRAS: 68000 time: interrupts unmasked */
    TRY(allocate(m,EA_LOC_591D6));
    cpu_time(16,16,16,16,10,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, clr.b, addq.w, bra.w, rts */
    pw(m,EA_DRAW_DELAYED_POSITION,0x1f0);                                            /* loc_58B64 */
    pw(m,EA_DRAW_DELAYED_ROWCOUNT,0xf);
    pb(m,EA_PALETTE_CYCLE_COUNTERS,0);
    addw(m,EA_EVENTS_ROUTINE_FG,4);
    return S3K_OK;                                                                   /* bra.w locret_58C7E */
loc_58B7C:
    cpu_time(8,8,20);                                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr Draw_PlaneVertBottomUp */
    TRY(s3k_draw_plane_vert_bottom_up(m,draw,0x200,0x100,&remaining));
    cpu_time((remaining&0x8000u)?12:10);                                            /* TONGARA-EXTRAS: 68000 time: bpl.w */
    if(!(remaining&0x8000u))cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
    if(!(remaining&0x8000u))return S3K_OK;                                           /* bpl.w locret_58C7E */
    cpu_time(16,24,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: clr.w, clr.l, clr.w, addq.w */
    pw(m,EA_CAMERA_Y_POS_COPY,0);
    pl(m,EA_CAMERA_Y_POS,0);
    pw(m,EA_CAMERA_X_POS,0);
    addw(m,EA_EVENTS_ROUTINE_FG,4);
loc_58B9E:
    cpu_movem_l(4,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_5B18E */
    TRY(s3k_ending_ea_credits(v));                                                   /* jsr sub_5B18E */
    cpu_movem_l(4,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(16,gb(m,EA_SUPER_EMERALD_COUNT)>=7u?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if(gb(m,EA_SUPER_EMERALD_COUNT)<7u)cpu_time(16,gb(m,EA_CHAOS_EMERALD_COUNT)<7u?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    if(gb(m,EA_SUPER_EMERALD_COUNT)>=7u||gb(m,EA_CHAOS_EMERALD_COUNT)>=7u){          /* bhs.s loc_58BBC / blo.s loc_58C1A */
        /* loc_58BBC */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_592EE */
        TRY(s3k_ssz2_ending_palette(m,1));                                           /* jsr sub_592EE */
        cpu_time(12,gw(m,EA_UNKFAAE)==0?10:12);                                     /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
        if(gw(m,EA_UNKFAAE)==0)cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: rts */
        if(gw(m,EA_UNKFAAE)==0)return S3K_OK;
        uint16_t d0=gw(m,EA_SK_ALONE_FLAG)!=0?0x14c0u:0x1660u;                        /* loc_58BD6 */
        cpu_time(8,12,gw(m,EA_SK_ALONE_FLAG)!=0?10:8);                              /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, bne.s */
        if(gw(m,EA_SK_ALONE_FLAG)==0)cpu_time(8);                                   /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,d0!=gw(m,EA_CAMERA_Y_POS)?10:12);                               /* TONGARA-EXTRAS: 68000 time: cmp.w, bne.w */
        if(d0==gw(m,EA_CAMERA_Y_POS))cpu_time(12,gw(m,EA_EVENTS_ROUTINE_BG)!=0?10:12);/* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
        if(d0!=gw(m,EA_CAMERA_Y_POS)||gw(m,EA_EVENTS_ROUTINE_BG)!=0)cpu_time(16);   /* TONGARA-EXTRAS: 68000 time: rts */
        if(d0!=gw(m,EA_CAMERA_Y_POS))return S3K_OK;
        if(gw(m,EA_EVENTS_ROUTINE_BG)!=0)return S3K_OK;
        cpu_time(16,12,8,12,16,12,12,12,8,4);                                       /* TONGARA-EXTRAS: 68000 time: clr.b, move.w, addi.w, move.w, clr.w, and.w, move.w, lea, lea, moveq */
        for(unsigned i=0;i<0x18u;i++)cpu_time(20,i==0x17u?14:10);                   /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        cpu_time(16,10,16);                                                         /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s, rts */
        pb(m,EA_UNKFAB9,0);
        d0=(uint16_t)(gw(m,EA_CAMERA_Y_POS_BG_COPY)+0x100u);
        pw(m,EA_CAMERA_Y_POS_BG_COPY,d0);
        pw(m,EA_CAMERA_Y_POS_BG_COPY+2u,0);
        pw(m,EA_CAMERA_Y_POS_BG_ROUNDED,(uint16_t)(d0&gw(m,EA_CAMERA_Y_POS_MASK)));
        TRY(copy_rom(m,EA_PAL_ENDING2,EA_NORMAL_PALETTE_LINE_2,0x60));              /* loc_58C0E */
        addw(m,EA_EVENTS_ROUTINE_BG,4);
        return S3K_OK;
    }
    /* loc_58C1A */
    cpu_time(12,gw(m,EA_EVENTS_FG_4)==0?10:8);                                      /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(gw(m,EA_EVENTS_FG_4)==0)cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if(gw(m,EA_EVENTS_FG_4)==0)return S3K_OK;
    cpu_time(12,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    for(unsigned i=0;i<0x18u;i++)cpu_time(20,i==0x17u?14:10);                       /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w */
    TRY(copy_rom(m,EA_PAL_ENDING1,EA_NORMAL_PALETTE_LINE_2,0x60));                  /* loc_58C2C */
    pw(m,EA_DRAW_DELAYED_POSITION,0x7f0);
    pw(m,EA_DRAW_DELAYED_ROWCOUNT,0xf);
    addw(m,EA_EVENTS_ROUTINE_FG,4);
loc_58C42:
    cpu_time(4,8,20);                                                               /* TONGARA-EXTRAS: 68000 time: moveq, move.w, jsr Draw_PlaneVertBottomUp */
    TRY(s3k_draw_plane_vert_bottom_up(m,draw,0,0x700,&remaining));
    cpu_time((remaining&0x8000u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: bpl.s */
    if(!(remaining&0x8000u))cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(8,12,12,16,12,16);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, clr.w, move.w, addq.w */
    if(!(remaining&0x8000u))return S3K_OK;
    pw(m,EA_CAMERA_Y_POS_COPY,0x720);
    pw(m,EA_CAMERA_Y_POS,0x720);
    pw(m,EA_CAMERA_Y_POS+2u,0);
    pw(m,EA_CAMERA_Y_POS_ROUNDED,0x720);
    addw(m,EA_EVENTS_ROUTINE_FG,4);
loc_58C68:
    return ssz2_foreground(m,draw);
}
