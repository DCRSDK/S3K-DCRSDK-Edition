/* TONGARA-EXTRAS: Robotnik flies to the Death Egg as it rises from Launch Base.
 *
 * Sonic 3 has this whole and never uses it: Obj_LBZ2UnusedRobotnik (s3.asm loc_51B3C on), its movement, and six
 * drawings of him in the Egg Mobile, each smaller than the last, that the game's own art scaling shrinks further. In
 * the lock-on ROM they are all in the Sonic 3 half. There he leaves to the left; here everything across is turned
 * round, so he goes off to the right, to the Death Egg, as in Sonic Origins.
 *
 * LAUNCH BASE ENDING, ORIGINS, plays the ending in that game's order (objects_lbz_ending.c): the platform's last explosions,
 * the day coming back, the pose and the score tally with the Death Egg sinking behind, the score sliding off, him, the
 * platform dropping, and then the Death Egg coming down on Angel Island (src/sk_title.c), before Mushroom Hill. Its
 * places, times and his sound were read off Origins itself. */
#include "s3k_lbz.h"
#include "s3k_lbz_ending.h"
#include "dcrsdk_extras.h"
#include "dcrsdk_internal.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_lbz_escape.h"
#include <string.h>
#if DCRSDK_LBZ_ESCAPE
enum{MAP=0x0c,XPOS=0x10,YPOS=0x14,XVEL=0x18,YVEL=0x1a,LEFT=0x1c,DRAWING=0x23,SHRINK=0x25,PLACE_X=0x30,PLACE_Y=0x34,TILES=0x3a,
     SCALE_FLAG=0x3e,SCALE=0x40,ART=0x42};
/* the Sonic 3 half's places, as the lock-on cartridge has them */
#define SONIC3 0x200000u
#define OBJDAT (SONIC3+0x51f9cu)          /* ObjDat3_51F9C */
#define TIMES (SONIC3+0x51e86u)           /* word_51E86: how long each drawing stays */
#define DRAWINGS (SONIC3+0x51e94u)        /* off_51E94: where each is, in the Sonic 3 half */
static S3kResult rom(S3kMemory*m,uint32_t a,size_t n,const uint8_t**p){return s3k_rom_slice(&m->rom,a,n,p);}
/* sub_4B30A and sub_51E10: moved, and drawn from the middle whatever its size (mirrored: the other way across) */
static void place(uint8_t*o){
    s3k_put32(o+PLACE_X,s3k_be32(o+PLACE_X)+((uint32_t)(int32_t)(int16_t)s3k_be16(o+XVEL)<<8));
    s3k_put32(o+PLACE_Y,s3k_be32(o+PLACE_Y)+((uint32_t)(int32_t)(int16_t)s3k_be16(o+YVEL)<<8));
    const uint16_t half=(uint16_t)(0x100u/(o[SCALE]+4u));
    s3k_put16(o+XPOS,(uint16_t)(s3k_be16(o+PLACE_X)+half));s3k_put16(o+YPOS,(uint16_t)(s3k_be16(o+PLACE_Y)-half));}
int dcrsdk_lbz_origins(const S3kMemory*m){
    return dcrsdk_feature_value(m,DCRSDK_FEATURE_LBZ_ENDING)&&s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))!=3u;}   /* (Knuckles: Robotnik is not there) */
/* the score slides off to the left, a frame of it: as it slid in (render_hud_at adds 8 as it draws) */
void dcrsdk_lbz_hud_leave(S3kMemory*m,unsigned frame){
    if(frame<=15u)*RAM(m,S3K_RAM_LEVEL_STARTED)=(uint8_t)(0u-8u*frame-8u);
    else if(frame==16u)*RAM(m,S3K_RAM_LEVEL_STARTED)=0;}
