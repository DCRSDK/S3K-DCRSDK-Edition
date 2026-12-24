/* IceCap native stage logic; all art/layout data remains in the supplied ROM. */
#include "s3k_icz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do { S3kResult result_=(e);if(result_!=S3K_OK)return result_; } while(0)
/* ICZ1_ScreenInit, including the original retained Knuckles entry branch. */
S3kResult s3k_icz1_screen_init(S3kVdp *v,const S3kTileDraw *draw) {
    if(!v || !v->memory || !draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    int star=*RAM(m,S3K_RAM_LAST_STAR_POST)!=0,knuckles=s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,star?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(!star)cpu_time(16,knuckles?8:10);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if(!star && knuckles)cpu_time(20);                                              /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    if(!*RAM(m,S3K_RAM_LAST_STAR_POST) && s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u) {
        uint32_t object;uint16_t counter;int found;
        TRY(s3k_allocate_object(m,&object,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found) {
            cpu_time(20,16,16,8,12,12,8,12,12);                                     /* TONGARA-EXTRAS: 68000 time: move.l to move.w */
            s3k_put32(RAM(m,object),0x53ad4u); /* Obj_ICZTeleporter */
            s3k_put16(RAM(m,S3K_RAM_PLAYER_1+16u),0x3640u);
            s3k_put16(RAM(m,S3K_RAM_PLAYER_1+20u),0x660u);
            s3k_put16(RAM(m,S3K_RAM_CAMERA_COPY),0x35a0u);
            s3k_put16(RAM(m,S3K_RAM_CAMERA_X),0x35a0u);
            s3k_put16(RAM(m,S3K_RAM_CAMERA_Y_COPY),0x5fbu);
            s3k_put16(RAM(m,S3K_RAM_CAMERA_Y),0x5fbu);
        }
    }
    cpu_time(16,16,16,18);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, jsr Reset_TileOffsetPositionActual */
    s3k_put16(RAM(m,0xffffeeaau),0x7ffu); /* Screen_Y_wrap_value */
    s3k_put16(RAM(m,S3K_RAM_CAMERA_Y_MASK),0x7f0u);
    s3k_put16(RAM(m,S3K_RAM_LAYOUT_ROW_MASK),0x3cu);
    uint16_t x,y;TRY(s3k_reset_tile_position_actual(m,&x,&y));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);
}

static uint16_t word(S3kMemory *m,uint32_t a){return s3k_be16(RAM(m,a));}
static void put(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
static uint32_t asr32(uint32_t v,unsigned n){return (v>>n)|((v&0x80000000u)?(~0u<<(32u-n)):0u);}
static uint16_t asr16(uint16_t v,unsigned n){return (uint16_t)asr32((uint32_t)(int32_t)s3k_signed16(v),n);}
/* Palette operands are loaded from original ROM instructions, not embedded assets. */
S3kResult s3k_icz1_set_palette(S3kMemory *m,int indoor){
    if(!m)return S3K_BAD_ARGUMENT;
    unsigned count=indoor?5u:7u;uint32_t code=indoor?0x23ded6u:0x23de96u;
    cpu_time(12,(*RAM(m,S3K_RAM_GAME_MODE)&128u)?10:8);                             /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    for(unsigned dest=0;dest<2;dest++){
        if(!dest && (*RAM(m,S3K_RAM_GAME_MODE)&128u))continue;
        uint32_t at=(dest?0xfffffce0u:0xfffffc60u)+2u;
        if(!dest)cpu_time(8,18);                                                    /* TONGARA-EXTRAS: 68000 time: lea, bsr.s */
        else cpu_time(8);                                                           /* TONGARA-EXTRAS: 68000 time: lea */
        if(indoor)cpu_time(20,20,20,20,20,12,16);                                   /* TONGARA-EXTRAS: 68000 time: the colours, rts */
        else cpu_time(20,20,20,20,20,20,20,12,16);                                  /* TONGARA-EXTRAS: 68000 time: the colours, rts */
        for(unsigned i=0;i<count;i++){
            const uint8_t *p;TRY(s3k_rom_slice(&m->rom,code+6u*i+2u,4,&p));
            s3k_put32(RAM(m,at+4u*i),s3k_be32(p));
        }
        const uint8_t *p;TRY(s3k_rom_slice(&m->rom,code+6u*count+2u,2,&p));put(m,at+4u*count,s3k_be16(p));
    }return S3K_OK;
}
S3kResult s3k_icz1_intro_deform(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(8,12,8,8,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, move.w, jsr Adjust_BGDuringLoop */
    TRY(s3k_adjust_bg_during_loop(m,0xffffeeb4u,word(m,S3K_RAM_CAMERA_Y_COPY),0x400u,0x800u));
    put(m,S3K_RAM_CAMERA_BG_Y_COPY,asr16(word(m,0xffffeeb6u),7));
    uint16_t shake=word(m,S3K_SETUP_SCREEN_SHAKE_OFFSET);
    uint32_t position=asr32((uint32_t)(uint16_t)(word(m,S3K_RAM_CAMERA_COPY)-shake)<<16,5),step=position,acceleration=0;
    position+=(uint32_t)shake<<16;
    cpu_time(12,20,12,12,12,4,4,4,18,4,4,4,4,8,4,4,18);                             /* TONGARA-EXTRAS: 68000 time: move.w to bsr.s sub_53996 */
    for(unsigned i=0;i<5;i++)cpu_time(4,8,4,8,8,16,i<4u?10:14);                     /* TONGARA-EXTRAS: 68000 time: sub_53996: swap to dbf */
    cpu_time(16,8,4,10,8,16,32,4);                                                  /* TONGARA-EXTRAS: 68000 time: rts, add.l, move.l, asr.l, add.l, move.l, addi.l, moveq */
    for(unsigned i=0;i<9;i++)cpu_time(4,8,4,8,8,16,i<8u?10:14);                     /* TONGARA-EXTRAS: 68000 time: sub_53996: swap to dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    uint32_t at=S3K_RAM_HSCROLL_TABLE;
    for(unsigned i=0;i<5;i++,at+=2){put(m,at,(uint16_t)(position>>16));position+=step;step+=acceleration;acceleration+=0x800u;}
    position+=step;step+=asr32(step,1);
    acceleration=s3k_be32(RAM(m,at+0x12u));s3k_put32(RAM(m,at+0x12u),acceleration+0x800u);
    for(unsigned i=0;i<9;i++,at+=2){put(m,at,(uint16_t)(position>>16));position+=step;step+=acceleration;acceleration+=0x800u;}
    return S3K_OK;
}
S3kResult s3k_icz1_deform(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(12,8,12,8,12,12,8,8,12,8,12,16);                                       /* TONGARA-EXTRAS: 68000 time: ICZ1_Deform: move.w to rts */
    uint16_t y=asr16(word(m,S3K_RAM_CAMERA_Y_COPY),1);put(m,S3K_RAM_CAMERA_BG_Y_COPY,y);put(m,0xffffeee4u,asr16(y,1));
    uint16_t x=(uint16_t)(asr16(word(m,S3K_RAM_CAMERA_COPY),1)-0x1d80u);put(m,S3K_RAM_CAMERA_BG_X_COPY,x);put(m,0xffffeee2u,asr16(x,1));return S3K_OK;
}
S3kResult s3k_icz1_background_init(S3kVdp *v,const S3kTileDraw *draw){
    if(!v || !v->memory || !draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    cpu_time(4,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    for(unsigned i=0;i<8;i++)cpu_time(16,8,i<7u?10:14);                             /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, dbf */
    for(unsigned i=0;i<8;i++)put(m,draw->layout+4u*i+0x20u,word(m,draw->layout+4u*i));
    uint16_t y=word(m,S3K_RAM_CAMERA_Y_COPY);put(m,0xffffeeb4u,y);put(m,0xffffeeb6u,y);
    int indoor=word(m,S3K_RAM_CAMERA_X)>=0x3940u;
    cpu_time(20,20,16,indoor?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, cmpi.w, bhs.s */
    if(!indoor)cpu_time(16,word(m,S3K_RAM_CAMERA_X)<0x3580u?10:8);                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if(!indoor && word(m,S3K_RAM_CAMERA_X)>=0x3580u)cpu_time(20);                   /* TONGARA-EXTRAS: 68000 time: addi.w */
    if(indoor)cpu_time(16,16,20);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, st, jsr ICZ1_SetIndoorPal */
    else cpu_time(16,20);                                                           /* TONGARA-EXTRAS: 68000 time: clr.w, jsr ICZ1_SetIntroPal */
    if(indoor){put(m,0xffffeec2u,0x10u);*RAM(m,0xffffeee8u)=255;}
    else{if(word(m,S3K_RAM_CAMERA_X)>=0x3580u)put(m,0xffffeeb6u,(uint16_t)(y+0x2800u));put(m,0xffffeee8u,0);}
    TRY(s3k_icz1_set_palette(m,indoor));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr ICZ1_Deform or ICZ1_IntroDeform */
    TRY(indoor?s3k_icz1_deform(m):s3k_icz1_intro_deform(m));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    uint16_t x;TRY(s3k_reset_tile_position_eff(m,&x,&y));
    if(indoor)cpu_time(18);                                                         /* TONGARA-EXTRAS: 68000 time: jsr Refresh_PlaneFull */
    else cpu_time(8,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jsr Refresh_PlaneFull */
    TRY(s3k_refresh_plane_full(v,draw,indoor?x:0x1880u,y));
    if(indoor)cpu_time(10);                                                         /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
    else cpu_time(12,8,10);                                                         /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp ApplyDeformation */
    if(indoor)return s3k_plain_deformation(m);
    S3kDeformation state={0x23defau,S3K_RAM_HSCROLL_TABLE,0,0,0,0};return s3k_apply_deformation(m,&state);
}

/* AnimateTiles_ICZ: scroll-indexed dynamic strips, followed by original AniPLC. */
S3kResult s3k_icz_animate_tiles(S3kMemory *m,uint32_t scripts){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *cache=RAM(m,S3K_RAM_ANIM_COUNTERS);unsigned shift=(word(m,0xffffeee2u)-word(m,S3K_RAM_CAMERA_BG_X_COPY))&31u;int queued;
    cpu_time(8,4,12,12,8,12,cache[1]!=shift?8:10);                                  /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.w, sub.w, andi.w, cmp.b, beq.s */
    if(cache[1]!=shift){
        cache[1]=(uint8_t)shift;uint16_t base=(uint16_t)((shift&7u)<<9),source=(uint16_t)(base+((shift&24u)<<4));
        const uint8_t *p;TRY(s3k_rom_slice(&m->rom,0x27cbcu+((shift&24u)>>1),4,&p));uint16_t first=s3k_be16(p),second=s3k_be16(p+2);
        cpu_time(12,4,4,8,20,4,8,4,14,4,8,12,12,8,8,4,8,4,4,20);                    /* TONGARA-EXTRAS: 68000 time: move.b to jsr Add_To_DMA_Queue */
        TRY(s3k_dma_queue_add(m,0x2b8580u+source,0x21c0u,first,&queued));
        cpu_time(4,8,4,8,second?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.l, add.l, move.w, move.w, beq.s */
        if(second)cpu_time(4,4,20);                                                 /* TONGARA-EXTRAS: 68000 time: add.w, add.w, jsr Add_To_DMA_Queue */
        if(second)TRY(s3k_dma_queue_add(m,0x2b8580u+base,(uint16_t)(0x21c0u+first*2u),second,&queued));
    }
    cpu_time(8,12,*RAM(m,S3K_RAM_CURRENT_ZONE+1u)?10:12);                           /* TONGARA-EXTRAS: 68000 time: addq.w, tst.b, bne.w */
    if(!*RAM(m,S3K_RAM_CURRENT_ZONE+1u)){
        uint16_t y=word(m,S3K_RAM_CAMERA_BG_Y_COPY),quarter=word(m,0xffffeee4u);unsigned phase=(quarter-y)&63u;
        cpu_time(4,12,12,4,8,12,cache[3]!=phase?12:10);                             /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, neg.w, andi.w, cmp.b, beq.w */
        if(cache[3]!=phase){cache[3]=(uint8_t)phase;
            cpu_time(12,4,4,16,8,8,20);                                             /* TONGARA-EXTRAS: 68000 time: move.b to jsr Add_To_DMA_Queue */
            TRY(s3k_dma_queue_add(m,0x2b9580u+phase*4u,0x2440u,0x80u,&queued));
            uint16_t half=asr16(quarter,1),fourth=asr16(half,1);
            cpu_time(4,12,12,8,4,8,4,4,8,4,4,16,8,8,20);                            /* TONGARA-EXTRAS: 68000 time: moveq to jsr Add_To_DMA_Queue */
            phase=(half+fourth-y)&31u;TRY(s3k_dma_queue_add(m,0x2b9780u+phase*4u,0x2540u,0x40u,&queued));
            cpu_time(4,12,12,8,4,4,8,4,4,16,8,8,20);                                /* TONGARA-EXTRAS: 68000 time: moveq to jsr Add_To_DMA_Queue */
            phase=(half-y)&15u;TRY(s3k_dma_queue_add(m,0x2b9880u+phase*4u,0x25c0u,0x20u,&queued));
            cpu_time(4,12,12,10,4,4,8,4,4,16,8,8,20);                               /* TONGARA-EXTRAS: 68000 time: moveq to jsr Add_To_DMA_Queue */
            phase=(asr16(quarter,2)-y)&7u;TRY(s3k_dma_queue_add(m,0x2b9900u+phase*4u,0x2600u,0x10u,&queued));
        }
    }
    cpu_time(8,10);                                                                 /* TONGARA-EXTRAS: 68000 time: addq.w, bra.w */
    return s3k_animate_tiles_scripts(m,scripts,S3K_RAM_ANIM_COUNTERS+4u);
}

/* Original foreground drawing/shake gates for all six ICZ1 event phases. */
S3kResult s3k_icz1_screen_event(S3kMemory *m,S3kTileDraw *draw){
    if(!m || !draw)return S3K_BAD_ARGUMENT;
    uint16_t phase=word(m,0xffffeec2u);if(phase>20u || (phase&3u))return S3K_UNMAPPED;
    int shake=word(m,S3K_RAM_SCREEN_SHAKE_FLAG)!=0,locked=*RAM(m,0xfffff7cau)!=0;   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    if(!phase) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,shake?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if(shake) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,locked?10:8);                                               /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if(!locked) cpu_time(16,16);                                            /* TONGARA-EXTRAS: 68000 time: st, clr.w */
        } /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,16,10);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, add.w, bra.s */
    } /* TONGARA-EXTRAS: 68000 time */
    if(phase==4u)cpu_time(12,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, add.w */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp DrawTilesAsYouMove */
    if(!phase){if(word(m,S3K_RAM_SCREEN_SHAKE_FLAG) && !*RAM(m,0xfffff7cau)){*RAM(m,0xfffff7cau)=255;put(m,0xfffff602u,0);}put(m,S3K_RAM_CAMERA_COPY,(uint16_t)(word(m,S3K_RAM_CAMERA_COPY)+word(m,S3K_SETUP_SCREEN_SHAKE_OFFSET)));}
    else if(phase==4u)put(m,S3K_RAM_CAMERA_Y_COPY,(uint16_t)(word(m,S3K_RAM_CAMERA_Y_COPY)+word(m,S3K_SETUP_SCREEN_SHAKE_OFFSET)));
    return s3k_draw_tiles_as_you_move(m,draw);
}
S3kResult s3k_icz1_big_snow_fall(S3kMemory *m,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    int falling=s3k_signed16(word(m,0xffffeed2u))>-0x12e,sound=!((word(m,S3K_RAM_LEVEL_FRAME_COUNTER)-1u)&15u); /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,falling?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, ble.s */
    if(falling)cpu_time(16,32,16,24,12,4,8,sound?8:10);                             /* TONGARA-EXTRAS: 68000 time: st to bne.s */
    if(falling && sound)cpu_time(4,20);                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if(!falling)cpu_time(12,(word(m,S3K_RAM_SCREEN_SHAKE_FLAG)&0x8000u)?8:10);      /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if(!falling && (word(m,S3K_RAM_SCREEN_SHAKE_FLAG)&0x8000u))cpu_time(16,16);     /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    if(s3k_signed16(word(m,0xffffeed2u))>-0x12e){
        *RAM(m,S3K_RAM_SCREEN_SHAKE_FLAG)=255;
        uint32_t speed=s3k_be32(RAM(m,0xffffeed6u))+0x2400u;s3k_put32(RAM(m,0xffffeed6u),speed);s3k_put32(RAM(m,0xffffeed2u),s3k_be32(RAM(m,0xffffeed2u))-speed);
        if(!((word(m,S3K_RAM_LEVEL_FRAME_COUNTER)-1u)&15u))TRY(s3k_play_sfx(m,0x6f,bus,user));
        if(sound)cpu_time(10);                                                      /* TONGARA-EXTRAS: 68000 time: bra.s */
    }else if(word(m,S3K_RAM_SCREEN_SHAKE_FLAG)&0x8000u){put(m,S3K_RAM_SCREEN_SHAKE_FLAG,4);put(m,0xffffeed2u,0xfed2u);}
    cpu_time(12,8,12,12,12,8,12,16);                                                /* TONGARA-EXTRAS: 68000 time: move.w to rts */
    put(m,S3K_RAM_CAMERA_BG_Y_COPY,(uint16_t)(word(m,S3K_RAM_CAMERA_Y_COPY)-0x460u+word(m,0xffffeed2u)));
    put(m,S3K_RAM_CAMERA_BG_X_COPY,(uint16_t)(word(m,S3K_RAM_CAMERA_COPY)-0x1d40u));return S3K_OK;
}
static S3kResult opening_bg_draw(S3kMemory *m,S3kTileDraw *draw,int shake){
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr DrawBGAsYouMove */
    TRY(s3k_draw_bg_as_you_move(m,draw));
    cpu_time(shake?18:10);                                                          /* TONGARA-EXTRAS: 68000 time: jsr or jmp PlainDeformation */
    TRY(s3k_plain_deformation(m));
    if(shake)cpu_time(10);                                                          /* TONGARA-EXTRAS: 68000 time: jmp ShakeScreen_Setup */
    return shake?s3k_shake_screen_setup(m):S3K_OK;}
static S3kResult opening_intro_draw(S3kMemory *m,S3kTileDraw *draw){
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr ICZ1_IntroDeform */
    TRY(s3k_icz1_intro_deform(m));
    cpu_time(8,8,8,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, moveq, jsr Draw_TileRow */
    TRY(s3k_draw_tile_row(m,draw,S3K_RAM_CAMERA_BG_Y_COPY,S3K_RAM_CAMERA_BG_Y_ROUNDED,0x1880u,32));
    cpu_time(12,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr ApplyDeformation */
    S3kDeformation state={0x23defau,S3K_RAM_HSCROLL_TABLE,0,0,0,0};TRY(s3k_apply_deformation(m,&state));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp ShakeScreen_Setup */
    return s3k_shake_screen_setup(m);
}
/* Opening through avalanche/background restoration. Later Act1-to-Act2 load remains explicit. */
static S3kResult icz1_background_event(S3kMemory *m,S3kTileDraw *draw,S3kZ80Bus bus,void *user,S3kVdp *v){
    if(!m || !draw)return S3K_BAD_ARGUMENT;
    uint16_t phase=word(m,0xffffeec2u),remaining,x,y;
    int flag=word(m,0xffffeec6u)!=0,knuckles=word(m,S3K_RAM_PLAYER_MODE)==3u;       /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    if(!phase){
        cpu_time(12,flag?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if(!word(m,0xffffeec6u))return opening_intro_draw(m,draw);
        put(m,0xffffeec6u,0);
        cpu_time(16,16,knuckles?8:10);                                              /* TONGARA-EXTRAS: 68000 time: clr.w, cmpi.w, bne.s */
        if(knuckles)cpu_time(16,10);                                                /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        if(word(m,S3K_RAM_PLAYER_MODE)==3u){put(m,0xffffeec2u,4);return opening_intro_draw(m,draw);}
        uint32_t object;uint16_t counter;int found;TRY(s3k_allocate_object(m,&object,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        if(found)s3k_put32(RAM(m,object),0x53a34u);
        cpu_time(24,24,18);                                                         /* TONGARA-EXTRAS: 68000 time: clr.l, clr.l, jsr ICZ1_BigSnowFall */
        s3k_put32(RAM(m,0xffffeed2u),0);s3k_put32(RAM(m,0xffffeed6u),0);TRY(s3k_icz1_big_snow_fall(m,bus,user));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
        TRY(s3k_reset_tile_position_eff(m,&x,&y));
        cpu_time(16,10);                                                            /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
        put(m,0xffffeec2u,4);return opening_bg_draw(m,draw,1);
    }
    if(phase==4u){
        cpu_time(12,flag?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if(!flag)cpu_time(16,knuckles?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if(!flag && !knuckles)cpu_time(18);                                         /* TONGARA-EXTRAS: 68000 time: jsr ICZ1_BigSnowFall */
        if(flag)cpu_time(16,16,16,16);                                              /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, move.w, addq.w */
        if(!word(m,0xffffeec6u)){if(word(m,S3K_RAM_PLAYER_MODE)==3u)return opening_intro_draw(m,draw);TRY(s3k_icz1_big_snow_fall(m,bus,user));return opening_bg_draw(m,draw,1);}
        put(m,0xffffeec6u,0);put(m,S3K_RAM_DRAW_DELAYED_POSITION,0x2e0);put(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT,15);phase=8;put(m,0xffffeec2u,phase);
    }
    if(phase==12u)cpu_time(18);                                                     /* TONGARA-EXTRAS: 68000 time: jsr ICZ1_Deform */
    if(phase==8u){
        cpu_time(8,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr Draw_PlaneVertBottomUp */
        TRY(s3k_draw_plane_vert_bottom_up(m,draw,0x1880,0x200,&remaining));
        cpu_time(remaining&0x8000u?12:10);                                          /* TONGARA-EXTRAS: 68000 time: bpl.w PlainDeformation */
        if(!(remaining&0x8000u))return s3k_plain_deformation(m);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ICZ1_Deform */
        TRY(s3k_icz1_deform(m));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
        TRY(s3k_reset_tile_position_eff(m,&x,&y));
        cpu_time(8,12,12,16,16,10);                                                 /* TONGARA-EXTRAS: 68000 time: addi.w, and.w, move.w, move.w, addq.w, bra.s */
        put(m,S3K_RAM_DRAW_DELAYED_POSITION,(uint16_t)((y+0xe0u)&word(m,S3K_RAM_CAMERA_Y_MASK)));put(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT,15);put(m,0xffffeec2u,12);phase=12;
    }else if(phase==12u)TRY(s3k_icz1_deform(m));
    if(phase==12u){
        cpu_time(12,12,18);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr Draw_PlaneVertBottomUp */
        TRY(s3k_draw_plane_vert_bottom_up(m,draw,word(m,S3K_RAM_CAMERA_BG_X_COPY),word(m,S3K_RAM_CAMERA_BG_Y_COPY),&remaining));
        cpu_time(remaining&0x8000u?8:10);                                           /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if(remaining&0x8000u)cpu_time(16,20);                                       /* TONGARA-EXTRAS: 68000 time: st, jsr ICZ1_SetIndoorPal */
        if(remaining&0x8000u){*RAM(m,0xffffeee8u)=255;TRY(s3k_icz1_set_palette(m,1));put(m,0xffffeec2u,16);}
        if(remaining&0x8000u)cpu_time(16,10);                                       /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
        return opening_bg_draw(m,draw,0);
    }
    if(phase==16u){
        cpu_time(16,word(m,S3K_RAM_CAMERA_X)<0x6900u?10:8);                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(word(m,S3K_RAM_CAMERA_X)>=0x6900u){
            cpu_movem_l(4,8);                                                       /* TONGARA-EXTRAS: 68000 time: movem.l */
            cpu_time(12,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
            TRY(s3k_queue_kos(m,0x3dcfbcu,0xffff0a00u));
            cpu_time(12,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
            TRY(s3k_queue_kos(m,0x3da26au,S3K_RAM_BLOCK_TABLE+0x408u));
            cpu_time(12,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
            TRY(s3k_queue_kos_module(m,0x3daf0au,0x2440u));
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
            TRY(s3k_load_plc(m,0x20,0));
            cpu_movem_l(4,12);                                                      /* TONGARA-EXTRAS: 68000 time: movem.l */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: addq.w */
            put(m,0xffffeec2u,20);
        }
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ICZ1_Deform */
        TRY(s3k_icz1_deform(m));return opening_bg_draw(m,draw,0);
    }
    if(phase==20u){
        if(!word(m,0xffffff0eu)){
            if(!v)return S3K_BAD_ARGUMENT;
            put(m,S3K_RAM_ZONE_ACT,0x501);*RAM(m,S3K_RAM_DYNAMIC_RESIZE_ROUTINE)=0;*RAM(m,S3K_RAM_OBJECT_LOAD_ROUTINE)=0;
            *RAM(m,S3K_RAM_RING_ROUTINE)=0;*RAM(m,S3K_RAM_BOSS_FLAG)=0;*RAM(m,0xffffff97u)=0;
            TRY(s3k_clear_switches(m));TRY(s3k_load_level_data(m));TRY(s3k_load_solids(m));TRY(s3k_check_level_for_water(m));
            TRY(s3k_vdp_control_write(v,0x8014));TRY(s3k_load_palette(m,0x15,1));
            const uint32_t xs[]={S3K_RAM_PLAYER_1+16u,S3K_RAM_PLAYER_2+16u,S3K_RAM_CAMERA_X,S3K_RAM_CAMERA_COPY};
            const uint32_t ys[]={S3K_RAM_PLAYER_1+20u,S3K_RAM_PLAYER_2+20u,S3K_RAM_CAMERA_Y,S3K_RAM_CAMERA_Y_COPY};
            for(unsigned i=0;i<2;i++){put(m,xs[i],(uint16_t)(word(m,xs[i])-0x6880u));put(m,ys[i],(uint16_t)(word(m,ys[i])+0x100u));}
            TRY(s3k_offset_objects_during_transition(m,0x6880,0xff00));TRY(s3k_offset_some_objects_during_transition(m,0x6880,0xff00));
            for(unsigned i=2;i<4;i++){put(m,xs[i],(uint16_t)(word(m,xs[i])-0x6880u));put(m,ys[i],(uint16_t)(word(m,ys[i])+0x100u));}
            s3k_put32(RAM(m,S3K_RAM_CAMERA_MIN_X),0x7000);s3k_put32(RAM(m,S3K_RAM_CAMERA_MIN_Y),0xb20);
            put(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS,0xb20);put(m,S3K_RAM_Y_WRAP,0xfff);put(m,S3K_RAM_CAMERA_Y_MASK,0xff0);put(m,S3K_RAM_LAYOUT_ROW_MASK,0x7c);
            TRY(s3k_reset_tile_position_actual(m,&x,&y));put(m,0xffffeec2u,0);
        }
        TRY(s3k_icz1_deform(m));return s3k_plain_deformation(m);
    }
    return S3K_UNMAPPED;
}
S3kResult s3k_icz1_opening_background_event(S3kMemory *m,S3kTileDraw *draw,S3kZ80Bus bus,void *user){return icz1_background_event(m,draw,bus,user,NULL);}
S3kResult s3k_icz1_background_event_vdp(S3kVdp *v,S3kTileDraw *draw,S3kZ80Bus bus,void *user){if(!v)return S3K_BAD_ARGUMENT;return icz1_background_event(v->memory,draw,bus,user,v);}
