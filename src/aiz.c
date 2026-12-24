#include "s3k.h"
#include "s3k_rom_symbols.h"
#include <string.h>
#include "dcrsdk_extras.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(call) do { S3kResult e=(call);if (e!=S3K_OK) return e; } while (0)
static uint16_t asr_word(uint16_t v,unsigned n);
S3kResult s3k_aiz1_resize(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *state=RAM(m,S3K_RAM_DYNAMIC_RESIZE_ROUTINE);
#if S3K_TONGARA_EXTRAS
    uint16_t x=s3k_be16(RAM(m,S3K_RAM_CAMERA_X)),mode=dcrsdk_intro_player_mode(m);   /* TONGARA-EXTRAS: Tails intro layout */
#else
    uint16_t x=s3k_be16(RAM(m,S3K_RAM_CAMERA_X)),mode=s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE));
#endif
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jmp */
    switch (*state) {
    case 0:
        cpu_time(16,16,x<0x1000u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.w, blo.s */
        if (x<0x1000u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
        *RAM(m,S3K_RAM_AIZ1_PALETTE_CYCLE_FLAG)=1;if (x<0x1000u) return S3K_OK;
        cpu_time(16,20,16,x<0x1308u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.w, cmpi.w, blo.s */
        if (x<0x1308u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
        *RAM(m,S3K_RAM_AIZ1_PALETTE_CYCLE_FLAG)=0;s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_X),x);
        if (x<0x1308u) return S3K_OK;
        cpu_time(12,*RAM(m,S3K_RAM_LAST_STAR_POST)?10:8);                           /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!*RAM(m,S3K_RAM_LAST_STAR_POST)) {                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,mode>=2u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if (mode<2u) cpu_time(4,20);                                            /* TONGARA-EXTRAS: 68000 time: moveq, jsr */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (!*RAM(m,S3K_RAM_LAST_STAR_POST) && mode<2u) TRY(s3k_load_plc(m,S3K_PLC_AIZ1_0B,0));
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr */
        TRY(s3k_load_palette(m,S3K_PAL_AIZ,1));
        cpu_time(16,mode!=3u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if (mode==3u) cpu_time(8,12,20,20);                                         /* TONGARA-EXTRAS: 68000 time: lea, lea, move.l, move.l */
        cpu_time(16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, addq.b, rts */
        if (mode==3u) {
            const uint8_t *palette;TRY(s3k_rom_slice(&m->rom,S3K_ROM_AIZ1_KNUCKLES_PALETTE,8,&palette));
            memcpy(RAM(m,S3K_RAM_NORMAL_PALETTE+0x70u),palette,8);
        }
        s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),2);*state=(uint8_t)(*state+2u);return S3K_OK;
    case 2:
        cpu_time(16,16,x<0x1400u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blo.s */
        if (x<0x1400u) {                                                            /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
        } else {                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,*RAM(m,S3K_RAM_LAST_STAR_POST)?10:8);                       /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if (!*RAM(m,S3K_RAM_LAST_STAR_POST)) cpu_time(16,mode>=2u?10:8);        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_X),0x1308);if (x<0x1400u) return S3K_OK;
        if (!*RAM(m,S3K_RAM_LAST_STAR_POST) && mode<2u) {
            cpu_time(12,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr */
            TRY(s3k_queue_kos(m,S3K_ROM_AIZ1_MAIN_BLOCKS,S3K_RAM_BLOCK_TABLE+0x268u));
            cpu_time(12,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr */
            TRY(s3k_queue_kos_module(m,S3K_ROM_AIZ1_MAIN_ART,0xbeu*32u));
            cpu_time(16,16,16,16);                                                  /* TONGARA-EXTRAS: 68000 time: st, move.w three times */
            *RAM(m,S3K_RAM_AIZ_FG_5)=255;
            for (unsigned i=0;i<3;i++) s3k_put16(RAM(m,S3K_RAM_ANIM_COUNTERS+2u*i),0x500);
        }
        cpu_time(16,16,16,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, jsr */
        *RAM(m,S3K_RAM_LAST_STAR_POST)=1;s3k_put16(RAM(m,S3K_RAM_SAVED_X),0x13a0);s3k_put16(RAM(m,S3K_RAM_SAVED_Y),0x41a);
        TRY(s3k_save_level_data(m));s3k_put32(RAM(m,S3K_RAM_SAVED_TIMER),0);
        cpu_time(24,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, moveq, jsr */
        TRY(s3k_load_plc(m,S3K_PLC_AIZ1_08,0));*state=(uint8_t)(*state+2u);return S3K_OK;
    case 4:
        cpu_time(12,18);                                                            /* TONGARA-EXTRAS: 68000 time: lea, bsr.w */
        TRY(s3k_resize_max_y_from_x(m,S3K_ROM_AIZ1_RESIZE_HEIGHTS));
        cpu_time(16,16,12,*RAM(m,S3K_RAM_GAME_MODE)&128u?10:8);                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, tst.b, bmi.s */
        if (!(*RAM(m,S3K_RAM_GAME_MODE)&128u)) {                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,s3k_be16(RAM(m,S3K_RAM_PALETTE_FADE_TIMER))?10:8);          /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
            if (!s3k_be16(RAM(m,S3K_RAM_PALETTE_FADE_TIMER))) cpu_time(16);         /* TONGARA-EXTRAS: 68000 time: move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,x<0x2b00u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (x>=0x2b00u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16,x<0x2c00u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (x>=0x2c00u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16,x<0x2d80u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (x<0x2d80u) {                                                            /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
        } else {                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,16,mode!=3u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, bne.s */
            if (mode==3u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(12,16,4,20);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, jsr */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_Y),0);s3k_put16(RAM(m,S3K_RAM_TARGET_PALETTE+0x5eu),0x20e);
        if (!(*RAM(m,S3K_RAM_GAME_MODE)&128u) && !s3k_be16(RAM(m,S3K_RAM_PALETTE_FADE_TIMER)))
            s3k_put16(RAM(m,S3K_RAM_NORMAL_PALETTE+0x5eu),0x20e);
        if (x>=0x2b00u) s3k_put16(RAM(m,S3K_RAM_NORMAL_PALETTE+0x5eu),4);
        if (x>=0x2c00u) s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_Y),0x2e0);
        if (x<0x2d80u) return S3K_OK;
        { uint16_t color=0xc02;
          if (mode==3u) { const uint8_t *p;TRY(s3k_rom_slice(&m->rom,S3K_ROM_AIZ1_KNUX_FIRE_COLOR,2,&p));color=s3k_be16(p); }
          s3k_put16(RAM(m,S3K_RAM_NORMAL_PALETTE+0x5eu),color); }
        s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_X),0x2d80);TRY(s3k_load_plc(m,S3K_PLC_AIZ1_5A,0));
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: addq.b, rts */
        *state=(uint8_t)(*state+2u);return S3K_OK;
    case 6:
        cpu_time(12,18);                                                            /* TONGARA-EXTRAS: 68000 time: lea, bsr.w */
        TRY(s3k_resize_max_y_from_x(m,S3K_ROM_AIZ1_RESIZE_HEIGHTS));s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_X),x);
        cpu_time(20,16,x<0x2e00u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blo.s */
        if (x>=0x2e00u) cpu_time(12,*RAM(m,S3K_RAM_KOS_MODULES_LEFT)?10:8);         /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (x<0x2e00u || *RAM(m,S3K_RAM_KOS_MODULES_LEFT)) cpu_time(16);            /* TONGARA-EXTRAS: 68000 time: rts */
        if (x<0x2e00u || *RAM(m,S3K_RAM_KOS_MODULES_LEFT)) return S3K_OK;
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,S3K_ROM_AIZ1_FLAMES_ART,0x500u*32u));
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
        TRY(s3k_load_plc(m,S3K_PLC_AIZ1_0C,0));
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: addq.b, rts */
        *state=(uint8_t)(*state+2u);return S3K_OK;
    case 8:
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_X),x);return S3K_OK;
    default:return S3K_UNMAPPED;
    }
}
S3kResult s3k_clear_switches(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    for (unsigned i=0;i<8u;i++) cpu_time(20,i<7u?10:14);                            /* TONGARA-EXTRAS: 68000 time: clr.l, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    memset(RAM(m,S3K_RAM_LEVEL_TRIGGERS),0,32);return S3K_OK;
}
static void offset_objects(S3kMemory *m,uint32_t first,unsigned count,uint16_t x,uint16_t y) {
    for (unsigned i=0;i<count;i++) {
        uint8_t *object=RAM(m,first+74u*i);
        if (s3k_be32(object) && (object[4]&4u)) {
            s3k_put16(object+16,(uint16_t)(s3k_be16(object+16)-x));
            s3k_put16(object+20,(uint16_t)(s3k_be16(object+20)-y));
        }
    }
}
S3kResult s3k_offset_some_objects_during_transition(S3kMemory *m,uint16_t x,uint16_t y) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,*RAM(m,S3K_RAM_SUPER_TAILS_FLAG)?10:8);                             /* TONGARA-EXTRAS: 68000 time: Offset_SomeObjectsDuringTransition: tst.b, bne.s */
    if (*RAM(m,S3K_RAM_SUPER_TAILS_FLAG)) cpu_time(8,4,10);                         /* TONGARA-EXTRAS: 68000 time: loc_4F3A8: lea, moveq, bra.s */
    if (*RAM(m,S3K_RAM_SUPER_TAILS_FLAG)) for (unsigned i=0;i<4u;i++) {               /* TONGARA-EXTRAS: 68000 time: loc_4F3B6, once per object */
        const uint8_t *object=RAM(m,S3K_RAM_INVINCIBILITY_STARS+74u*i);              /* TONGARA-EXTRAS: 68000 time: the object this pass tests */
        int live=s3k_be32(object)!=0,moved=live && (object[4]&4u);                  /* TONGARA-EXTRAS: 68000 time: occupied, and on screen */
        cpu_time(12,live?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.l, beq.s */
        if (live) cpu_time(16,moved?8:10);                                          /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (moved) cpu_time(16,16);                                                 /* TONGARA-EXTRAS: 68000 time: sub.w, sub.w */
        cpu_time(8,i<3u?10:14);                                                     /* TONGARA-EXTRAS: 68000 time: lea, dbf */
    }                                                                               /* TONGARA-EXTRAS: 68000 time: end of loc_4F3B6 */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,S3K_RAM_SUPER_TAILS_FLAG)) offset_objects(m,S3K_RAM_INVINCIBILITY_STARS,4,x,y);
    return S3K_OK;
}
S3kResult s3k_offset_objects_during_transition(S3kMemory *m,uint16_t x,uint16_t y) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint32_t first=S3K_RAM_DYNAMIC_OBJECTS+74u;
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    for (unsigned i=0,count=(S3K_RAM_BREATHING_BUBBLES-first)/74u;i<count;i++) {    /* TONGARA-EXTRAS: 68000 time: loc_4F3B6, once per object */
        const uint8_t *object=RAM(m,first+74u*i);                                   /* TONGARA-EXTRAS: 68000 time: the object this pass tests */
        int live=s3k_be32(object)!=0,moved=live && (object[4]&4u);                  /* TONGARA-EXTRAS: 68000 time: occupied, and on screen */
        cpu_time(12,live?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.l, beq.s */
        if (live) cpu_time(16,moved?8:10);                                          /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (moved) cpu_time(16,16);                                                 /* TONGARA-EXTRAS: 68000 time: sub.w, sub.w */
        cpu_time(8,i+1u<count?10:14);                                               /* TONGARA-EXTRAS: 68000 time: lea, dbf */
    }                                                                               /* TONGARA-EXTRAS: 68000 time: end of loc_4F3B6 */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    offset_objects(m,first,(S3K_RAM_BREATHING_BUBBLES-first)/74u,x,y);return S3K_OK;
}
static S3kResult chunk_word(S3kMemory *m,uint32_t *a,uint16_t value) {
    TRY(s3k_write8(m,*a,(uint8_t)(value>>8)));TRY(s3k_write8(m,*a+1,(uint8_t)value));*a+=2;return S3K_OK;
}
S3kResult s3k_aiz1_apply_deform_water(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint16_t water=s3k_be16(RAM(m,S3K_RAM_WATER_LEVEL));
    uint16_t distance=(uint16_t)(water-s3k_be16(RAM(m,S3K_RAM_CAMERA_Y_COPY)));
    S3kDeformation above={S3K_ROM_AIZ1_DEFORM_ARRAY,S3K_RAM_HSCROLL_TABLE+8,0,0,0,0};
    cpu_time(8,8,12,12,8,s3k_signed16(distance)>=224?8:10);                         /* TONGARA-EXTRAS: 68000 time: AIZ1_ApplyDeformWater: lea, lea, move.w, sub.w, cmpi.w, blt.s */
    if (s3k_signed16(distance)>=224) cpu_time(10);                                  /* TONGARA-EXTRAS: 68000 time: jmp ApplyDeformation */
    if (s3k_signed16(distance)>=224) return s3k_apply_deformation(m,&above);
    above.lines_minus_one=(uint16_t)(distance-1u);
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_3B0EE: subq.w, jsr ApplyDeformation3 */
    TRY(s3k_apply_deformation3(m,&above));
    cpu_time(12,8,8,12,8,4,12,4,4,8,8,12,4,18);                                     /* TONGARA-EXTRAS: 68000 time: move.l, lea, lea, move.w, subi.w, neg.w, move.w, add.w, add.w, andi.w, adda.w, move.w, neg.w, jsr MakeFGDeformArray */
    uint16_t count=(uint16_t)(0u-(uint16_t)(above.lines_minus_one-222u));
    uint16_t frame=s3k_be16(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER));
    uint16_t phase=(uint16_t)((frame+water+water)&126u);
    uint32_t source=S3K_ROM_AIZ1_WATER_FG_DELTA+phase,output=S3K_RAM_HSCROLL_TABLE+64;
    uint16_t base=(uint16_t)(0u-s3k_be16(RAM(m,S3K_RAM_CAMERA_COPY)));
    TRY(s3k_make_fg_deform_array(m,&source,&output,count,base));
    cpu_time(12,8,8,8,8,12,12,12,12,8,4,4,8,8,10);                                  /* TONGARA-EXTRAS: 68000 time: movea.l, lea, lea, lea, lea, move.w, sub.w, add.w, move.w, asr.w, add.w, add.w, andi.w, adda.w, jmp ApplyFGandBGDeformation */
    uint16_t y=(uint16_t)(distance+s3k_be16(RAM(m,S3K_RAM_CAMERA_BG_Y_COPY)));
    uint16_t half=(uint16_t)((frame>>1)|((frame&32768u)?32768u:0u));
    phase=(uint16_t)((half+y+y)&126u);
    S3kWaterDeformation below={{S3K_ROM_AIZ1_DEFORM_ARRAY,S3K_RAM_HSCROLL_TABLE+8,above.output,y,0,count},
                              S3K_RAM_HSCROLL_TABLE+64,S3K_ROM_AIZ1_WATER_BG_DELTA+phase};
    return s3k_apply_fg_and_bg_deformation(m,&below);
}
/* sub_4FADA and its eight-word entry sub_4FAD8. */
S3kResult s3k_aiz1_fill_chunk_words(S3kMemory *m,uint32_t *destination,uint16_t count_minus_one) {
    if (!m || !destination) return S3K_BAD_ARGUMENT;
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: sub_4FADA: moveq */
    for (unsigned i=0;i<(unsigned)count_minus_one+1u;i++) cpu_time(8,i<count_minus_one?10:14);/* TONGARA-EXTRAS: 68000 time: loc_4FADC: move.w, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    for (unsigned i=0;i<(unsigned)count_minus_one+1u;i++) TRY(chunk_word(m,destination,0x4b));
    return S3K_OK;
}
S3kResult s3k_aiz1_fill_chunk_eight(S3kMemory *m,uint32_t *destination) {
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: sub_4FAD8: moveq */
    return s3k_aiz1_fill_chunk_words(m,destination,7);
}
S3kResult s3k_adjust_aiz1_chunks2(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    const uint8_t *palette;TRY(s3k_rom_slice(&m->rom,S3K_ROM_AIZ1_KNUCKLES_PALETTE,8,&palette));
    memcpy(RAM(m,S3K_RAM_TARGET_PALETTE+112u),palette,8);
    cpu_time(8,8,20,20);                                                            /* TONGARA-EXTRAS: 68000 time: Adjust_AIZ1Chunks2: lea, lea, move.l, move.l */
    const uint32_t rows[]={0xff4c70u,0xff4cf0u,0xff4d70u,0xff52f0u,0xff4980u,0xff4d80u,0xff3420u};
    uint32_t a=0;
    for (unsigned i=0;i<sizeof rows/sizeof rows[0];i++) {
        cpu_time(12,18);                                                            /* TONGARA-EXTRAS: 68000 time: lea, bsr.s sub_4FAD8 */
        a=rows[i];TRY(s3k_aiz1_fill_chunk_eight(m,&a));}
    cpu_time(12,4,18);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, moveq, bsr.s sub_4FADA */
    TRY(chunk_word(m,&a,0x402));TRY(s3k_aiz1_fill_chunk_words(m,&a,5));
    cpu_time(12,12,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, lea, bsr.s sub_4FAD8 */
    TRY(chunk_word(m,&a,2));
    a=0xff3fa0u;TRY(s3k_aiz1_fill_chunk_eight(m,&a));a+=4;
    cpu_time(8,12,12,12,12,16,12,12,4,18);                                          /* TONGARA-EXTRAS: 68000 time: addq.w, move.w, move.w, move.w, move.w, move.w, lea, move.w, moveq, bsr.s sub_4FADA */
    TRY(chunk_word(m,&a,12));TRY(chunk_word(m,&a,0x406));TRY(chunk_word(m,&a,0x4b));TRY(chunk_word(m,&a,0x4b));
    uint32_t tail=a+2;TRY(chunk_word(m,&tail,0x40a));
    a=0xff5820u;TRY(chunk_word(m,&a,0x40b));TRY(s3k_aiz1_fill_chunk_words(m,&a,5));a+=6;
    cpu_time(8,12,12,4,10);                                                         /* TONGARA-EXTRAS: 68000 time: addq.w, move.w, move.w, moveq, bra.s sub_4FADA */
    TRY(chunk_word(m,&a,12));TRY(chunk_word(m,&a,0x406));return s3k_aiz1_fill_chunk_words(m,&a,1);
}
S3kResult s3k_adjust_aiz1_chunks(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(16,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u?10:8);                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
    if (s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))!=3u) cpu_time(16);                     /* TONGARA-EXTRAS: 68000 time: rts */
    return s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u?s3k_adjust_aiz1_chunks2(m):S3K_OK;
}
S3kResult s3k_aiz1_screen_init(S3kVdp *v,const S3kTileDraw *draw) {
    if (!v || !v->memory || !draw) return S3K_BAD_ARGUMENT;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Adjust_AIZ1Chunks */
    TRY(s3k_adjust_aiz1_chunks(v->memory));uint16_t x,y;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionActual */
    TRY(s3k_reset_tile_position_actual(v->memory,&x,&y));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);
}
S3kResult s3k_aiz1_background_init(S3kVdp *v,const S3kTileDraw *draw) {
    if (!v || !v->memory || !draw) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t x,y;
    cpu_time(16,s3k_be16(RAM(m,S3K_RAM_CAMERA_X))<0x1300u?8:10);                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (s3k_be16(RAM(m,S3K_RAM_CAMERA_X))<0x1300u) {
        cpu_time(8,4);                                                              /* TONGARA-EXTRAS: 68000 time: lea, moveq */
        for (unsigned i=10;i;i--) cpu_time(20,i>1u?10:14);                          /* TONGARA-EXTRAS: 68000 time: clr.l, dbf */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AIZ1_IntroDeform */
        memset(RAM(m,S3K_RAM_HSCROLL_TABLE),0,40);
        TRY(s3k_aiz1_intro_deform(m));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
        TRY(s3k_reset_tile_position_eff(m,&x,&y));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_PlaneFull */
        TRY(s3k_refresh_plane_full(v,draw,x,y));
        cpu_time(12,8,10);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp ApplyDeformation */
        S3kDeformation s={S3K_ROM_AIZ1_INTRO_DEFORM_ARRAY,S3K_RAM_HSCROLL_TABLE+40,0,0,0,0};
        return s3k_apply_deformation(m,&s);
    }
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr AIZ1_Deform */
    s3k_put16(RAM(m,S3K_RAM_EVENTS_BG),8);
    TRY(s3k_aiz1_deform(m));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(24,12,12,8,18);                                                        /* TONGARA-EXTRAS: 68000 time: clr.l, move.w, lea, lea, jsr Refresh_PlaneTileDeform */
    s3k_put32(RAM(m,S3K_RAM_HSCROLL_TABLE),0);
    s3k_put16(RAM(m,S3K_RAM_HSCROLL_TABLE+6),(uint16_t)(x&65520u));
    S3kPlaneDeformation s={S3K_ROM_AIZ1_BG_DRAW_ARRAY,S3K_RAM_HSCROLL_TABLE,y};
    TRY(s3k_refresh_plane_tile_deform(v,draw,&s));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp AIZ1_ApplyDeformWater */
    return s3k_aiz1_apply_deform_water(m);
}
static uint32_t asr_long(uint32_t v,unsigned n) {
    return (v>>n)|((v&0x80000000u)?(0xffffffffu<<(32u-n)):0u);
}
static void fire_palette(S3kMemory *m) {
    uint8_t *p=RAM(m,S3K_RAM_NORMAL_PALETTE+98);
    cpu_time(8,20,20,20);                                                           /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.l, move.l */
    s3k_put32(p,0x004e006eu);s3k_put32(p+4,0x00ae00ceu);s3k_put32(p+8,0x02ee0aeeu);
}
static void next_background_state(S3kMemory *m) {
    uint8_t *p=RAM(m,S3K_RAM_EVENTS_BG);s3k_put16(p,(uint16_t)(s3k_be16(p)+4u));
}
static S3kResult flame_scroll(S3kMemory *m) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AIZTrans_WavyFlame */
    TRY(s3k_aiz_trans_wavy_flame(m));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
    return s3k_plain_deformation(m);
}
static S3kResult finish_aiz_transition(S3kMemory *m) {
    cpu_time(12,*RAM(m,S3K_RAM_KOS_MODULES_LEFT)?10:12);                            /* TONGARA-EXTRAS: 68000 time: loc_4FD62: tst.b, bne.w */
    if (!*RAM(m,S3K_RAM_KOS_MODULES_LEFT)) {
        cpu_time(16,16,16,16,16,16,18);                                             /* TONGARA-EXTRAS: 68000 time: move.w, clr.b x5, jsr Clear_Switches */
        s3k_put16(RAM(m,S3K_RAM_ZONE_ACT),1);
        *RAM(m,S3K_RAM_DYNAMIC_RESIZE_ROUTINE)=0;*RAM(m,S3K_RAM_OBJECT_LOAD_ROUTINE)=0;
        *RAM(m,S3K_RAM_RING_ROUTINE)=0;*RAM(m,S3K_RAM_BOSS_FLAG)=0;*RAM(m,S3K_RAM_RESPAWN_KEEP)=0;
        TRY(s3k_clear_switches(m));
        cpu_movem_l(4,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Load_Level */
        TRY(s3k_load_level_layout(m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr LoadSolids */
        TRY(s3k_load_solids(m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr CheckLevelForWater */
        TRY(s3k_check_level_for_water(m));
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr LoadPalette_Immediate */
        TRY(s3k_load_palette(m,S3K_PAL_AIZ_FIRE,1));
        cpu_movem_l(4,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Adjust_AIZ2Layout */
        TRY(s3k_adjust_aiz2_layout(m));fire_palette(m);
        cpu_time(8,8,16,16,16,16,18);                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, sub.w x4, jsr Offset_SomeObjectsDuringTransition */
        const uint32_t objects[2]={S3K_RAM_PLAYER_1,S3K_RAM_PLAYER_2};
        for (unsigned i=0;i<2;i++) {
            uint8_t *o=RAM(m,objects[i]);s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)-0x2f00u));
            s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)-0x80u));
        }
        TRY(s3k_offset_some_objects_during_transition(m,0x2f00,0x80));
        cpu_time(16,16,16,16,12,16,12,16,12,20,20,18);                              /* TONGARA-EXTRAS: 68000 time: sub.w x4, move.l, move.l, move.l, move.l, move.w, move.w, move.w, jsr Reset_TileOffsetPositionActual */
        const uint32_t xs[2]={S3K_RAM_CAMERA_X,S3K_RAM_CAMERA_COPY},ys[2]={S3K_RAM_CAMERA_Y,S3K_RAM_CAMERA_Y_COPY};
        for (unsigned i=0;i<2;i++) {
            s3k_put16(RAM(m,xs[i]),(uint16_t)(s3k_be16(RAM(m,xs[i]))-0x2f00u));
            s3k_put16(RAM(m,ys[i]),(uint16_t)(s3k_be16(RAM(m,ys[i]))-0x80u));
        }
        s3k_put32(RAM(m,S3K_RAM_CAMERA_MIN_X),0x00100010u);
        s3k_put32(RAM(m,S3K_RAM_CAMERA_MIN_Y),0x260);
        s3k_put16(RAM(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS),0x260);
        uint16_t x=s3k_be16(RAM(m,S3K_RAM_CAMERA_COPY)),y;
        s3k_put16(RAM(m,S3K_RAM_AIZ_FG_0),x);s3k_put16(RAM(m,S3K_RAM_AIZ_FG_1),x);
        TRY(s3k_reset_tile_position_actual(m,NULL,&y));
        cpu_time(8,12,12,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: addi.w, and.w, move.w, move.w, clr.w */
        y=(uint16_t)((y+224u)&s3k_be16(RAM(m,S3K_RAM_CAMERA_Y_MASK)));
        s3k_put16(RAM(m,S3K_RAM_DRAW_DELAYED_POSITION),y);s3k_put16(RAM(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT),15);
        s3k_put16(RAM(m,S3K_RAM_EVENTS_BG),0);
    }
    return flame_scroll(m);
}
S3kResult s3k_aiz1_background_event(S3kMemory *m,S3kTileDraw *draw) {
    if (!m || !draw) return S3K_BAD_ARGUMENT;
    uint16_t state=s3k_be16(RAM(m,S3K_RAM_EVENTS_BG)),count;
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    switch (state) {
    case 0:
        cpu_time(12,s3k_be16(RAM(m,S3K_RAM_AIZ_FG_5))?8:10);                        /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (s3k_be16(RAM(m,S3K_RAM_AIZ_FG_5))) cpu_time(12,s3k_be16(RAM(m,S3K_RAM_KOS_COUNT))?10:12);/* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
        if (!s3k_be16(RAM(m,S3K_RAM_AIZ_FG_5)) || s3k_be16(RAM(m,S3K_RAM_KOS_COUNT))) {
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AIZ1_IntroDeform */
            TRY(s3k_aiz1_intro_deform(m));
            cpu_time(12,8,4,4,18);                                                  /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jsr Draw_BG */
            TRY(s3k_draw_bg(m,draw,S3K_ROM_AIZ1_INTRO_DRAW_ARRAY,S3K_RAM_HSCROLL_TABLE,32,10));
            cpu_time(12,8,10);                                                      /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp ApplyDeformation */
            S3kDeformation s={S3K_ROM_AIZ1_INTRO_DEFORM_ARRAY,S3K_RAM_HSCROLL_TABLE+40,0,0,0,0};
            return s3k_apply_deformation(m,&s);
        }
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: clr.w, jsr AIZ1_Deform */
        s3k_put16(RAM(m,S3K_RAM_AIZ_FG_5),0);TRY(s3k_aiz1_deform(m));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
        { uint16_t x,y;TRY(s3k_reset_tile_position_eff(m,&x,&y));
            cpu_time(24,12,8,12,12,16,16,10);                                       /* TONGARA-EXTRAS: 68000 time: clr.l, move.w, addi.w, and.w, move.w, move.w, addq.w, bra.s loc_4FBD0 */
          s3k_put32(RAM(m,S3K_RAM_HSCROLL_TABLE),0);s3k_put16(RAM(m,S3K_RAM_HSCROLL_TABLE+6),(uint16_t)(x&65520u));
          s3k_put16(RAM(m,S3K_RAM_DRAW_DELAYED_POSITION),(uint16_t)((y+224u)&s3k_be16(RAM(m,S3K_RAM_CAMERA_Y_MASK))));
          s3k_put16(RAM(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT),15); }
        next_background_state(m);break;
    case 4:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: AIZ1BGE_NormalRefresh: jsr AIZ1_Deform */
        TRY(s3k_aiz1_deform(m));break;
    case 8:
        cpu_time(12,s3k_be16(RAM(m,S3K_RAM_AIZ_FG_5))?10:8);                        /* TONGARA-EXTRAS: 68000 time: AIZ1BGE_Normal: tst.w, bne.s */
        if (!s3k_be16(RAM(m,S3K_RAM_AIZ_FG_5))) {
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AIZ1_Deform */
            TRY(s3k_aiz1_deform(m));
            cpu_time(12,8,4,4,18);                                                  /* TONGARA-EXTRAS: 68000 time: loc_4FBF6: lea, lea, moveq, moveq, jsr Draw_BG */
            TRY(s3k_draw_bg(m,draw,S3K_ROM_AIZ1_BG_DRAW_ARRAY,S3K_RAM_HSCROLL_TABLE,32,2));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp AIZ1_ApplyDeformWater */
            return s3k_aiz1_apply_deform_water(m);
        }
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: AIZ1_AIZ2_Transition: clr.w */
        s3k_put16(RAM(m,S3K_RAM_AIZ_FG_5),0);fire_palette(m);
        cpu_time(24,16,16,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, addq.w */
        s3k_put32(RAM(m,S3K_RAM_CAMERA_BG_Y_COPY),0x200000);s3k_put16(RAM(m,S3K_RAM_CAMERA_BG_Y_ROUNDED),16);
        s3k_put16(RAM(m,S3K_RAM_AIZ_BG_EVENTS),0x68);s3k_put16(RAM(m,S3K_RAM_SPECIAL_VINT_ROUTINE),4);
        next_background_state(m);
        /* The original falls through into the first fire-transition frame. */
        /* fall through */
    case 12:
        cpu_time(12,s3k_be16(RAM(m,S3K_RAM_AIZ_BG_EVENTS+2))?10:8);                 /* TONGARA-EXTRAS: 68000 time: AIZ1BGE_FireTransition: tst.w, bne.s */
        if (!s3k_be16(RAM(m,S3K_RAM_AIZ_BG_EVENTS+2))) cpu_time(16,*RAM(m,S3K_RAM_PLAYER_1+5)>=6u?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_4FC6E: jsr AIZ1_FireRise */
        if (s3k_be16(RAM(m,S3K_RAM_AIZ_BG_EVENTS+2))) TRY(s3k_aiz1_fire_rise(m));
        else if (*RAM(m,S3K_RAM_PLAYER_1+5)<6u) {
            uint32_t target=(uint32_t)s3k_be16(RAM(m,S3K_RAM_AIZ_BG_EVENTS))<<16;
            uint8_t *p=RAM(m,S3K_RAM_CAMERA_BG_Y_COPY);uint32_t delta=asr_long(target-s3k_be32(p),5);
            cpu_time(12,4,4,18,18,24,14,delta<0x1400u?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.w, swap, clr.w, sub.l, asr.l, add.l, cmpi.l, bhs.s */
            if (delta<0x1400u) cpu_time(20);                                        /* TONGARA-EXTRAS: 68000 time: loc_4FC6E: jsr AIZ1_FireRise */
            s3k_put32(p,s3k_be32(p)+delta);if (delta<0x1400u) TRY(s3k_aiz1_fire_rise(m));
        }
        cpu_time(8,8,8,4,18);                                                       /* TONGARA-EXTRAS: 68000 time: loc_4FC74: lea, lea, move.w, moveq, jsr Draw_TileRow */
        TRY(s3k_draw_tile_row(m,draw,S3K_RAM_CAMERA_BG_Y_COPY,S3K_RAM_CAMERA_BG_Y_ROUNDED,0x1000,32));
        cpu_time(16,s3k_be16(RAM(m,S3K_RAM_CAMERA_BG_Y_COPY))<0x190u?10:12);        /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
        if (s3k_be16(RAM(m,S3K_RAM_CAMERA_BG_Y_COPY))<0x190u) return flame_scroll(m);
        cpu_movem_l(4,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(12,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
        TRY(s3k_queue_kos(m,S3K_ROM_AIZ2_CHUNKS,0xff0000));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
        TRY(s3k_queue_kos(m,S3K_ROM_AIZ2_BLOCKS_PRIMARY,S3K_RAM_BLOCK_TABLE));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
        TRY(s3k_queue_kos(m,S3K_ROM_AIZ2_BLOCKS_SECONDARY,S3K_RAM_BLOCK_TABLE+0xab8));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,S3K_ROM_AIZ2_ART_PRIMARY,0));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,S3K_ROM_AIZ2_ART_SECONDARY,0x3f80));
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr Load_PLC_Raw */
        TRY(s3k_load_plc_raw(m,S3K_ROM_PLC_SPIKES_SPRINGS));
        cpu_movem_l(4,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        { uint32_t address;uint16_t counter;int found;
          TRY(s3k_allocate_object(m,&address,&counter,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if (found) cpu_time(20,16,16);                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
          if (found) { uint8_t *o=RAM(m,address);s3k_put32(o,S3K_ROM_AIZ_TRANSITION_FLOOR);s3k_put16(o+16,0x2fb0);s3k_put16(o+20,0x3a0); } }
        cpu_time(16,16,16,10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_4FD10: move.w, move.w, addq.w, bra.s loc_4FD32 */
        s3k_put16(RAM(m,S3K_RAM_DRAW_DELAYED_POSITION),0xf0);s3k_put16(RAM(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT),15);
        next_background_state(m);goto fire_refresh;
    case 16:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: AIZ1BGE_FireRefresh: jsr AIZ1_FireRise */
        TRY(s3k_aiz1_fire_rise(m));
fire_refresh:
        cpu_time(8,8,8,4,18);                                                       /* TONGARA-EXTRAS: 68000 time: loc_4FD32: lea, move.w, move.w, moveq, jsr Draw_PlaneVertBottomUp */
        draw->layout=S3K_RAM_LAYOUT_HEADER+8;draw->plane=0xc000;
        TRY(s3k_draw_plane_vert_bottom_up(m,draw,0x180,0,&count));
        cpu_time((count&32768u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if (count&32768u) cpu_time(8,8,16,10);                                      /* TONGARA-EXTRAS: 68000 time: addq.w, move.w, addq.w, bra.s loc_4FD62 */
        if (!(count&32768u)) return flame_scroll(m);
        draw->layout+=2;draw->plane=0xe000;next_background_state(m);
        return finish_aiz_transition(m);
    case 20:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: AIZ1BGE_Finish: jsr AIZ1_FireRise */
        TRY(s3k_aiz1_fire_rise(m));return finish_aiz_transition(m);
    default:return S3K_UNMAPPED;
    }
    cpu_time(12,8,12,18);                                                           /* TONGARA-EXTRAS: 68000 time: loc_4FBD0: lea, lea, move.w, jsr Draw_PlaneVertBottomUpComplex */
    TRY(s3k_draw_plane_vert_bottom_up_complex(m,draw,S3K_ROM_AIZ1_BG_DRAW_ARRAY,S3K_RAM_HSCROLL_TABLE-4,
                                            s3k_be16(RAM(m,S3K_RAM_CAMERA_BG_Y_COPY)),&count));
    cpu_time((count&32768u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: bpl.s */
    if (count&32768u) cpu_time(16,10);                                              /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s loc_4FBF6 */
    if (count&32768u) next_background_state(m);
    cpu_time(12,8,4,4,18);                                                          /* TONGARA-EXTRAS: 68000 time: loc_4FBF6: lea, lea, moveq, moveq, jsr Draw_BG */
    TRY(s3k_draw_bg(m,draw,S3K_ROM_AIZ1_BG_DRAW_ARRAY,S3K_RAM_HSCROLL_TABLE,32,2));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp AIZ1_ApplyDeformWater */
    return s3k_aiz1_apply_deform_water(m);
}
static S3kResult aiz2_fill(S3kMemory *m,uint32_t *destination,unsigned count) {
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: sub_4FF00: moveq */
    for (unsigned i=0;i<count;i++) cpu_time(8,i+1u<count?10:14);                    /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    for (unsigned i=0;i<count;i++) TRY(chunk_word(m,destination,0x5b));
    return S3K_OK;
}
S3kResult s3k_adjust_aiz2_layout(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(16,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u?8:10);                     /* TONGARA-EXTRAS: 68000 time: Adjust_AIZ2Layout: cmpi.w, bne.s */
    if (s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u) {
        cpu_time(20,12,4,18);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, lea, moveq, bsr.s sub_4FF00 */
        s3k_put16(RAM(m,0xff1020u),0x5b);
        uint32_t a=0xff3420u;TRY(aiz2_fill(m,&a,8));
        cpu_time(12,4,18);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, moveq, bsr.s sub_4FF00 */
        TRY(chunk_word(m,&a,0xcae));
        TRY(aiz2_fill(m,&a,6));
        cpu_time(12,12,4,18);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, lea, moveq, bsr.s sub_4FF00 */
        s3k_put16(RAM(m,a),0x8ae);
        a=0xff3fa0u;TRY(aiz2_fill(m,&a,8));a+=4;
        cpu_time(8,12,12,12,12,16,12,4,18);                                         /* TONGARA-EXTRAS: 68000 time: addq.w, move.w, move.w, move.w, move.w, move.w, lea, moveq, bsr.s sub_4FF00 */
        TRY(chunk_word(m,&a,0x4b6));TRY(chunk_word(m,&a,0x4cc));
        TRY(chunk_word(m,&a,0x5b));TRY(chunk_word(m,&a,0x5b));s3k_put16(RAM(m,a+2),0x4b7);
        a=0xff5822u;TRY(aiz2_fill(m,&a,6));a+=6;
        cpu_time(8,12,12,12,12);                                                    /* TONGARA-EXTRAS: 68000 time: addq.w, move.w, move.w, move.w, move.w */
        TRY(chunk_word(m,&a,0x4b6));TRY(chunk_word(m,&a,0x4cc));
        TRY(chunk_word(m,&a,0x5b));s3k_put16(RAM(m,a),0x5b);
    }
    cpu_time(12,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_4FECC: movea.w, movea.w, move.b */
    uint32_t layout=S3K_RAM_LAYOUT_HEADER+8u;
    uint32_t source=(uint32_t)s3k_signed16(s3k_be16(RAM(m,layout+12)));
    uint32_t target=(uint32_t)s3k_signed16(s3k_be16(RAM(m,layout+64)));
    uint8_t value;TRY(s3k_read8(m,source+127,&value));TRY(s3k_write8(m,target+99,value));
    const unsigned rows[3][2]={{10,30},{14,34},{18,38}};
    for (unsigned row=0;row<3u;row++) {
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: movea.w, movea.w */
        if (row<2u) cpu_time(18);                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s sub_4FEF6, the last pass runs on into it */
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: sub_4FEF6: moveq */
        for (unsigned i=0;i<4u;i++) cpu_time(12,i<3u?10:14);                        /* TONGARA-EXTRAS: 68000 time: move.b, dbf */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        source=(uint32_t)s3k_signed16(s3k_be16(RAM(m,layout+rows[row][0])));
        target=(uint32_t)s3k_signed16(s3k_be16(RAM(m,layout+rows[row][1])));
        for (unsigned i=0;i<4u;i++) { TRY(s3k_read8(m,source+i,&value));TRY(s3k_write8(m,target+i,value)); }
    }
    return S3K_OK;
}
S3kResult s3k_aiz2_screen_init(S3kVdp *v,const S3kTileDraw *draw) {
    if (!v || !v->memory || !draw) return S3K_BAD_ARGUMENT;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: AIZ2_ScreenInit: jsr Adjust_AIZ2Layout */
    TRY(s3k_adjust_aiz2_layout(v->memory));uint16_t x,y;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionActual */
    TRY(s3k_reset_tile_position_actual(v->memory,&x,&y));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);
}
S3kResult s3k_aiz1_fire_rise(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(16,*RAM(m,S3K_RAM_PLAYER_1+5)>=6u?10:8);                               /* TONGARA-EXTRAS: 68000 time: AIZ1_FireRise: cmpi.b, bcc.s */
    if (*RAM(m,S3K_RAM_PLAYER_1+5)>=6u) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,S3K_RAM_PLAYER_1+5)>=6u) return S3K_OK;
    uint16_t speed=(uint16_t)(s3k_be16(RAM(m,S3K_RAM_AIZ_BG_EVENTS+2))+0x280u);
    cpu_time(4,12,8,8,speed>=0xa000u?8:10);                                         /* TONGARA-EXTRAS: 68000 time: moveq, move.w, addi.w, cmpi.w, bcs.s */
    if (speed>=0xa000u) cpu_time(8);                                                /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,16,24,16);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, lsl.l, add.l, rts */
    if (speed>=0xa000u) speed=0xa000u;
    s3k_put16(RAM(m,S3K_RAM_AIZ_BG_EVENTS+2),speed);
    s3k_put32(RAM(m,S3K_RAM_CAMERA_BG_Y_COPY),s3k_be32(RAM(m,S3K_RAM_CAMERA_BG_Y_COPY))+((uint32_t)speed<<4));
    return S3K_OK;
}
S3kResult s3k_aiz_trans_wavy_flame(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(16,*RAM(m,S3K_RAM_PLAYER_1+5)>=6u?10:8);                               /* TONGARA-EXTRAS: 68000 time: AIZTrans_WavyFlame: cmpi.b, bcc.s */
    if (*RAM(m,S3K_RAM_PLAYER_1+5)>=6u) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,S3K_RAM_PLAYER_1+5)>=6u) return S3K_OK;
    cpu_time(16,12,8,8,12,8,8,12,4,12,12,10,4);                                     /* TONGARA-EXTRAS: 68000 time: addq.w, move.w, andi.w, addi.w, move.w, lea, lea, move.w, swap, move.w, move.w, asr.w, moveq */
    for (unsigned pass=0;pass<20u;pass++) cpu_time(4,8,14,4,4,12,pass<19u?10:14);   /* TONGARA-EXTRAS: 68000 time: addq.w, andi.w, move.b, ext.w, add.w, move.l, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    uint16_t phase=(uint16_t)(s3k_be16(RAM(m,S3K_RAM_AIZ_FLAME_PHASE))+6u);
    s3k_put16(RAM(m,S3K_RAM_AIZ_FLAME_PHASE),phase);
    s3k_put16(RAM(m,S3K_RAM_CAMERA_BG_X_COPY),(uint16_t)(0x1000u+(phase&96u)));
    uint16_t foreground=s3k_be16(RAM(m,S3K_RAM_CAMERA_Y_COPY));
    uint16_t background=s3k_be16(RAM(m,S3K_RAM_CAMERA_BG_Y_COPY));
    uint16_t frame=asr_word(s3k_be16(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)),2);
    for (unsigned column=0;column<20u;column++) {
        frame=(uint16_t)((frame+2u)&15u);uint8_t delta;
        TRY(s3k_read8(m,S3K_ROM_AIZ_FLAME_VSCROLL+frame,&delta));
        uint16_t signed_delta=(delta&128u)?(uint16_t)(0xff00u|delta):delta;
        uint32_t value=((uint32_t)foreground<<16)|(uint16_t)(background+signed_delta);
        s3k_put32(RAM(m,S3K_RAM_VSCROLL_BUFFER+4u*column),value);
    }
    return S3K_OK;
}
static uint16_t asr_word(uint16_t v,unsigned n) {
    return (uint16_t)((v>>n)|((v&32768u)?(65535u<<(16u-n)):0u));
}
S3kResult s3k_aiz1_intro_deform(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    s3k_put16(RAM(m,S3K_RAM_CAMERA_BG_Y_COPY),s3k_be16(RAM(m,S3K_RAM_CAMERA_Y_COPY)));
    uint16_t position=s3k_be16(RAM(m,S3K_RAM_AIZ_FG_1));
    cpu_time(20,12,(position&32768u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bmi.s */
    if (!(position&32768u)) cpu_time(12);                                           /* TONGARA-EXTRAS: 68000 time: move.w */
    if (!(position&32768u)) position=s3k_be16(RAM(m,S3K_RAM_CAMERA_COPY));
    position=asr_word(position,1);uint8_t *table=RAM(m,S3K_RAM_HSCROLL_TABLE);
    cpu_time(8,8,8,s3k_signed16(position)>=0x580?8:10);                             /* TONGARA-EXTRAS: 68000 time: asr.w, lea, cmpi.w, blt.s */
    s3k_put16(table+40,position);
    if (s3k_signed16(position)>=0x580) {
        cpu_time(4,8,10);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.w, dbf */
        for (unsigned i=1;i<37u;i++) cpu_time(8,i<36u?10:14);                       /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
        for (unsigned i=1;i<37u;i++) s3k_put16(table+40+2u*i,position);
    } else {
        cpu_time(8,8,4,4,4,18,4);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, swap, clr.w, move.l, asr.l, moveq */
        for (unsigned i=1;i<37u;i++) cpu_time(8,4,4,8,8,i<36u?10:14);               /* TONGARA-EXTRAS: 68000 time: add.l, move.l, swap, addi.w, move.w, dbf */
        uint32_t value=(uint32_t)(uint16_t)(position-0x580u)<<16,step=asr_long(value,5);
        for (unsigned i=1;i<37u;i++) {
            value+=step;s3k_put16(table+40+2u*i,(uint16_t)((value>>16)+0x580u));
        }
    }
    uint16_t first=s3k_be16(table+40);s3k_put16(table,(first&32768u)?0:first);
    cpu_time(8,8,8,(first&32768u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, bpl.s */
    if (first&32768u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(8,8,4);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, moveq */
    for (unsigned i=0;i<9u;i++) {
        uint16_t value=s3k_be16(table+42+8u*i);s3k_put16(table+4+4u*i,(value&32768u)?0:value);
        cpu_time(8,(value&32768u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
        if (value&32768u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(8,8,8,i<8u?10:14);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, addq.w, dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_aiz1_deform(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,8,12,12,8,4,4,18,4,8,4,14,8,8);                                     /* TONGARA-EXTRAS: 68000 time: AIZ1_Deform: move.w, asr.w, move.w, move.w, subi.w, swap, clr.w, asr.l, move.l, add.l, move.l, lsl.l, sub.l, lea */
    cpu_time(4,8,4,8,4,12,12,12,4,8,4,12,12,4,8,4,12);                              /* TONGARA-EXTRAS: 68000 time: swap, move.w, swap, add.l, swap, move.w x3, swap, add.l, swap, move.w x2, swap, add.l, swap, move.w */
    cpu_time(8,4,4,8,4,16,32,10,4);                                                 /* TONGARA-EXTRAS: 68000 time: lea, move.l, swap, move.w, swap, move.l, addi.l, asr.l, moveq */
    s3k_put16(RAM(m,S3K_RAM_CAMERA_BG_Y_COPY),asr_word(s3k_be16(RAM(m,S3K_RAM_CAMERA_Y_COPY)),1));
    uint16_t x=s3k_be16(RAM(m,S3K_RAM_CAMERA_COPY));uint8_t *table=RAM(m,S3K_RAM_HSCROLL_TABLE);
    uint32_t base=asr_long((uint32_t)(uint16_t)(x-0x1300u)<<16,5),step=base+base,value=step*8u-step;
    s3k_put16(table+0x30,(uint16_t)(value>>16));value+=step;
    s3k_put16(table+4,(uint16_t)(value>>16));s3k_put16(table+0x32,(uint16_t)(value>>16));s3k_put16(table+0x3a,(uint16_t)(value>>16));
    value+=step;s3k_put16(table+0x34,(uint16_t)(value>>16));s3k_put16(table+0x38,(uint16_t)(value>>16));
    value+=step;s3k_put16(table+0x36,(uint16_t)(value>>16));s3k_put16(table+0x14,(uint16_t)(base>>16));
    uint32_t phase=s3k_be32(table+0x3c);s3k_put32(table+0x3c,phase+0x2000u);value=asr_long(base,1);
    for (unsigned i=0;i<6u;i++) {
        cpu_time(8,4,8,4,8,i<5u?10:14);                                             /* TONGARA-EXTRAS: 68000 time: loc_3B0AE: add.l, swap, move.w, swap, add.l, dbf */
        value+=phase;s3k_put16(table+0x12-2u*i,(uint16_t)(value>>16));value+=base;
    }
    cpu_time(8,4,14,4);                                                             /* TONGARA-EXTRAS: 68000 time: lea, move.l, asr.l, moveq */
    value=base;step=asr_long(base,3);
    for (unsigned i=0;i<13u;i++) {
        cpu_time(8,4,8,4,i<12u?10:14);                                              /* TONGARA-EXTRAS: 68000 time: loc_3B0C6: add.l, swap, move.w, swap, dbf */
        value+=step;s3k_put16(table+0x16+2u*i,(uint16_t)(value>>16));}
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

S3kResult s3k_aiz2_resize(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *state=RAM(m,S3K_RAM_DYNAMIC_RESIZE_ROUTINE);
    uint16_t x=s3k_be16(RAM(m,S3K_RAM_CAMERA_X));
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: AIZ2_Resize: moveq, move.b, move.w, jmp */
    if (*state==0) {                                                                /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u?8:10);                 /* TONGARA-EXTRAS: 68000 time: loc_1C64E: cmpi.w, bne.s */
        if (s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u) cpu_time(16,10);              /* TONGARA-EXTRAS: 68000 time: move.b, bra.w */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: addq.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (*state==0) *state=s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u?0x12:2;
    switch (*state) {
    case 2:case 0x12:
        cpu_time(16,x>=0x2e0u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (x>=0x2e0u) {
            cpu_time(8,12,12,16,16,s3k_be16(RAM(m,S3K_RAM_APPARENT_ZONE_AND_ACT))==1?8:10);/* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, addq.b, cmpi.w, bne.s */
            if (s3k_be16(RAM(m,S3K_RAM_APPARENT_ZONE_AND_ACT))==1) cpu_time(16,16); /* TONGARA-EXTRAS: 68000 time: move.w, addq.b */
            s3k_put16(RAM(m,S3K_RAM_CAMERA_MAX_Y),0x590);
            s3k_put16(RAM(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS),0x590);
            uint16_t lock=*state==2?0xf50:0x1040;*state+=2;
            if (s3k_be16(RAM(m,S3K_RAM_APPARENT_ZONE_AND_ACT))==1) { s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_X),lock);*state+=2; }
        }
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        break;
    case 4:case 0x14: {
        int knux=*state==0x14;uint16_t height=x<(knux?0xe80u:0xed0u)?0x590:(knux?0x450:0x2b8);
        s3k_put16(RAM(m,S3K_RAM_CAMERA_MAX_Y),height);s3k_put16(RAM(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS),height);
        uint16_t lock=knux?0x1040:0xf50;
        cpu_time(8,16,x<(knux?0xe80u:0xed0u)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blo.s */
        if (x>=(knux?0xe80u:0xed0u)) cpu_time(8);                                   /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,12,16,x>=lock?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w, cmpi.w, blo.s */
        if (x<lock) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
        if (x>=lock) {
            cpu_time(16,12,s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))?10:8);          /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, bne.s */
            s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_X),lock);
#if DCRSDK_FIX_AIZ_DEBUG_BOSS
            /* TONGARA-EXTRAS: BUG FIXES: AIZ 1 BOSS IN DEBUG. The spot is passed once: passed in debug
             * placement, the original never makes the boss, and act 1 never ends. */
            if (!s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT)) || dcrsdk_feature(m,DCRSDK_FEATURE_FIX_AIZ_DEBUG_BOSS)) {
#else
            if (!s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))) {
#endif
                cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
                uint32_t object;uint16_t counter;int found;TRY(s3k_allocate_object(m,&object,&counter,&found));
                cpu_time(found?8:10);                                               /* TONGARA-EXTRAS: 68000 time: bne.s */
                if (found) cpu_time(20,16,16);                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
                if (found) {
                    s3k_put32(RAM(m,object),S3K_ROM_AIZ_MINIBOSS);
                    s3k_put16(RAM(m,object+16),knux?0x11d0:0x11f0);s3k_put16(RAM(m,object+20),knux?0x420:0x289);
                }
            }
            if (knux) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(16,16);                                                        /* TONGARA-EXTRAS: 68000 time: addq.b, rts */
            if (knux) s3k_put16(RAM(m,S3K_RAM_TARGET_WATER_LEVEL),0xf80);
            *state+=2;
        } break;
    }
    case 6:
        cpu_time(16,x>=0x1500u?8:10);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (x>=0x1500u) cpu_time(16,16,16);                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (x>=0x1500u) { s3k_put16(RAM(m,S3K_RAM_CAMERA_MAX_Y),0x630);s3k_put16(RAM(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS),0x630);*state+=2; } break;
    case 8:case 0x18: {
        int knux=*state==0x18;
        cpu_time(16,x<(knux?0x3b80u:0x3c00u)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (x>=(knux?0x3b80u:0x3c00u)) cpu_time(12,*RAM(m,S3K_RAM_KOS_MODULES_LEFT)?10:8);/* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (x<(knux?0x3b80u:0x3c00u) || *RAM(m,S3K_RAM_KOS_MODULES_LEFT)) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: rts */
        if (x<(knux?0x3b80u:0x3c00u) || *RAM(m,S3K_RAM_KOS_MODULES_LEFT)) break;
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
        TRY(s3k_queue_kos(m,S3K_ROM_AIZ2_BOMBER_BLOCKS,S3K_RAM_BLOCK_TABLE+0xab8));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,S3K_ROM_AIZ2_BOMBER_ART,0x1fc*32));
        if (!knux) cpu_time(12,8,20);                                               /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        if (!knux) TRY(s3k_queue_kos_module(m,S3K_ROM_AIZ2_BOMBER_ART2,S3K_TILE_AIZ2_BOMBER*32));
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr LoadPalette_Immediate */
        TRY(s3k_load_palette(m,S3K_PAL_AIZ_BOSS,1));
        if (knux) cpu_time(16,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
        cpu_time(16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: st, addq.b, rts */
        if (knux) { s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_X),0x3b80);s3k_put16(RAM(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS),0x5da); }
        *RAM(m,S3K_RAM_AIZ_FG_5)=255;*state+=2;break;
    }
    case 0xa:
        cpu_time(16,x>=0x3f00u?8:10);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (x>=0x3f00u) cpu_time(8,12,12,16);                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, addq.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (x>=0x3f00u) { s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_Y),0x15a);s3k_put16(RAM(m,S3K_RAM_CAMERA_TARGET_MIN_Y_POS),0x15a);*state+=2; } break;
    case 0xc:
        cpu_time(16,x>=0x4000u?8:10);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (x>=0x4000u) cpu_time(8,12,12,16);                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, addq.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (x>=0x4000u) { s3k_put16(RAM(m,S3K_RAM_CAMERA_MAX_Y),0x15a);s3k_put16(RAM(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS),0x15a);*state+=2; } break;
    case 0xe:
        cpu_time(16,x>=0x4160u?8:10);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (x>=0x4160u) cpu_time(16,16);                                            /* TONGARA-EXTRAS: 68000 time: st, addq.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: AIZ2_SonicResizeEnd: rts */
        if (x>=0x4160u) { *RAM(m,S3K_RAM_EVENTS_FG_4)=255;*state+=2; } break;
    case 0x16:
        cpu_time(16,x>=0x11a0u?8:10);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (x>=0x11a0u) cpu_time(16,16);                                            /* TONGARA-EXTRAS: 68000 time: move.w, addq.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (x>=0x11a0u) { s3k_put16(RAM(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS),0x820);*state+=2; } break;
    case 0x1a:
        cpu_time(8,12,x>=0x3f80u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhi.s */
        if (x>=0x3f80u) cpu_time(12,16);                                            /* TONGARA-EXTRAS: 68000 time: move.w, addq.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: AIZ2_KnuxResizeEnd: rts */
        if (x>=0x3f80u) { s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_X),0x3f80);*state+=2; } break;
    case 0x10:case 0x1c:
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        break;
    default:return S3K_UNMAPPED;
    }
    return S3K_OK;
}

