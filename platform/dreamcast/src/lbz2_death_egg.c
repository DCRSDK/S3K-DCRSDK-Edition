/* Original Death Egg acceleration and screen/ship/water displacement. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
static uint16_t w(S3kMemory*m,uint32_t a){return s3k_be16(RAM(m,a));}
static void put(S3kMemory*m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
S3kResult s3k_lbz2_end_falling_accel(S3kMemory*m){
    if(!m)return S3K_BAD_ARGUMENT;
    uint16_t speed=w(m,0xffffeea2u);
    cpu_time(12,speed?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: LBZ2_EndFallingAccel: tst.w, beq.s */
    if(speed) cpu_time(20,10,16);                                                   /* TONGARA-EXTRAS: 68000 time: subi.w, bra.s, rts */
    if(speed)put(m,0xffffeea2u,(uint16_t)(speed-0x100u));else {uint32_t v=s3k_be32(RAM(m,0xffffee9cu));
        int faster=(v^0x80000000u)>(0xfffe8000u^0x80000000u);                       /* TONGARA-EXTRAS: 68000 time */
        cpu_time(24,faster?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_54AA2: cmpi.l, ble.s */
        if(faster) cpu_time(32);                                                    /* TONGARA-EXTRAS: 68000 time: subi.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_54AB4: rts */
        if((v^0x80000000u)>(0xfffe8000u^0x80000000u))s3k_put32(RAM(m,0xffffee9cu),v-0x100u);}return S3K_OK;
}
S3kResult s3k_lbz2_death_egg_move_screen(S3kMemory*m){
    if(!m)return S3K_BAD_ARGUMENT;
    int dying=*RAM(m,S3K_RAM_PLAYER_1+5u)>=6;                                       /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,dying?10:12);                                                       /* TONGARA-EXTRAS: 68000 time: LBZ2_DeathEggMoveScreen: cmpi.b, bhs.w */
    if(dying) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: locret_54A92: rts */
    if(*RAM(m,S3K_RAM_PLAYER_1+5u)>=6)return S3K_OK;
    uint8_t*lock=RAM(m,S3K_RAM_SCROLL_LOCK);
    cpu_time(12,*lock?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(*lock){uint16_t distance=(uint16_t)(w(m,S3K_RAM_PLAYER_1+16u)-w(m,S3K_RAM_CAMERA_X));
        cpu_time(12,12,8,distance>=0xa0?8:10);                                      /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, subi.w, bcs.s */
        if(distance>=0xa0) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: add.w */
        if(distance>=0xa0)put(m,S3K_RAM_CAMERA_X,(uint16_t)(w(m,S3K_RAM_CAMERA_X)+distance-0xa0u));
        int edge_x=w(m,S3K_RAM_CAMERA_X)>=0x4390u,edge_y=w(m,S3K_RAM_CAMERA_Y)>=0x668u; /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,edge_x?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_549E8: cmpi.w, bhs.s */
        if(!edge_x) cpu_time(16,edge_y?8:10);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(edge_x || edge_y) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: loc_549F8: clr.b */
        if(w(m,S3K_RAM_CAMERA_X)>=0x4390u || w(m,S3K_RAM_CAMERA_Y)>=0x668u)*lock=0;}
    uint16_t timer=w(m,0xffffeee0u);
    cpu_time(12,timer?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_549FC: tst.w, beq.s */
    if(timer) cpu_time(16,10,16);                                                   /* TONGARA-EXTRAS: 68000 time: subq.w, bra.w, rts */
    if(timer){put(m,0xffffeee0u,(uint16_t)(timer-1));return S3K_OK;}
    cpu_time(16,w(m,S3K_RAM_CAMERA_X)>=0x4390u?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_54A0A: cmpi.w, blo.s */
    if(w(m,S3K_RAM_CAMERA_X)>=0x4390u) cpu_time(12,12);                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    if(w(m,S3K_RAM_CAMERA_X)>=0x4390u)put(m,S3K_RAM_CAMERA_MIN_X,w(m,S3K_RAM_CAMERA_MAX_X));
    cpu_time(16,w(m,S3K_RAM_CAMERA_Y)>=0x668u?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_54A1A: cmpi.w, blo.s */
    if(w(m,S3K_RAM_CAMERA_Y)>=0x668u) cpu_time(12,12);                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    if(w(m,S3K_RAM_CAMERA_Y)>=0x668u)put(m,S3K_RAM_CAMERA_MIN_Y,w(m,S3K_RAM_CAMERA_MAX_Y));
    cpu_time(8,4,12,20,8,4,12,12,8,12,*lock?10:8);                                  /* TONGARA-EXTRAS: 68000 time: loc_54A2A: lea, moveq, move.w, add.l, move.w, move.w, sub.w, move.w, move.w, tst.b, bne.s */
    if(!*lock) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(24,12,4,12,12,12,*lock?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_54A50: add.l, move.w, move.w, sub.w, move.w, tst.b, beq.s */
    if(*lock) cpu_time(12,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: movea.w, add.w, add.w */
    uint32_t v=s3k_be32(RAM(m,0xffffeed4u))+w(m,0xffffeea2u);s3k_put32(RAM(m,0xffffeed4u),v);uint16_t dy=(uint16_t)((v>>16)-w(m,0xffffeedcu));put(m,0xffffeedcu,(uint16_t)(v>>16));uint32_t velocity=*lock?0x2200u:s3k_be32(RAM(m,0xffffee9cu));v=s3k_be32(RAM(m,0xffffeed8u))+velocity;s3k_put32(RAM(m,0xffffeed8u),v);uint16_t bgdy=(uint16_t)((v>>16)-w(m,0xffffeedeu));put(m,0xffffeedeu,(uint16_t)(v>>16));
    if(*lock){uint32_t ship=(uint32_t)s3k_signed16(w(m,0xffffeed2u));put(m,ship+20u,(uint16_t)(w(m,ship+20u)+dy));put(m,S3K_RAM_CAMERA_Y,(uint16_t)(w(m,S3K_RAM_CAMERA_Y)+dy));}
    uint16_t water=(uint16_t)(w(m,S3K_RAM_TARGET_WATER_LEVEL)+dy+bgdy);
    cpu_time(12,4,4,8,water>=0xf00?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_54A74: move.w, add.w, add.w, cmpi.w, blo.s */
    if(water>=0xf00) cpu_time(8);                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,12,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: loc_54A86: move.w, move.w, add.w, rts */
    if(water>=0xf00)water=0xf80;
    put(m,S3K_RAM_TARGET_WATER_LEVEL,water);put(m,0xffffeee6u,(uint16_t)(dy+bgdy));return S3K_OK;
}

#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static S3kResult death_draw(S3kMemory*m,S3kTileDraw*draw,int accelerate){
    if(accelerate) cpu_time(18);                                                    /* TONGARA-EXTRAS: 68000 time: sub_545DA: jsr LBZ2_EndFallingAccel */
    if(accelerate){TRY(s3k_lbz2_end_falling_accel(m));}
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_545DE: jsr LBZ2_DeathEggMoveScreen */
    TRY(s3k_lbz2_death_egg_move_screen(m));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr LBZ2_DeathEggDeform */
    TRY(s3k_lbz2_death_egg_deform(m));
    cpu_time(8,8,4,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jsr Draw_TileRow */
    TRY(s3k_draw_tile_row(m,draw,S3K_RAM_CAMERA_BG_Y_COPY,S3K_RAM_CAMERA_BG_Y_ROUNDED,0,32));
    cpu_time(12,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr ApplyDeformation */
    S3kDeformation d={0x23ef04u,S3K_RAM_HSCROLL_TABLE,0,0,0,0};TRY(s3k_apply_deformation(m,&d));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp ShakeScreen_Setup */
    return s3k_shake_screen_setup(m);
}
S3kResult s3k_lbz2_death_egg_event(S3kMemory*m,S3kTileDraw*draw,S3kZ80Bus bus,void*user,int*skip){
    if(!m || !draw || !skip)return S3K_BAD_ARGUMENT;
    *skip=0;uint16_t phase=w(m,0xffffeec2u);
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: LBZ2_BackgroundEvent: move.w, jmp, bra.w */
    if(phase==8) cpu_time(12,10,16,16,20,8,12,8,12,12,16,16,24,16,16,16);           /* TONGARA-EXTRAS: 68000 time: LBZ2BGE_Normal: tst.w, bne.s, loc_544C6: clr.w, move.w, move.w, move.w, move.w, move.w, move.w, move.w, move.w, move.w, move.l, st, st, addq.w */
    if(phase==8){put(m,0xffffeec6u,0);put(m,draw->layout,w(m,draw->layout+8u));put(m,draw->layout+4u,w(m,draw->layout+12u));put(m,S3K_RAM_CAMERA_MAX_X,0x4390);put(m,S3K_RAM_CAMERA_MAX_Y,0x668);put(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS,0x668);put(m,0xffffeee0u,60);put(m,0xffffeea2u,0x1e00);s3k_put32(RAM(m,0xffffee9cu),0x6200);*RAM(m,S3K_RAM_SCROLL_LOCK)=255;*RAM(m,0xffffef40u)=255;put(m,0xffffeec2u,12);phase=12;}
    if(phase==12){
        cpu_time(12,w(m,0xffffef40u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: LBZ2BGE_DeathEgg: tst.w, beq.s */
        if(w(m,0xffffef40u)){
            int shaking=w(m,S3K_RAM_SCREEN_SHAKE_FLAG)!=0;                          /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,shaking?10:8);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
            if(!shaking) cpu_time(16,10);                                           /* TONGARA-EXTRAS: 68000 time: clr.w, bra.s */
            int rumble=shaking && ((w(m,S3K_RAM_LEVEL_FRAME_COUNTER)-1u)&15u)==0;   /* TONGARA-EXTRAS: 68000 time */
            if(shaking) cpu_time(12,4,8,rumble?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_5451A: move.w, subq.w, andi.w, bne.s */
            if(rumble) cpu_time(4,20);                                              /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
            if(!w(m,S3K_RAM_SCREEN_SHAKE_FLAG))put(m,0xffffef40u,0);else if(((w(m,S3K_RAM_LEVEL_FRAME_COUNTER)-1u)&15u)==0){TRY(s3k_play_sfx(m,0xcd,bus,user));}}
        cpu_time(12,w(m,0xffffeec6u)?12:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_5452E: tst.w, beq.w */
        if(w(m,0xffffeec6u)) cpu_time(18);                                          /* TONGARA-EXTRAS: 68000 time: jsr LBZ2_EndFallingAccel */
        if(w(m,0xffffeec6u)){TRY(s3k_lbz2_end_falling_accel(m));
            cpu_time(12,(w(m,0xffffee9cu)&0x8000u)?12:10);                          /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.w */
            if(w(m,0xffffee9cu)&0x8000u) cpu_time(16,16,16,16,16,10);               /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, move.w, clr.b, addq.w, bra.w */
            if(w(m,0xffffee9cu)&0x8000u){put(m,0xffffeec6u,0);put(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT,27);put(m,S3K_RAM_SPECIAL_VINT_ROUTINE,16);*RAM(m,S3K_RAM_WATER_FLAG)=0;put(m,0xffffeec2u,16);}}return death_draw(m,draw,0);}
    if(phase==16){
        cpu_time(12,w(m,S3K_RAM_SPECIAL_VINT_ROUTINE)?10:8);                        /* TONGARA-EXTRAS: 68000 time: LBZ2BGE_PlatformDetach: tst.w, bne.s */
        if(w(m,S3K_RAM_SPECIAL_VINT_ROUTINE))return death_draw(m,draw,1);
        cpu_time(12,8,(w(m,S3K_RAM_LEVEL_FRAME_COUNTER)&3u)?10:8);                  /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, bne.s */
        if(!(w(m,S3K_RAM_LEVEL_FRAME_COUNTER)&3u)){uint16_t scroll=w(m,0xffffeee8u);
            cpu_time(12,8,scroll>=40?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blo.s */
            if(scroll>=40) cpu_time(16,16,12,8,12,16,16,16,12,12,12,16,10);         /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, movea.w, lea, clr.b, clr.b, clr.b, adda.w, clr.b, clr.b, clr.b, addq.w, bra.s */
            else cpu_time(4,12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_545A4: addq.w, move.w */
            if(scroll>=40){put(m,0xffffeee8u,0);put(m,S3K_RAM_SPECIAL_VINT_ROUTINE,24);uint32_t row=(uint32_t)s3k_signed16(w(m,draw->layout+0x2au))+0x87u;for(unsigned i=0;i<3;i++)*RAM(m,row+i)=0;row+=(uint32_t)s3k_signed16(w(m,draw->layout-10u));for(unsigned i=0;i<3;i++)*RAM(m,row+i)=0;put(m,0xffffeec2u,20);phase=20;}else put(m,0xffffeee8u,(uint16_t)(scroll+1u));}
        if(phase==16) cpu_time(18);                                                 /* TONGARA-EXTRAS: 68000 time: loc_545AA: bsr.s sub_545DA */
        if(phase==16){TRY(death_draw(m,draw,1));
            cpu_time(20,20,12,16,8,16);                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, add.w, addq.w, rts */
            put(m,S3K_RAM_V_SCROLL_VALUE,(uint16_t)(w(m,S3K_RAM_CAMERA_Y_COPY)+w(m,0xffffeee8u)));put(m,S3K_SETUP_V_SCROLL_VALUE_BG,w(m,S3K_RAM_CAMERA_BG_Y_COPY));*skip=1;return S3K_OK;}}
    if(phase==20){
        cpu_time(12,w(m,0xffffeec6u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: LBZ2BGE_Falling: tst.w, beq.s */
        if(w(m,0xffffeec6u)) cpu_time(16,20,16,16);                                 /* TONGARA-EXTRAS: 68000 time: st, move.w, subq.w, rts */
        if(!w(m,0xffffeec6u))return death_draw(m,draw,1);
        *RAM(m,S3K_RAM_SCROLL_LOCK)=255;put(m,S3K_RAM_CAMERA_Y_COPY,w(m,S3K_RAM_CAMERA_Y));put(m,S3K_RAM_CAMERA_Y,(uint16_t)(w(m,S3K_RAM_CAMERA_Y)-2u));return S3K_OK;}
    return S3K_UNMAPPED;
}
