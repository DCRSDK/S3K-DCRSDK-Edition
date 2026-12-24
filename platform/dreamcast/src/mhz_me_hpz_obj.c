/* Hidden Palace Zone (zone $16) Super Emerald room objects: Obj_HPZMasterEmerald, Obj_HPZSuperEmerald,
   Obj_HPZSSEntryControl and all their children/states (sonic3k.asm 197585-198500, ROM $906A0-$90FF6).
   Data tables stay in the supplied ROM. 68k registers are mapped to typed locals, condition codes are evaluated
   explicitly, original labels are kept as comments. */
#include "s3k_mhz_me_obj.h"
#include "dcrsdk_extras.h"
#include "s3k_ss_e.h"
#include "s3k_knux.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
#define MAKE_ART_TILE(addr,pal,pri) ((uint16_t)((((pri)&1u)<<15)|(((pal)&3u)<<13)|((addr)&0x7ffu)))
#define ART_HPZ_EMERALD_MISC 0x3b5u
#define ART_HPZ_GRAY_EMERALD 0x477u
#define ART_HPZ_ENTRY_TELEPORTER 0x488u
#define ART_HPZ_SMALL_EMERALDS 0x4acu
#define SFX_ENTER_SS 0xafu
#define SFX_BOSS_LASER 0x54u
#define SFX_SIGNPOST 0xb8u
#define SFX_SUPER_EMERALD 0x9cu
#define GAME_MODE_SPECIAL_STAGE 0x34u
/* object field offsets */
enum { O_RENDER=4, O_ROUTINE=5, O_PRIO=8, O_ART=0x0a, O_X=0x10, O_Y=0x14, O_XVEL=0x18, O_YVEL=0x1a, O_ANIM=0x20, O_FRAME=0x22,
       O_STATUS=0x2a, O_SUBTYPE=0x2c, O_TIMER=0x2e, O_CALLBACK=0x34, O_38=0x38, O_PARENT3=0x46 };

