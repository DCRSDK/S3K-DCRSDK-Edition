/* MHZ Act 2 ship / end-boss scene objects spawned by the background events (sonic3k.asm 113338-113600):
   loc_556F8 (pillar cap), loc_55732 (pillar), loc_5576A (scene display), loc_5577C / loc_557C8 (spike rows),
   loc_55814 / loc_5582E (ship propellers), loc_5583E (ship controller), plus Gradual_SwingOffset.
   Dispatcher keyed by the ROM address of the object's code pointer; the two SpecialEvents routines are also
   exported through it (code $54CB0 / $5560C, object argument ignored). */
#include "s3k_mhz_ma.h"
#include "dcrsdk_extras.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
#define MAKE_ART_TILE(a,p,pr) ((uint16_t)((((pr)&1u)<<15)|(((p)&3u)<<13)|((a)&0x7ffu)))
static uint16_t gw(S3kMemory *m,uint32_t a){return s3k_be16(RAM(m,a));}
static void pw(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
static uint32_t gl(S3kMemory *m,uint32_t a){return s3k_be32(RAM(m,a));}
static void pl(S3kMemory *m,uint32_t a,uint32_t v){s3k_put32(RAM(m,a),v);}
static uint8_t gb(S3kMemory *m,uint32_t a){return *RAM(m,a);}
static void pb(S3kMemory *m,uint32_t a,uint8_t v){*RAM(m,a)=v;}

/* Gradual_SwingOffset ($465D6): a0=object, d0/d1 long arguments; returns d0.w. */
uint16_t s3k_mhz_ma_gradual_swing_offset(S3kMemory *m,uint32_t object,uint32_t d0,uint32_t d1){
    uint32_t d2=gl(m,object+0x2eu);
    cpu_time(16,12,gb(m,object+0x36u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: Gradual_SwingOffset: move.l, tst.b, beq.s */
    if(gb(m,object+0x36u)){                                                         /* beq.s loc_465F6 not taken */
        d1=(uint32_t)(0u-d1);
        uint32_t sum=gl(m,object+0x32u)+d2;pl(m,object+0x32u,sum);
        cpu_time(6,24,(sum&0x80000000u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: neg.l, add.l, bmi.s */
        if(!(sum&0x80000000u)) cpu_time(16,24,16,10,12,16);                         /* TONGARA-EXTRAS: 68000 time: move.l, clr.l, clr.b, bra.s, move.w, rts */
        if(!(sum&0x80000000u)){                                                     /* bmi.s loc_4660E not taken */
            pl(m,object+0x2eu,d0);pl(m,object+0x32u,0);pb(m,object+0x36u,0);
            return gw(m,object+0x32u);                                              /* bra.s loc_46612 */
        }
    }else{
        uint32_t sum=gl(m,object+0x32u)+d2;pl(m,object+0x32u,sum);                  /* loc_465F6 */
        cpu_time(24,(sum&0x80000000u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_465F6: add.l, bmi.s */
        if(!(sum&0x80000000u)) cpu_time(sum?10:8);                                  /* TONGARA-EXTRAS: 68000 time: bne.s */
        if((sum&0x80000000u)||!sum) cpu_time(6,16,24,16,10,12,16);                  /* TONGARA-EXTRAS: 68000 time: loc_465FE: neg.l, move.l, clr.l, st, bra.s, move.w, rts */
        if((sum&0x80000000u)||!sum){                                                /* bmi.s loc_465FE; bne.s loc_4660E not taken */
            d0=(uint32_t)(0u-d0);pl(m,object+0x2eu,d0);pl(m,object+0x32u,0);pb(m,object+0x36u,0xff);   /* loc_465FE */
            return gw(m,object+0x32u);
        }
    }
    cpu_time(24,12,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_4660E: sub.l, move.w, rts */
    pl(m,object+0x2eu,gl(m,object+0x2eu)-d1);                                       /* loc_4660E */
    return gw(m,object+0x32u);                                                      /* loc_46612 */
}
/* loc_5576A */
static S3kResult scene_display(S3kMemory *m,uint32_t object){
    cpu_time(12,gb(m,MA_Events_bg+1u)?10:8,12);                                     /* TONGARA-EXTRAS: 68000 time: loc_5576A: tst.b, bne.s, jmp Draw_Sprite or Delete_Current_Sprite */
    if(!gb(m,MA_Events_bg+1u))return s3k_delete_sprite(m,object);
    return s3k_draw_sprite(m,object);                                               /* loc_55776 */
}
/* loc_5583E */
static S3kResult ship_controller(S3kMemory *m,uint32_t o,S3kZ80Bus bus,void *user){
    pb(m,o+0x3cu,(uint8_t)(gb(m,o+0x3cu)+1u));
    pl(m,o+0x38u,gl(m,o+0x38u)+0xc0u);
    pl(m,MA__unkEE98,gl(m,MA__unkEE98)-gl(m,o+0x38u));
    uint16_t d0;
    int fg4=gw(m,MA_Events_fg_4)!=0;(void)fg4;                                      /* TONGARA-EXTRAS: 68000 time */
    int held=fg4&&gl(m,o+0x2eu)==0x2800u;(void)held;                                /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,32,16,24,12,fg4?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_5583E: addq.b, addi.l, move.l, sub.l, tst.w, beq.s */
    if(fg4) cpu_time(24,held?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.l, bne.s */
    if(gw(m,MA_Events_fg_4)&&gl(m,o+0x2eu)==0x2800u){                               /* beq.s / bne.s loc_55876 */
        d0=gw(m,o+0x32u);
        uint16_t d1=(uint16_t)(gb(m,o+0x3cu)&3u);
        cpu_time(12,12,8,d1?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.b, andi.w, bne.s */
        if(!d1) cpu_time(16,10);                                                    /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
        if(!d1)pw(m,o+0x32u,(uint16_t)(gw(m,o+0x32u)+1u));                          /* bne.s loc_55888 not taken */
    }else{
        cpu_time(12,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_55876: move.l, move.l, jsr Gradual_SwingOffset */
        d0=s3k_mhz_ma_gradual_swing_offset(m,o,0x2800,0xc0);                        /* loc_55876 */
    }
    d0=(uint16_t)(d0+gw(m,MA__unkEEA2));d0=(uint16_t)(d0+5u);                        /* loc_55888 */
    pw(m,MA__unkEE9C,d0);
    cpu_time(12,4,12,12,gb(m,MA__unkFAA9)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_55888: add.w, addq.w, move.w, tst.b, bne.s */
    if(!gb(m,MA__unkFAA9)){                                                         /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,(int16_t)gw(m,MA__unkEE98)<=-0x3e6?8:10);                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.s */
        if((int16_t)gw(m,MA__unkEE98)<=-0x3e6) cpu_time(16,16,16);                  /* TONGARA-EXTRAS: 68000 time: st, st, st */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(!gb(m,MA__unkFAA9)&&(int16_t)gw(m,MA__unkEE98)<=-0x3e6){                       /* bne.s / bgt.s loc_558AC */
        pb(m,MA__unkFAA9,0xff);pb(m,MA_Events_fg_4,0xff);pb(m,MA_Scroll_lock,0xff);
    }
    d0=(uint16_t)(gw(m,MA_Level_frame_counter)-1u);d0&=0xfu;                        /* loc_558AC */
    cpu_time(12,4,8,d0?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: loc_558AC: move.w, subq.w, andi.w, bne.s */
    if(!d0) cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if(!d0)TRY(s3k_play_sfx(m,(uint8_t)MA_sfx_LargeShip,bus,user));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_558C0: rts */
    return S3K_OK;
}
S3kResult s3k_mhz_ma_objects_call(S3kMemory *m,uint32_t code,uint32_t o,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=1;
    switch(code){
    case MA_loc_556F8:
        cpu_time(20,16,16,16,16,16,24,16,16,10);                                    /* TONGARA-EXTRAS: 68000 time: loc_556F8: move.l to move.w, bra.s loc_5576A */
        pl(m,o,MA_loc_5576A);pb(m,o+MA_render_flags,4);pb(m,o+MA_height_pixels,0x18);pb(m,o+MA_width_pixels,0x18);
        pw(m,o+MA_priority,0x80);pw(m,o+MA_art_tile,MAKE_ART_TILE(MA_ArtTile_MHZEndBossPillar,3,1));
        pl(m,o+MA_mappings,MA_Map_MHZEndBossMisc);pw(m,o+MA_x_pos,0x4238);pw(m,o+MA_y_pos,0x2f0);
        return scene_display(m,o);                                                  /* bra.s loc_5576A */
    case MA_loc_55732:
        cpu_time(20,16,16,16,16,16,24,16,16);                                       /* TONGARA-EXTRAS: 68000 time: loc_55732: move.l to move.b */
        pl(m,o,MA_loc_5576A);pb(m,o+MA_render_flags,0x44);pb(m,o+MA_height_pixels,0x80);pb(m,o+MA_width_pixels,0xc);
        pw(m,o+MA_priority,0x380);pw(m,o+MA_art_tile,MAKE_ART_TILE(MA_ArtTile_MHZEndBossPillar,3,0));
        pl(m,o+MA_mappings,MA_Map_MHZEndBossMisc);pw(m,o+MA_y_pos,0x300);pb(m,o+MA_mapping_frame,1);
        return scene_display(m,o);
    case MA_loc_5576A:return scene_display(m,o);
    case MA_loc_5577C:{
        pl(m,o,MA_loc_557C8);pb(m,o+MA_render_flags,0x44);pb(m,o+MA_height_pixels,0x10);pb(m,o+MA_width_pixels,0x10);
        pw(m,o+MA_art_tile,MAKE_ART_TILE(MA_ArtTile_MHZEndBossSpikes,1,0));pl(m,o+MA_mappings,MA_Map_MHZEndBossMisc);
        pb(m,o+MA_collision_flags,0x8b);
        uint16_t d0=0x80,d1=4,d2=gw(m,o+0x2eu);
        cpu_time(20,16,16,16,16,24,16,8,4,12,4,d2?8:10);                            /* TONGARA-EXTRAS: 68000 time: loc_5577C: move.l, move.b, move.b, move.b, move.w, move.l, move.b, move.w, moveq, move.w, subq.w, bcs.s */
        if(d2){                                                                     /* subq.w #1,d2 / bcs.s loc_557C0 */
            d2=(uint16_t)(d2-1u);
            for(;;){d0=(uint16_t)(d0+0x80u);d1=(uint16_t)(d1-1u);
                cpu_time(8,4,d2?10:14);                                             /* TONGARA-EXTRAS: 68000 time: loc_557B6: addi.w, subq.w, dbf */
                if(d2==0)break;
                d2=(uint16_t)(d2-1u);}                                              /* loc_557B6 / dbf */
        }
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: loc_557C0: move.w, move.b */
        pw(m,o+MA_priority,d0);pb(m,o+MA_mapping_frame,(uint8_t)d1);                /* loc_557C0 */
    }
    /* fall through */
    case MA_loc_557C8:{
        cpu_time(12,gw(m,MA_Events_bg+0xau)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: loc_557C8: tst.w, bne.s */
        if(!gw(m,MA_Events_bg+0xau)) cpu_time(12,gb(m,MA_Events_bg+1u)?10:8);       /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(gw(m,MA_Events_bg+0xau)||!gb(m,MA_Events_bg+1u)) cpu_time(12);           /* TONGARA-EXTRAS: 68000 time: loc_557D4: jmp Delete_Current_Sprite */
        if(gw(m,MA_Events_bg+0xau)||!gb(m,MA_Events_bg+1u))return s3k_delete_sprite(m,o);   /* loc_557D4 */
        uint16_t d0=gw(m,MA_Events_bg+6u);                                          /* loc_557DA */
        cpu_time(12,12,gw(m,o+0x30u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_557DA: move.w, tst.w, beq.s */
        if(gw(m,o+0x30u)){                                                          /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,d0!=4u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
            if(d0!=4u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_55812: rts */
            else cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: moveq */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(gw(m,o+0x30u)){if(d0!=4u)return S3K_OK;d0=0;}                            /* tst.w $30(a0) / bne.s locret_55812 */
        cpu_time(10,12,4,8,22,20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_557EC: lsl.w, add.w, add.w, lea, move.w, jsr Draw_Sprite */
        d0=(uint16_t)(d0<<2);d0=(uint16_t)(d0+gw(m,o+0x2eu));d0=(uint16_t)(d0+d0);  /* loc_557EC */
        const uint8_t *p;TRY(s3k_rom_slice(&m->rom,MA_word_558C2+(uint32_t)(int32_t)(int16_t)d0,2,&p));
        pw(m,o+MA_y_pos,s3k_be16(p));
        TRY(s3k_draw_sprite(m,o));
        cpu_time(16,gw(m,o+0x2eu)!=1u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if(gw(m,o+0x2eu)!=1u) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_55812: rts */
        else cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: jmp Add_SpriteToCollisionResponseList */
        if(gw(m,o+0x2eu)!=1u)return S3K_OK;
        return s3k_add_sprite_to_collision_list(m,o);
    }
    case MA_loc_55814:
        cpu_time(20,16,16,24);                                                      /* TONGARA-EXTRAS: 68000 time: loc_55814: move.l, move.w, move.w, move.l */
        pl(m,o,MA_loc_5582E);pw(m,o+MA_priority,0x380);pw(m,o+MA_art_tile,MAKE_ART_TILE(MA_ArtTile_MHZShipPropeller,1,1));
        pl(m,o+MA_mappings,MA_Map_MHZEndBossMisc);
        /* fallthrough */
    case MA_loc_5582E:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_5582E: lea, jsr Animate_Sprite */
        TRY(s3k_animate_sprite(&m->rom,(S3kObject *)(void *)RAM(m,o),MA_Ani_MHZEndPropellers,0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,o);
    case MA_loc_5583E:return ship_controller(m,o,bus,user);
    case MA_loc_54CB0:return s3k_mhz_ma_special_event_mhz1(m);
    case MA_loc_5560C:return s3k_mhz_ma_special_event_mhz2(m);
    default:break;
    }
    return s3k_mhz_ma_cutscene_call(m,code,o,bus,user,handled);
}