S3kResult s3k_aiz_plane_intro_init(S3kMemory *m,uint32_t address) {
    if (!m || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    cpu_time(16,24,16,16,16,16,16,16,16,16,24,16,16,16,8,16,16,16);                 /* TONGARA-EXTRAS: 68000 time: loc_674AC, addq.b to rts */
    uint8_t *p=RAM(m,address);p[5]=(uint8_t)(p[5]+2u);s3k_put32(p+12,S3K_ROM_SONIC_MAP);
    s3k_put16(p+10,S3K_TILE_PLAYER_1);s3k_put16(p+8,0x280);p[34]=0xba;p[7]=0x40;p[6]=0x20;
    s3k_put16(p+16,0x60);s3k_put16(p+20,0x30);s3k_put16(p+46,0x40);
    s3k_put32(p+52,S3K_ROM_AIZ_PLANE_LAUNCH_CALLBACK);s3k_put16(p+64,8);
    s3k_put16(RAM(m,S3K_RAM_AIZ_FG_1),0xe918);*RAM(m,S3K_RAM_PLAYER_PREV_FRAME)=255;
    *RAM(m,S3K_RAM_PLAYER_1+34)=0;*RAM(m,S3K_RAM_PLAYER_1+46)=0x53;return S3K_OK;
}
S3kResult s3k_aiz_intro_advance(S3kMemory *m,uint32_t address) {
    if (!m || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint16_t speed=s3k_be16(RAM(m,address+64)),position=s3k_be16(RAM(m,S3K_RAM_AIZ_FG_1));
    cpu_time(12,12,(position&32768u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: sub_67A08: move.w, move.w, bpl.s */
    if (position&32768u) cpu_time(4,12,16);                                         /* TONGARA-EXTRAS: 68000 time: add.w, move.w, rts */
    else cpu_time(16,16);                                                           /* TONGARA-EXTRAS: 68000 time: add.w, rts */
    uint32_t target=(position&32768u)?S3K_RAM_AIZ_FG_1:S3K_RAM_PLAYER_1+16;
    s3k_put16(RAM(m,target),(uint16_t)(s3k_be16(RAM(m,target))+speed));return S3K_OK;
}

S3kResult s3k_aiz_plane_launch(S3kMemory *m,uint32_t address) {
    if (!m || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    cpu_time(16,16,16,8,12);                                                        /* TONGARA-EXTRAS: 68000 time: loc_6751A: move.b, move.w, move.w, lea, jmp */
    uint8_t *p=RAM(m,address);p[5]=4;s3k_put16(p+24,0x300);s3k_put16(p+26,0x600);
    uint32_t table=S3K_ROM_AIZ_PLANE_LAUNCH_CHILDREN;unsigned created;
    return s3k_create_child1_normal(m,address,&table,&created);
}
S3kResult s3k_aiz_plane_departure(S3kMemory *m,uint32_t address) {
    if (!m || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *p=RAM(m,address);uint16_t velocity=(uint16_t)(s3k_be16(p+26)-0x18u);s3k_put16(p+26,velocity);
    cpu_time(20,velocity?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_67536: subi.w, beq.s */
    if (velocity) {
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp */
        S3kObject o;memcpy(o.bytes,p,sizeof o.bytes);s3k_move_sprite2(&o);memcpy(p,o.bytes,sizeof o.bytes);return S3K_OK;
    }
    cpu_time(16,16,16,24,10);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, clr.w, move.w, move.l, jmp */
    p[5]=6;s3k_put16(p+24,0);s3k_put16(p+46,0x5f);s3k_put32(p+52,S3K_ROM_AIZ_PLANE_JUMP_CALLBACK);
    return s3k_swing_setup1(m,address);
}
S3kResult s3k_aiz_plane_jump(S3kMemory *m,uint32_t address) {
    if (!m || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    cpu_time(16,16,16,24,20,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_67572: move.b, move.w, move.w, move.l, bset, rts */
    uint8_t *p=RAM(m,address);p[5]=8;s3k_put16(p+24,0x400);s3k_put16(p+26,0xfc00);
    s3k_put32(p+48,S3K_ROM_AIZ_PLANE_JUMP_ANIMATION);p[56]|=8;return S3K_OK;
}
S3kResult s3k_aiz_intro_animation(S3kMemory *m,uint32_t address) {
    if (!m || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *p=RAM(m,address);uint32_t table=s3k_be32(p+48);p[36]=(uint8_t)(p[36]-1u);
    cpu_time(16,16,(p[36]&128u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_67A20: movea.l, subq.b, bpl.s */
    if (!(p[36]&128u)) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(p[36]&128u)) return S3K_OK;
    TRY(s3k_read8(m,table,p+36));uint16_t index=(uint16_t)(p[35]+1u);uint8_t limit;
    TRY(s3k_read8(m,table+1u,&limit));
    cpu_time(16,4,12,4,12,(uint8_t)index<limit?10:8);                               /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, addq.w, cmp.b, blo.s */
    if ((uint8_t)index>=limit) cpu_time(4);                                         /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,4,14,12,16);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, move.b, rts */
    if ((uint8_t)index>=limit) index=0;
    p[35]=(uint8_t)index;TRY(s3k_read8(m,table+2u+index,p+34));return S3K_OK;
}
S3kResult s3k_aiz_intro_super(S3kMemory *m,uint32_t address) {
    if (!m || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: sub_679B8: move.b, move.b */
    int odd=(*RAM(m,S3K_RAM_VINT_COUNT+3)&2u)!=0;                                   /* TONGARA-EXTRAS: 68000 time: the btst's read, as the next line's */
    *RAM(m,S3K_RAM_SUPER_FLAG)=1;*RAM(m,address+34)=(*RAM(m,S3K_RAM_VINT_COUNT+3)&2u)?0x22:0x21;
    cpu_time(16,odd?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (odd) cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: move.b */
    uint8_t *timer=RAM(m,S3K_RAM_PALETTE_TIMER);*timer=(uint8_t)(*timer-1u);
    cpu_time(16,(*timer&128u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if (!(*timer&128u)) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(*timer&128u)) return S3K_OK;
    *timer=6;uint16_t frame=s3k_be16(RAM(m,S3K_RAM_PALETTE_FRAME)),next=(uint16_t)(frame+6u);
    cpu_time(16,12,12,16,16,next<0x36u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.b, lea, move.w, addq.w, cmpi.w, blo.s */
    if (next>=0x36u) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(8,26,18,16);                                                           /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.w, rts */
    s3k_put16(RAM(m,S3K_RAM_PALETTE_FRAME),next<0x36u?next:0x24u);
    uint32_t source=S3K_ROM_PAL_SUPER_SONIC+(uint32_t)s3k_signed16(frame);
    for (unsigned i=0;i<6u;i++) { TRY(s3k_read8(m,source+i,RAM(m,S3K_RAM_NORMAL_PALETTE+4u+i))); }
    return S3K_OK;
}
S3kResult s3k_aiz_plane_fall(S3kMemory *m,uint32_t address) {
    if (!m || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_67594: subi.w, jsr */
    uint8_t *p=RAM(m,address);s3k_put16(p+24,(uint16_t)(s3k_be16(p+24)-0x40u));
    S3kObject o;memcpy(o.bytes,p,sizeof o.bytes);s3k_move_sprite(&o);memcpy(p,o.bytes,sizeof o.bytes);
    cpu_time(16,s3k_be16(p+20)>=0x130u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (s3k_be16(p+20)<0x130u) cpu_time(12);                                        /* TONGARA-EXTRAS: 68000 time: jmp */
    if (s3k_be16(p+20)<0x130u) return s3k_aiz_intro_animation(m,address);
    cpu_time(16,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.w, clr.w, rts */
    p[5]=0xa;s3k_put16(p+20,0x130);s3k_put16(p+26,0);return S3K_OK;
}
static S3kResult intro_callback(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)user;(void)counter;
    switch (code) {
    case S3K_ROM_AIZ_PLANE_LAUNCH_CALLBACK:return s3k_aiz_plane_launch(m,*address);
    case S3K_ROM_AIZ_PLANE_JUMP_CALLBACK:return s3k_aiz_plane_jump(m,*address);
    case S3K_ROM_AIZ_PLANE_TRAIL_CALLBACK:return s3k_aiz_plane_trail(m,*address);
    default:return S3K_UNMAPPED;
    }
}
S3kResult s3k_aiz_plane_wait(S3kMemory *m,uint32_t address) {
    uint16_t counter=0;return s3k_object_wait(m,&address,&counter,intro_callback,NULL);
}
S3kResult s3k_aiz_plane_bob(S3kMemory *m,uint32_t address) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_67560: jsr */
    int turned;TRY(s3k_swing(m,address,0,&turned));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr */
    uint8_t *p=RAM(m,address);S3kObject o;memcpy(o.bytes,p,sizeof o.bytes);s3k_move_sprite2(&o);memcpy(p,o.bytes,sizeof o.bytes);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp */
    return s3k_aiz_plane_wait(m,address);
}
S3kResult s3k_aiz_intro_super_init(S3kMemory *m,uint32_t address) {
    if (!m || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    cpu_time(24,16,16,16,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_67996: move.l, move.b, move.b, move.w, move.w, rts */
    uint8_t *p=RAM(m,address);s3k_put32(p+12,S3K_ROM_SUPER_SONIC_MAP);p[34]=0x21;
    *RAM(m,S3K_RAM_PALETTE_TIMER)=0;s3k_put16(RAM(m,S3K_RAM_PALETTE_FRAME),0x24);
    s3k_put16(RAM(m,S3K_RAM_SUPER_FRAME_COUNT),0x7fff);return S3K_OK;
}
S3kResult s3k_aiz_plane_accelerate(S3kMemory *m,uint32_t address) {
    if (!m || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_675C0: subi.w, jsr */
    uint8_t *p=RAM(m,address);s3k_put16(p+24,(uint16_t)(s3k_be16(p+24)-0x40u));
    S3kObject o;memcpy(o.bytes,p,sizeof o.bytes);s3k_move_sprite2(&o);memcpy(p,o.bytes,sizeof o.bytes);
    cpu_time(16,s3k_be16(p+16)<0x40u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (s3k_be16(p+16)>=0x40u) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (s3k_be16(p+16)>=0x40u) return S3K_OK;
    cpu_time(16,16,16,24,16,10);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.l, move.w, bra.w */
    p[5]=0xc;s3k_put16(p+16,0x40);s3k_put16(p+46,5);s3k_put32(p+52,S3K_ROM_AIZ_PLANE_TRAIL_CALLBACK);
    s3k_put16(p+58,0x3f);return s3k_aiz_intro_super_init(m,address);
}
S3kResult s3k_aiz_plane_trail(S3kMemory *m,uint32_t address) {
    if (!m || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *p=RAM(m,address);
    cpu_time(16,16,s3k_be16(p+16)<0x80u?10:12);                                     /* TONGARA-EXTRAS: 68000 time: loc_675FA: move.w, cmpi.w, blo.w */
    if (s3k_be16(p+16)<0x80u) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(8,12);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jmp */
    s3k_put16(p+46,5);if (s3k_be16(p+16)<0x80u) return S3K_OK;
    uint32_t table=S3K_ROM_AIZ_PLANE_TRAIL_CHILDREN;unsigned created;return s3k_create_child1_normal(m,address,&table,&created);
}
S3kResult s3k_aiz_plane_transform_wait(S3kMemory *m,uint32_t address) {
    if (!m || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *p=RAM(m,address);uint16_t timer=(uint16_t)(s3k_be16(p+58)-1u);s3k_put16(p+58,timer);
    cpu_time(16,(timer&32768u)?12:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_67614: subq.w, bpl.w */
    if (timer&32768u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (timer&32768u) p[5]=0xe;
    return S3K_OK;
}
S3kResult s3k_aiz_plane_super_motion(S3kMemory *m,uint32_t address) {
    if (!m || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *p=RAM(m,address);uint8_t phase=p[5];
    if (phase!=0xe && phase!=0x10 && phase!=0x12 && phase!=0x14 && phase!=0x18) return S3K_UNMAPPED;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w */
    TRY(s3k_aiz_intro_super(m,address));
    if (phase==0x18) {
        int reached=s3k_be16(RAM(m,S3K_RAM_PLAYER_1+16))>=0x1240u;                  /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,reached?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_676E8: cmpi.w, bhs.s */
        if (reached) cpu_time(16,20);                                               /* TONGARA-EXTRAS: 68000 time: move.b, subi.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (s3k_be16(RAM(m,S3K_RAM_PLAYER_1+16))>=0x1240u) {
            p[5]=0x1a;s3k_put16(p+20,(uint16_t)(s3k_be16(p+20)-0x20u));
        }
        return S3K_OK;
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr */
    TRY(s3k_aiz_plane_wait(m,address));
    if (phase==0xe) {
        uint16_t x=(uint16_t)(s3k_be16(p+16)+4u);s3k_put16(p+16,x);
        cpu_time(12,4,12,8,x>=0x200u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_67624: move.w, addq.w, move.w, cmpi.w, bhs.s */
        if (x>=0x200u) cpu_time(16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (x>=0x200u) { p[5]=0x10;s3k_put16(p+58,0x1f); }
    } else if (phase==0x12) {
        uint16_t x=(uint16_t)(s3k_be16(p+16)-4u);s3k_put16(p+16,x);
        cpu_time(12,8,12,8,x<=0x120u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_67674: move.w, subi.w, move.w, cmpi.w, bls.s */
        if (x<=0x120u) cpu_time(16,20,16,16);                                       /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.w, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (x<=0x120u) { p[5]=0x14;p[56]|=4;s3k_put16(p+58,0x1f);s3k_put16(p+64,0x10); }
    } else {
        uint16_t timer=(uint16_t)(s3k_be16(p+58)-1u);s3k_put16(p+58,timer);
        cpu_time(16,(timer&32768u)?12:10);                                          /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
        if ((timer&32768u) && phase==0x10) cpu_time(16,20,16);                      /* TONGARA-EXTRAS: 68000 time: loc_6764E: move.b, bset, move.w */
        if ((timer&32768u) && phase!=0x10) cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: loc_676AC: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (timer&32768u) {
            p[5]=phase==0x10?0x12:0x16;
            if (phase==0x10) { p[56]|=4;s3k_put16(p+64,0xc); }
        }
    }
    return S3K_OK;
}
S3kResult s3k_aiz_plane_knuckles_trigger(S3kMemory *m,uint32_t address) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_676C6: bsr.w */
    TRY(s3k_aiz_intro_super(m,address));
    int reached=s3k_be16(RAM(m,S3K_RAM_PLAYER_1+16))>=0x918u;                       /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,reached?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (!reached) cpu_time(12);                                                     /* TONGARA-EXTRAS: 68000 time: jmp */
    if (s3k_be16(RAM(m,S3K_RAM_PLAYER_1+16))<0x918u) return s3k_aiz_plane_wait(m,address);
    cpu_time(16,8,12);                                                              /* TONGARA-EXTRAS: 68000 time: move.b, lea, jmp */
    *RAM(m,address+5)=0x18;uint32_t table=S3K_ROM_AIZ_PLANE_KNUCKLES_CHILDREN;unsigned created;
    return s3k_create_child6_simple(m,address,&table,&created);
}
S3kResult s3k_aiz_plane_punch(S3kMemory *m,uint32_t address) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_67704: bsr.w */
    TRY(s3k_aiz_intro_super(m,address));
    uint8_t *player=RAM(m,S3K_RAM_PLAYER_1);
    cpu_time(16,s3k_be16(player+16)>=0x13d0u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (s3k_be16(player+16)<0x13d0u) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if (s3k_be16(player+16)<0x13d0u) return S3K_OK;
    cpu_time(16,8,16,20,16,16,16,16,16,16,16,16,16,16,8,8,4);                       /* TONGARA-EXTRAS: 68000 time: st, lea, move.b, bset, move.w x3, move.b, clr.b, clr.w, st, clr.b, move.b, move.w, lea, lea, moveq */
    *RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTERS)=255;player[5]=4;player[42]|=2;
    s3k_put16(player+26,0xfc00);s3k_put16(player+24,0xfe00);s3k_put16(player+28,0);
    player[32]=0x1a;player[46]=0;s3k_put16(RAM(m,S3K_RAM_CTRL_HELD_LOGICAL),0);*RAM(m,S3K_RAM_CTRL_1_LOCKED)=255;
    *RAM(m,S3K_RAM_SUPER_FLAG)=0;*RAM(m,S3K_RAM_SUPER_PALETTE_STATUS)=2;
    s3k_put16(RAM(m,S3K_RAM_PALETTE_FRAME),0x1e);
    for (unsigned i=0;i<8u;i++) cpu_time(20,i<7u?10:14);                            /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    const uint8_t *palette;TRY(s3k_rom_slice(&m->rom,S3K_ROM_AIZ_INTRO_EMERALD_PALETTE,32,&palette));
    memcpy(RAM(m,S3K_RAM_NORMAL_PALETTE+96),palette,32);
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr */
    uint32_t table=S3K_ROM_AIZ_PLANE_EMERALD_CHILDREN;unsigned created;
    TRY(s3k_create_child6_simple(m,address,&table,&created));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp */
    return s3k_go_delete_sprite(m,address);
}
S3kResult s3k_aiz_plane_intro(S3kMemory *m,uint32_t address) {
    if (!m || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_AIZPlaneIntro: moveq, move.b, move.w, jsr */
    switch (*RAM(m,address+5)) {
    case 0:TRY(s3k_aiz_plane_intro_init(m,address));break;
    case 2:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_67514: jmp */
        TRY(s3k_aiz_plane_wait(m,address));break;
    case 4:TRY(s3k_aiz_plane_departure(m,address));break;
    case 6:TRY(s3k_aiz_plane_bob(m,address));break;
    case 8:TRY(s3k_aiz_plane_fall(m,address));break;
    case 10:TRY(s3k_aiz_plane_accelerate(m,address));break;
    case 12:TRY(s3k_aiz_plane_transform_wait(m,address));break;
    case 14:case 16:case 18:case 20:case 24:TRY(s3k_aiz_plane_super_motion(m,address));break;
    case 22:TRY(s3k_aiz_plane_knuckles_trigger(m,address));break;
    case 26:TRY(s3k_aiz_plane_punch(m,address));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr */
    TRY(s3k_sonic_load_plc(m,address));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w */
    TRY(s3k_aiz_intro_advance(m,address));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp */
    return s3k_draw_sprite(m,address);
}
S3kResult s3k_aiz_plane_follow(S3kMemory *m,uint32_t address) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_677CE: jsr */
    int turned;TRY(s3k_swing(m,address,0,&turned));uint8_t *p=RAM(m,address);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr */
    S3kObject o;memcpy(o.bytes,p,sizeof o.bytes);s3k_move_sprite2(&o);memcpy(p,o.bytes,sizeof o.bytes);
    uint32_t parent=(uint32_t)s3k_signed16(s3k_be16(p+70));
    if ((parent&0xffffffu)<0xff0000u || (parent&65535u)>65536u-74u) return S3K_UNMAPPED;
    uint8_t flags=*RAM(m,parent+56);
    cpu_time(12,16,(flags&4u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
    if (flags&4u) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16,(flags&8u)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(flags&8u)) cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: jsr */
    if (flags&4u) s3k_put32(p,S3K_ROM_AIZ_PLANE_EXIT);
    if (!(flags&8u)) { TRY(s3k_refresh_child_position(m,address)); }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp */
    return s3k_draw_sprite(m,address);
}
S3kResult s3k_aiz_plane_exit(S3kMemory *m,uint32_t address) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_67800: jsr */
    int turned;TRY(s3k_swing(m,address,0,&turned));uint8_t *p=RAM(m,address);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr */
    S3kObject o;memcpy(o.bytes,p,sizeof o.bytes);s3k_move_sprite2(&o);memcpy(p,o.bytes,sizeof o.bytes);
    uint16_t x=(uint16_t)(s3k_be16(p+16)-4u);s3k_put16(p+16,x);
    cpu_time(16,16,x<0x20u?10:8,12);                                                /* TONGARA-EXTRAS: 68000 time: subq.w, cmpi.w, blo.s, jmp */
    return x<0x20u?s3k_go_delete_sprite(m,address):s3k_draw_sprite(m,address);
}
S3kResult s3k_aiz_plane_part(S3kMemory *m,uint32_t address,unsigned part,int initialize) {
    if (!m || part>1u || (initialize!=0 && initialize!=1) || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    if (initialize) {
        cpu_time(24,16,16,16,16,20);                                                /* TONGARA-EXTRAS: 68000 time: loc_67824: move.l, move.w, move.w, move.b, move.b, move.l */
        uint8_t *p=RAM(m,address);s3k_put32(p+12,S3K_ROM_AIZ_INTRO_PLANE_MAP);s3k_put16(p+10,S3K_TILE_AIZ_INTRO_PLANE);
        s3k_put16(p+8,0x280);p[7]=0xc;
        s3k_put32(p,part?S3K_ROM_AIZ_PLANE_PART2_UPDATE:S3K_ROM_AIZ_PLANE_PART1_UPDATE);
    }
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_6784A: lea, jsr */
    uint32_t table=part?S3K_ROM_AIZ_PLANE_PART2_ANIMATION:S3K_ROM_AIZ_PLANE_PART1_ANIMATION;uint16_t counter=0;
    TRY(s3k_animate_raw_no_sst(m,&address,table,&counter,NULL,NULL));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr */
    TRY(s3k_refresh_child_position(m,address));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp */
    return s3k_child_draw_sprite(m,address);
}
S3kResult s3k_aiz_plane_setup(S3kMemory *m,uint32_t address) {
    if (!m || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    cpu_time(20,24,16,16,16,16,18);                                                 /* TONGARA-EXTRAS: 68000 time: loc_6777A: move.l, move.l, move.w, move.w, move.b, move.b, jsr */
    uint8_t *p=RAM(m,address);s3k_put32(p,S3K_ROM_AIZ_PLANE_FOLLOW);s3k_put32(p+12,S3K_ROM_AIZ_INTRO_PLANE_MAP);
    s3k_put16(p+10,S3K_TILE_AIZ_INTRO_PLANE);s3k_put16(p+8,0x280);p[7]=0x20;
    TRY(s3k_swing_setup1(m,address));
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr */
    TRY(s3k_queue_kos_module(m,S3K_ROM_AIZ_INTRO_PLANE_ART,(uint16_t)(S3K_TILE_AIZ_INTRO_PLANE*32u)));
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr */
    TRY(s3k_queue_kos_module(m,S3K_ROM_AIZ_INTRO_EMERALD_ART,(uint16_t)(S3K_TILE_AIZ_INTRO_EMERALDS*32u)));
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp */
    uint32_t table=S3K_ROM_AIZ_PLANE_PART_CHILDREN;unsigned created;return s3k_create_child1_normal(m,address,&table,&created);
}
static S3kResult wave_callback(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)user;(void)counter;if (code!=S3K_ROM_GO_DELETE_SPRITE) return S3K_UNMAPPED;
    return s3k_go_delete_sprite(m,*address);
}
S3kResult s3k_aiz_intro_wave(S3kMemory *m,uint32_t address,int initialize) {
    if (!m || (initialize!=0 && initialize!=1) || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *p=RAM(m,address);
    if (initialize) {
        cpu_time(20,24,16,16,16,20,12,24,24);                                       /* TONGARA-EXTRAS: 68000 time: loc_678A0: move.l, move.l, move.w, move.w, move.b, bset, movea.w, move.l, move.l */
        s3k_put32(p,S3K_ROM_AIZ_INTRO_WAVE_UPDATE);s3k_put32(p+12,S3K_ROM_AIZ_INTRO_WAVE_MAP);
        s3k_put16(p+10,S3K_TILE_AIZ_INTRO_SPRITES);s3k_put16(p+8,0x100);p[7]=0x10;p[4]|=1;
        s3k_put32(p+48,S3K_ROM_AIZ_INTRO_WAVE_ANIMATION);s3k_put32(p+52,S3K_ROM_GO_DELETE_SPRITE);
    }
    cpu_time(16,s3k_be16(p+16)<0x60u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_678DA: cmpi.w, blo.s */
    if (s3k_be16(p+16)<0x60u) cpu_time(12);                                         /* TONGARA-EXTRAS: 68000 time: jmp */
    if (s3k_be16(p+16)<0x60u) return s3k_delete_sprite(m,address);
    cpu_time(12,12,16,20);                                                          /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, sub.w, jsr */
    uint32_t parent=(uint32_t)s3k_signed16(s3k_be16(p+70));
    if ((parent&0xffffffu)<0xff0000u || (parent&65535u)>65536u-74u) return S3K_UNMAPPED;
    s3k_put16(p+16,(uint16_t)(s3k_be16(p+16)-s3k_be16(RAM(m,parent+64))));
    uint16_t counter=0;int changed;TRY(s3k_animate_raw_multi_delay(m,&address,0,1,&counter,wave_callback,NULL,&changed));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp */
    return s3k_draw_sprite(m,address);
}
S3kResult s3k_aiz_emerald_collect(S3kMemory *m,uint32_t address) {
    if (!m || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *p=RAM(m,address);uint32_t knuckles=(uint32_t)s3k_signed16(s3k_be16(RAM(m,S3K_RAM_CUTSCENE_KNUCKLES_OBJECT)));
    if ((knuckles&0xffffffu)<0xff0000u || (knuckles&65535u)>65536u-74u) return S3K_UNMAPPED;
    uint8_t *q=RAM(m,knuckles);uint16_t low=(uint16_t)(s3k_be16(p+16)-8u),x=s3k_be16(q+16);
    cpu_time(12,12,12,4,4,x<low?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_6795C: movea.w, move.w, move.w, subq.w, cmp.w, blo.s */
    if (x>=low) cpu_time(8,4,x<(uint16_t)(low+16u)?10:8);                           /* TONGARA-EXTRAS: 68000 time: addi.w, cmp.w, blo.s */
    if (x<low || x>=(uint16_t)(low+16u)) cpu_time(12);                              /* TONGARA-EXTRAS: 68000 time: jmp */
    if (x<low || x>=(uint16_t)(low+16u)) return s3k_draw_sprite(m,address);
    cpu_time(12,16,(p[44]&2u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_6797C: move.w, btst, beq.s */
    if (p[44]&2u) cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: neg.w */
    uint16_t velocity=s3k_be16(q+24);if (p[44]&2u) velocity=(uint16_t)(0u-velocity);
    cpu_time(4,(velocity&32768u)?10:12);                                            /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w */
    if (velocity&32768u) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(12);                                                              /* TONGARA-EXTRAS: 68000 time: jmp */
    return (velocity&32768u)?S3K_OK:s3k_delete_sprite(m,address);
}
S3kResult s3k_aiz_emerald_fall(S3kMemory *m,uint32_t address,int initialize) {
    if (!m || (initialize!=0 && initialize!=1) || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *p=RAM(m,address);
    if (initialize) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_67900: lea, jsr */
        uint32_t table=S3K_ROM_AIZ_INTRO_EMERALD_ATTRIBUTES;TRY(s3k_set_up_obj_attributes(m,address,&table,1));
        cpu_time(12,8,12,20,16,8,20,20,4,20);                                       /* TONGARA-EXTRAS: 68000 time: move.b, lsr.b, move.b, move.l, move.b, lea, move.w, move.w, moveq, jsr */
        p[34]=(uint8_t)(p[44]>>1);s3k_put32(p,S3K_ROM_AIZ_INTRO_EMERALD_FALL);p[30]=4;
        s3k_put16(p+16,s3k_be16(RAM(m,S3K_RAM_PLAYER_1+16)));s3k_put16(p+20,s3k_be16(RAM(m,S3K_RAM_PLAYER_1+20)));
        TRY(s3k_set_indexed_velocity(m,address,0x40));
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_67938: jsr */
    uint16_t velocity=s3k_be16(p+26);S3kObject o;memcpy(o.bytes,p,sizeof o.bytes);s3k_move_sprite(&o);memcpy(p,o.bytes,sizeof o.bytes);
    cpu_time(4,(velocity&32768u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: tst.l, bmi.s */
    if (!(velocity&32768u)) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr */
        int16_t distance;uint8_t angle;TRY(s3k_object_floor_distance(m,address,0,0,&distance,&angle));
        cpu_time(4,distance<0?8:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if (distance<0) cpu_time(16,20);                                            /* TONGARA-EXTRAS: 68000 time: add.w, move.l */
        if (distance<0) { s3k_put16(p+20,(uint16_t)(s3k_be16(p+20)+(uint16_t)distance));s3k_put32(p,S3K_ROM_AIZ_INTRO_EMERALD_COLLECT); }
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp */
    return s3k_draw_sprite(m,address);
}
S3kResult s3k_cutscene_knuckles_select(S3kMemory *m,uint32_t *address,uint16_t *counter,S3kObjectRoutineCall call,void *user) {
    if (!m || !address || !counter || !call || (*address&0xffffffu)<0xff0000u || (*address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    cpu_time(12,4,12,18,12,8);                                                      /* TONGARA-EXTRAS: 68000 time: Obj_CutsceneKnuckles: move.w, moveq, move.b, movea.l, move.l, jmp */
    uint8_t *p=RAM(m,*address);s3k_put16(RAM(m,S3K_RAM_CUTSCENE_KNUCKLES_OBJECT),(uint16_t)*address);
    uint32_t table=S3K_ROM_CUTSCENE_KNUCKLES_INDEX+p[44];uint8_t bytes[4];
    for (unsigned i=0;i<4u;i++) { TRY(s3k_read8(m,table+i,bytes+i)); }
    uint32_t code=s3k_be32(bytes);s3k_put32(p,code);return call(user,m,code,address,counter);
}
static S3kResult opening_read_word(S3kMemory *m,uint32_t address,uint16_t *value) {
    uint8_t bytes[2];TRY(s3k_read8(m,address,bytes));TRY(s3k_read8(m,address+1u,bytes+1));*value=s3k_be16(bytes);return S3K_OK;
}
S3kResult s3k_break_object_to_pieces(S3kMemory *m,uint32_t address,uint32_t *velocities,unsigned *created,int sound,S3kZ80Bus bus,void *user) {
    if (!m || !velocities || !created || (sound!=0 && sound!=1) || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *p=RAM(m,address);*created=0;
    if (sound) cpu_time(4,20);                                                      /* TONGARA-EXTRAS: 68000 time: BreakObjectToPieces: moveq, jsr */
    if (sound) { TRY(s3k_play_sfx(m,S3K_SOUND_COLLAPSE,bus,user));s3k_put16(p+8,0x80); }
    if (sound) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(4,12,4,16,18,8,4,20,12,12,4,10);                                       /* TONGARA-EXTRAS: 68000 time: BreakObjectToPieces2: moveq to bra.s */
    uint32_t mapping=s3k_be32(p+12);uint16_t offset,count;
    TRY(opening_read_word(m,mapping+2u*p[34],&offset));mapping+=(uint32_t)s3k_signed16(offset);
    TRY(opening_read_word(m,mapping,&count));mapping+=2u;count=(uint16_t)(count-1u);
    p[4]|=32u;uint32_t code=s3k_be32(p);uint8_t flags=p[4];uint32_t target=address;
    for (;;) {
        cpu_time(12,16,12,20,20,20,20,20,20,20,16,16,count==0?14:10);               /* TONGARA-EXTRAS: 68000 time: BreakObjectToPieces_InitObject: move.l to dbf (code is 0, so move.l d4,code(a1) is assembled as move.l d4,(a1)) */
        uint8_t *q=RAM(m,target);s3k_put32(q,code);s3k_put32(q+12,mapping);q[4]=flags;
        s3k_put16(q+16,s3k_be16(p+16));s3k_put16(q+20,s3k_be16(p+20));
        s3k_put16(q+10,s3k_be16(p+10));s3k_put16(q+10,(uint16_t)(s3k_be16(q+10)|0x8000u));
        q[8]=p[8];q[7]=p[7];q[6]=p[6];uint16_t velocity;
        TRY(opening_read_word(m,*velocities,&velocity));*velocities+=2u;s3k_put16(q+24,velocity);
        TRY(opening_read_word(m,*velocities,&velocity));*velocities+=2u;s3k_put16(q+26,velocity);(*created)++;
        if (count==0) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
        if (count==0) return S3K_OK;
        count=(uint16_t)(count-1u);uint16_t counter;int found;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr */
        TRY(s3k_allocate_object_after(m,address,&target,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
        if (!found) return S3K_OK;
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: addq.w */
        mapping+=6u;
    }
}
S3kResult s3k_aiz_intro_rock(S3kMemory *m,uint32_t address,int initialize,S3kZ80Bus bus,void *user) {
    if (!m || (initialize!=0 && initialize!=1) || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *p=RAM(m,address);
    if (initialize) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_61F60: lea, jsr */
        uint32_t table=S3K_ROM_AIZ_INTRO_ROCK_ATTRIBUTES;TRY(s3k_set_up_obj_attributes(m,address,&table,1));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(p,S3K_ROM_AIZ_INTRO_ROCK_UPDATE);
    }
    uint32_t parent=(uint32_t)s3k_signed16(s3k_be16(p+70));uint8_t status;TRY(s3k_read8(m,parent+42u,&status));
    cpu_time(12,16,(status&128u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_61F70: movea.w, btst, bne.s */
    if (!(status&128u)) cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: jmp */
    if (!(status&128u)) return s3k_draw_sprite(m,address);
    cpu_time(12,16,20,12);                                                          /* TONGARA-EXTRAS: 68000 time: lea, addq.b, move.l, jmp */
    p[34]++;s3k_put32(p,S3K_ROM_AIZ_INTRO_ROCK_FRAGMENT);uint32_t velocities=S3K_ROM_AIZ_INTRO_ROCK_VELOCITIES;unsigned created;
    return s3k_break_object_to_pieces(m,address,&velocities,&created,1,bus,user);
}
S3kResult s3k_aiz_intro_rock_fragment(S3kMemory *m,uint32_t address) {
    if (!m || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2A5F8: jsr */
    uint8_t *p=RAM(m,address);S3kObject o;memcpy(o.bytes,p,sizeof o.bytes);s3k_move_sprite2(&o);memcpy(p,o.bytes,sizeof o.bytes);
    cpu_time(20,12,(p[4]&128u)?12:10,12);                                           /* TONGARA-EXTRAS: 68000 time: addi.w, tst.b, bpl.w, jmp */
    s3k_put16(p+26,(uint16_t)(s3k_be16(p+26)+0x18u));
    return (p[4]&128u)?s3k_draw_sprite(m,address):s3k_delete_sprite(m,address);
}
S3kResult s3k_after_boss_cleanup(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *zone=RAM(m,S3K_RAM_ZONE_ACT);
    unsigned offset=(uint8_t)((uint8_t)((uint8_t)(zone[0]*2u)+zone[1])*2u);
    if (offset>=96u) return S3K_UNMAPPED;
    unsigned index=offset/2u;uint32_t palette;
    cpu_time(4,8,8,4,8,4,14,14);                                                    /* TONGARA-EXTRAS: 68000 time: AfterBoss_Cleanup: moveq, lea, move.b, add.b, add.b, add.b, move.w, jmp */
    if (!index) cpu_time(12,8,4);                                                   /* TONGARA-EXTRAS: 68000 time: AfterBoss_AIZ1: lea, lea, moveq */
    if (!index) for (unsigned i=0;i<24u;i++) cpu_time(20,i<23u?10:14);              /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    if (index==1u) cpu_time(12,20);                                                 /* TONGARA-EXTRAS: 68000 time: AfterBoss_AIZ2: lea, jsr PalLoad_Line1 */
    if (index==4u || index==5u) cpu_time(8,12);                                     /* TONGARA-EXTRAS: 68000 time: AfterBoss_MGZ: lea, jmp Load_PLC_Raw */
    if (index==11u || (index>=12u && index<=15u)) cpu_time(12,12);                  /* TONGARA-EXTRAS: 68000 time: lea, jmp PalLoad_Line1 */
    if (index!=1u && index!=4u && index!=5u && index<11u) cpu_time(16);             /* TONGARA-EXTRAS: 68000 time: rts */
    if (index>15u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: AfterBoss_None: rts */
    if (!index) {
        for (unsigned i=0;i<96u;i+=4u) {
            uint8_t value[4];for (unsigned j=0;j<4u;j++) { TRY(s3k_read8(m,S3K_ROM_AIZ_PALETTE+i+j,value+j)); }
            memcpy(RAM(m,S3K_RAM_NORMAL_PALETTE+32u+i),value,4);
        }
        return S3K_OK;
    }
    if (index==1u) {
        palette=S3K_ROM_AIZ_FIRE_PALETTE;TRY(s3k_pal_load_line1(m,&palette));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp Load_PLC_Raw */
        return s3k_load_plc_raw(m,S3K_ROM_AIZ_AFTER_MINIBOSS_PLC);
    }
    if (index==4u || index==5u) return s3k_load_plc_raw(m,S3K_ROM_MONITORS_SPIKES_SPRINGS_PLC);
    if (index==11u) { palette=S3K_ROM_ICZ2_PALETTE;return s3k_pal_load_line1(m,&palette); }
    if (index>=12u && index<=15u) { palette=S3K_ROM_MHZ2_PALETTE;return s3k_pal_load_line1(m,&palette); }
    return S3K_OK;
}
S3kResult s3k_remove_from_tracking_slot(S3kMemory *m,uint32_t address) {
    if (!m || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *p=RAM(m,address);uint32_t slot=(uint32_t)s3k_signed16(s3k_be16(p+60));uint8_t value;
    cpu_time(12,12,12,16);                                                          /* TONGARA-EXTRAS: 68000 time: Remove_From_TrackingSlot: move.b, movea.w, bclr, rts */
    TRY(s3k_read8(m,slot,&value));return s3k_write8(m,slot,(uint8_t)(value&~(1u<<(p[59]&7u))));
}
S3kResult s3k_cutscene_knuckles_aiz1_depart(S3kMemory *m,uint32_t address) {
    if (!m || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *p=RAM(m,address);
    cpu_time(12,(p[4]&128u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_61F10: tst.b, bpl.s */
    if (p[4]&128u) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr */
        uint16_t counter=0;TRY(s3k_animate_raw(m,&address,&counter,NULL,NULL));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp */
        p=RAM(m,address);S3kObject o;memcpy(o.bytes,p,sizeof o.bytes);s3k_move_sprite2(&o);memcpy(p,o.bytes,sizeof o.bytes);return S3K_OK;
    }
    cpu_time(16,16,20);                                                             /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, jsr */
    *RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTERS)=0;*RAM(m,S3K_RAM_CTRL_1_LOCKED)=0;
    TRY(s3k_after_boss_cleanup(m));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr */
    TRY(s3k_remove_from_tracking_slot(m,address));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr */
    uint32_t allocated;uint16_t counter;int found;TRY(s3k_allocate_object(m,&allocated,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (found) cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16,16,24,16,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.b, clr.l, move.b, jmp */
    if (found) s3k_put32(RAM(m,allocated),S3K_ROM_TITLE_CARD_OBJECT);
    *RAM(m,S3K_RAM_LEVEL_STARTED)=0x91;*RAM(m,S3K_RAM_HUD_TIMER_UPDATE)=0x80;
    s3k_put32(RAM(m,S3K_RAM_TIMER),0);*RAM(m,S3K_RAM_HUD_LIFE_UPDATE)=1;
    return s3k_go_delete_sprite(m,address);
}
S3kResult s3k_cutscene_knuckles_aiz1(S3kMemory *m,uint32_t address) {
    if (!m || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    unsigned phase=RAM(m,address)[5];
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: CutsceneKnux_AIZ1: moveq, move.b, move.w, jsr */
    if (!phase) { int allocated;TRY(s3k_cutscene_knuckles_aiz1_setup(m,address,&allocated));if (!allocated) return S3K_OK; }
    else if (phase==2u || phase==4u) { TRY(s3k_cutscene_knuckles_aiz1_emerge(m,address,phase==4u)); }
    else if (phase==6u || phase==8u || phase==10u) { TRY(s3k_cutscene_knuckles_aiz1_run(m,address,phase)); }
    else if (phase==12u) { TRY(s3k_cutscene_knuckles_aiz1_depart(m,address)); }
    else return S3K_UNMAPPED;
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr */
    uint32_t table=S3K_ROM_CUTSCENE_KNUCKLES_DPLC_DESCRIPTOR;TRY(s3k_perform_dplc(m,address,&table));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp */
    return s3k_draw_sprite(m,address);
}
S3kResult s3k_cutscene_knuckles_aiz1_setup(S3kMemory *m,uint32_t address,int *allocated) {
    if (!m || !allocated || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_61DBE: lea, jsr */
    uint32_t table=S3K_ROM_CUTSCENE_KNUCKLES_SLOT_ATTRIBUTES;
    TRY(s3k_set_up_obj_attributes_slotted(m,address,&table,allocated));
    if (!*allocated) return S3K_OK;
    cpu_time(20,16,16,16,16,18);                                                    /* TONGARA-EXTRAS: 68000 time: bclr, move.b, move.b, move.w, move.w, bsr.w */
    uint8_t *p=RAM(m,address);p[10]&=127u;p[30]=0x13;p[34]=8;
    s3k_put16(p+16,0x1400);s3k_put16(p+20,0x440);
    TRY(s3k_cutscene_knuckles_music_request(m));
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp */
    table=S3K_ROM_CUTSCENE_KNUCKLES_AIZ1_CHILDREN;unsigned created;
    return s3k_create_child1_normal(m,address,&table,&created);
}
static S3kResult knuckles_run_callback(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)user;(void)counter;uint8_t *p=RAM(m,*address);
    if (code==S3K_ROM_CUTSCENE_KNUCKLES_RUN_CALLBACK) {
        cpu_time(16,20,24,16,16,16,24);                                             /* TONGARA-EXTRAS: 68000 time: loc_61E6A: move.b, bchg, move.l, move.w, clr.w, move.w, move.l */
        p[5]=8;p[4]^=1;s3k_put32(p+48,S3K_ROM_CUTSCENE_KNUCKLES_RUN_ANIMATION);
        s3k_put16(p+24,0xfa00);s3k_put16(p+26,0);s3k_put16(p+46,0x29);
        s3k_put32(p+52,S3K_ROM_CUTSCENE_KNUCKLES_TURN_CALLBACK);
        return s3k_cutscene_knuckles_aiz1_run(m,*address,8);
    }
    if (code==S3K_ROM_CUTSCENE_KNUCKLES_TURN_CALLBACK) {
        cpu_time(16,20,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_61EA8: neg.w, bchg, move.w, move.l, rts */
        s3k_put16(p+24,(uint16_t)(0u-s3k_be16(p+24)));p[4]^=1;
        s3k_put16(p+46,0x29);s3k_put32(p+52,S3K_ROM_CUTSCENE_KNUCKLES_LAUGH_CALLBACK);return S3K_OK;
    }
    if (code==S3K_ROM_CUTSCENE_KNUCKLES_LAUGH_CALLBACK) {
        cpu_time(16,16,16,24,10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_61EC2: move.b, move.b, move.w, move.l, bra.w */
        p[5]=10;p[34]=0x16;s3k_put16(p+46,0x3f);s3k_put32(p+52,S3K_ROM_CUTSCENE_KNUCKLES_LEAVE_CALLBACK);
        return s3k_cutscene_knuckles_laugh_setup(m,*address);
    }
    if (code==S3K_ROM_CUTSCENE_KNUCKLES_LEAVE_CALLBACK) {
        cpu_time(16,24,16,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_61EEC: move.b, move.l, move.w, jsr */
        p[5]=12;s3k_put32(p+48,S3K_ROM_CUTSCENE_KNUCKLES_RUN_ANIMATION);s3k_put16(p+24,0x600);
        uint32_t allocated;uint16_t count;int found;TRY(s3k_allocate_object(m,&allocated,&count,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (found) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (found) s3k_put32(RAM(m,allocated),S3K_ROM_SONG_FADE_LEVEL_OBJECT);
        return S3K_OK;
    }
    return S3K_UNMAPPED;
}
S3kResult s3k_cutscene_knuckles_aiz1_run(S3kMemory *m,uint32_t address,unsigned phase) {
    if (!m || (phase!=6 && phase!=8 && phase!=10) || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint16_t counter=0;
    if (phase!=6) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: loc_61E96 or loc_61EE0: jsr */
    if (phase!=6) { TRY(s3k_animate_raw(m,&address,&counter,knuckles_run_callback,NULL)); }
    if (phase==8) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: jsr */
    if (phase==8) {
        uint8_t *p=RAM(m,address);S3kObject o;memcpy(o.bytes,p,sizeof o.bytes);s3k_move_sprite2(&o);memcpy(p,o.bytes,sizeof o.bytes);
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp */
    return s3k_object_wait(m,&address,&counter,knuckles_run_callback,NULL);
}
S3kResult s3k_cutscene_knuckles_laugh_setup(S3kMemory *m,uint32_t address) {
    if (!m || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    cpu_time(24,16,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_62056: move.l, clr.b, clr.b, move.b, rts */
    uint8_t *p=RAM(m,address);s3k_put32(p+48,S3K_ROM_CUTSCENE_KNUCKLES_LAUGH_ANIMATION);
    p[36]=0;p[35]=0;p[34]=0x1c;return S3K_OK;
}
S3kResult s3k_cutscene_knuckles_aiz1_emerge(S3kMemory *m,uint32_t address,int moving) {
    if (!m || (moving!=0 && moving!=1) || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *p=RAM(m,address);
    if (!moving) {
        uint32_t parent=(uint32_t)s3k_signed16(s3k_be16(p+70));
        if ((parent&0xffffffu)<0xff0000u || (parent&65535u)>65536u-74u) return S3K_UNMAPPED;
        int broken=(*RAM(m,parent+42)&128u)!=0;                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,16,broken?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_61DF4: movea.w, btst, bne.s */
        if (!broken) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(*RAM(m,parent+42)&128u)) return S3K_OK;
        cpu_time(16,20,16,16,8,12);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.w, move.w, lea, jmp */
        p[5]=4;p[42]|=128u;s3k_put16(p+26,0xfa00);s3k_put16(p+24,0x80);
        uint32_t palette=S3K_ROM_CUTSCENE_KNUCKLES_PALETTE;return s3k_pal_load_line1(m,&palette);
    }
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_61E24: lea, jsr */
    uint16_t counter=0;TRY(s3k_animate_raw_no_sst(m,&address,S3K_ROM_CUTSCENE_KNUCKLES_EMERGE_ANIMATION,&counter,NULL,NULL));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr */
    p=RAM(m,address);uint16_t velocity=s3k_be16(p+26);S3kObject o;memcpy(o.bytes,p,sizeof o.bytes);s3k_move_sprite(&o);memcpy(p,o.bytes,sizeof o.bytes);
    cpu_time(4,(velocity&32768u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: tst.l, bmi.s */
    if (velocity&32768u) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (velocity&32768u) return S3K_OK;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr */
    int16_t distance;uint8_t angle;TRY(s3k_object_floor_distance(m,address,0,0,&distance,&angle));
    cpu_time(4,distance<0?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
    if (distance<0) cpu_time(16,16,16,16,24);                                       /* TONGARA-EXTRAS: 68000 time: move.b, add.w, move.b, move.w, move.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (distance<0) {
        p[5]=6;s3k_put16(p+20,(uint16_t)(s3k_be16(p+20)+(uint16_t)distance));p[34]=0x16;
        s3k_put16(p+46,0x7f);s3k_put32(p+52,S3K_ROM_CUTSCENE_KNUCKLES_RUN_CALLBACK);
    }
    return S3K_OK;
}