static uint16_t gw(S3kMemory *m,uint32_t a){return s3k_be16(RAM(m,a));}
static void pw(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
static uint32_t sx(uint16_t v){return (uint32_t)(int32_t)(int16_t)v;}           /* movea.w sign extension */
static S3kResult rom8(S3kMemory *m,uint32_t a,uint8_t *v){return s3k_read8(m,a,v);}
static S3kResult rom16(S3kMemory *m,uint32_t a,uint16_t *v){uint8_t h,l;TRY(s3k_read8(m,a,&h));TRY(s3k_read8(m,a+1u,&l));*v=(uint16_t)((h<<8)|l);return S3K_OK;}
static S3kResult rom32(S3kMemory *m,uint32_t a,uint32_t *v){uint16_t h,l;TRY(rom16(m,a,&h));TRY(rom16(m,a+2u,&l));*v=((uint32_t)h<<16)|l;return S3K_OK;}
static void set_code(S3kMemory *m,uint32_t a0,uint32_t code){s3k_put32(RAM(m,a0),code);}
static S3kResult sfx(S3kMemory *m,uint8_t id,S3kZ80Bus bus,void *user){return s3k_play_sfx(m,id,bus,user);}
/* SetUp_ObjAttributes (entry 1) / SetUp_ObjAttributes2 (entry 2) */
static S3kResult setup_attr(S3kMemory *m,uint32_t a0,uint32_t table,unsigned entry){uint32_t t=table;return s3k_set_up_obj_attributes(m,a0,&t,entry);}
static S3kResult create_child6(S3kMemory *m,uint32_t a0,uint32_t table){unsigned n;uint32_t t=table;return s3k_create_child6_simple(m,a0,&t,&n);}

/* Sprite_CheckDeleteTouch ($85000 area): off-screen test on x_pos, else touch list + Draw_Sprite */
static S3kResult sprite_check_delete_touch(S3kMemory *m,uint32_t a0){
    uint8_t *o=RAM(m,a0);
    uint16_t d0=(uint16_t)((s3k_be16(o+O_X)&0xff80u)-gw(m,MHO_Camera_X_pos_coarse_back));
    cpu_time(12,8,12,8,d0>0x280u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: Sprite_CheckDeleteTouch: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if(d0>0x280u){                                                              /* bhi.w loc_85088 */
        uint16_t r=s3k_be16(o+0x48);
        cpu_time(12,r?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_85088: move.w, beq.s */
        if(r)cpu_time(4,16);                                                        /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
        cpu_time(20,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_85094: bset, move.l, rts */
        if(r)RAM(m,sx(r))[0]&=0x7fu;                                            /* bclr #7,(a2) */
        o[O_STATUS]|=0x80u;set_code(m,a0,MHO_Delete_Current_Sprite);            /* loc_85094 */
        return S3K_OK;
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* Run_PalRotationScript2 ($85A1A): a1 -> script header, a2 -> palette destination (RAM) */
S3kResult s3k_run_pal_rotation_script2(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t a2){
    uint8_t *o=RAM(m,a0);
    cpu_time(12,*RAM(m,MHO_Palette_rotation_disable)?10:8);                         /* TONGARA-EXTRAS: 68000 time: Run_PalRotationScript2: tst.b, bne.s */
    if(*RAM(m,MHO_Palette_rotation_disable))cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: rts */
    if(*RAM(m,MHO_Palette_rotation_disable))return S3K_OK;
    o[0x3a]=(uint8_t)(o[0x3a]-1u);
    cpu_time(16,(o[0x3a]&0x80u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if(!(o[0x3a]&0x80u))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
    if(!(o[0x3a]&0x80u))return S3K_OK;                                          /* bpl.s locret_85A58 */
    uint32_t a3;TRY(rom32(m,a1,&a3));a1+=4u;
    uint16_t d0;TRY(rom16(m,a1,&d0));a1+=2u;                                    /* number of colors to replace (dbf count) */
    uint16_t d1=(uint16_t)((o[0x3b]+2u)&0xffu);                                 /* moveq #0,d1 / move.b $3B(a0),d1 / addq.b #2,d1 */
    uint8_t b;TRY(rom8(m,a1+d1,&b));uint16_t d2=b;
    cpu_time(12,8,4,12,4,4,14,(b&0x80u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, moveq, move.b, addq.b, moveq, move.b, bpl.s */
    if(b&0x80u)cpu_time(4,8);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b */
    cpu_time(12,22,4,14,12);                                                        /* TONGARA-EXTRAS: 68000 time: loc_85A3E: move.b, move.b, add.w, move.w, lea */
    if(b&0x80u){d1=0;TRY(rom8(m,a1,&b));d2=b;}                                  /* not bpl: restart the script */
    o[0x3b]=(uint8_t)d1;                                                        /* loc_85A3E */
    TRY(rom8(m,a1+1u+d1,&b));o[0x3a]=b;
    d2=(uint16_t)(d2+d2);
    uint16_t off;TRY(rom16(m,a3+d2,&off));
    a3=a3+sx(off);
    for(int n=(int)d0;;n--){                                                    /* loc_85A52: dbf d0 */
        cpu_time(12,n?10:14);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
        uint16_t w;TRY(rom16(m,a3,&w));a3+=2u;s3k_put16(RAM(m,a2),w);a2+=2u;
        if(n==0)break;
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

/* ---- Obj_HPZMasterEmerald ($906A0) ---------------------------------------- */
static S3kResult master_emerald_run(S3kMemory *m,uint32_t a0){                  /* loc_90700 */
    uint8_t *o=RAM(m,a0);
    cpu_time(12,(o[O_RENDER]&0x80u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_90700: tst.b, bpl.s */
    if(o[O_RENDER]&0x80u){                                                      /* tst.b render_flags(a0) / bpl.s loc_9072E */
        cpu_time(12,o[0x26]?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(!o[0x26]){
            cpu_time(24,12);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, jmp Sprite_CheckDeleteTouch */
            s3k_put32(RAM(m,MHO_Normal_palette_line_4+2u),0x06a00660u);
            return sprite_check_delete_touch(m,a0);
        }
        cpu_time(12,*RAM(m,MHO__unkFAC1)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_9071A: tst.b, bne.s */
        if(!*RAM(m,MHO__unkFAC1))cpu_time(8,8,20);                                  /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Run_PalRotationScript2 */
        if(!*RAM(m,MHO__unkFAC1))                                               /* loc_9071A */
            TRY(s3k_run_pal_rotation_script2(m,a0,MHO_off_914CE,MHO_Normal_palette_line_4+2u));
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_9072E: jmp Sprite_CheckDeleteTouch */
    return sprite_check_delete_touch(m,a0);                                     /* loc_9072E */
}
static S3kResult master_emerald_init(S3kMemory *m,uint32_t a0){
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(setup_attr(m,a0,MHO_ObjDat_HPZMasterEmerald,1));
    cpu_time(20,12,16,16,12,8,20,20,12,16,16,16,8,4,4);                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, move.b, lea, lea, move.l, move.l, clr.w, move.w, move.w, move.w, lea, moveq, moveq */
    uint8_t *o=RAM(m,a0);
    set_code(m,a0,MHO_loc_90700);
    pw(m,MHO__unkFABA,(uint16_t)a0);
    *RAM(m,MHO__unkFABC)=0xf0u;*RAM(m,MHO__unkFABD)=0xe8u;
    for(unsigned i=0;i<8u;i++){uint8_t b;TRY(rom8(m,MHO_off_914CE+i,&b));*RAM(m,MHO_Palette_rotation_data+i)=b;}
    pw(m,MHO_Palette_rotation_data+8u,0);                                       /* clr.w (a2) */
    s3k_put16(o+O_X,0x1640u);s3k_put16(o+O_Y,0x340u);
    pw(m,MHO_Palette_cycle_counter1,8000u-1u);
    int all3=1;
    for(unsigned i=0;i<7u;i++){
        cpu_time(8,*RAM(m,MHO_Collected_emeralds_array+i)!=3u?10:8);                /* TONGARA-EXTRAS: 68000 time: loc_906EA: cmp.b, bne.s */
        if(*RAM(m,MHO_Collected_emeralds_array+i)!=3u){all3=0;break;}
        cpu_time(i<6u?10:14);                                                       /* TONGARA-EXTRAS: 68000 time: dbf */
    }   /* cmp.b (a1)+,d0 / bne.s loc_90700 */
    if(all3)cpu_time(16,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: st, lea, jsr CreateChild6_Simple */
    if(all3){
        o[0x26]=0xffu;                                                          /* st $26(a0) */
        TRY(create_child6(m,a0,MHO_ChildObjDat_90FE4));
    }
    return master_emerald_run(m,a0);                                            /* falls into loc_90700 */
}
static S3kResult master_emerald_child(S3kMemory *m,uint32_t a0){                /* loc_90744 */
    uint8_t *o=RAM(m,a0);
    uint32_t a1=sx(s3k_be16(o+O_PARENT3));uint8_t *p=RAM(m,a1);
    cpu_time(12,20,20,4,12,8,22,12);                                                /* TONGARA-EXTRAS: 68000 time: loc_90744: movea.w, move.w, move.w, moveq, move.b, lsr.w, move.b, jmp Child_Draw_Sprite */
    s3k_put16(o+O_X,s3k_be16(p+O_X));s3k_put16(o+O_Y,s3k_be16(p+O_Y));
    uint16_t d0=(uint16_t)(p[0x3b]>>1);
    uint8_t b;TRY(rom8(m,MHO_RawAni_90768+d0,&b));o[O_FRAME]=b;
    return s3k_child_draw_sprite(m,a0);
}

static S3kResult master_emerald_child_init(S3kMemory *m,uint32_t a0){           /* loc_90734 */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_90734: lea, jsr SetUp_ObjAttributes2 */
    TRY(setup_attr(m,a0,MHO_word_90FB8,2));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    set_code(m,a0,MHO_loc_90744);
    return master_emerald_child(m,a0);                                          /* falls into loc_90744 */
}
/* ---- Obj_HPZSuperEmerald ($90774) ----------------------------------------- */
static S3kResult sub_9084e(S3kMemory *m,uint32_t a0,uint16_t d0){               /* position from word_90860 */
    cpu_time(4,10,12,16,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: sub_9084E: move.w, lsl.w, lea, move.w, move.w, rts */
    uint8_t *o=RAM(m,a0);uint16_t d1=(uint16_t)(d0<<2),w;
    TRY(rom16(m,MHO_word_90860+d1,&w));s3k_put16(o+O_X,w);
    TRY(rom16(m,MHO_word_90860+d1+2u,&w));s3k_put16(o+O_Y,w);
    return S3K_OK;
}
static S3kResult sub_90832(S3kMemory *m,uint32_t a0,uint16_t d0){               /* priority from word_9083E */
    cpu_time(4,4,22,16);                                                            /* TONGARA-EXTRAS: 68000 time: sub_90832: move.w, add.w, move.w, rts */
    uint16_t d1=(uint16_t)(d0+d0),w;TRY(rom16(m,MHO_word_9083E+d1,&w));s3k_put16(RAM(m,a0)+O_PRIO,w);return S3K_OK;
}
static S3kResult sub_907fa(S3kMemory *m,uint32_t a0,uint16_t d0){               /* art_tile from word_90816 */
    uint8_t *o=RAM(m,a0);uint16_t d1=(uint16_t)(d0<<2);
    cpu_time(4,10,16,gw(m,MHO_Player_mode)==3u?8:10);                               /* TONGARA-EXTRAS: 68000 time: sub_907FA: move.w, lsl.w, cmpi.w, bne.s */
    if(gw(m,MHO_Player_mode)==3u)cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(14,12,12,16);                                                          /* TONGARA-EXTRAS: 68000 time: loc_90808: move.w, move.w, move.w, rts */
    if(gw(m,MHO_Player_mode)==3u)d1=(uint16_t)(d1+2u);
    uint16_t w;TRY(rom16(m,MHO_word_90816+d1,&w));
    s3k_put16(o+O_ART,w);s3k_put16(o+0x3a,w);return S3K_OK;
}
static S3kResult super_emerald_init(S3kMemory *m,uint32_t a0){
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(setup_attr(m,a0,MHO_ObjDat_HPZSuperEmerald,1));
    cpu_time(4,12,8,4,14,4,4,14,14);                                                /* TONGARA-EXTRAS: 68000 time: moveq, move.b, lea, moveq, move.b, move.w, add.w, move.w, jmp */
    uint8_t *o=RAM(m,a0);
    uint16_t d0=o[O_SUBTYPE];
    uint16_t d1=*RAM(m,MHO_Collected_emeralds_array+d0);
    uint16_t d2=(uint16_t)(d1+d1);
    const uint32_t off_9079a=MHO_Obj_HPZSuperEmerald+0x26u;
    uint16_t off;TRY(rom16(m,off_9079a+d2,&off));
    switch(off_9079a+sx(off)){
    case 0x907a2u:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_907A2: jmp Delete_Current_Sprite */
        return s3k_delete_sprite(m,a0);                               /* loc_907A2 */
    case 0x907a8u:                                                              /* loc_907A8 */
        cpu_time(20,16,20,18);                                                      /* TONGARA-EXTRAS: 68000 time: loc_907A8: move.l, move.w, bset, bsr.w sub_9084E */
        set_code(m,a0,MHO_loc_908DE);
        s3k_put16(o+O_ART,MAKE_ART_TILE(ART_HPZ_GRAY_EMERALD,0,1));
        o[O_38]|=1u;
        TRY(sub_9084e(m,a0,d0));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_90832 */
        TRY(sub_90832(m,a0,d0));
        cpu_time(16,(o[O_38]&0x80u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(o[O_38]&0x80u){
            cpu_time(20,12,18);                                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.b, bsr.w sub_907FA */
            set_code(m,a0,MHO_loc_90880);o[O_FRAME]=(uint8_t)d0;
            TRY(sub_907fa(m,a0,d0));
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_907D8: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);                                           /* loc_907D8 */
    case 0x907deu:                                                              /* loc_907DE */
        cpu_time(12,20,18);                                                         /* TONGARA-EXTRAS: 68000 time: loc_907DE: move.b, move.l, bsr.w sub_9084E */
        o[O_FRAME]=(uint8_t)d0;set_code(m,a0,MHO_loc_9089E);
        TRY(sub_9084e(m,a0,d0));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_90832 */
        TRY(sub_90832(m,a0,d0));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_907FA */
        TRY(sub_907fa(m,a0,d0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);
    default:return S3K_UNMAPPED;                                                /* Collected_emeralds_array entries are 0..3 */
    }
}
static S3kResult super_emerald_solid(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user){    /* loc_908DE */
    uint8_t *o=RAM(m,a0);
    cpu_time(8,8,8,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_908DE: move.w, move.w, move.w, move.w, jsr SolidObjectTop */
    TRY(s3k_solid_object_top(m,a0,0x1b,0x10,s3k_be16(o+O_X),bus,user));        /* d1=$1B d2=$10 d3=$10 d4=x_pos */
    o=RAM(m,a0);
    cpu_time(16,(o[O_STATUS]&(1u<<3))?8:10);                                        /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(o[O_STATUS]&(1u<<3))cpu_time(16,(o[O_38]&1u)?8:10);                          /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if((o[O_STATUS]&(1u<<3)) && (o[O_38]&1u))cpu_time(20,16,8,16,16);               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, lea, move.b, move.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_90920: jmp Draw_Sprite */
    if((o[O_STATUS]&(1u<<3)) && (o[O_38]&1u)){                                  /* p1_standing_bit */
        set_code(m,a0,MHO_loc_90926);s3k_put16(o+O_TIMER,0xf);
        uint8_t *p=RAM(m,MHO_Player_1);p[0x2e]=0x81u;
        s3k_put16(p+O_ANIM,5u<<8);                                              /* anim=5, prev_anim=0 */
    }
    return s3k_draw_sprite(m,a0);                                               /* loc_90920 */
}
static S3kResult super_emerald_gray(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user){     /* frame $1E + gray art, bra loc_908DE */
    cpu_time(16,16,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.w, bra.w loc_908DE */
    uint8_t *o=RAM(m,a0);o[O_FRAME]=0x1e;s3k_put16(o+O_ART,MAKE_ART_TILE(ART_HPZ_GRAY_EMERALD,0,1));
    return super_emerald_solid(m,a0,bus,user);
}
static S3kResult super_emerald_89e(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user){      /* loc_9089E */
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o=RAM(m,a0);
    uint8_t d0=*RAM(m,MHO__unkFAC0);
    cpu_time(12,(d0&0x80u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_9089E: move.b, bpl.s */
    if(d0&0x80u){                                                               /* bpl.s loc_908BE not taken */
        d0&=0x7fu;
        cpu_time(12,12,d0==o[O_SUBTYPE]?8:10);                                      /* TONGARA-EXTRAS: 68000 time: bclr, cmp.b, bne.s */
        if(d0==o[O_SUBTYPE])return super_emerald_gray(m,a0,bus,user);           /* cmp.b subtype(a0),d0 / bne.s loc_908BE */
    }
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_908BE: move.b, move.w */
    vints=*RAM(m,MHO_V_int_run_count+3u);                                           /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,(vints&1u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(vints&1u)cpu_time(16,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
    o[O_FRAME]=o[O_SUBTYPE];s3k_put16(o+O_ART,s3k_be16(o+0x3a));               /* loc_908BE */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if(vints&1u){                                                                   /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if(*RAM(m,MHO_V_int_run_count+3u)&1u){
#endif
        o[O_FRAME]=7;s3k_put16(o+O_ART,MAKE_ART_TILE(ART_HPZ_EMERALD_MISC,0,1));
    }
    return super_emerald_solid(m,a0,bus,user);
}
static S3kResult super_emerald_880(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user){      /* loc_90880 */
    uint8_t *o=RAM(m,a0);
    cpu_time(16,(o[O_38]&0x20u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_90880: btst, beq.s */
    if(!(o[O_38]&0x20u))return super_emerald_89e(m,a0,bus,user);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    set_code(m,a0,MHO_loc_908DE);
    return super_emerald_gray(m,a0,bus,user);
}
static S3kResult super_emerald_926(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user){      /* loc_90926 */
    uint8_t *o=RAM(m,a0);
    uint16_t t=(uint16_t)(s3k_be16(o+O_TIMER)-1u);s3k_put16(o+O_TIMER,t);
    cpu_time(16,(t&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_90926: subq.w, bpl.s */
    if(!(t&0x8000u))cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: loc_9095E: jmp Draw_Sprite */
    if(!(t&0x8000u))return s3k_draw_sprite(m,a0);                               /* bpl.s loc_9095E */
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    TRY(sfx(m,SFX_ENTER_SS,bus,user));
    cpu_time(20,16,16,16,16,20,20,12);                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.b, move.b, move.b, move.b, jmp Draw_Sprite */
    *RAM(m,MHO_Current_special_stage)=o[O_SUBTYPE];
    *RAM(m,MHO_Special_bonus_entry_flag)=1;
    *RAM(m,MHO_Game_mode)=GAME_MODE_SPECIAL_STAGE;
    *RAM(m,MHO_Respawn_table_keep)=1;
    *RAM(m,MHO_SK_special_stage_flag)=1;
    *RAM(m,MHO_Last_star_post_hit)=*RAM(m,MHO_Saved2_last_star_post_hit);
    *RAM(m,MHO_Saved2_status_secondary)=RAM(m,MHO_Player_1)[0x2b];
    return s3k_draw_sprite(m,a0);
}

/* ---- Obj_HPZSSEntryControl ($90964) --------------------------------------- */
static S3kResult copy_rom_longs_to_ram(S3kMemory *m,uint32_t src,uint32_t dst,unsigned count){
    for(unsigned i=0;i<count;i++){
        cpu_time(20,i+1u<count?10:14);                                              /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        uint32_t v;TRY(rom32(m,src+4u*i,&v));s3k_put32(RAM(m,dst+4u*i),v);}
    return S3K_OK;
}
static void sub_90a4c(S3kMemory *m,uint32_t a1){                               /* park a player in the room */
    uint8_t *p=RAM(m,a1);
    cpu_time(16,20,16,16,16,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: sub_90A4C: move.b, bset, move.b, move.b, move.w, move.w, rts */
    p[0x2e]=0x83u;p[O_ART]|=0x80u;                                              /* bset #7,art_tile(a1) (high byte) */
    p[O_FRAME]=0;p[O_ANIM]=0x1c;
    s3k_put16(p+O_X,0x1640u);s3k_put16(p+O_Y,0x3a3u);
}
static S3kResult ss_entry_control_init(S3kMemory *m,uint32_t a0){
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,MHO_ArtKosM_HPZSmallEmeralds,(uint16_t)(ART_HPZ_SMALL_EMERALDS*32u)));
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,MHO_ArtKosM_Teleporter,(uint16_t)(ART_HPZ_ENTRY_TELEPORTER*32u)));
    cpu_time(12,16,gw(m,MHO_Player_mode)==3u?8:10);                                 /* TONGARA-EXTRAS: 68000 time: lea, cmpi.w, bne.s */
    if(gw(m,MHO_Player_mode)==3u)cpu_time(12);                                      /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: loc_90998: lea, moveq */
    uint32_t a1=MHO_Pal_CutsceneKnux;
    if(gw(m,MHO_Player_mode)==3u)a1=MHO_Pal_SonicTails;
    TRY(copy_rom_longs_to_ram(m,a1,MHO_Target_palette_line_2,8));               /* bytesToLcnt($20) */
    cpu_time(12,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    TRY(copy_rom_longs_to_ram(m,MHO_Pal_HPZ+0x20u,MHO_Target_palette_line_3,16));/* bytesToLcnt($40) */
    cpu_time(24,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, jsr AllocateObject */
    s3k_put32(RAM(m,MHO_Target_palette_line_4+2u),0x06a00660u);
    uint32_t a;uint16_t counter;int found;
    TRY(s3k_allocate_object(m,&a,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found)cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l */
    if(found)set_code(m,a,MHO_Obj_HPZMasterEmerald);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_909CC: jsr AllocateObject */
    TRY(s3k_allocate_object(m,&a,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found)cpu_time(20,16,16,12);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w */
    cpu_time(12,gw(m,MHO_HPZ_special_stage_completed)?8:10);                        /* TONGARA-EXTRAS: 68000 time: loc_909EA: tst.w, beq.s */
    if(found){
        uint8_t *t;set_code(m,a,MHO_Obj_SSZHPZTeleporter);t=RAM(m,a);
        s3k_put16(t+O_X,0x1640u);s3k_put16(t+O_Y,0x3c7u);
        s3k_put16(RAM(m,a0)+0x44,(uint16_t)a);
    }
    if(gw(m,MHO_HPZ_special_stage_completed)){                                  /* loc_909EA: tst.w / beq.s loc_90A10 not taken */
        uint16_t d2=0;
        cpu_time(4,4);                                                              /* TONGARA-EXTRAS: 68000 time: moveq, moveq */
        for(int d3=7-1;d3>=0;d3--){                                             /* loc_909F4: allocation result is not tested */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_909F4: jsr AllocateObject */
            TRY(s3k_allocate_object(m,&a,&counter,&found));
            cpu_time(20,12,4,d3?10:14);                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.b, addq.w, dbf */
            set_code(m,a,MHO_Obj_HPZSuperEmerald);RAM(m,a)[O_SUBTYPE]=(uint8_t)d2;
            d2++;
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        return s3k_delete_sprite(m,a0);
    }
    set_code(m,a0,MHO_loc_90A72);                                               /* loc_90A10 */
    s3k_put16(RAM(m,a0)+O_TIMER,0x1fu);
    {
        uint16_t d2=0;
        cpu_time(20,16,8,4,4,4);                                                    /* TONGARA-EXTRAS: 68000 time: loc_90A10: move.l, move.w, lea, moveq, moveq, moveq */
        for(int d3=7-1;d3>=0;d3--){                                             /* loc_90A26 */
            uint8_t b=*RAM(m,MHO_Collected_emeralds_array+d2);
            cpu_time(8,2u>b?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_90A26: cmp.b, bhi.s */
            if(!(2u>b))cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
            if(!(2u>b)){                                                        /* cmp.b (a2)+,d1 / bhi.s loc_90A3A */
                TRY(s3k_allocate_object(m,&a,&counter,&found));
                cpu_time(20,12);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
                set_code(m,a,MHO_Obj_HPZSuperEmerald);RAM(m,a)[O_SUBTYPE]=(uint8_t)d2;
            }
            cpu_time(4,d3?10:14);                                                   /* TONGARA-EXTRAS: 68000 time: loc_90A3A: addq.w, dbf */
            d2++;
        }
    }
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_90A4C */
    sub_90a4c(m,MHO_Player_1);
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: lea */
    sub_90a4c(m,MHO_Player_2);
    return S3K_OK;
}
static S3kResult ss_entry_control_90a72(S3kMemory *m,uint32_t a0){              /* loc_90A72 */
    uint8_t *o=RAM(m,a0);
    uint16_t t=(uint16_t)(s3k_be16(o+O_TIMER)-1u);s3k_put16(o+O_TIMER,t);
    cpu_time(16,(t&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_90A72: subq.w, bpl.s */
    if(t&0x8000u){                                                              /* bpl.s locret_90A92 */
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, jsr AllocateObject */
        set_code(m,a0,MHO_loc_90A94);
        uint32_t a;uint16_t counter;int found;
        TRY(s3k_allocate_object(m,&a,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
        if(found){set_code(m,a,MHO_loc_90CA2);RAM(m,a)[O_SUBTYPE]=7;}
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_90A92: rts */
    return S3K_OK;
}
static S3kResult ss_entry_control_c16(S3kMemory *m,uint32_t a0){               /* loc_90C16 */
    cpu_time(20,16,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_90C16: move.l, clr.b, clr.b, clr.b, rts */
    set_code(m,a0,MHO_loc_90C34);
    *RAM(m,MHO_Scroll_lock)=0;
    RAM(m,MHO_Player_1)[0x2e]=0;RAM(m,MHO_Player_2)[0x2e]=0;
    return S3K_OK;
}
static S3kResult ss_entry_control_90a94(S3kMemory *m,uint32_t a0){              /* loc_90A94 */
    uint8_t *o=RAM(m,a0);
    uint8_t flag=*RAM(m,MHO__unkFAB8);
    *RAM(m,MHO__unkFAB8)=(uint8_t)(flag&0xfeu);                                 /* bclr #0 */
    cpu_time(20,(flag&1u)?12:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_90A94: bclr, beq.w */
    if(!(flag&1u))cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: locret_90C32: rts */
    if(!(flag&1u))return S3K_OK;                                                /* beq.w locret_90C32 */
    cpu_time(8,8,8,8,8,4,4,4,4);                                                    /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, lea, lea, moveq, moveq, moveq, moveq */
    uint32_t a2=MHO_byte_90B1A,a3=MHO__unkFA82,a5=MHO__unkFAB0;
    uint16_t d1=0,d2=0;
    for(int d3=7-1;d3>=0;d3--){                                                 /* loc_90ABA */
        uint8_t d0;TRY(rom8(m,a2,&d0));a2++;
        uint8_t d4=*RAM(m,MHO_Collected_emeralds_array+d0);
        cpu_time(8,14,d4?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_90ABA: move.b, move.b, beq.s */
        if(d4)cpu_time(8,d4!=1u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if(d4==1u)cpu_time(8,4,18,4);                                               /* TONGARA-EXTRAS: 68000 time: move.b, add.w, move.w, moveq */
        cpu_time(8,d4!=2u?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_90AD2: cmpi.b, bne.s */
        if(d4==2u)cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(d3?10:14);                                                         /* TONGARA-EXTRAS: 68000 time: loc_90ADA: dbf */
        if(d4==1u){                                                             /* beq.s loc_90AD2 / cmpi.b #1,d4 / bne.s loc_90AD2 */
            *RAM(m,a5)=d0;a5++;
            uint16_t off=(uint16_t)(d0+d0);uint16_t w;TRY(rom16(m,MHO_word_90B0C+off,&w));
            pw(m,a3,w);a3+=2u;d1=1;
        }
        if(d4==2u)d2=1;                                                         /* loc_90AD2 */
    }
    cpu_time(12,4,d1?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: clr.w, tst.w, bne.s */
    pw(m,a3,0);                                                                 /* clr.w (a3) */
    if(d1==0){
        cpu_time(4,d2?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if(d2==0)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_90AEE: bra.w loc_90C16 */
        if(d2==0)o[O_38]|=0x20u;                                                /* bset #5,$38(a0) */
        return ss_entry_control_c16(m,a0);                                      /* loc_90AEE: bra.w loc_90C16 */
    }
    cpu_time(20,16,16,8,12);                                                        /* TONGARA-EXTRAS: 68000 time: loc_90AF2: move.l, move.w, st, lea, jmp CreateChild6_Simple */
    set_code(m,a0,MHO_loc_90B22);                                               /* loc_90AF2 */
    s3k_put16(o+O_TIMER,0x21fu);
    *RAM(m,MHO_Emeralds_converted_flag)=0xffu;
    return create_child6(m,a0,MHO_ChildObjDat_90FEA);
}
/* sub_90B84: face and pose one player for the emerald they are holding, then Player_Load_PLC2 */
static S3kResult sub_90b84(S3kMemory *m,uint32_t a1,uint32_t a2){
    uint8_t *p=RAM(m,a1);
    p[O_RENDER]&=(uint8_t)~1u;p[O_STATUS]&=(uint8_t)~1u;                        /* bclr #0,render_flags / bclr #Status_Facing,status */
    uint8_t b0,b1;TRY(rom8(m,a2,&b0));
    cpu_time(20,20,8,b0?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: sub_90B84: bclr, bclr, tst.b, beq.s */
    if(b0)cpu_time(20,20);                                                          /* TONGARA-EXTRAS: 68000 time: bset, bset */
    cpu_time(4,12,12,22,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: loc_90BA0: moveq, move.b, add.b, move.b, move.l, jsr Player_Load_PLC2 */
    if(b0){p[O_RENDER]|=1u;p[O_STATUS]|=1u;}
    TRY(rom8(m,a2+1u,&b1));
    uint16_t d0=(uint16_t)((b1+p[0x38])&0xffu);                                 /* move.b 1(a2),d0 / add.b character_id(a1),d0 */
    uint8_t f;TRY(rom8(m,MHO_RawAni_90BCA+d0,&f));p[O_FRAME]=f;
    S3kResult e=s3k_knux_player_load_plc(m,a1,1);                               /* Player_Load_PLC2 */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    return e;
}
static S3kResult ss_entry_control_b32(S3kMemory *m,uint32_t a0){                /* loc_90B32 */
    uint8_t *o=RAM(m,a0);
    set_code(m,a0,MHO_loc_90BD2);
    *RAM(m,MHO_Scroll_lock)=0xffu;
    uint16_t d0=o[0x39];o[0x39]=(uint8_t)(o[0x39]+1u);
    uint16_t d1=*RAM(m,MHO__unkFAB0+d0);
    o[0x3c]=(uint8_t)d1;
    d0=(uint16_t)(d0+d0);
    uint16_t w=gw(m,MHO__unkFA82+d0);s3k_put16(o+0x3a,w);
    cpu_time(20,16,4,12,16,8,4,14,12,4,8,22,w?10:8);                                /* TONGARA-EXTRAS: 68000 time: loc_90B32: move.l, st, moveq, move.b, addq.b, lea, moveq, move.b, move.b, add.w, lea, move.w, bne.s */
    if(!w)cpu_time(24,16,4);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.w, moveq */
    cpu_time(4,12,8,18);                                                            /* TONGARA-EXTRAS: 68000 time: loc_90B72: add.w, lea, lea, bsr.w sub_90B84 */
    if(w==0){                                                                   /* bne.s loc_90B72 not taken */
        s3k_put32(o+O_CALLBACK,MHO_loc_90C16);
        s3k_put16(o+0x3a,0x15a0u);d1=2;
    }
    d1=(uint16_t)(d1+d1);                                                       /* loc_90B72 */
    uint32_t a2=MHO_byte_90BBC+d1;
    TRY(sub_90b84(m,MHO_Player_1,a2));
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: lea */
    return sub_90b84(m,MHO_Player_2,a2);
}
static S3kResult ss_entry_control_bf4(S3kMemory *m,uint32_t a0){                /* loc_90BF4 */
    cpu_time(20,16,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_90BF4: move.l, move.w, jsr AllocateObject */
    set_code(m,a0,MHO_loc_90C2A);
    s3k_put16(RAM(m,a0)+O_TIMER,0x1fu);
    uint32_t a;uint16_t counter;int found;
    TRY(s3k_allocate_object(m,&a,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found)cpu_time(20,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_90C14: rts */
    if(found){set_code(m,a,MHO_loc_90CA2);RAM(m,a)[O_SUBTYPE]=RAM(m,a0)[0x3c];}
    return S3K_OK;
}
static S3kResult ss_entry_control_90b22(S3kMemory *m,uint32_t a0){              /* loc_90B22 */
    uint8_t *o=RAM(m,a0);
    uint16_t t=(uint16_t)(s3k_be16(o+O_TIMER)-1u);s3k_put16(o+O_TIMER,t);
    cpu_time(16,(t&0x8000u)?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_90B22: subq.w, bpl.w */
    if(!(t&0x8000u))cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_90C32: rts */
    if(!(t&0x8000u))return S3K_OK;                                              /* bpl.w locret_90C32 */
    cpu_time(24);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    s3k_put32(o+O_CALLBACK,MHO_loc_90BF4);
    return ss_entry_control_b32(m,a0);
}
static S3kResult ss_entry_control_90bd2(S3kMemory *m,uint32_t a0){              /* loc_90BD2: scroll camera to the emerald */
    uint8_t *o=RAM(m,a0);
    uint16_t d0=gw(m,MHO_Camera_X_pos),d1=0xfff0u;
    d0=(uint16_t)(d0-s3k_be16(o+0x3a));
    cpu_time(12,4,12,(d0&0x8000u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_90BD2: move.w, moveq, sub.w, bpl.s */
    if(d0&0x8000u)cpu_time(4,4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
    if(d0&0x8000u){d0=(uint16_t)(0u-d0);d1=(uint16_t)(0u-d1);}                  /* bpl.s loc_90BE2 */
    cpu_time(8,d0<0x10u?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: loc_90BE2: cmpi.w, blo.s */
    if(d0>=0x10u)cpu_time(16,16);                                                   /* TONGARA-EXTRAS: 68000 time: add.w, rts */
    else cpu_time(16,8);                                                            /* TONGARA-EXTRAS: 68000 time: loc_90BEE: movea.l, jmp (a1) */
    if(d0>=0x10u){                                                              /* blo.s loc_90BEE */
        pw(m,MHO_Camera_X_pos,(uint16_t)(gw(m,MHO_Camera_X_pos)+d1));
        return S3K_OK;
    }
    uint32_t cb=s3k_be32(o+O_CALLBACK);                                         /* loc_90BEE: movea.l $34(a0),a1 / jmp (a1) */
    if(cb==MHO_loc_90BF4)return ss_entry_control_bf4(m,a0);
    if(cb==MHO_loc_90C16)return ss_entry_control_c16(m,a0);
    return S3K_UNMAPPED;
}
static S3kResult ss_entry_control_90c2a(S3kMemory *m,uint32_t a0){              /* loc_90C2A */
    uint8_t *o=RAM(m,a0);
    uint16_t t=(uint16_t)(s3k_be16(o+O_TIMER)-1u);s3k_put16(o+O_TIMER,t);
    cpu_time(16,(t&0x8000u)?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_90C2A: subq.w, bmi.w */
    if(!(t&0x8000u))cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_90C32: rts */
    if(t&0x8000u)return ss_entry_control_b32(m,a0);                             /* bmi.w loc_90B32 */
    return S3K_OK;
}
static S3kResult ss_entry_control_90c34(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user){  /* loc_90C34: leave when the player steps on the teleporter */
    uint8_t *o=RAM(m,a0);
    uint16_t d0=(uint16_t)(s3k_be16(RAM(m,MHO_Player_1)+O_X)-0x1640u);
    cpu_time(8,12,8,(d0&0x8000u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_90C34: lea, move.w, subi.w, bpl.s */
    if(d0&0x8000u)cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: neg.w */
    if(d0&0x8000u)d0=(uint16_t)(0u-d0);
    cpu_time(8,d0<8u?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: loc_90C44: cmpi.w, blo.s */
    if(d0>=8u){                                                                 /* blo.s loc_90C58 */
        cpu_time(8,d0<0x18u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(d0>=0x18u)cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(d0>=0x18u)o[O_38]|=8u;                                               /* cmpi.w #$18,d0 / blo.s locret_90CA0 */
        return S3K_OK;
    }
    uint8_t had=(uint8_t)(o[O_38]&8u);o[O_38]&=(uint8_t)~8u;                    /* loc_90C58 */
    cpu_time(20,had?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: loc_90C58: bclr, beq.s */
    if(!had)cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_90CA0: rts */
    if(!had)return S3K_OK;
    uint32_t a1=sx(s3k_be16(o+0x44));
    cpu_time(12,16,(RAM(m,a1)[O_STATUS]&8u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
    if(!(RAM(m,a1)[O_STATUS]&8u))cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_90CA0: rts */
    if(!(RAM(m,a1)[O_STATUS]&8u))return S3K_OK;
    cpu_time(16,(o[O_38]&0x20u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(!(o[O_38]&0x20u))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_90CA0: rts */
    if(!(o[O_38]&0x20u))return S3K_OK;
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    TRY(sfx(m,SFX_ENTER_SS,bus,user));
    cpu_time(16,20,20,20,20,20,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.w, move.w, move.b, ori.b, rts */
    pw(m,MHO_Restart_level_flag,1);
    *RAM(m,MHO_Last_star_post_hit)=*RAM(m,MHO_Saved2_last_star_post_hit);
    pw(m,MHO_Current_zone_and_act,gw(m,MHO_Saved2_zone_and_act));
    pw(m,MHO_Apparent_zone_and_act,gw(m,MHO_Saved2_apparent_zone_and_act));
    *RAM(m,MHO_Saved2_status_secondary)=RAM(m,MHO_Player_1)[0x2b];
    *RAM(m,MHO_Last_star_post_hit)|=0x80u;
    return S3K_OK;
}

/* ---- falling emerald (loc_90CA2 .. loc_90D5E) and its sparkle children --- */
static S3kResult move_sprite2(S3kMemory *m,uint32_t a0){s3k_move_sprite2((S3kObject *)(void *)RAM(m,a0));return S3K_OK;}
static S3kResult fall_init(S3kMemory *m,uint32_t a0){                           /* loc_90CA2 */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_90CA2: lea, jsr SetUp_ObjAttributes */
    TRY(setup_attr(m,a0,MHO_ObjDat3_90FCC,1));
    cpu_time(20,4,12,10,12,16,16,12,8,12,16);                                       /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, lsl.w, lea, move.w, move.w, move.w, subi.w, move.w, rts */
    uint8_t *o=RAM(m,a0);
    set_code(m,a0,MHO_loc_90CF4);
    uint16_t d0=(uint16_t)(o[O_SUBTYPE]<<2);
    uint16_t w;
    TRY(rom16(m,MHO_word_90CD4+d0,&w));s3k_put16(o+O_X,w);
    TRY(rom16(m,MHO_word_90CD4+d0+2u,&w));s3k_put16(o+0x3a,w);
    s3k_put16(o+O_Y,(uint16_t)(gw(m,MHO_Camera_Y_pos)-0x80u));
    return S3K_OK;
}
static S3kResult fall_draw_flicker(S3kMemory *m,uint32_t a0){                   /* loc_90D20 */
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    vints=*RAM(m,MHO_V_int_run_count+3u);                                           /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,(vints&1u)?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: loc_90D20: btst, bne.w */
    if(vints&1u)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_90C32: rts */
    else cpu_time(12);                                                              /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if(vints&1u)return S3K_OK;                         /* bne.w locret_90C32 */     /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if(*RAM(m,MHO_V_int_run_count+3u)&1u)return S3K_OK;                         /* bne.w locret_90C32 */
#endif
    return s3k_draw_sprite(m,a0);
}
static S3kResult fall_fall(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user){  /* loc_90CF4 */
    uint8_t *o=RAM(m,a0);
    uint16_t d0=(uint16_t)(s3k_be16(o+O_Y)+0x10u);s3k_put16(o+O_Y,d0);
    cpu_time(12,8,12,12,d0<s3k_be16(o+0x3a)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: loc_90CF4: move.w, addi.w, move.w, cmp.w, blo.s */
    if(d0>=s3k_be16(o+0x3a))cpu_time(20,16,16,4,20);                                /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, moveq, jsr Play_SFX */
    if(d0>=s3k_be16(o+0x3a)){                                                   /* blo.s loc_90D20 not taken */
        set_code(m,a0,MHO_loc_90D30);s3k_put16(o+O_TIMER,0x3fu);
        pw(m,MHO_Screen_shake_flag,8);
        TRY(sfx(m,SFX_BOSS_LASER,bus,user));
    }
    return fall_draw_flicker(m,a0);
}
/* sub_90EAE: pose one player, Player_Load_PLC2 (tail jump) */
static S3kResult sub_90eae(S3kMemory *m,uint32_t a1){
    uint8_t *p=RAM(m,a1);uint16_t d0=p[0x38];
    cpu_time(4,12,8,d0!=1u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: sub_90EAE: moveq, move.b, cmpi.b, bne.s */
    if(d0==1u)cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(22,16,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_90EBE: move.b, move.b, jmp Player_Load_PLC2 */
    if(d0==1u)s3k_put16(p+O_Y,(uint16_t)(s3k_be16(p+O_Y)+4u));
    uint8_t f;TRY(rom8(m,MHO_RawAni_90F06+d0,&f));p[O_FRAME]=f;
    p[O_ANIM]=5;
    return s3k_knux_player_load_plc(m,a1,1);
}
static S3kResult sub_90e9a(S3kMemory *m,uint32_t a0){
    uint8_t *o=RAM(m,a0);
    cpu_time(16,o[O_SUBTYPE]==7u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: sub_90E9A: cmpi.b, bne.s */
    if(o[O_SUBTYPE]==7u){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_90EAE */
        TRY(sub_90eae(m,MHO_Player_1));
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: lea */
        return sub_90eae(m,MHO_Player_2);
    }
    cpu_time(8,4,12,18,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_90ED0: lea, moveq, move.b, addq.b, jsr AllocateObject */
    uint16_t d0=o[O_SUBTYPE];                                                   /* loc_90ED0 */
    (*RAM(m,MHO_Collected_emeralds_array+d0))++;
    uint32_t a;uint16_t counter;int found;
    TRY(s3k_allocate_object(m,&a,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found)cpu_time(20,20,20,12);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.b, bset, move.w */
    cpu_time(16,12);                                                                /* TONGARA-EXTRAS: 68000 time: loc_90EFC: st, jmp SaveGame_SpecialStage */
    if(found){
        set_code(m,a,MHO_Obj_HPZSuperEmerald);RAM(m,a)[O_SUBTYPE]=RAM(m,a0)[O_SUBTYPE];
        RAM(m,a)[O_38]|=0x80u;s3k_put16(RAM(m,a0)+0x44,(uint16_t)a);
    }
    *RAM(m,MHO_SRAM_mask_interrupts_flag)=0xffu;
    return s3k_ss_savegame_specialstage(m,NULL);
}
static S3kResult fall_90d30(S3kMemory *m,uint32_t a0){                          /* loc_90D30 */
    uint8_t *o=RAM(m,a0);
    uint16_t t=(uint16_t)(s3k_be16(o+O_TIMER)-1u);s3k_put16(o+O_TIMER,t);
    cpu_time(16,(t&0x8000u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_90D30: subq.w, bmi.s */
    if(!(t&0x8000u)){                                                           /* bmi.s loc_90D42 */
        cpu_time(16,t!=0x20u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if(t!=0x20u)return fall_draw_flicker(m,a0);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_90E9A */
        TRY(sub_90e9a(m,a0));
    }
    cpu_time(20,24,10);                                                             /* TONGARA-EXTRAS: 68000 time: loc_90D42: move.l, move.l, bra.s loc_90D20 */
    set_code(m,a0,MHO_loc_90D52);                                               /* loc_90D42 */
    s3k_put32(RAM(m,a0)+O_CALLBACK,MHO_loc_90D5E);
    return fall_draw_flicker(m,a0);
}
static S3kResult fall_90d5e(S3kMemory *m,uint32_t a0){                          /* loc_90D5E: animation custom code */
    uint8_t *o=RAM(m,a0);
    *RAM(m,MHO__unkFAB8)|=1u;
    uint16_t d0=s3k_be16(o+0x44);
    cpu_time(20,12,d0?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_90D5E: bset, move.w, beq.s */
    if(d0)cpu_time(4,20);                                                           /* TONGARA-EXTRAS: 68000 time: movea.w, bset */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_90D72: jmp Go_Delete_Sprite */
    if(d0){RAM(m,sx(d0))[O_38]|=0x20u;}                                         /* bset #5,$38(a1) */
    return s3k_go_delete_sprite(m,a0);                                          /* loc_90D72 */
}
static S3kResult anim_custom_code(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter){
    (void)user;(void)counter;
    if(code==MHO_loc_90D5E)return fall_90d5e(m,*address);
    return S3K_UNMAPPED;
}
static S3kResult fall_90d52(S3kMemory *m,uint32_t a0){                          /* loc_90D52 */
    uint32_t addr=a0;uint16_t counter=0;
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_90D52: lea, jsr Animate_RawNoSST */
    TRY(s3k_animate_raw_no_sst(m,&addr,MHO_byte_90FF6,&counter,anim_custom_code,NULL));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.s loc_90D20 */
    return fall_draw_flicker(m,a0);
}
/* sub_90DC0: pose one player for the emerald ceremony */
static S3kResult sub_90dc0(S3kMemory *m,uint32_t a1){
    cpu_time(4,12,22,12,20);                                                        /* TONGARA-EXTRAS: 68000 time: sub_90DC0: moveq, move.b, move.b, move.l, jsr Player_Load_PLC2 */
    uint8_t *p=RAM(m,a1);uint8_t f;
    TRY(rom8(m,MHO_byte_90DD8+p[0x38],&f));p[O_FRAME]=f;
    S3kResult e=s3k_knux_player_load_plc(m,a1,1);
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    return e;
}
static S3kResult sparkle_parent_move(S3kMemory *m,uint32_t a0);
static S3kResult sparkle_parent_init(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user){     /* loc_90D78 */
    uint8_t *o=RAM(m,a0);
    cpu_time(20,20,16,16,4,20);                                                     /* TONGARA-EXTRAS: 68000 time: loc_90D78: move.l, bset, move.w, move.w, moveq, jsr Play_SFX */
    set_code(m,a0,MHO_loc_90DA2);
    o[O_RENDER]|=4u;
    s3k_put16(o+O_YVEL,(uint16_t)-0x80);s3k_put16(o+O_TIMER,0x7fu);
    TRY(sfx(m,SFX_SIGNPOST,bus,user));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
    TRY(create_child6(m,a0,MHO_ChildObjDat_90FF0));
    return sparkle_parent_move(m,a0);                                           /* falls into loc_90DA2 */
}
static S3kResult sparkle_parent_move(S3kMemory *m,uint32_t a0){                 /* loc_90DA2 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_90DA2: jsr MoveSprite2 */
    TRY(move_sprite2(m,a0));
    uint8_t *o=RAM(m,a0);
    uint16_t t=(uint16_t)(s3k_be16(o+O_TIMER)-1u);s3k_put16(o+O_TIMER,t);
    cpu_time(16,(t&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if(t&0x8000u){
        cpu_time(20,8,18);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, lea, bsr.w sub_90DC0 */
        set_code(m,a0,MHO_loc_90DDC);
        TRY(sub_90dc0(m,MHO_Player_1));
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: lea */
        return sub_90dc0(m,MHO_Player_2);
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_90DD6: rts */
    return S3K_OK;
}
static S3kResult sparkle_parent_90ddc(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user){   /* loc_90DDC */
    uint8_t *o=RAM(m,a0);
    cpu_time(16,o[0x27]!=0x7fu?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_90DDC: cmpi.b, bne.s */
    if(o[0x27]!=0x7fu)cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: locret_90DFA: rts */
    if(o[0x27]!=0x7fu)return S3K_OK;
    o[O_38]|=4u;
    uint8_t had=(uint8_t)(o[O_38]&0x80u);o[O_38]|=0x80u;                        /* bset #7,$38(a0) / bne.s locret_90DFA */
    cpu_time(20,20,had?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: bset, bset, bne.s */
    if(!had)cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    else cpu_time(16);                                                              /* TONGARA-EXTRAS: 68000 time: locret_90DFA: rts */
    if(had)return S3K_OK;
    S3kResult e=sfx(m,SFX_SUPER_EMERALD,bus,user);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_90DFA: rts */
    return e;
}

/* MoveSprite_Circular ($84231): position = parent + (amplitude $3A) * (sin,cos)($3C) + child offsets */
static S3kResult move_sprite_circular(S3kMemory *m,uint32_t a0){
    uint8_t *o=RAM(m,a0);
    int32_t sine,cosine;
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: MoveSprite_Circular: move.b, jsr GetSineCosine */
    TRY(s3k_sine_cosine(&m->rom,o[0x3c],&sine,&cosine));
    cpu_time(12,4);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    cpu_muls((int16_t)sine,0);                                                      /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: swap */
    cpu_muls((int16_t)cosine,0);                                                    /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(4,12,12,4,12,4,4,12,12,4,12,4,4,12,16);                                /* TONGARA-EXTRAS: 68000 time: swap, movea.w, move.w, add.w, move.b, ext.w, add.w, move.w, move.w, add.w, move.b, ext.w, add.w, move.w, rts */
    int32_t d2=(int32_t)(int16_t)s3k_be16(o+0x3a);int32_t d3=d2;
    d2=(int32_t)((int64_t)(int16_t)d2*(int16_t)sine);d2=(int32_t)(int16_t)((uint32_t)d2>>16);        /* muls.w d0,d2 / swap d2 */
    d3=(int32_t)((int64_t)(int16_t)d3*(int16_t)cosine);d3=(int32_t)(int16_t)((uint32_t)d3>>16);      /* muls.w d1,d3 / swap d3 */
    uint8_t *p=RAM(m,sx(s3k_be16(o+O_PARENT3)));
    s3k_put16(o+O_X,(uint16_t)(s3k_be16(p+O_X)+(uint16_t)d2+(uint16_t)(int16_t)(int8_t)o[0x42]));
    s3k_put16(o+O_Y,(uint16_t)(s3k_be16(p+O_Y)+(uint16_t)d3+(uint16_t)(int16_t)(int8_t)o[0x43]));
    return S3K_OK;
}
/* sub_90F0A: configure one orbiting small emerald; returns *delete=1 when the emerald is not owed (loc_90F54) */
static S3kResult sub_90f0a(S3kMemory *m,uint32_t a0,int *deleted){
    uint8_t *o=RAM(m,a0);*deleted=0;
    uint16_t d0=o[O_SUBTYPE],d1=d0;
    d0=(uint16_t)(d0>>1);o[O_SUBTYPE]=(uint8_t)d0;
    uint8_t b;TRY(rom8(m,MHO_byte_90F64+d0,&b));o[0x3c]=b;
    TRY(rom8(m,MHO_byte_90F6C+d0,&b));o[0x3d]=b;
    uint8_t d2=*RAM(m,MHO_Collected_emeralds_array+d0);
    cpu_time(4,12,4,8,12,22,22,8,14,d2==0?10:8);                                    /* TONGARA-EXTRAS: 68000 time: sub_90F0A: moveq, move.b, move.w, lsr.w, move.b, move.b, move.b, lea, move.b, beq.s */
    if(d2)cpu_time(8,d2>=2u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if(d2==0 || d2>=2u)cpu_time(12,16,8,12);                                        /* TONGARA-EXTRAS: 68000 time: loc_90F54: movea.w, bset, addq.w, jmp Delete_Current_Sprite */
    else cpu_time(12,4,30,16,gw(m,MHO_Player_mode)==3u?8:10);                       /* TONGARA-EXTRAS: 68000 time: move.b, add.w, move.l, cmpi.w, bne.s */
    if(d2==1u&&gw(m,MHO_Player_mode)==3u)cpu_time(4);                               /* TONGARA-EXTRAS: 68000 time: addq.w */
    if(d2==1u)cpu_time(14,12,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_90F4A: move.w, move.w, rts */
    if(d2==0 || d2>=2u){                                                        /* loc_90F54 */
        uint8_t *p=RAM(m,sx(s3k_be16(o+O_PARENT3)));
        p[0x27]|=(uint8_t)(1u<<(d0&7u));                                        /* bset d0,$27(a1) (memory operand: bit mod 8) */
        *deleted=1;
        return s3k_delete_sprite(m,a0);
    }
    o[O_FRAME]=(uint8_t)d0;
    d1=(uint16_t)(d1+d1);
    uint32_t v;TRY(rom32(m,MHO_word_90F74+d1,&v));s3k_put32(o+O_XVEL,v);        /* move.l ...,x_vel(a0) (and y_vel) */
    if(gw(m,MHO_Player_mode)==3u)d1=(uint16_t)(d1+2u);
    uint16_t w;TRY(rom16(m,MHO_word_90F90+d1,&w));s3k_put16(o+O_ART,w);
    return S3K_OK;
}
static S3kResult sparkle_draw_flicker(S3kMemory *m,uint32_t a0){                /* loc_90E3E */
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    vints=*RAM(m,MHO_V_int_run_count+3u);                                           /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,(vints&1u)?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: loc_90E3E: btst, bne.w */
    if(vints&1u)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_90C32: rts */
    else cpu_time(12);                                                              /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if(vints&1u)return S3K_OK;                                                      /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if(*RAM(m,MHO_V_int_run_count+3u)&1u)return S3K_OK;
#endif
    return s3k_draw_sprite(m,a0);
}
static S3kResult sparkle_orbit(S3kMemory *m,uint32_t a0){                       /* loc_90E34 */
    uint8_t *o=RAM(m,a0);
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_90E34: addq.b, jsr MoveSprite_Circular */
    o[0x3c]=(uint8_t)(o[0x3c]+4u);
    TRY(move_sprite_circular(m,a0));
    return sparkle_draw_flicker(m,a0);
}
static S3kResult sparkle_90e72(S3kMemory *m,uint32_t a0){                       /* loc_90E72 */
    uint8_t *p=RAM(m,sx(s3k_be16(RAM(m,a0)+O_PARENT3)));
    cpu_time(12,16,(p[O_38]&4u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_90E72: movea.w, btst, beq.s */
    if(p[O_38]&4u)cpu_time(20,10);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, bra.s loc_90E3E */
    if(p[O_38]&4u)set_code(m,a0,MHO_loc_90E86);
    return sparkle_draw_flicker(m,a0);
}
static S3kResult sparkle_90e1c(S3kMemory *m,uint32_t a0){                       /* loc_90E1C */
    uint8_t *o=RAM(m,a0);
    uint16_t d0=(uint16_t)(s3k_be16(o+0x3a)+0x10u);s3k_put16(o+0x3a,d0);
    cpu_time(12,8,12,8,d0<0x1800u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_90E1C: move.w, addi.w, move.w, cmpi.w, blo.s */
    if(d0>=0x1800u)cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l */
    if(d0>=0x1800u)set_code(m,a0,MHO_loc_90E4E);                                /* blo.s loc_90E34 */
    return sparkle_orbit(m,a0);
}
static S3kResult sparkle_90e4e(S3kMemory *m,uint32_t a0){                       /* loc_90E4E */
    uint8_t *o=RAM(m,a0);
    uint8_t d0=(uint8_t)(o[0x3d]-o[0x3c]);
    cpu_time(12,12,8,d0<4u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_90E4E: move.b, sub.b, cmpi.b, blo.s */
    if(d0>=4u)cpu_time(10);                                                         /* TONGARA-EXTRAS: 68000 time: bra.s loc_90E34 */
    else cpu_time(20,4,12,12,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_90E5E: move.l, moveq, move.b, movea.w, bset */
    if(d0>=4u)return sparkle_orbit(m,a0);                                       /* blo.s loc_90E5E not taken: bra.s loc_90E34 */
    set_code(m,a0,MHO_loc_90E72);                                               /* loc_90E5E */
    uint8_t *p=RAM(m,sx(s3k_be16(o+O_PARENT3)));
    p[0x27]|=(uint8_t)(1u<<(o[O_SUBTYPE]&7u));                                  /* bset d0,$27(a1) */
    return sparkle_90e72(m,a0);
}
static S3kResult sparkle_init(S3kMemory *m,uint32_t a0){                        /* loc_90DFC */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_90DFC: lea, jsr SetUp_ObjAttributes */
    TRY(setup_attr(m,a0,MHO_ObjDat3_90FD8,1));
    cpu_time(20,20,16,18);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, bset, move.w, bsr.w sub_90F0A */
    uint8_t *o=RAM(m,a0);
    set_code(m,a0,MHO_loc_90E1C);
    o[O_RENDER]|=0x80u;
    s3k_put16(o+O_TIMER,0x7fu);
    int deleted;TRY(sub_90f0a(m,a0,&deleted));
    if(deleted)return S3K_OK;                                                   /* addq.w #4,sp skips the fall-through into loc_90E1C */
    return sparkle_90e1c(m,a0);
}
static S3kResult sparkle_90e86(S3kMemory *m,uint32_t a0){                       /* loc_90E86 */
    uint8_t *o=RAM(m,a0);
    cpu_time(12,(o[O_RENDER]&0x80u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_90E86: tst.b, bpl.s */
    if(!(o[O_RENDER]&0x80u))cpu_time(12);                                           /* TONGARA-EXTRAS: 68000 time: loc_90E94: jmp Delete_Current_Sprite */
    if(!(o[O_RENDER]&0x80u))return s3k_delete_sprite(m,a0);                     /* loc_90E94 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    TRY(move_sprite2(m,a0));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.s loc_90E3E */
    return sparkle_draw_flicker(m,a0);
}

/* ======================= Obj_SSZHPZTeleporter ($45528) ========================= */
#include "s3k_savescreen.h"
#include "s3k_knux_zb.h"
#define SFX_CHARGING 0x53u
#define SFX_TRANSPORTER 0x73u
#define CMD_FADEOUT 0xe1u
#define ART_SSZ_MISC 0x2d4u
#define ART_HPZ_TELEPORTER 0x52eu
#define ZONE_SSZ 0x0au
#define ZONE_HPZ 0x16u
static uint16_t frame_low(S3kMemory *m){return *RAM(m,MHO_Level_frame_counter+1u);}
static S3kResult sprite_onscreen_test(S3kMemory *m,uint32_t a0){return s3k_sprite_onscreen_test(m,a0);}

/* sub_45866: palette flash of the teleporter lights */
static S3kResult sub_45866(S3kMemory *m,uint32_t a0){
    uint8_t *o=RAM(m,a0);
    cpu_time(12,o[0x39]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(o[0x39])cpu_time(16,10,16);                                                  /* TONGARA-EXTRAS: 68000 time: subq.b, bra.s, rts */
    if(o[0x39]){o[0x39]--;return S3K_OK;}
    o[0x39]=3;
    uint16_t d0=s3k_be16(o+0x3a);
    cpu_time(16,12,d0?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.w, bne.s */
    if(!d0)cpu_time(12,o[0x38]?8:10);                                               /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(d0==0 && o[0x38]==0)cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
    if(d0==0 && o[0x38]==0)return S3K_OK;                                       /* bne.s loc_45884 / tst.b $38(a0) / beq.s locret_458B2 */
    d0=(uint16_t)(d0+4u);                                                       /* loc_45884 */
    cpu_time(4,8,d0<0x28u?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: addq.w, cmpi.w, blo.s */
    if(d0>=0x28u)cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,8,16,*RAM(m,MHO_Current_zone)==ZONE_SSZ?8:10);                      /* TONGARA-EXTRAS: 68000 time: move.w, lea, cmpi.b, bne.s */
    if(*RAM(m,MHO_Current_zone)==ZONE_SSZ)cpu_time(30,10,16);                       /* TONGARA-EXTRAS: 68000 time: move.l, bra.s, rts */
    else cpu_time(22,22,16);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, rts */
    if(d0>=0x28u)d0=0;
    s3k_put16(o+0x3a,d0);
    if(*RAM(m,MHO_Current_zone)==ZONE_SSZ){
        uint32_t v;TRY(rom32(m,MHO_word_4670C+d0,&v));s3k_put32(RAM(m,MHO_Normal_palette_line_3+0x18u),v);
    }else{
        uint16_t w;TRY(rom16(m,MHO_word_4670C+d0+2u,&w));pw(m,MHO_Normal_palette_line_4+2u,w);
        TRY(rom16(m,MHO_word_4670C+d0,&w));pw(m,MHO_Normal_palette_line_4+4u,w);
    }
    return S3K_OK;
}
/* sub_45856: SolidObjectTopSloped2, then sub_45866 */
S3kResult s3k_teleporter_palette_flash(S3kMemory *m,uint32_t object){
    if(!m)return S3K_BAD_ARGUMENT;
    return sub_45866(m,object);
}
static S3kResult sub_45856(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user){
    cpu_time(4,8,12,20);                                                            /* TONGARA-EXTRAS: 68000 time: sub_45856: moveq, lea, move.w, jsr SolidObjectTopSloped2 */
    TRY(s3k_solid_object_top_sloped2(m,a0,0x23,MHO_byte_466E8,s3k_be16(RAM(m,a0)+O_X),bus,user));
    return sub_45866(m,a0);
}
/* Obj_TeleporterBeam spawn shared by loc_456EE-area code: AllocateObjectAfterCurrent + beam setup */
static S3kResult spawn_beam(S3kMemory *m,uint32_t a0,int *created){
    uint32_t a1;uint16_t counter;int found;
    TRY(s3k_allocate_object_after(m,a0,&a1,&counter,&found));
    *created=found;
    if(!found)return S3K_OK;
    uint8_t *o=RAM(m,a0),*b;
    s3k_put16(o+0x3c,(uint16_t)a1);
    set_code(m,a1,S3K_KZB_OBJ_TELEPORTER_BEAM);b=RAM(m,a1);
    s3k_put16(b+0x48,(uint16_t)a0);                                             /* parent2 */
    s3k_put16(b+O_X,s3k_be16(o+O_X));s3k_put16(b+O_Y,s3k_be16(o+O_Y));
    return S3K_OK;
}
/* shared "pull the rider up" part of loc_456F4 / loc_45B1C. target = player/boss object whose position is nudged. */
static S3kResult beam_pull(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t a2,int *phase){
    /* phase: 0 = nothing more, 1 = $46>=$18 (loc_45744/loc_45B6C), 2 = $46==8 (loc_457A2/loc_45B7E) */
    uint8_t *o=RAM(m,a0);(void)o;
    int8_t v=(int8_t)RAM(m,a2)[0x46];
    *phase=0;
    cpu_time(16,v<8?10:12);                                                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, blt.w */
    if(v>=8)cpu_time(v==8?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: beq.w */
    if(v>8)cpu_time(16,RAM(m,a2)[0x46]>=0x18u?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if(v>8&&RAM(m,a2)[0x46]<0x18u)cpu_time(16,(frame_low(m)&1u)?12:10);             /* TONGARA-EXTRAS: 68000 time: btst, beq.w */
    if(v<8)return S3K_OK;                                                       /* blt */
    if(v==8){*phase=2;return S3K_OK;}                                           /* beq */
    if(RAM(m,a2)[0x46]>=0x18u){*phase=1;return S3K_OK;}                         /* bhs */
    if(!(frame_low(m)&1u))return S3K_OK;
    uint8_t *t=RAM(m,a1);
    cpu_time(16,16,(frame_low(m)&2u)?12:10);                                        /* TONGARA-EXTRAS: 68000 time: subq.w, btst, beq.w */
    s3k_put16(t+O_Y,(uint16_t)(s3k_be16(t+O_Y)-1u));
    if(!(frame_low(m)&2u))return S3K_OK;
    int16_t d1=1;uint16_t d0=s3k_be16(t+O_X),px=s3k_be16(RAM(m,a0)+O_X);
    cpu_time(4,12,12,d0==px?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: moveq, move.w, cmp.w, beq.s */
    if(d0!=px)cpu_time(d0<px?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: bcs.s */
    if(d0!=px&&!(d0<px))cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: neg.w */
    if(d0!=px)cpu_time(16,10);                                                      /* TONGARA-EXTRAS: 68000 time: add.w, bra.s */
    if(d0==px)return S3K_OK;                                                    /* beq.s */
    if(!(d0<px))d1=(int16_t)-d1;                                                /* bcs.s loc_4573E / neg.w d1 */
    s3k_put16(t+O_X,(uint16_t)(s3k_be16(t+O_X)+(uint16_t)d1));
    return S3K_OK;
}
static S3kResult teleporter_main(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user);   /* loc_455CC */
static S3kResult teleporter_45a72(S3kMemory *m,uint32_t a0);                            /* loc_45A72 */
static S3kResult teleporter_init(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user){    /* Obj_SSZHPZTeleporter */
    uint8_t *o=RAM(m,a0);
    (void)bus;(void)user;
    cpu_time(20,16,16,16,16,16,24,20,12,o[O_SUBTYPE]&0x80u?8:10);                   /* TONGARA-EXTRAS: 68000 time: move.l to bpl.s */
    if(o[O_SUBTYPE]&0x80u)cpu_time(8,4,o[O_SUBTYPE]&0x40u?8:10);                    /* TONGARA-EXTRAS: 68000 time: lea, add.b, bpl.s */
    if((o[O_SUBTYPE]&0xc0u)==0xc0u)cpu_time(8);                                     /* TONGARA-EXTRAS: 68000 time: addq.w */
    set_code(m,a0,MHO_loc_455CC);
    o[O_RENDER]=4;o[6]=0x10;o[7]=0x18;s3k_put16(o+O_PRIO,0x180);
    s3k_put16(o+O_ART,MAKE_ART_TILE(ART_SSZ_MISC+0x88u,0,0));
    s3k_put32(o+0x0c,MHO_Map_SSZHPZTeleporter);
    s3k_put16(o+0x16,s3k_be16(o+O_Y));
    uint8_t d0=o[O_SUBTYPE];
    if(d0&0x80u){                                                               /* bpl.s loc_45574 not taken */
        uint32_t a1=MHO_Events_bg;
        d0=(uint8_t)(d0+d0);
        if(d0&0x80u)a1+=2u;                                                     /* bpl.s loc_4556A */
        cpu_time(8,*RAM(m,a1)&0x80u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
        if(!(*RAM(m,a1)&0x80u))cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: move.w */
        if(!(*RAM(m,a1)&0x80u))s3k_put16(o+O_YVEL,0x20u);                       /* tst.b (a1) / bmi.s loc_45574 */
    }
    cpu_time(16,gw(m,MHO_Current_zone_and_act)==0x1701u?10:8);                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
    if(gw(m,MHO_Current_zone_and_act)==0x1701u)cpu_time(16,16,10);                  /* TONGARA-EXTRAS: 68000 time: move.w, move.b, bra.s */
    else cpu_time(16,*RAM(m,MHO_Current_zone)==ZONE_HPZ?8:10);                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if(gw(m,MHO_Current_zone_and_act)==0x1701u){                                /* loc_45574 */
        s3k_put16(o+O_ART,MAKE_ART_TILE(ART_SSZ_MISC+0x1b4u,0,0));              /* loc_455AC */
        o[O_FRAME]=0x0a;return teleporter_main(m,a0,bus,user);
    }
    if(*RAM(m,MHO_Current_zone)==ZONE_HPZ){
        uint32_t a1;uint16_t counter;int found;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        TRY(s3k_allocate_object_after(m,a0,&a1,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20,12);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        cpu_time(16,16,gw(m,MHO_Player_mode)==3u?8:10);                             /* TONGARA-EXTRAS: 68000 time: loc_45596: move.w, cmpi.w, bne.s */
        if(gw(m,MHO_Player_mode)==3u)cpu_time(16,10);                               /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
        cpu_time(16,10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_455B2: move.b, bra.s */
        if(found){set_code(m,a1,MHO_loc_45B94);s3k_put16(RAM(m,a1)+O_TIMER,(uint16_t)a0);}
        s3k_put16(o+O_ART,MAKE_ART_TILE(ART_HPZ_TELEPORTER,0,0));               /* loc_45596 */
        if(gw(m,MHO_Player_mode)==3u)o[O_SUBTYPE]=0x4a;
        o[O_FRAME]=0x0a;return teleporter_main(m,a0,bus,user);                  /* loc_455B2 */
    }
    cpu_time(16,s3k_be16(o+O_X)<0x1a00u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if(s3k_be16(o+O_X)>=0x1a00u)cpu_time(16,s3k_be16(o+O_Y)<0x680u?10:12);          /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
    if(s3k_be16(o+O_X)>=0x1a00u && s3k_be16(o+O_Y)<0x680u){                     /* loc_455BA */
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_45A66: move.l, addi.w */
        set_code(m,a0,MHO_loc_45A72);                                           /* loc_45A66 */
        s3k_put16(o+O_ART,(uint16_t)(s3k_be16(o+O_ART)+0x8000u));
        return teleporter_45a72(m,a0);                                          /* falls into loc_45A72 */
    }
    return teleporter_main(m,a0,bus,user);
}

static S3kResult teleporter_main(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user){   /* loc_455CC */
    uint8_t *o=RAM(m,a0);
    int hpz=*RAM(m,MHO_Current_zone)==ZONE_HPZ;                                     /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(16,hpz?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if(hpz)cpu_time(12,o[O_RENDER]&0x80u?8:10,12,o[0x38]?10:8);                     /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s, tst.b, bne.s */
    if(hpz&&!o[0x38]&&(o[O_RENDER]&0x80u))cpu_time(24,16,10);                       /* TONGARA-EXTRAS: 68000 time: move.l, st, bra.s */
    if(hpz&&!o[0x38]&&!(o[O_RENDER]&0x80u))cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: clr.b */
    cpu_time(12,12,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, jsr sub_45866 */
    if(*RAM(m,MHO_Current_zone)==ZONE_HPZ && o[0x38]==0){                       /* tst.b render_flags: on-screen decides the palette-cycle lock */
        if(o[O_RENDER]&0x80u){
            s3k_put32(RAM(m,MHO_Normal_palette_line_4+2u),0x040c0408u);
            *RAM(m,MHO_Palette_cycle_counters)=0xffu;
        }else *RAM(m,MHO_Palette_cycle_counters)=0;                             /* loc_455EE */
    }
    s3k_put16(o+O_Y,(uint16_t)(s3k_be16(o+0x16)+s3k_be16(o+O_YVEL)));           /* loc_455F8: move.w $16(a0),d0 / add.w $1A(a0),d0 */
    TRY(sub_45866(m,a0));                                                       /* jsr sub_45866(pc) */
    o=RAM(m,a0);
    int solid=1;
    if(o[O_SUBTYPE]==0 && *RAM(m,MHO_Events_bg+4u))solid=0;                     /* bne.w loc_456EE */
    cpu_time(12,o[O_SUBTYPE]?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(!o[O_SUBTYPE])cpu_time(12,*RAM(m,MHO_Events_bg+4u)?10:12);                   /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if(solid)cpu_time(12,s3k_be16(o+O_YVEL)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(solid&&!s3k_be16(o+O_YVEL))cpu_time(4,8,12,20);                              /* TONGARA-EXTRAS: 68000 time: moveq, lea, move.w, jsr SolidObjectTopSloped2 */
    if(solid && s3k_be16(o+O_YVEL)==0)                                          /* loc_45616 */
        TRY(s3k_solid_object_top_sloped2(m,a0,0x23,MHO_byte_466E8,s3k_be16(o+O_X),bus,user));
    if(solid){
        o=RAM(m,a0);
        uint8_t d0=o[O_SUBTYPE];
        int ride=0;
        cpu_time(8,12,d0?12:10);                                                    /* TONGARA-EXTRAS: 68000 time: lea, move.b, beq.w */
        if(d0)cpu_time(d0&0x80u?8:10);                                              /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if(d0==0)solid=0;                                                       /* beq.w loc_456EE */
        else if(!(d0&0x80u))ride=1;                                             /* bpl.s loc_45660 */
        else{
            uint32_t a1=MHO_Events_bg;
            d0=(uint8_t)(d0+d0);
            if(d0&0x80u)a1+=2u;
            int armed=(*RAM(m,a1)&0x80u)!=0,moving=s3k_be16(o+O_YVEL)!=0;           /* TONGARA-EXTRAS: 68000 time: for the costs */
            cpu_time(4,d0&0x80u?8:10);                                              /* TONGARA-EXTRAS: 68000 time: add.b, bpl.s */
            if(d0&0x80u)cpu_time(8);                                                /* TONGARA-EXTRAS: 68000 time: addq.w */
            cpu_time(8,armed?12:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
            if(armed)cpu_time(12,moving?8:10);                                      /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
            if(armed&&moving)cpu_time(12,8,(gw(m,MHO_Level_frame_counter)&3u)?10:12);/* TONGARA-EXTRAS: 68000 time: move.w, andi.w, bne.w */
            if(armed&&moving&&!(gw(m,MHO_Level_frame_counter)&3u))cpu_time(16,10);  /* TONGARA-EXTRAS: 68000 time: subq.w, bra.w */
            if(!(*RAM(m,a1)&0x80u))solid=0;                                     /* bpl.w loc_456EE */
            else if(s3k_be16(o+O_YVEL)==0)ride=1;                               /* beq.s loc_45660 */
            else{
                if((gw(m,MHO_Level_frame_counter)&3u)==0)s3k_put16(o+O_YVEL,(uint16_t)(s3k_be16(o+O_YVEL)-1u));
                solid=0;
            }
        }
        if(ride)cpu_time(16,(o[O_STATUS]&(1u<<3))?12:10);                           /* TONGARA-EXTRAS: 68000 time: btst, beq.w */
        if(ride && (o[O_STATUS]&(1u<<3))){                                      /* loc_45660: btst #p1_standing_bit */
            uint8_t *p=RAM(m,MHO_Player_1);
            uint16_t d=(uint16_t)(s3k_be16(p+O_X)-s3k_be16(o+O_X)+0xcu);
            int in_reach=d<0x18u,ready=in_reach&&!p[0x2e]&&p[O_ROUTINE]<4u;         /* TONGARA-EXTRAS: 68000 time: for the costs */
            cpu_time(8,12,12,8,8,in_reach?8:10);                                    /* TONGARA-EXTRAS: 68000 time: lea, move.w, sub.w, addi.w, cmpi.w, bhs.s */
            if(in_reach)cpu_time(12,p[0x2e]?10:12);                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
            if(in_reach&&!p[0x2e])cpu_time(16,p[O_ROUTINE]>=4u?10:12);              /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
            if(ready)cpu_time(12,gw(m,MHO_Debug_placement_mode)?10:12);             /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
            if(ready&&!gw(m,MHO_Debug_placement_mode))cpu_time(20);                 /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
            if(d<0x18u && !p[0x2e] && p[O_ROUTINE]<4u && !gw(m,MHO_Debug_placement_mode)){
                int created;TRY(spawn_beam(m,a0,&created));
                cpu_time(created?8:10);                                             /* TONGARA-EXTRAS: 68000 time: bne.s */
                if(created)cpu_time(12,20,12,20,20,16,16,16,16,16,16,20,16,4,20);   /* TONGARA-EXTRAS: 68000 time: move.w to jsr Play_SFX */
                if(created){
                    o=RAM(m,a0);
                    s3k_put16(p+O_XVEL,0);s3k_put16(p+0x1c,0);s3k_put16(p+O_YVEL,0xffffu);
                    p[0x3d]=0;p[0x2e]=1;p[O_ANIM]=5;
                    set_code(m,a0,MHO_loc_456F4);
                    s3k_put16(o+0x38,0xff00u);
                    TRY(sfx(m,SFX_CHARGING,bus,user));
                }
            }
        }
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return sprite_onscreen_test(m,a0);                                          /* loc_456EE */
}
static S3kResult teleporter_456f4(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user){  /* loc_456F4: lift the player while the beam grows */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_45856 */
    TRY(sub_45856(m,a0,bus,user));
    uint8_t *o=RAM(m,a0);
    uint32_t a1=MHO_Player_1,a2=sx(s3k_be16(o+0x3c));
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, movea.w */
    int phase;TRY(beam_pull(m,a0,a1,a2,&phase));
    uint8_t *p=RAM(m,a1);
    int hpz=*RAM(m,MHO_Current_zone)==ZONE_HPZ;                                     /* TONGARA-EXTRAS: 68000 time: for the costs */
    if(phase==1)cpu_time(20,12,16,hpz?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_45744: move.l, move.b, cmpi.b, beq.s */
    if(phase==1&&!hpz)cpu_time(8);                                                  /* TONGARA-EXTRAS: 68000 time: andi.w */
    if(phase==1)cpu_time(12,16,4,12,12,16,hpz?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_4575A: move.b, move.b, moveq, move.b, move.b, cmpi.b, bne.s */
    if(phase==1&&hpz)cpu_time(16,10);                                               /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
    if(phase==1&&!hpz)cpu_time(16,8,12,12);                                         /* TONGARA-EXTRAS: 68000 time: loc_4577E: move.w, move.w, move.w, move.w */
    if(phase==1)cpu_time(16,4,20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_45790: clr.b, moveq, jsr Play_SFX */
    if(phase==2)cpu_time(20,20,16,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_457A2: bclr, bset, move.b, st */
    if(phase==1){                                                               /* loc_45744 */
        set_code(m,a0,MHO_loc_457BE);
        uint16_t d0=o[O_SUBTYPE];
        if(*RAM(m,MHO_Current_zone)!=ZONE_HPZ)d0&=0x3fu;
        o[0x2d]=(uint8_t)d0;
        p[0x2e]=3;p[O_ANIM]=0;p[O_FRAME]=0;
        if(*RAM(m,MHO_Current_zone)==ZONE_HPZ)pw(m,MHO_Camera_min_X_pos,0xaa0u);
        else{
            pw(m,MHO_Camera_min_Y_pos,0xff00u);
            pw(m,MHO_Camera_max_Y_pos,0x1000u);pw(m,MHO_Camera_target_max_Y_pos,0x1000u);
        }
        *RAM(m,MHO_Events_bg+5u)=0;                                             /* loc_45790 */
        TRY(sfx(m,SFX_TRANSPORTER,bus,user));
        cpu_time(16,10);                                                            /* TONGARA-EXTRAS: 68000 time: st, bra.s */
        *RAM(m,MHO_Scroll_lock)=0xffu;
    }else if(phase==2){                                                         /* loc_457A2 */
        p[O_STATUS]&=(uint8_t)~(1u<<3);p[O_STATUS]|=(1u<<2);
        p[O_ANIM]=2;*RAM(m,MHO_Events_bg+4u)=0xffu;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_457B8: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);                                               /* loc_457B8 */
}
static S3kResult teleporter_4581c(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user){   /* loc_4581C: ride up/down with Gradual_SwingOffset */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_45856 */
    TRY(sub_45856(m,a0,bus,user));
    uint8_t *o=RAM(m,a0);uint8_t *p=RAM(m,MHO_Player_1);
    cpu_time(8,12,12,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.l, jsr Gradual_SwingOffset */
    uint16_t d0=s3k_knux_zb_gradual_swing_offset(m,a0,0x20000u,0x800u);
    d0=(uint16_t)(d0+s3k_be16(o+0x3e));
    s3k_put16(p+O_Y,d0);
    cpu_time(12,12,16,(s3k_be32(o+0x2e)&0x80000000u)?10:8);                         /* TONGARA-EXTRAS: 68000 time: add.w, move.w, tst.l, bmi.s */
    if(!(s3k_be32(o+0x2e)&0x80000000u))cpu_time(16,16,16,20);                       /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, clr.b, move.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_45854: rts */
    if(s3k_be32(o+0x2e)&0x80000000u)return S3K_OK;                              /* bmi.s locret_45854 */
    p[0x2e]=0;p[O_ANIM]=0;*RAM(m,MHO_Events_bg+4u)=0;
    set_code(m,a0,MHO_loc_455CC);
    return S3K_OK;
}
static S3kResult teleporter_457be(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user){   /* loc_457BE */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_45856 */
    TRY(sub_45856(m,a0,bus,user));
    uint8_t *o=RAM(m,a0);uint8_t *p=RAM(m,MHO_Player_1);
    cpu_time(8,12,o[0x2d]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: lea, tst.b, bne.s */
    if(!o[0x2d])cpu_time(16,16,20,20,24,24,16,16,12,16,20,16);                      /* TONGARA-EXTRAS: 68000 time: move.b to rts */
    else cpu_time(20,16,o[0x2d]==1?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_45804: subi.w, subq.b, beq.s */
    if(o[0x2d]>1)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: subi.w */
    if(o[0x2d])cpu_time(12);                                                        /* TONGARA-EXTRAS: 68000 time: loc_45816: jmp Draw_Sprite */
    if(o[0x2d]==0){
        p[0x2e]=1;p[O_ANIM]=2;p[O_STATUS]|=(1u<<2);
        s3k_put16(o+0x3e,s3k_be16(p+O_Y));
        s3k_put32(o+0x2e,0);s3k_put32(o+0x32,0);o[0x36]=0;
        *RAM(m,MHO_Scroll_lock)=0;
        RAM(m,sx(s3k_be16(o+0x3c)))[O_ROUTINE]=0xffu;
        set_code(m,a0,MHO_loc_4581C);
        return S3K_OK;
    }
    s3k_put16(p+O_Y,(uint16_t)(s3k_be16(p+O_Y)-0x10u));                         /* loc_45804 */
    o[0x2d]=(uint8_t)(o[0x2d]-1u);
    if(o[0x2d]!=0)pw(m,MHO_Camera_Y_pos,(uint16_t)(gw(m,MHO_Camera_Y_pos)-0x10u));
    return s3k_draw_sprite(m,a0);                                               /* loc_45816 */
}
/* loc_45A72: SSZ ending teleporter waiting for the boss, spawns Obj_SSZEndBoss and the boss-explosion child */
static S3kResult teleporter_45a72(S3kMemory *m,uint32_t a0){
    uint8_t *o=RAM(m,a0);
    cpu_time(12,s3k_be16(o+0x32)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_45A72: tst.w, beq.s */
    if(s3k_be16(o+0x32)){
        uint16_t t=(uint16_t)(s3k_be16(o+0x32)-1u);s3k_put16(o+0x32,t);
        cpu_time(16,t?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite or Delete_Current_Sprite */
        if(t)return s3k_draw_sprite(m,a0);                                      /* bne.s loc_45AD0 */
        return s3k_delete_sprite(m,a0);
    }
    cpu_time(12,s3k_be16(o+O_TIMER)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_45A84: tst.w, bne.s */
    if(s3k_be16(o+O_TIMER)==0){                                                 /* loc_45A84 */
        cpu_time(12,12,gw(m,MHO_Camera_Y_pos)!=gw(m,MHO_Camera_max_Y_pos)?10:8);    /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bne.s */
        if(gw(m,MHO_Camera_Y_pos)!=gw(m,MHO_Camera_max_Y_pos))cpu_time(12);         /* TONGARA-EXTRAS: 68000 time: loc_45AD0: jmp Draw_Sprite */
        if(gw(m,MHO_Camera_Y_pos)!=gw(m,MHO_Camera_max_Y_pos))return s3k_draw_sprite(m,a0);
        uint32_t a1;uint16_t counter;int found;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        TRY(s3k_allocate_object(m,&a1,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20,12,12,16);                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, st */
        cpu_time(10,12);                                                            /* TONGARA-EXTRAS: 68000 time: loc_45AAE: bra.s, jmp Draw_Sprite */
        if(found){
            set_code(m,a1,MHO_Obj_SSZEndBoss);
            pw(m,MHO__unkFAA4,(uint16_t)a1);
            s3k_put16(o+0x30,(uint16_t)a1);
            o[O_TIMER]=0xffu;                                                   /* st $2E(a0) */
        }
        return s3k_draw_sprite(m,a0);
    }
    uint8_t *b=RAM(m,sx(s3k_be16(o+0x30)));                                     /* loc_45AB0 */
    cpu_time(12,12,12,s3k_be16(b+O_X)>s3k_be16(o+O_X)?10:8);                        /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, cmp.w, bhi.s */
    if(s3k_be16(b+O_X)>s3k_be16(o+O_X))cpu_time(12);                                /* TONGARA-EXTRAS: 68000 time: loc_45AD0: jmp Draw_Sprite */
    if(s3k_be16(b+O_X)>s3k_be16(o+O_X))return s3k_draw_sprite(m,a0);            /* bhi.s loc_45AD0 */
    s3k_put16(o+0x32,0x20u);
    cpu_time(16,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, lea, jsr CreateChild1_Normal */
    unsigned created;uint32_t t=MHO_Child6_CreateBossExplosion;
    TRY(s3k_create_child1_normal(m,a0,&t,&created));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_45AD0: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
static S3kResult teleporter_45ad6(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user){  /* loc_45AD6 */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_45866 */
    TRY(sub_45866(m,a0));
    cpu_time(12,RAM(m,a0)[O_ROUTINE]?8:10);                                         /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(RAM(m,a0)[O_ROUTINE]){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        int created;TRY(spawn_beam(m,a0,&created));
        cpu_time(created?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(created)cpu_time(12,20,12,20,20,20,16,4,20);                             /* TONGARA-EXTRAS: 68000 time: move.w to jsr Play_SFX */
        if(created){
            set_code(m,a0,MHO_loc_45B1C);
            s3k_put16(RAM(m,a0)+0x38,0xff00u);
            TRY(sfx(m,SFX_CHARGING,bus,user));
        }
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_45B16: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);                                               /* loc_45B16 */
}
static S3kResult teleporter_45b1c(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user){  /* loc_45B1C */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_45866 */
    TRY(sub_45866(m,a0));
    uint8_t *o=RAM(m,a0);
    uint32_t a1=sx(gw(m,MHO__unkFAA4)),a2=sx(s3k_be16(o+0x3c));
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: movea.w, movea.w */
    int phase;TRY(beam_pull(m,a0,a1,a2,&phase));
    if(phase==1)cpu_time(20,4,20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_45B6C: clr.l, moveq, jsr Play_SFX */
    if(phase==2)cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_45B7E: bset */
    if(phase==1){                                                               /* loc_45B6C */
        s3k_put32(RAM(m,a1),0);
        TRY(sfx(m,SFX_TRANSPORTER,bus,user));
        cpu_time(20,10);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, bra.s */
        set_code(m,a0,MHO_loc_45B8A);
    }else if(phase==2)*RAM(m,MHO__unkFAB8)|=0x80u;                              /* loc_45B7E */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_45B84: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);                                               /* loc_45B84 */
}
static S3kResult teleporter_45b8a(S3kMemory *m,uint32_t a0){                    /* loc_45B8A */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_45866 */
    TRY(sub_45866(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
static S3kResult teleporter_45b94(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user){  /* loc_45B94: HPZ exit controller */
    uint8_t *o=RAM(m,a0);
    cpu_time(16,gw(m,MHO_Player_mode)==3u?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_45B94: cmpi.w, bne.s */
    if(gw(m,MHO_Player_mode)==3u){
        cpu_time(16,gw(m,MHO_Camera_Y_pos)>=0x240u?10:8);                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(gw(m,MHO_Camera_Y_pos)<0x240u)cpu_time(16,s3k_be16(RAM(m,MHO_Player_1)+O_X)<0xb00u?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(gw(m,MHO_Camera_Y_pos)>=0x240u||s3k_be16(RAM(m,MHO_Player_1)+O_X)<0xb00u)cpu_time(16);/* TONGARA-EXTRAS: 68000 time: locret_45BF2: rts */
        if(gw(m,MHO_Camera_Y_pos)>=0x240u)return S3K_OK;
        if(s3k_be16(RAM(m,MHO_Player_1)+O_X)<0xb00u)return S3K_OK;
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_Music */
        TRY(s3k_play_music(m,CMD_FADEOUT,bus,user));
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: st, jsr SaveGame */
        *RAM(m,MHO_SRAM_mask_interrupts_flag)=0xffu;
        TRY(s3k_save_game(m));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp StartNewLevel */
        return s3k_start_new_level(m,0xa01u);
    }
    uint32_t a1=sx(s3k_be16(o+O_TIMER));                                        /* loc_45BC8 */
    cpu_time(12,16,s3k_be16(RAM(m,a1)+O_X)>=0x1000u?10:8);                          /* TONGARA-EXTRAS: 68000 time: loc_45BC8: movea.w, cmpi.w, bhs.s */
    if(s3k_be16(RAM(m,a1)+O_X)<0x1000u)cpu_time(12);                                /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    else cpu_time(24,16,20,20,16);                                                  /* TONGARA-EXTRAS: 68000 time: loc_45BDA: move.l, st, move.l, move.l, rts */
    if(s3k_be16(RAM(m,a1)+O_X)<0x1000u)return s3k_delete_sprite(m,a0);
    s3k_put32(RAM(m,MHO_Normal_palette_line_4+2u),0x040c0408u);                 /* loc_45BDA */
    *RAM(m,MHO_Palette_cycle_counters)=0xffu;
    set_code(m,a1,MHO_loc_45AD6);
    set_code(m,a0,0x45bf4u);
    return S3K_OK;
}
/* sub_45C8E: one player's scripted walk to the teleporter pad (a4 = state byte, a5 = other player's state byte) */
static S3kResult sub_45c8e(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t a2,uint32_t a3,uint32_t a4,uint32_t a5,uint16_t d6,S3kZ80Bus bus,void *user){
    uint8_t *o=RAM(m,a0);uint8_t *p=RAM(m,a1);
    uint8_t d0=*RAM(m,a4);
    cpu_time(8,(d0&0x80u)?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: sub_45C8E: move.b, bmi.w */
    if(d0&0x80u)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_45DAC: rts */
    if(d0&0x80u)return S3K_OK;                                                  /* bmi.w locret_45DAC */
    cpu_time(d0?10:8);                                                              /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(d0)cpu_time(4,d0!=1?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_45CC0: subq.b, bne.s */
    if(d0>1)cpu_time(4,d0!=2?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_45CE4: subq.b, bne.s */
    if(d0>2)cpu_time(4,d0!=3?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_45D0C: subq.b, bne.s */
    if(d0>3)cpu_time(4,d0!=4?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_45D2E: subq.b, bne.s */
    if(d0==0){
        uint16_t t=0x1628u;if(d6)t=(uint16_t)(t+0x10u);
        cpu_time(8,4,d6?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, beq.s */
        if(d6)cpu_time(8);                                                          /* TONGARA-EXTRAS: 68000 time: addi.w */
        cpu_time(12,t<s3k_be16(p+O_X)?10:12);                                       /* TONGARA-EXTRAS: 68000 time: loc_45CA2: cmp.w, blo.w */
        if(t<s3k_be16(p+O_X))cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_45DAC: rts */
        else cpu_time(12,16,16,12,12,12,10,16);                                     /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, clr.w, clr.w, st, addq.b, bra.w, rts */
        if(t<s3k_be16(p+O_X))return S3K_OK;                                     /* blo.w */
        s3k_put16(p+O_X,t);s3k_put16(p+O_XVEL,0);s3k_put16(p+0x1c,0);
        pw(m,a2,0);*RAM(m,a3)=0xffu;(*RAM(m,a4))++;
        return S3K_OK;
    }
    if(d0==1){
        cpu_time(16,(p[O_STATUS]&2u)?10:12);                                        /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
        if(p[O_STATUS]&2u)cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_45DAC: rts */
        else cpu_time(16,4,d6?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.b, tst.w, beq.s */
        if(!(p[O_STATUS]&2u)&&d6)cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: move.b */
        if(!(p[O_STATUS]&2u))cpu_time(12,10,16);                                    /* TONGARA-EXTRAS: 68000 time: loc_45CDE: addq.b, bra.w, rts */
        if(p[O_STATUS]&2u)return S3K_OK;
        *RAM(m,a4+2u)=0xa0u;if(d6)*RAM(m,a4+2u)=0xdcu;
        (*RAM(m,a4))++;return S3K_OK;
    }
    if(d0==2){
        cpu_time(12,gw(m,MHO_Player_mode)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if(!gw(m,MHO_Player_mode))cpu_time(12,*RAM(m,a5+2u)?12:10);                 /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
        if(gw(m,MHO_Player_mode)==0u && !*RAM(m,a5+2u))cpu_time(16);                /* TONGARA-EXTRAS: 68000 time: locret_45DAC: rts */
        else cpu_time(16,16,16,12,10,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_45CF6: move.w, move.b, st, addq.b, bra.w, rts */
        if(gw(m,MHO_Player_mode)==0u && !*RAM(m,a5+2u))return S3K_OK;          /* tst.w Player_mode / bne / tst.b 2(a5) / beq */
        s3k_put16(o+O_SUBTYPE,(uint16_t)((1u<<8)|60u));
        o[O_ROUTINE]=0x48;*RAM(m,MHO_Scroll_lock)=0xffu;(*RAM(m,a4))++;
        return S3K_OK;
    }
    if(d0==3){
        cpu_time(12,s3k_be16(o+O_SUBTYPE)?10:12);                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
        if(s3k_be16(o+O_SUBTYPE))cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_45DAC: rts */
        if(s3k_be16(o+O_SUBTYPE))return S3K_OK;
        uint8_t *c=RAM(m,a4+2u);*c=(uint8_t)(*c-1u);
        cpu_time(16,*c?10:12);                                                      /* TONGARA-EXTRAS: 68000 time: subq.b, bne.w */
        if(*c)cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: locret_45DAC: rts */
        else cpu_time(16,12,12,10,16);                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.b, bra.s, rts */
        if(*c)return S3K_OK;
        s3k_put16(p+O_XVEL,0xff00u);pw(m,a2,0x2424u);(*RAM(m,a4))++;
        return S3K_OK;
    }
    if(d0==4){
        uint16_t t=0x15c0u;
        cpu_time(8,12,t<s3k_be16(p+O_X)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.s */
        if(t<s3k_be16(p+O_X))cpu_time(12,10,16);                                    /* TONGARA-EXTRAS: 68000 time: loc_45D84: move.w, bra.s, rts */
        if(t<s3k_be16(p+O_X)){pw(m,a2,0x2404u);return S3K_OK;}                  /* blo.s loc_45D84 */
        cpu_time(12,20,16,16,16,16,16,12,4,20);                                     /* TONGARA-EXTRAS: 68000 time: move.w to jsr Play_SFX */
        s3k_put16(p+O_X,t);s3k_put16(p+O_Y,(uint16_t)(s3k_be16(p+O_Y)-0x80u));
        s3k_put16(p+O_XVEL,0);s3k_put16(p+0x1c,0);
        p[0x2e]=3;p[O_ANIM]=0;p[O_FRAME]=0;pw(m,a2,0);
        TRY(sfx(m,SFX_TRANSPORTER,bus,user));
        cpu_time(4,d6?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if(d6)cpu_time(12,16);                                                      /* TONGARA-EXTRAS: 68000 time: st, rts */
        else cpu_time(16,12,gw(m,MHO_Player_mode)?10:8);                            /* TONGARA-EXTRAS: 68000 time: loc_45D6E: move.b, tst.w, bne.s */
        if(!d6&&!gw(m,MHO_Player_mode))cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: move.b */
        if(!d6)cpu_time(12,10,16);                                                  /* TONGARA-EXTRAS: 68000 time: loc_45D80: addq.b, bra.s, rts */
        if(d6){*RAM(m,a4)=0xffu;return S3K_OK;}
        *RAM(m,a4+2u)=60;
        if(gw(m,MHO_Player_mode)==0u)*RAM(m,a4+2u)=2*60;
        (*RAM(m,a4))++;return S3K_OK;
    }
    {                                                                           /* loc_45D8A */
        uint8_t *c=RAM(m,a4+2u);*c=(uint8_t)(*c-1u);
        cpu_time(16,*c?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: loc_45D8A: subq.b, bne.s */
        if(*c)cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: locret_45DAC: rts */
        if(*c)return S3K_OK;
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_Music */
        TRY(s3k_play_music(m,CMD_FADEOUT,bus,user));
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: st, jsr SaveGame */
        *RAM(m,MHO_SRAM_mask_interrupts_flag)=0xffu;
        TRY(s3k_save_game(m));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp StartNewLevel */
        return s3k_start_new_level(m,0xa00u);
    }
}
static S3kResult teleporter_45bf4(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user){  /* loc_45BF4: Knuckles/Sonic walk-in cutscene at the pad */
    uint8_t *o=RAM(m,a0);
    uint16_t d0=0x1600u;
    cpu_time(8,12,d0<gw(m,MHO_Camera_X_pos)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: loc_45BF4: move.w, cmp.w, blo.s */
    if(!(d0<gw(m,MHO_Camera_X_pos)))cpu_time(12,d0==gw(m,MHO_Camera_max_X_pos)?10:8);/* TONGARA-EXTRAS: 68000 time: cmp.w, beq.s */
    if(!(d0<gw(m,MHO_Camera_X_pos))&&d0!=gw(m,MHO_Camera_max_X_pos))cpu_time(12,16);/* TONGARA-EXTRAS: 68000 time: move.w, clr.w */
    if(!(d0<gw(m,MHO_Camera_X_pos))){                                           /* blo.s loc_45C0C */
        if(d0!=gw(m,MHO_Camera_max_X_pos)){pw(m,MHO_Camera_max_X_pos,d0);pw(m,MHO_Camera_min_Y_pos,0);}
    }
    cpu_time(8,8,8,8,8,4,18);                                                       /* TONGARA-EXTRAS: 68000 time: loc_45C0C: lea, lea, lea, lea, lea, moveq, bsr.s sub_45C8E */
    TRY(sub_45c8e(m,a0,MHO_Player_1,MHO_Ctrl_1_logical,MHO_Ctrl_1_locked,a0+0x30u,a0+0x31u,0,bus,user));
    o=RAM(m,a0);
    cpu_time(12,gw(m,MHO_Player_mode)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(gw(m,MHO_Player_mode)==0u)cpu_time(8,8,8,8,8,4,18);                          /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, lea, lea, moveq, bsr.s sub_45C8E */
    if(gw(m,MHO_Player_mode)==0u)
        TRY(sub_45c8e(m,a0,MHO_Player_2,MHO_Ctrl_2_logical,MHO_Ctrl_2_locked,a0+0x31u,a0+0x30u,1,bus,user));
    o=RAM(m,a0);
    uint8_t st=o[O_SUBTYPE];                                                    /* loc_45C42 */
    cpu_time(12,st?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: loc_45C42: move.b, beq.s */
    if(st)cpu_time(4,st!=1?10:8,16,o[0x2d]!=1?10:8);                                /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s; subq.b, bne.s */
    if(st==1&&o[0x2d]==1)cpu_time(20,16,10);                                        /* TONGARA-EXTRAS: 68000 time: bset, move.w, bra.s */
    if(st>1&&o[0x2d]==1)cpu_time(12,16,16);                                         /* TONGARA-EXTRAS: 68000 time: movea.w, st, clr.w */
    if(st){
        st--;
        if(st==0){
            o[0x2d]=(uint8_t)(o[0x2d]-1u);
            if(o[0x2d]==0){
                *RAM(m,MHO__unkFAB8)|=0x40u;
                s3k_put16(o+O_SUBTYPE,(uint16_t)((2u<<8)|60u));
            }
        }else{
            o[0x2d]=(uint8_t)(o[0x2d]-1u);
            if(o[0x2d]==0){
                RAM(m,sx(s3k_be16(o+O_TIMER)))[O_ROUTINE]=0xffu;
                s3k_put16(o+O_SUBTYPE,0);
            }
        }
    }
    cpu_time(12,o[O_ROUTINE]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_45C72: tst.b, beq.s */
    if(o[O_ROUTINE])cpu_time(16,16,(o[O_ROUTINE]&1u)?8:10);                         /* TONGARA-EXTRAS: 68000 time: subq.w, btst, beq.s */
    if(o[O_ROUTINE]&1u)cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: subq.w */
    if(o[O_ROUTINE])cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_45C88: subq.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_45C8C: rts */
    if(o[O_ROUTINE]){                                                           /* loc_45C72 */
        pw(m,MHO_Camera_X_pos,(uint16_t)(gw(m,MHO_Camera_X_pos)-1u));
        if(o[O_ROUTINE]&1u)pw(m,MHO_Camera_Y_pos,(uint16_t)(gw(m,MHO_Camera_Y_pos)-1u));
        o[O_ROUTINE]=(uint8_t)(o[O_ROUTINE]-1u);
    }
    return S3K_OK;
}

/* ---- dispatcher ----------------------------------------------------------- */
S3kResult s3k_mhz_me_hpz_call(S3kMemory *m,uint32_t code,uint32_t a0,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=1;
    switch(code){
    case MHO_Obj_HPZMasterEmerald:return master_emerald_init(m,a0);
    case MHO_loc_90700:return master_emerald_run(m,a0);
    case MHO_loc_90734:return master_emerald_child_init(m,a0);
    case MHO_loc_90744:return master_emerald_child(m,a0);
    case MHO_Obj_HPZSuperEmerald:return super_emerald_init(m,a0);
    case MHO_loc_908DE:return super_emerald_solid(m,a0,bus,user);
    case MHO_loc_90880:return super_emerald_880(m,a0,bus,user);
    case MHO_loc_9089E:return super_emerald_89e(m,a0,bus,user);
    case MHO_loc_90926:return super_emerald_926(m,a0,bus,user);
    case MHO_Obj_HPZSSEntryControl:return ss_entry_control_init(m,a0);
    case MHO_loc_90A72:return ss_entry_control_90a72(m,a0);
    case MHO_loc_90A94:return ss_entry_control_90a94(m,a0);
    case MHO_loc_90B22:return ss_entry_control_90b22(m,a0);
    case MHO_loc_90BD2:return ss_entry_control_90bd2(m,a0);
    case MHO_loc_90C2A:return ss_entry_control_90c2a(m,a0);
    case MHO_loc_90C34:return ss_entry_control_90c34(m,a0,bus,user);
    case MHO_loc_90CA2:return fall_init(m,a0);
    case MHO_loc_90CF4:return fall_fall(m,a0,bus,user);
    case MHO_loc_90D30:return fall_90d30(m,a0);
    case MHO_loc_90D52:return fall_90d52(m,a0);
    case MHO_loc_90D78:return sparkle_parent_init(m,a0,bus,user);
    case MHO_loc_90DA2:return sparkle_parent_move(m,a0);
    case MHO_loc_90DDC:return sparkle_parent_90ddc(m,a0,bus,user);
    case MHO_loc_90DFC:return sparkle_init(m,a0);
    case MHO_loc_90E1C:return sparkle_90e1c(m,a0);
    case MHO_loc_90E4E:return sparkle_90e4e(m,a0);
    case MHO_loc_90E72:return sparkle_90e72(m,a0);
    case MHO_loc_90E86:return sparkle_90e86(m,a0);
    case MHO_Obj_SSZHPZTeleporter:return teleporter_init(m,a0,bus,user);
    case MHO_loc_455CC:return teleporter_main(m,a0,bus,user);
    case MHO_loc_456F4:return teleporter_456f4(m,a0,bus,user);
    case MHO_loc_457BE:return teleporter_457be(m,a0,bus,user);
    case MHO_loc_4581C:return teleporter_4581c(m,a0,bus,user);
    case MHO_loc_45A72:return teleporter_45a72(m,a0);
    case MHO_loc_45AD6:return teleporter_45ad6(m,a0,bus,user);
    case MHO_loc_45B1C:return teleporter_45b1c(m,a0,bus,user);
    case MHO_loc_45B8A:return teleporter_45b8a(m,a0);
    case MHO_loc_45B94:return teleporter_45b94(m,a0,bus,user);
    case MHO_loc_45BF4:return teleporter_45bf4(m,a0,bus,user);
    default:*handled=0;return S3K_OK;
    }
}