static int death_egg;                                                  /* the Death Egg is to come down before the next level */
void dcrsdk_lbz_death_egg_next(void){death_egg=1;}
int dcrsdk_lbz_death_egg_due(void){const int due=death_egg;death_egg=0;return due;}
S3kResult dcrsdk_lbz_escape_make(S3kMemory*m){
    /* a free place that no object names as its parent: Robotnik's head from the fight can still be there, following whatever
     * is in his ship's old place */
    enum{SIZE=0x4a,PARENT=0x46};
    for(uint32_t a=S3K_RAM_DYNAMIC_OBJECTS;a+SIZE<=S3K_RAM_DYNAMIC_OBJECTS_END;a+=SIZE){
        if(s3k_be32(RAM(m,a)))continue;
        int followed=0;
        for(uint32_t q=S3K_RAM_DYNAMIC_OBJECTS;q<S3K_RAM_DYNAMIC_OBJECTS_END;q+=SIZE)
            followed|=s3k_be32(RAM(m,q))&&s3k_be16(RAM(m,q)+PARENT)==(uint16_t)a;
        if(followed)continue;
        memset(RAM(m,a),0,SIZE);s3k_put32(RAM(m,a),DCRSDK_LBZ_ESCAPE_START);break;}
    return S3K_OK;}
S3kResult dcrsdk_lbz_escape_object(S3kMemory*m,uint32_t object,int*handled){
    uint8_t*o=RAM(m,object);const uint8_t*p;*handled=1;
    switch(s3k_be32(o)){
    case DCRSDK_LBZ_ESCAPE_START:{                                     /* Obj_LBZ2UnusedRobotnik */
        uint32_t table=OBJDAT;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        s3k_put32(o+MAP,SONIC3+s3k_be32(o+MAP));                        /* Map_ScaledArt: the table's place is the Sonic 3 half's own */
        s3k_put32(o,DCRSDK_LBZ_ESCAPE_FLY);
        s3k_put16(o+TILES,DCRSDK_LBZ_ESCAPE_TILE*32u);o[SHRINK]=0x30;   /* (facing right: not turned, as it was to go left) */
        s3k_put16(o+PLACE_X,(uint16_t)(s3k_be16(RAM(m,LBZE_RAM_Camera_X_pos))+0xbcu));   /* (from the left, as Origins has him) */
        s3k_put16(o+PLACE_Y,(uint16_t)(s3k_be16(RAM(m,LBZE_RAM_Camera_Y_pos))+0x100u));
        s3k_put16(o+XVEL,0xf800u);s3k_put16(o+YVEL,0xfc40u);o[SCALE]=4;
        TRY(rom(m,DRAWINGS,4,&p));s3k_put32(o+ART,SONIC3+s3k_be32(p));o[SCALE_FLAG]=1;
        place(o);TRY(s3k_perform_art_scaling(m,object));
        return s3k_draw_sprite(m,object);}
    case DCRSDK_LBZ_ESCAPE_FLY:{                                       /* loc_51BB6 */
        uint16_t t=(uint16_t)(s3k_be16(o+LEFT)-1u);s3k_put16(o+LEFT,t);   /* sub_51E3A: the next drawing, smaller */
        if(t&0x8000u){
            const unsigned d=o[DRAWING]+1u;if(d>6u){s3k_put32(o,DCRSDK_LBZ_ESCAPE_GONE);s3k_put16(o+LEFT,60);return S3K_OK;}
            o[DRAWING]=(uint8_t)d;TRY(rom(m,TIMES+d*2u,2,&p));s3k_put16(o+LEFT,s3k_be16(p));
            TRY(rom(m,DRAWINGS+d*4u,4,&p));s3k_put32(o+ART,SONIC3+s3k_be32(p));}
        if(--o[SHRINK]&0x80u){                                          /* and shrunk a step more every fifth frame */
            o[SHRINK]=4;const uint8_t s=(uint8_t)(o[SCALE]+1u);
            if(!(s&0x80u)){o[SCALE]=s;TRY(s3k_perform_art_scaling(m,object));}}
        const int16_t vx=(int16_t)(s3k_be16(o+XVEL)+0x28u),vy=(int16_t)(s3k_be16(o+YVEL)+8u);   /* sub_51DEA, mirrored across */
        if(vx<=0x80)s3k_put16(o+XVEL,(uint16_t)vx);
        if(vy<0x40)s3k_put16(o+YVEL,(uint16_t)vy);
        place(o);return s3k_draw_sprite(m,object);}
    case DCRSDK_LBZ_ESCAPE_GONE:{                                      /* gone: a second on, the platform drops (loc_72CC6) */
        const uint16_t t=(uint16_t)(s3k_be16(o+LEFT)-1u);s3k_put16(o+LEFT,t);if(t)return S3K_OK;
        *RAM(m,LBZE_RAM_unkFA88)|=2u;return s3k_delete_sprite(m,object);}
    default:*handled=0;return S3K_OK;}}
#endif
