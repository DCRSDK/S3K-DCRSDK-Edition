/* Sonic & Knuckles intro cutscene (sonic3k.asm 130606-131100, CutsceneKnux_SKIntro .. loc_63A5x) and the helpers it needs:
   CutsceneKnux_SKIntro, loc_63466 (+ its 7 routines and 3 mapping/DPLC selectors), Obj_SkipIntro, the 8 animals (loc_63694,
   loc_63720, loc_63750 + sub_65E02), the bomb (loc_63790, loc_637EC, loc_63846, loc_638A2) with its fuse (loc_638DC,
   loc_638EC, loc_63916, loc_63946), the explosions (loc_6395C, loc_639B6) and the Egg Robo intro badnik (loc_639C8,
   loc_63A16, loc_63A46, sub_91988) with its parts (loc_916A8 .. loc_917B4, sub_91930).
   Local ports of leaf routines without a native counterpart: Set_Raw_Animation, Animate_RawCheckResult,
   Knuckles_Load_PLC_6618A, MoveSprite_LightGravity, CreateChild10_NormalAdjusted, Child_DrawTouch_Sprite. */
#include "s3k_mhz_mo.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
#define PA(w) (0xffff0000u|(uint16_t)(w))
#define SFX_MISSILEEXPLODE 0x4eu   /* sfx_MissileExplode */
#define SFX_MISSILETHROW 0x51u     /* sfx_MissileThrow */
#define SFX_FLOORTHUMP 0x5du       /* sfx_FloorThump */
#define SFX_LASER 0x5eu            /* sfx_Laser */
#define SFX_EXPLODE 0xb4u          /* sfx_Explode */
#define MUS_ENDBOSS 0x19u          /* mus_EndBoss */
#define CMD_FADEOUT 0xe1u          /* cmd_FadeOut */
#define TILES_PLAYER_2 0x6a0u      /* ArtTile_Player_2 */
#define TILES_KNUX_INTRO_BOMB 0x52eu
#define TILES_EGGROBO_BADNIK 0x500u
#define CHARACTER_ID 56u           /* character_id */
typedef struct{S3kZ80Bus bus;void *user;} Host;
static uint16_t gw(S3kMemory *m,uint32_t a){return s3k_be16(RAM(m,a));}
static void pw(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
static uint32_t gl(S3kMemory *m,uint32_t a){return s3k_be32(RAM(m,a));}
static void pl(S3kMemory *m,uint32_t a,uint32_t v){s3k_put32(RAM(m,a),v);}
static uint8_t gb(S3kMemory *m,uint32_t a){return *RAM(m,a);}
static void pb(S3kMemory *m,uint32_t a,uint8_t v){*RAM(m,a)=v;}
static S3kResult run(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter);

/* ---- ROM readers ---------------------------------------------------------------------------------------------- */
static S3kResult rom8(S3kMemory *m,uint32_t a,uint8_t *v){return s3k_read8(m,a,v);}
static S3kResult rom16(S3kMemory *m,uint32_t a,uint16_t *v){uint8_t b[2];TRY(rom8(m,a,b));TRY(rom8(m,a+1u,b+1));*v=s3k_be16(b);return S3K_OK;}
static S3kResult rom32(S3kMemory *m,uint32_t a,uint32_t *v){uint16_t h,l;TRY(rom16(m,a,&h));TRY(rom16(m,a+2u,&l));*v=((uint32_t)h<<16)|l;return S3K_OK;}

/* ---- leaf routines that have no native counterpart ---------------------------------------------------------- */
static void set_raw_animation(S3kMemory *m,uint32_t a0,uint32_t table){pl(m,a0+48,table);pb(m,a0+35,0);pb(m,a0+36,0);}   /* Set_Raw_Animation */
static void move_sprite(S3kMemory *m,uint32_t a0,int two){
    S3kObject *o=(S3kObject*)RAM(m,a0);if(two)s3k_move_sprite2(o);else s3k_move_sprite(o);
}
static void move_sprite_light_gravity(S3kMemory *m,uint32_t a0){                                     /* MoveSprite_LightGravity */
    pl(m,a0+16,gl(m,a0+16)+(uint32_t)((int32_t)(int16_t)gw(m,a0+24)*256));
    int16_t old=(int16_t)gw(m,a0+26);pw(m,a0+26,(uint16_t)(old+0x20));
    pl(m,a0+20,gl(m,a0+20)+(uint32_t)((int32_t)old*256));
}
static uint32_t random_number(S3kMemory *m){                                                         /* Random_Number: d0.l */
    uint32_t seed=gl(m,MO_RNG_seed),d0=s3k_random_number(&seed);pl(m,MO_RNG_seed,seed);return d0;
}
static S3kResult floor_distance(S3kMemory *m,uint32_t a0,int16_t *d1){                              /* ObjCheckFloorDist */
    uint8_t angle;return s3k_object_floor_distance(m,a0,0,0,d1,&angle);
}
static S3kResult create_child6(S3kMemory *m,uint32_t a0,uint32_t table){                            /* CreateChild6_Simple */
    unsigned made;uint32_t t=table;return s3k_create_child6_simple(m,a0,&t,&made);
}
static S3kResult create_child1(S3kMemory *m,uint32_t a0,uint32_t table){                            /* CreateChild1_Normal */
    unsigned made;uint32_t t=table;return s3k_create_child1_normal(m,a0,&t,&made);
}
static S3kResult attributes(S3kMemory *m,uint32_t a0,uint32_t table,unsigned entry){                /* SetUp_ObjAttributes / 3 */
    uint32_t t=table;return s3k_set_up_obj_attributes(m,a0,&t,entry);
}
static S3kResult copy_palette(S3kMemory *m,uint32_t source,uint32_t destination,unsigned longs){    /* move.l (a1)+,(a2)+ / dbf */
    for(unsigned i=0;i<4u*longs;i++){uint8_t v;TRY(rom8(m,source+i,&v));pb(m,destination+i,v);}
    return S3K_OK;
}
static S3kResult sprite_check_delete(S3kMemory *m,uint32_t a0){return s3k_sprite_check_delete(m,a0,0,0,0);}   /* Sprite_CheckDelete */
static S3kResult sprite_check_delete_touch(S3kMemory *m,uint32_t a0){return s3k_sprite_check_delete(m,a0,0,1,0);}  /* Sprite_CheckDeleteTouch */
static S3kResult child_draw_touch_sprite(S3kMemory *m,uint32_t a0){                                  /* Child_DrawTouch_Sprite */
    if(gb(m,PA(gw(m,a0+70))+42)&0x80u)return s3k_go_delete_sprite(m,a0);
    TRY(s3k_add_sprite_to_collision_list(m,a0));return s3k_draw_sprite(m,a0);
}
/* CreateChild10_NormalAdjusted: like CreateChild1 per entry, but the x offset (and the child's x flip) follow the parent's x flip */
static S3kResult create_child10(S3kMemory *m,uint32_t a0,uint32_t table){
    uint16_t d6;TRY(rom16(m,table,&d6));table+=2u;uint16_t d2=0;
    do{
        uint32_t a1;uint16_t c;int found;TRY(s3k_allocate_object_after(m,a0,&a1,&c,&found));
        if(!found)return S3K_OK;                                                                     /* .end */
        uint32_t code;uint8_t dx,dy;
        pw(m,a1+70,(uint16_t)a0);pl(m,a1+12,gl(m,a0+12));pw(m,a1+10,gw(m,a0+10));
        TRY(rom32(m,table,&code));pl(m,a1,code);pb(m,a1+44,(uint8_t)d2);
        TRY(rom8(m,table+4u,&dx));TRY(rom8(m,table+5u,&dy));table+=6u;
        uint16_t d0=gw(m,a0+16);int8_t d1=(int8_t)dx;
        if(gb(m,a0+4)&1u){pb(m,a1+4,(uint8_t)(gb(m,a1+4)|1u));d1=(int8_t)-d1;}                      /* bset #0 / neg.b d1 */
        pb(m,a1+66,(uint8_t)d1);pw(m,a1+16,(uint16_t)(d0+(uint16_t)(int16_t)d1));
        pb(m,a1+67,dy);pw(m,a1+20,(uint16_t)(gw(m,a0+20)+(uint16_t)(int16_t)(int8_t)dy));
        d2=(uint16_t)(d2+2u);
    }while(d6--);                                                                                    /* dbf d6 */
    return S3K_OK;
}
/* Knuckles_Load_PLC_6618A: uploads Knuckles' DPLC for mapping_frame(a0) to ArtTile_Player_2, cached in $3A(a0) */
static S3kResult knuckles_load_plc_6618a(S3kMemory *m,uint32_t a0){
    uint8_t d0=gb(m,a0+34);if(d0==gb(m,a0+58))return S3K_OK;
    pb(m,a0+58,d0);uint16_t offset,count;
    TRY(rom16(m,MO_PLC_Knuckles+2u*d0,&offset));uint32_t entry=MO_PLC_Knuckles+(uint32_t)(int32_t)(int16_t)offset;
    TRY(rom16(m,entry,&count));entry+=2u;
    if((int16_t)(uint16_t)(count-1u)<0)return S3K_OK;
    uint16_t destination=(uint16_t)(TILES_PLAYER_2*32u);
    for(unsigned i=0;i<count;i++,entry+=2u){
        uint16_t descriptor;TRY(rom16(m,entry,&descriptor));int queued;
        uint16_t words=(uint16_t)(((descriptor>>8)&240u)+16u);
        TRY(s3k_dma_queue_add(m,MO_ArtUnc_Knux+32u*(descriptor&4095u),destination,words,&queued));
        destination=(uint16_t)(destination+2u*words);
    }
    return S3K_OK;
}
/* Animate_RawCheckResult (table = $30(a0)): *result is d2 (1 frame changed, 0 waiting, -1 command executed) */
static S3kResult animate_raw_check_result(Host *h,S3kMemory *m,uint32_t a0,uint16_t *count,int *result){
    uint32_t a1=gl(m,a0+48);
    uint8_t t=(uint8_t)(gb(m,a0+36)-1u);pb(m,a0+36,t);
    if(!(t&0x80u)){*result=0;return S3K_OK;}                                                         /* bpl.s loc_8453E */
    uint16_t d0=(uint16_t)(gb(m,a0+35)+1u);pb(m,a0+35,(uint8_t)d0);
    uint32_t a2=a1+1u+d0;uint8_t d1;TRY(rom8(m,a2,&d1));a2++;
    if(d1!=0xffu){
        uint8_t timer;TRY(rom8(m,a1,&timer));pb(m,a0+36,timer);pb(m,a0+34,d1);*result=1;return S3K_OK;
    }
    TRY(rom8(m,a2,&d1));a2++;d1=(uint8_t)-d1;                                                         /* loc_84542 */
    if(d1==8u){                                                                                      /* loc_8455E */
        uint8_t o;TRY(rom8(m,a2,&o));a1+=(uint32_t)(int32_t)(int8_t)o;pl(m,a0+48,a1);d1=4u;
    }
    if(d1==4u){                                                                                      /* loc_8456A */
        uint8_t f,tm;TRY(rom8(m,a1+1u,&f));TRY(rom8(m,a1,&tm));pb(m,a0+34,f);pb(m,a0+36,tm);
    }else if(d1==12u){                                                                               /* loc_84576 */
        pb(m,a0+36,0);uint32_t a=a0;TRY(run(h,m,gl(m,a0+52),&a,count));
    }else return S3K_UNMAPPED;
    pb(m,a0+35,0);*result=-1;return S3K_OK;
}
/* sub_65E02: random hop velocities for the animals */
static void sub_65e02(S3kMemory *m,uint32_t a0){
    uint32_t d0=random_number(m);
    d0=(d0&0xffff0000u)|(uint16_t)((d0&0x1ffu));
    d0=(d0&0xffff0000u)|(uint16_t)(d0+0x100u);
    d0=(d0&0xffff0000u)|(uint16_t)(0u-(uint16_t)d0);
    pw(m,a0+26,(uint16_t)d0);
    d0=(d0<<16)|(d0>>16);                                                                            /* swap d0 */
    uint16_t d1=0x100;int negate=0;
    if(gb(m,MO__unkFAB8)&4u)negate=1;                                                                /* bne.s loc_65E3E */
    else{
        pb(m,a0+4,(uint8_t)(gb(m,a0+4)&~1u));uint16_t d2=gw(m,a0+16);
        if(d2>=gw(m,a0+58)){                                                                         /* blo.s loc_65E46 */
            if(d2>gw(m,a0+60))negate=1;                                                              /* bhi.s loc_65E3E */
            else if((uint16_t)d0&0x8000u)negate=1;                                                   /* bpl.s loc_65E46 */
        }
    }
    if(negate){d1=(uint16_t)(0u-d1);pb(m,a0+4,(uint8_t)(gb(m,a0+4)|1u));}                           /* loc_65E3E */
    pw(m,a0+24,d1);                                                                                  /* loc_65E46 */
}
static void sub_91988(S3kMemory *m,uint32_t a0){pb(m,a0+34,(gb(m,MO_V_int_run_count+3u)&1u)?3u:1u);}   /* sub_91988 */
static void sub_91930(S3kMemory *m,uint32_t a0){                                                     /* sub_91930 */
    uint32_t a1=PA(gw(m,a0+70));uint16_t d0=gw(m,a1+16);int16_t d1=(int8_t)gb(m,a0+66);
    pb(m,a0+4,(uint8_t)(gb(m,a0+4)&~1u));
    if(gb(m,a1+4)&1u){d1=(int16_t)-d1;pb(m,a0+4,(uint8_t)(gb(m,a0+4)|1u));}
    pw(m,a0+16,(uint16_t)(d0+(uint16_t)d1));
    d0=gw(m,a1+50);if(!d0)d0=gw(m,a1+20);                                                            /* bne.s loc_91964 */
    d1=(int8_t)gb(m,a0+67);pb(m,a0+4,(uint8_t)(gb(m,a0+4)&~2u));
    if(gb(m,a1+4)&2u){d1=(int16_t)-d1;pb(m,a0+4,(uint8_t)(gb(m,a0+4)|2u));}
    pw(m,a0+20,(uint16_t)(d0+(uint16_t)d1));
}
static S3kResult sfx(S3kMemory *m,uint8_t sound,Host *h){return s3k_play_sfx(m,sound,h->bus,h->user);}

/* ---- CutsceneKnux_SKIntro / loc_63466 ------------------------------------------------------------------------ */
/* loc_6364E: starts the level at the first star post position and restarts it (Start pressed / Knuckles exits) */
static S3kResult loc_6364e(S3kMemory *m,uint32_t a0){
    pb(m,MO_Last_star_post_hit,1);pw(m,MO_Saved_X_pos,0x6f4);pw(m,MO_Saved_Y_pos,0x9ec);
    TRY(s3k_save_level_data(m));pl(m,MO_Saved_timer,0);
    pw(m,MO_Current_zone_and_act,0x700);pw(m,MO_Apparent_zone_and_act,0x700);pw(m,MO_Restart_level_flag,1);
    return s3k_go_delete_sprite(m,a0);
}
/* The seven routines of off_63486. *left=1: the object ended without drawing (SetUp_ObjAttributesSlotted found no slot). */
static S3kResult skintro_routine(Host *h,S3kMemory *m,uint32_t a0,uint16_t *count,int *left){
    uint8_t r=gb(m,a0+5);uint32_t a=a0;
    if(r>12u||(r&1u))return S3K_UNMAPPED;
    switch(r){
    case 0:{                                                                                          /* loc_634CA */
        uint32_t table=MO_ObjSlot_KnuxIntroLay;int allocated;TRY(s3k_set_up_obj_attributes_slotted(m,a0,&table,&allocated));
        if(!allocated){*left=1;return S3K_OK;}
        pw(m,a0+46,0xef);pb(m,MO_Player_1+46,0x83);pw(m,MO_Camera_X_pos,0x560);pw(m,MO_Camera_Y_pos,0x948);
        pb(m,MO_Scroll_lock,0xff);pl(m,MO_RNG_seed,gl(m,MO_V_int_run_count));pb(m,MO_Level_started_flag,0);
        uint32_t a1;uint16_t c;int found;TRY(s3k_allocate_object(m,&a1,&c,&found));
        if(found)pl(m,a1,MO_Obj_SkipIntro);
        TRY(create_child6(m,a0,MO_ChildObjDat_66656));
        return copy_palette(m,MO_Pal_SKIntroBomb,MO_Target_palette_line_2,8);}
    case 2:                                                                                           /* loc_63526 */
        if(!(gb(m,MO__unkFAB8)&1u)){
            uint16_t t=(uint16_t)(gw(m,a0+46)-1u);pw(m,a0+46,t);
            if(!t){
                uint32_t a1;uint16_t c;int found;TRY(s3k_allocate_object(m,&a1,&c,&found));
                if(found)pl(m,a1,MO_loc_63790);
            }
            return s3k_animate_raw_no_sst(m,&a,MO_byte_668C3,count,run,h);                           /* loc_63542 */
        }
        pb(m,a0+5,4);pb(m,a0+34,4);set_raw_animation(m,a0,MO_byte_668C7);return S3K_OK;                /* loc_6354C */
    case 4:{                                                                                          /* loc_63562 */
        if(!(gb(m,MO__unkFAB8)&2u)){int changed;return s3k_animate_raw_multi_delay(m,&a,0,1,count,run,h,&changed);}
        pb(m,a0+5,6);pw(m,a0+66,2);pb(m,a0+34,0x8d);pw(m,a0+24,(uint16_t)-0x100);pw(m,a0+26,(uint16_t)-0x100);   /* loc_63570 */
    }
    /* fall through */
    case 6:                                                                                           /* loc_6358E */
        if(!(gb(m,MO__unkFAB8)&4u)){
            pw(m,a0+26,(uint16_t)(gw(m,a0+26)+8u));move_sprite(m,a0,1);return S3K_OK;
        }
        pb(m,a0+5,8);pw(m,a0+66,4);pb(m,a0+34,3);pw(m,a0+20,(uint16_t)(gw(m,a0+20)-8u));pb(m,a0+30,0x13);   /* loc_635A2 */
        pw(m,a0+24,(uint16_t)-0x100);pw(m,a0+26,0);
    /* fall through */
    case 8:{                                                                                          /* loc_635C8 */
        move_sprite_light_gravity(m,a0);int16_t d1;TRY(floor_distance(m,a0,&d1));
        if(d1>=0)return S3K_OK;                                                                       /* bpl.w locret_6206C */
        pw(m,a0+20,(uint16_t)(gw(m,a0+20)+(uint16_t)d1));pb(m,a0+5,0xa);pl(m,a0+52,MO_loc_635FC);
        set_raw_animation(m,a0,MO_byte_668D0);return S3K_OK;}
    case 10:{int changed;return s3k_animate_raw_multi_delay(m,&a,0,1,count,run,h,&changed);}          /* loc_635F6 */
    case 12:{                                                                                         /* loc_63620 */
        uint16_t d0=(uint16_t)(gw(m,a0+24)+0xcu);if(!(d0>0x400u))pw(m,a0+24,d0);                      /* bhi.s loc_63632 */
        move_sprite(m,a0,1);int result;TRY(animate_raw_check_result(h,m,a0,count,&result));
        d0=(uint16_t)(gw(m,MO_Camera_X_pos)+0x180u);
        if(d0>=gw(m,a0+16))return S3K_OK;                                                             /* bhs.w locret_6206C */
        return loc_6364e(m,a0);}
    }
    return S3K_UNMAPPED;
}
static S3kResult skintro(Host *h,S3kMemory *m,uint32_t a0,uint16_t *count){                          /* loc_63466 */
    int left=0;TRY(skintro_routine(h,m,a0,count,&left));if(left)return S3K_OK;
    uint16_t d0=gw(m,a0+66);uint32_t table;
    switch(d0){
    case 0:pl(m,a0+12,MO_Map_KnuxIntroLay);table=MO_DPLCPtr_KnuxIntroLay;TRY(s3k_perform_dplc(m,a0,&table));break;           /* loc_6349A */
    case 2:pl(m,a0+12,MO_Map_Knuckles);TRY(knuckles_load_plc_6618a(m,a0));break;                       /* loc_634AC */
    case 4:pl(m,a0+12,MO_Map_HPZKnucklesGrab);table=MO_DPLCPtr_HPZKnucklesGrab;TRY(s3k_perform_dplc(m,a0,&table));break;   /* loc_634B8 */
    default:return S3K_UNMAPPED;
    }
    return s3k_draw_sprite(m,a0);
}
static S3kResult skintro_entry(Host *h,S3kMemory *m,uint32_t a0,uint16_t *count){                    /* CutsceneKnux_SKIntro */
    if(gb(m,MO_Player_1+CHARACTER_ID)!=2u)return s3k_delete_sprite(m,a0);                            /* CutsceneKnux_Delete */
    if(gb(m,MO_Last_star_post_hit))return s3k_delete_sprite(m,a0);
    if(!gw(m,MO_SK_alone_flag))return s3k_delete_sprite(m,a0);
    pl(m,a0,MO_loc_63466);return skintro(h,m,a0,count);
}
static S3kResult skip_intro(S3kMemory *m,uint32_t a0){                                               /* Obj_SkipIntro */
    if(gb(m,MO_Ctrl_1_pressed)&0x80u)return loc_6364e(m,a0);
    if(gb(m,MO_Ctrl_2_pressed)&0x80u)return loc_6364e(m,a0);
    return S3K_OK;
}

/* ---- animals ---------------------------------------------------------------------------------------------------- */
static S3kResult animal_init(S3kMemory *m,uint32_t a0){                                              /* loc_63694 */
    uint16_t d0=gb(m,a0+44);uint32_t d1=0;uint16_t x;
    TRY(rom16(m,MO_word_636F4+(uint16_t)d0,&x));pw(m,a0+16,x);pw(m,a0+20,0x9f4);
    if(!(d0<8u))d1=4;                                                                                 /* blo.s loc_636B0 */
    uint32_t range;TRY(rom32(m,MO_word_63704+d1,&range));pl(m,a0+58,range);
    uint32_t a1=MO_off_6370C;pb(m,a0+30,0xc);
    if(d0&2u){a1+=0xau;pb(m,a0+30,0xa);}
    uint32_t code,mappings;uint16_t art;
    TRY(rom32(m,a1,&code));TRY(rom32(m,a1+4u,&mappings));TRY(rom16(m,a1+8u,&art));
    pl(m,a0,code);pl(m,a0+12,mappings);pw(m,a0+10,art);pb(m,a0+4,(uint8_t)(gb(m,a0+4)|4u));
    pw(m,a0+8,0x200);pb(m,a0+7,0x10);pb(m,a0+6,0x10);return S3K_OK;
}
static S3kResult animal_hop(S3kMemory *m,uint32_t a0,int second){                                    /* loc_63720 / loc_63750 */
    if(!second){
        move_sprite(m,a0,0);pb(m,a0+34,1);
        if(!(gw(m,a0+26)&0x8000u)){
            pb(m,a0+34,0);int16_t d1;TRY(floor_distance(m,a0,&d1));
            if(d1<0){pw(m,a0+20,(uint16_t)(gw(m,a0+20)+(uint16_t)d1));sub_65e02(m,a0);}
        }
        return s3k_draw_sprite(m,a0);
    }
    move_sprite(m,a0,1);pw(m,a0+26,(uint16_t)(gw(m,a0+26)+0x18u));
    if(!(gw(m,a0+26)&0x8000u)){
        int16_t d1;TRY(floor_distance(m,a0,&d1));
        if(d1<0){pw(m,a0+20,(uint16_t)(gw(m,a0+20)+(uint16_t)d1));sub_65e02(m,a0);}
    }
    uint8_t t=(uint8_t)(gb(m,a0+36)-1u);pb(m,a0+36,t);                                               /* loc_63774 */
    if(t&0x80u){pb(m,a0+36,1);pb(m,a0+34,(uint8_t)((gb(m,a0+34)+1u)&1u));}
    return s3k_draw_sprite(m,a0);
}

/* ---- the bomb ----------------------------------------------------------------------------------------------------- */
static S3kResult bomb(Host *h,S3kMemory *m,uint32_t a0,uint32_t code){
    switch(code){
    case MO_loc_63790:                                                                                /* loc_63790 */
        TRY(attributes(m,a0,MO_ObjDat3_66486,1));pl(m,a0,MO_loc_637EC);pb(m,a0+30,0x10);
        pw(m,a0+16,(uint16_t)(gw(m,MO_Camera_X_pos)+0xa0u));pw(m,a0+20,(uint16_t)(gw(m,MO_Camera_Y_pos)-0x40u));
        TRY(sfx(m,SFX_MISSILETHROW,h));TRY(create_child1(m,a0,MO_ChildObjDat_6665C));
        TRY(s3k_load_plc_raw(m,MO_PLC_BossExplosion));
        return s3k_queue_kos_module(m,MO_ArtKosM_KnuxIntroBomb,(uint16_t)(TILES_KNUX_INTRO_BOMB*32u));
    case MO_loc_637EC:{                                                                               /* loc_637EC */
        move_sprite(m,a0,0);
        if(!(gb(m,a0+4)&0x80u))return s3k_draw_sprite(m,a0);                                          /* bpl.s loc_63840 */
        if(gw(m,a0+26)&0x8000u)return s3k_draw_sprite(m,a0);                                          /* bmi.s loc_63840 */
        int16_t d1;TRY(floor_distance(m,a0,&d1));
        if(d1>=0)return s3k_draw_sprite(m,a0);                                                        /* bpl.s loc_63840 */
        pw(m,a0+20,(uint16_t)(gw(m,a0+20)+(uint16_t)d1));pb(m,MO__unkFAB8,(uint8_t)(gb(m,MO__unkFAB8)|1u));
        TRY(sfx(m,SFX_FLOORTHUMP,h));
        int16_t d0=(int16_t)gw(m,a0+26);d0=(int16_t)(d0>>2);d0=(int16_t)(0-d0);pw(m,a0+26,(uint16_t)d0);
        if(d0<-0x100)return s3k_draw_sprite(m,a0);                                                    /* blt.s loc_63840 */
        pl(m,a0,MO_loc_63846);pw(m,a0+46,(2*60)-1);TRY(s3k_play_music(m,CMD_FADEOUT,h->bus,h->user));
        return s3k_draw_sprite(m,a0);}
    case MO_loc_63846:{                                                                               /* loc_63846 */
        uint16_t t=(uint16_t)(gw(m,a0+46)-1u);pw(m,a0+46,t);
        if(!(t&0x8000u))return s3k_draw_sprite(m,a0);                                                 /* bpl.s loc_6389C */
        pl(m,a0,MO_loc_638A2);pb(m,a0+42,(uint8_t)(gb(m,a0+42)|0x80u));pb(m,MO__unkFAB8,(uint8_t)(gb(m,MO__unkFAB8)|2u));
        TRY(sfx(m,SFX_MISSILEEXPLODE,h));
        for(unsigned i=0;i<32u;i++)pb(m,MO_Target_palette+i,gb(m,MO_Normal_palette+i));
        uint32_t a1;uint16_t c;int found;TRY(s3k_allocate_object(m,&a1,&c,&found));
        if(!found)return s3k_draw_sprite(m,a0);
        pw(m,a0+68,(uint16_t)a1);pl(m,a1,MO_loc_85E64);pw(m,a1+58,7);pb(m,a1+44,0xff);
        TRY(create_child6(m,a0,MO_ChildObjDat_66650));return s3k_draw_sprite(m,a0);}
    case MO_loc_638A2:{                                                                               /* loc_638A2 */
        uint32_t a1=PA(gw(m,a0+68));
        if(!(gb(m,a1+56)&0x20u))return S3K_OK;                                                        /* beq.w locret_6206C */
        pb(m,MO__unkFAB8,(uint8_t)(gb(m,MO__unkFAB8)|4u));
        uint16_t c;int found;TRY(s3k_allocate_object(m,&a1,&c,&found));
        if(found)pl(m,a1,MO_loc_639C8);
        TRY(copy_palette(m,MO_Pal_SSZ1,MO_Target_palette_line_2,8));return s3k_go_delete_sprite(m,a0);}
    }
    return S3K_UNMAPPED;
}

/* ---- fuse sparks and explosions --------------------------------------------------------------------------------- */
static S3kResult fuse(Host *h,S3kMemory *m,uint32_t a0,uint32_t code,uint16_t *count){
    uint32_t a=a0;
    switch(code){
    case MO_loc_638DC:pl(m,a0,MO_loc_638EC);return attributes(m,a0,MO_word_66492,3);                  /* loc_638DC */
    case MO_loc_638EC:                                                                                /* loc_638EC */
        TRY(s3k_animate_raw_no_sst(m,&a,MO_byte_66905,count,run,h));TRY(s3k_refresh_child_position(m,a0));
        if(!(gb(m,MO_V_int_run_count+3u)&7u))TRY(create_child6(m,a0,MO_ChildObjDat_66664));
        return s3k_child_draw_sprite(m,a0);
    case MO_loc_63916:{                                                                               /* loc_63916 */
        TRY(attributes(m,a0,MO_word_66498,3));pl(m,a0,MO_loc_63946);pl(m,a0+52,MO_Go_Delete_Sprite);
        uint16_t d0=(uint16_t)(random_number(m)&0x7fu);d0=(uint16_t)(d0-0x3fu);
        pw(m,a0+24,d0);pw(m,a0+26,(uint16_t)-0x100);}
    /* fall through */
    case MO_loc_63946:                                                                                /* loc_63946 */
        move_sprite(m,a0,1);TRY(s3k_animate_raw_no_sst(m,&a,MO_byte_6690B,count,run,h));return s3k_child_draw_sprite(m,a0);
    case MO_loc_6395C:{                                                                               /* loc_6395C */
        TRY(attributes(m,a0,MO_ObjDat_BossExplosion1,1));pl(m,a0+52,MO_Go_Delete_Sprite);TRY(sfx(m,SFX_EXPLODE,h));
        uint16_t d0=gb(m,a0+44);uint32_t a1=MO_byte_639A2+d0;pw(m,a0+46,(uint16_t)(d0>>1));
        uint8_t dx,dy;TRY(rom8(m,a1,&dx));TRY(rom8(m,a1+1u,&dy));
        pw(m,a0+16,(uint16_t)(gw(m,a0+16)+(uint16_t)(int16_t)(int8_t)dx));
        pw(m,a0+20,(uint16_t)(gw(m,a0+20)+(uint16_t)(int16_t)(int8_t)dy));
        pl(m,a0,MO_loc_639B6);code=MO_loc_639B6;}
        /* fall through */
    case MO_loc_639B6:{                                                                               /* loc_639B6 */
        uint16_t t=(uint16_t)(gw(m,a0+46)-1u);pw(m,a0+46,t);
        if(!(t&0x8000u))return S3K_OK;                                                                /* bpl.w locret_6206C */
        pl(m,a0,MO_Obj_BossExplosionAnim);return run(h,m,MO_Obj_BossExplosionAnim,&a,count);}
    }
    return S3K_UNMAPPED;
}

/* ---- Egg Robo intro badnik and its parts -------------------------------------------------------------------------- */
static S3kResult egg_robo(Host *h,S3kMemory *m,uint32_t a0,uint32_t code){
    switch(code){
    case MO_loc_639C8:                                                                                /* loc_639C8 */
        TRY(attributes(m,a0,MO_ObjDat3_919A6,1));pl(m,a0,MO_loc_63A16);
        pw(m,a0+16,(uint16_t)(gw(m,MO_Camera_X_pos)+0x110u));pw(m,a0+20,(uint16_t)(gw(m,MO_Camera_Y_pos)-0x60u));
        TRY(s3k_play_music(m,MUS_ENDBOSS,h->bus,h->user));TRY(create_child1(m,a0,MO_ChildObjDat_919D0));
        return s3k_queue_kos_module(m,MO_ArtKosM_EggRoboBadnik,(uint16_t)(TILES_EGGROBO_BADNIK*32u));
    case MO_loc_63A16:{                                                                               /* loc_63A16 */
        pw(m,a0+20,(uint16_t)(gw(m,a0+20)+1u));
        int16_t d0=(int16_t)(gw(m,MO_Camera_Y_pos)+0x40u);
        if(!(d0>=(int16_t)gw(m,a0+20))){pl(m,a0,MO_loc_63A46);pw(m,a0+46,0x7f);TRY(s3k_swing_setup1(m,a0));}   /* bge.s loc_63A3A */
        sub_91988(m,a0);return s3k_draw_sprite(m,a0);}
    case MO_loc_63A46:{                                                                               /* loc_63A46 */
        uint16_t t=(uint16_t)(gw(m,a0+46)-1u);pw(m,a0+46,t);if(!t)pw(m,a0+24,0x400);
        int turned;TRY(s3k_swing(m,a0,0,&turned));move_sprite(m,a0,1);sub_91988(m,a0);
        return sprite_check_delete(m,a0);}
    case MO_loc_916A8:case MO_loc_916EE:{                                                             /* loc_916A8 / loc_916EE */
        TRY(attributes(m,a0,code==MO_loc_916A8?MO_word_919BE:MO_word_919C4,3));
        uint32_t a1=PA(gw(m,a0+70));if(!(gb(m,a1+4)&4u))pb(m,a0+4,(uint8_t)(gb(m,a0+4)&~4u));
        pl(m,a0,code==MO_loc_916A8?MO_loc_916CC:MO_loc_91712);return S3K_OK;}
    case MO_loc_916CC:{                                                                               /* loc_916CC */
        TRY(s3k_refresh_child_position_adjusted(m,a0));uint32_t a1=PA(gw(m,a0+70));
        uint8_t d0=6;int16_t d1=(int16_t)gw(m,a1+26);
        if(d1>=0){d0=5;if(!((uint16_t)d1<0x20u))d0=4;}                                                /* bmi.s / blo.s loc_916E4 */
        pb(m,a0+34,d0);return s3k_child_draw_sprite(m,a0);}
    case MO_loc_91712:{                                                                               /* loc_91712 */
        sub_91930(m,a0);uint32_t a1=PA(gw(m,a0+70));
        if(!(gb(m,a1+56)&2u))return s3k_child_draw_sprite(m,a0);                                      /* beq.s loc_91734 */
        pl(m,a0,MO_loc_9173A);pw(m,a0+46,0x5f);TRY(create_child10(m,a0,MO_ChildObjDat_919DE));
        return s3k_child_draw_sprite(m,a0);}
    case MO_loc_9173A:{                                                                               /* loc_9173A */
        uint16_t t=(uint16_t)(gw(m,a0+46)-1u);pw(m,a0+46,t);
        if(t&0x8000u){pl(m,a0,MO_loc_91712);uint32_t a1=PA(gw(m,a0+70));pb(m,a1+56,(uint8_t)(gb(m,a1+56)&~2u));}
        return s3k_child_draw_sprite(m,a0);}
    case MO_loc_91756:                                                                                /* loc_91756 */
        TRY(attributes(m,a0,MO_word_919CA,3));pl(m,a0,MO_loc_9176C);pw(m,a0+46,0x1f);
        /* fall through */
    case MO_loc_9176C:{                                                                               /* loc_9176C */
        pb(m,a0+34,(gb(m,MO_V_int_run_count+3u)&1u)?7u:0u);
        uint16_t t=(uint16_t)(gw(m,a0+46)-1u);pw(m,a0+46,t);
        if(t&0x8000u){
            pl(m,a0,MO_loc_917B4);pb(m,a0+34,7);pb(m,a0+40,0x9c);
            uint16_t d0=(uint16_t)-0x800;if(gb(m,a0+4)&1u)d0=(uint16_t)(0u-d0);
            pw(m,a0+24,d0);TRY(sfx(m,SFX_LASER,h));
        }
        return child_draw_touch_sprite(m,a0);}                                                        /* loc_917AE */
    case MO_loc_917B4:move_sprite(m,a0,1);return sprite_check_delete_touch(m,a0);                    /* loc_917B4 */
    }
    return S3K_UNMAPPED;
}

/* ---- dispatcher ------------------------------------------------------------------------------------------------- */
static S3kResult run(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter){
    Host *h=user;uint32_t a0=*address;code&=0xffffffu;
    switch(code){
    case MO_CutsceneKnux_SKIntro:return skintro_entry(h,m,a0,counter);
    case MO_loc_63466:return skintro(h,m,a0,counter);
    case MO_Obj_SkipIntro:return skip_intro(m,a0);
    case MO_loc_63694:return animal_init(m,a0);
    case MO_loc_63720:return animal_hop(m,a0,0);
    case MO_loc_63750:return animal_hop(m,a0,1);
    case MO_loc_63790:case MO_loc_637EC:case MO_loc_63846:case MO_loc_638A2:return bomb(h,m,a0,code);
    case MO_loc_638DC:case MO_loc_638EC:case MO_loc_63916:case MO_loc_63946:case MO_loc_6395C:case MO_loc_639B6:
        return fuse(h,m,a0,code,counter);
    case MO_loc_639C8:case MO_loc_63A16:case MO_loc_63A46:case MO_loc_916A8:case MO_loc_916CC:case MO_loc_916EE:
    case MO_loc_91712:case MO_loc_9173A:case MO_loc_91756:case MO_loc_9176C:case MO_loc_917B4:return egg_robo(h,m,a0,code);
    case MO_loc_635FC:                                                                                /* $34 callback of loc_635F6 */
        pb(m,a0+5,0xc);pw(m,a0+66,2);pb(m,a0+34,7);pw(m,a0+24,0);pw(m,a0+26,0);
        set_raw_animation(m,a0,MO_byte_6682F);return S3K_OK;
    case MO_Go_Delete_Sprite:return s3k_go_delete_sprite(m,a0);
    }
    {   int handled;S3kResult r=s3k_level_object_call(m,code,a0,h->bus,h->user,&handled);return handled?r:S3K_UNMAPPED;   }
}
S3kResult s3k_mhz_mo_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    code&=0xffffffu;object=PA(object);*handled=0;
    switch(code){
    case MO_CutsceneKnux_SKIntro:case MO_loc_63466:case MO_Obj_SkipIntro:case MO_loc_63694:case MO_loc_63720:case MO_loc_63750:
    case MO_loc_63790:case MO_loc_637EC:case MO_loc_63846:case MO_loc_638A2:case MO_loc_638DC:case MO_loc_638EC:
    case MO_loc_63916:case MO_loc_63946:case MO_loc_6395C:case MO_loc_639B6:case MO_loc_639C8:case MO_loc_63A16:
    case MO_loc_63A46:case MO_loc_916A8:case MO_loc_916CC:case MO_loc_916EE:case MO_loc_91712:case MO_loc_9173A:
    case MO_loc_91756:case MO_loc_9176C:case MO_loc_917B4:break;
    case MO_Obj_CutsceneKnuckles:if(gb(m,object+44)!=48u)return S3K_OK;break;                          /* subtype 12*4 -> CutsceneKnux_SKIntro */
    default:return S3K_OK;
    }
    *handled=1;Host h={bus,user};uint16_t count=0;
    if(code==MO_Obj_CutsceneKnuckles)return s3k_cutscene_knuckles_select(m,&object,&count,run,&h);
    return run(&h,m,code,&object,&count);
}
