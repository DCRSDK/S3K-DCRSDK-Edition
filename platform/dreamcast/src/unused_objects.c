/* Unused original object code (unreachable in the shipped game).  See include/s3k_unused_objects.h:
 * this dispatcher is intentionally NOT wired into objects_common.c or any shared file.
 * Every table the original reads (collision flags, height steps, routine offsets, the bugged ROM word
 * at $30/$34) is read from the player-supplied ROM at runtime via s3k_rom_slice. */
#include "s3k_unused_objects.h"
#include "s3k_lbz.h"
#define R(a) (m->ram+((uint32_t)(a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
#define SETW(r,v) ((r)=((r)&0xffff0000u)|(uint16_t)(v))
#define SETB(r,v) ((r)=((r)&0xffffff00u)|(uint8_t)(v))
#define SWAP(r) ((r)=((r)<<16)|((r)>>16))

/* RAM (68k word addresses) */
#define PLAYER_1 0xffffb000u
#define PLAYER_2 0xffffb04au
#define CTRL_1 0xfffff604u
#define CTRL_2 0xfffff606u
#define LEVEL_TRIGGER_ARRAY 0xfffff7e0u
#define DEBUG_PLACEMENT_MODE 0xfffffe08u
#define COMPETITION_MODE 0xffffffe8u
#define CAMERA_X_POS_COARSE_BACK 0xfffff7dau
#define NOT_GHOST_FLAG 0xffffef49u
#define SAVED_X_POS 0xfffffe2eu
#define SAVED2_X_POS 0xfffffe4cu
#define EVENTS_BG 0xffffeed2u
#define LEVEL_FRAME_COUNTER 0xfffffe04u
#define SUPER_SONIC_KNUX_FLAG 0xfffffe19u
/* SST offsets */
enum{RENDER=4,ROUTINE=5,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=10,MAPS=12,XPOS=16,YPOS=20,XVEL=24,YVEL=26,GVEL=28,
     YRAD=30,ANIM=32,FRAME=34,ANGLE=38,CFLAGS=40,CPROP=41,STATUS=42,SHIELD=43,SUBTYPE=44,OBJCTRL=46,
     DJUMP=47,CHARID=56,JUMPING=64,PARENT3=70,RESPAWN=72};

static uint16_t w(const uint8_t *o,unsigned off){return s3k_be16(o+off);}
static void put(uint8_t *o,unsigned off,uint16_t v){s3k_put16(o+off,v);}
static int16_t sw(const uint8_t *o,unsigned off){return (int16_t)s3k_be16(o+off);}
static uint32_t muls(uint32_t a,uint32_t b){return (uint32_t)((int32_t)(int16_t)(uint16_t)a*(int32_t)(int16_t)(uint16_t)b);}
static uint32_t asr32(uint32_t v,unsigned n){return (v&0x80000000u)?~((~v)>>n):v>>n;}
static S3kResult rom8(S3kMemory *m,uint32_t address,uint8_t *v){const uint8_t *p;TRY(s3k_rom_slice(&m->rom,address,1,&p));*v=p[0];return S3K_OK;}
static S3kResult rom16(S3kMemory *m,uint32_t address,uint16_t *v){const uint8_t *p;TRY(s3k_rom_slice(&m->rom,address,2,&p));*v=s3k_be16(p);return S3K_OK;}
/* GetSineCosine: d0.w=sin, d1.w=cos of d0.b; upper register words are preserved. */
static S3kResult sincos(S3kMemory *m,uint32_t *d0,uint32_t *d1){int32_t s,c;TRY(s3k_sine_cosine(&m->rom,(uint16_t)(*d0&255u),&s,&c));SETW(*d1,(uint32_t)c);SETW(*d0,(uint32_t)s);return S3K_OK;}
static S3kResult solid_full(S3kMemory *m,uint32_t a,uint16_t d1,uint16_t d2,uint16_t d3,uint16_t d4,S3kZ80Bus bus,void *user){S3kSolidResult r;return s3k_solid_object_full(m,a,d1,d2,d3,d4,0,bus,user,&r);}
static S3kResult allocate(S3kMemory *m,uint32_t a,uint32_t *a1,int *found){uint16_t n;return s3k_allocate_object_after(m,a,a1,&n,found);}

/* ===================== Obj_S2LavaMarker (sonic3k.asm 42645) ===================== */
static S3kResult lava_marker(S3kMemory *m,uint32_t code,uint32_t a){
    uint8_t *o=R(a);
    if(code==0x1eb36u){ /* Obj_S2LavaMarker */
        TRY(rom8(m,0x1eb32u+o[SUBTYPE],&o[CFLAGS])); /* byte_1EB32 */
        s3k_put32(o+MAPS,0x1ebbcu); /* Map_S2LavaMarker */
        if(s3k_be16(R(DEBUG_PLACEMENT_MODE)))s3k_put32(o+MAPS,0x1ebc4u); /* Map_S2LavaMarkerDebug */
        /* loc_1EB58: */
        put(o,ART,0x86bc);o[RENDER]=0x84;o[WIDTH]=0x80;o[HEIGHT]=0x80;put(o,PRIORITY,0x200);o[FRAME]=o[SUBTYPE];
        s3k_put32(o,0x1eb82u);
    }
    /* loc_1EB82: */
    if(!s3k_be16(R(COMPETITION_MODE))){
        uint16_t d0=(uint16_t)((w(o,XPOS)&0xff80u)-s3k_be16(R(CAMERA_X_POS_COARSE_BACK)));
        if(d0>0x280u){ /* loc_1EBAA: */
            uint16_t respawn=w(o,RESPAWN);if(respawn)*R(respawn)&=0x7fu;
            return s3k_delete_sprite(m,a); /* loc_1EBB6: Delete_Current_Sprite */
        }
    }
    /* loc_1EB9C: */
    if(s3k_be16(R(DEBUG_PLACEMENT_MODE)))return s3k_draw_sprite(m,a);
    return S3K_OK; /* locret_1EBA8 */
}

/* ===================== Obj_LBZUnusedBarPlatform (50656) ===================== */
/* sub_253FA: a2 = grab flag, a2+2 = regrab delay */
static void bar_player(S3kMemory *m,uint8_t *o,uint8_t *a2,uint32_t p,uint16_t d0,uint16_t d4){
    uint8_t *q=R(p);
    if(a2[0]){
        if(!(q[RENDER]&0x80u)||q[ROUTINE]>=4){ /* loc_25456: */
            q[OBJCTRL]=0;a2[0]=0;a2[2]=0x3c;return;
        }
        d0=(uint16_t)((d0&0xff00u)|(d0&0x70u)); /* andi.b #A|B|C */
        if(!(d0&0xffu)){ /* loc_25464: */
            put(q,XPOS,(uint16_t)(w(q,XPOS)-d4));put(q,YPOS,(uint16_t)(w(o,YPOS)+0x24u));return;
        }
        q[OBJCTRL]=0;a2[0]=0;a2[2]=0x12;
        d0&=0x0f00u;if(d0)a2[2]=0x3c;
        /* loc_25430: */ if(d0&(1u<<10))put(q,XVEL,(uint16_t)-0x200);
        /* loc_2543C: */ if(d0&(1u<<11))put(q,XVEL,0x200);
        /* loc_25448: */ put(q,YVEL,(uint16_t)-0x380);q[STATUS]|=2u;return;
    }
    /* loc_25476: */
    if(a2[2]){a2[2]--;if(a2[2])return;}
    /* loc_25484: */
    if((uint16_t)(w(q,XPOS)-w(o,XPOS)+0x1cu)>=0x38u)return;
    if((uint16_t)(w(q,YPOS)-w(o,YPOS)-0x18u)>=0x18u)return;
    if(q[OBJCTRL])return;
    if(q[ROUTINE]>=4)return;
    if(s3k_be16(R(DEBUG_PLACEMENT_MODE)))return;
    put(q,XVEL,0);put(q,YVEL,0);put(q,GVEL,0);put(q,YPOS,(uint16_t)(w(o,YPOS)+0x24u));
    q[ANIM]=0x14;q[OBJCTRL]=1;a2[0]=1;
}
static S3kResult bar_platform(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user){
    uint8_t *o=R(a);
    if(code==0x25368u){ /* Obj_LBZUnusedBarPlatform */
        uint32_t a1;int found;TRY(allocate(m,a,&a1,&found));
        if(found){
            uint8_t *c=R(a1);
            put(c,XPOS,w(o,XPOS));put(c,YPOS,w(o,YPOS));c[STATUS]=o[STATUS];
            s3k_put32(c+MAPS,0x254eau);put(c,ART,0x42ea);c[RENDER]=4;put(c,PRIORITY,0x180);c[WIDTH]=0x20;c[HEIGHT]=0x10;
            put(c,0x3e,(uint16_t)a);s3k_put32(c,0x253c2u);put(o,0x3e,(uint16_t)a1);o[0x3d]=1;
        }
        /* loc_253BE: bra.w Obj_LBZMovingPlatform */
        int handled;TRY(s3k_lbz_moving_platform_call(m,0x24e3cu,a,bus,user,&handled));
        return handled?S3K_OK:S3K_UNMAPPED;
    }
    /* loc_253C2: */
    uint16_t d4=w(o,XPOS);uint8_t *parent=R(w(o,0x3e));
    put(o,XPOS,w(parent,XPOS));put(o,YPOS,w(parent,YPOS));d4=(uint16_t)(d4-w(parent,XPOS));
    /* sub_253E2: */
    bar_player(m,o,o+0x33,PLAYER_2,s3k_be16(R(CTRL_2)),d4);
    bar_player(m,o,o+0x32,PLAYER_1,s3k_be16(R(CTRL_1)),d4);
    return s3k_draw_sprite(m,a);
}

/* ===================== Obj_LBZUnusedElevator (51283) ===================== */
/* sub_25C2E: returns d0.w = $32 */
static uint16_t elevator_move(uint8_t *o){
    uint16_t d2=w(o,YPOS),d1=8,d0;
    if(!o[0x34]){
        put(o,YVEL,(uint16_t)(w(o,YVEL)+d1));
        s3k_put32(o+YPOS,s3k_be32(o+YPOS)+((uint32_t)(int32_t)sw(o,YVEL)<<8));
        d0=w(o,0x32);
        if(d0>w(o,YPOS))return d0; /* bhi locret_25CBC */
        if(d0==w(o,YPOS)){ /* loc_25C6C: */
            put(o,0x16,(uint16_t)-w(o,0x16));put(o,YVEL,(uint16_t)(w(o,YVEL)+d1));o[0x34]=1;return d0;
        }
        put(o,YPOS,(uint16_t)(d0-(uint16_t)(d2-d0)));put(o,0x16,(uint16_t)-w(o,0x16));o[0x34]=1;return d0;
    }
    /* loc_25C7C: */
    put(o,YVEL,(uint16_t)(w(o,YVEL)-d1));
    s3k_put32(o+YPOS,s3k_be32(o+YPOS)+((uint32_t)(int32_t)sw(o,YVEL)<<8));
    d0=w(o,0x32);
    if(d0<w(o,YPOS))return d0; /* blo locret_25CBC */
    if(d0==w(o,YPOS)){ /* loc_25CAE: */
        put(o,0x16,(uint16_t)-w(o,0x16));put(o,YVEL,(uint16_t)(w(o,YVEL)-d1));o[0x34]=0;return d0;
    }
    put(o,YPOS,(uint16_t)(d0-(uint16_t)(d2-d0)));put(o,0x16,(uint16_t)-w(o,0x16));o[0x34]=0;return d0;
}
static S3kResult elevator(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user){
    uint8_t *o=R(a);
    if(code==0x25af6u){ /* Obj_LBZUnusedElevator */
        s3k_put32(o+MAPS,0x2248eau);put(o,ART,0x43c3);o[RENDER]=4;put(o,PRIORITY,0x200);o[WIDTH]=0x30;o[HEIGHT]=8;
        put(o,0x32,w(o,YPOS));put(o,0x16,0x8000);
        uint8_t step;TRY(rom8(m,0x25af0u+((o[SUBTYPE]>>4)&15u),&step)); /* byte_25AF0 */
        uint16_t d0=(uint16_t)(step<<3);put(o,0x38,d0);put(o,YPOS,(uint16_t)(w(o,YPOS)-d0));
        if(o[STATUS]&1u){put(o,YPOS,(uint16_t)(w(o,YPOS)+(uint16_t)(d0+d0)));o[0x34]=1;}
        /* loc_25B56: */ s3k_put32(o,0x25b5cu);
    }
    /* loc_25B5C: */
    uint16_t offset;TRY(rom16(m,0x25b92u+(uint32_t)(int32_t)sw(o,0x36),&offset)); /* off_25B92 */
    uint32_t target=0x25b92u+(uint32_t)(int32_t)(int16_t)offset;
    uint8_t *trig=R(LEVEL_TRIGGER_ARRAY+(o[SUBTYPE]&15u));
    if(target==0x25b9au){ /* loc_25B9A: */
        if(*trig){put(o,0x16,0x8000);put(o,0x36,(uint16_t)(w(o,0x36)+2u));}
    }else if(target==0x25bb8u){ /* loc_25BB8: */
        uint16_t d0=elevator_move(o);
        if(!w(o,YVEL)){
            put(o,0x36,(uint16_t)(w(o,0x36)+2u));put(o,YPOS,d0);d0=w(o,0x38);put(o,YPOS,(uint16_t)(w(o,YPOS)-d0));
            if(!(o[STATUS]&1u))put(o,YPOS,(uint16_t)(w(o,YPOS)+(uint16_t)(d0+d0)));
        }
    }else if(target==0x25be4u){ /* loc_25BE4: */
        if(!*trig){put(o,0x16,0x8000);put(o,0x36,(uint16_t)(w(o,0x36)+2u));}
    }else if(target==0x25c02u){ /* loc_25C02: */
        uint16_t d0=elevator_move(o);
        if(!w(o,YVEL)){
            put(o,0x36,0);put(o,YPOS,d0);d0=w(o,0x38);put(o,YPOS,(uint16_t)(w(o,YPOS)-d0));
            if(o[STATUS]&1u)put(o,YPOS,(uint16_t)(w(o,YPOS)+(uint16_t)(d0+d0)));
        }
    }else return S3K_UNMAPPED; /* $36 outside the original 4-entry table */
    if(o[RENDER]&0x80u){
        uint16_t d1=(uint16_t)(o[WIDTH]+0x0bu),d2=o[HEIGHT];
        TRY(solid_full(m,a,d1,d2,(uint16_t)(d2+1u),w(o,XPOS),bus,user));
    }
    /* loc_25B8C: */ return s3k_sprite_onscreen_test(m,a);
}

/* ===================== Obj_LBZUnusedTiltingBridge (53257) ===================== */
typedef struct{uint32_t d[8];} Regs;
/* Non-FixBugs "lea $30,a2" / "lea $34,a2": a2 points into the cartridge ROM vector table.  Reads come
 * from the ROM, writes are dropped (the cartridge ignores them), exactly as on hardware. */
static S3kResult mem16(S3kMemory *m,uint32_t address,uint16_t *v){address&=0xffffffu;if(address>=0xff0000u){*v=s3k_be16(R(address));return S3K_OK;}return rom16(m,address,v);}
static void store16(S3kMemory *m,uint32_t address,uint16_t v){address&=0xffffffu;if(address>=0xff0000u)s3k_put16(R(address),v);}
/* sub_272F0 */
static S3kResult bridge_place(S3kMemory *m,uint8_t *o,uint32_t a2,uint8_t *q,Regs *r){
    uint32_t *d=r->d;uint16_t v;
    SETW(d[5],d[3]);
    SETB(d[0],o[0x42]);TRY(sincos(m,&d[0],&d[1]));
    SETW(d[2],w(o,YPOS));SETW(d[3],w(o,XPOS));TRY(mem16(m,a2,&v));SETW(d[4],v);
    d[0]=muls(d[0],d[4]);d[1]=muls(d[1],d[4]);SWAP(d[0]);SWAP(d[1]);
    SETW(d[2],d[2]+d[0]);SETW(d[3],d[3]+d[1]);
    SETB(d[0],o[0x42]);SETB(d[1],d[0]);SETB(d[1],(d[1]&255u)+0x40u);
    if(d[1]&0x80u)SETB(d[0],(d[0]&255u)+0x80u);
    /* loc_27322: */
    q[ANGLE]=(uint8_t)d[0];
    d[1]=0;SETB(d[1],q[YRAD]);SETW(d[5],d[5]+d[1]);SETW(d[5],(d[5]&0xffffu)<<8);
    TRY(sincos(m,&d[0],&d[1]));
    d[0]=muls(d[0],d[5]);d[1]=muls(d[1],d[5]);SWAP(d[0]);SWAP(d[1]);
    SETW(d[3],d[3]+d[0]);SETW(d[2],d[2]-d[1]);
    put(q,YPOS,(uint16_t)d[2]);put(q,XPOS,(uint16_t)d[3]);return S3K_OK;
}
/* sub_2728E */
static S3kResult bridge_player(S3kMemory *m,uint32_t a,uint32_t a2,uint32_t p,Regs *r,S3kZ80Bus bus,void *user){
    uint8_t *o=R(a),*q=R(p);uint32_t *d=r->d;unsigned bit=d[6]&7u;uint16_t v;
    if(o[STATUS]&(1u<<bit)){
        SETW(d[0],w(q,GVEL));SETB(d[4],o[0x42]);SETB(d[4],(d[4]&255u)+0x40u);
        if(d[4]&0x80u)SETW(d[0],0u-d[0]);
        /* loc_272A6: */
        TRY(mem16(m,a2,&v));store16(m,a2,(uint16_t)(v+d[0]));
        if(!(q[STATUS]&2u)){
            SETB(d[0],o[0x42]);TRY(sincos(m,&d[0],&d[1]));
            if(!(d[1]&0x8000u))SETW(d[1],0u-d[1]);
            /* loc_272C0: */
            SETW(d[1],(uint16_t)((int16_t)d[1]>>2));SETW(d[0],w(q,XPOS)-w(o,XPOS));
            if(!((int16_t)d[0]<(int16_t)d[1])){
                SETW(d[1],0u-d[1]);
                if((int16_t)d[0]<(int16_t)d[1]){ /* loc_272E8: */
                    TRY(bridge_place(m,o,a2,q,r));d[4]=0;return S3K_OK;
                }
            }
        }
        /* loc_272D4: */
        q[STATUS]&=(uint8_t)~8u;q[STATUS]|=2u;o[STATUS]&=(uint8_t)~(1u<<bit);d[4]=0;return S3K_OK;
    }
    /* loc_2734C: */
    if(sw(q,YVEL)<0)return S3K_OK;
    SETB(d[0],o[0x42]);TRY(sincos(m,&d[0],&d[1]));SETW(d[4],d[0]);SETW(d[2],d[1]);
    if(!(d[1]&0x8000u))SETW(d[1],0u-d[1]);
    /* loc_27368: */
    SETW(d[1],(uint16_t)((int16_t)d[1]>>2));SETW(d[0],w(q,XPOS)-w(o,XPOS));
    if((int16_t)d[0]<(int16_t)d[1])return S3K_OK;
    SETW(d[1],0u-d[1]);
    if((int16_t)d[0]>=(int16_t)d[1])return S3K_OK;
    SWAP(d[0]);
    { /* divs.w d2,d0 (divisor is never 0 here: cos==0 makes the window above empty) */
        int32_t divisor=(int16_t)d[2];if(!divisor)return S3K_UNMAPPED;
        int64_t quotient=(int64_t)(int32_t)d[0]/divisor,remainder=(int64_t)(int32_t)d[0]%divisor;
        if(quotient>=-32768&&quotient<=32767)d[0]=((uint32_t)(uint16_t)remainder<<16)|(uint16_t)quotient; /* else V set, d0 unchanged */
    }
    store16(m,a2,(uint16_t)d[0]);
    SETW(d[4],0u-d[4]);d[0]=muls(d[0],d[4]);SWAP(d[0]);SETW(d[5],d[3]);SETW(d[3],d[3]+d[0]);
    SETW(d[0],w(o,YPOS));SETW(d[0],d[0]-d[3]);SETW(d[2],w(q,YPOS));
    SETB(d[1],q[YRAD]);SETW(d[1],(uint16_t)(int16_t)(int8_t)q[YRAD]);SETW(d[1],d[1]+d[2]);SETW(d[1],d[1]+4u);
    {uint16_t before=(uint16_t)d[0],sub=(uint16_t)d[1];SETW(d[0],before-sub);if(before>sub)return S3K_OK;} /* bhi */
    if((uint16_t)d[0]<0xfff0u)return S3K_OK; /* blo */
    if(q[OBJCTRL]&0x80u)return S3K_OK;
    if(q[ROUTINE]>=6)return S3K_OK;
    SETB(d[0],o[0x42]);SETB(d[1],d[0]);SETB(d[1],(d[1]&255u)+0x40u);
    if(d[1]&0x80u)SETB(d[0],(d[0]&255u)+0x80u);
    /* loc_273C8: */
    TRY(sincos(m,&d[0],&d[1]));d[0]=muls(d[0],0x1b00u);SWAP(d[0]);
    TRY(mem16(m,a2,&v));store16(m,a2,(uint16_t)(v-d[0]));
    SETW(d[3],d[5]);TRY(bridge_place(m,o,a2,q,r));
    /* RideObject_SetRide.  Register side effect kept for the next player's divs: when the player lands
     * (Status_InAir was set) as Sonic with a bubble-shield bounce pending, Player_TouchFloor ->
     * BubbleShield_Bounce leaves d0 = ext((sin($C0)*d2)>>8) with high word $FFFF (angle was just cleared). */
    int bubble=(q[STATUS]&2u)&&q[CHARID]==0&&q[DJUMP]&&!*R(SUPER_SONIC_KNUX_FLAG)&&(q[SHIELD]&0x40u);
    TRY(s3k_ride_object_set_ride(m,a,p,d[6]&255u,bus,user));
    if(bubble)d[0]|=0xffff0000u;
    return S3K_OK;
}
/* sub_271F4 */
static S3kResult bridge_child_sprites(S3kMemory *m,uint8_t *o,Regs *r){
    uint32_t *d=r->d,save[6];
    SETB(d[0],o[0x42]);TRY(sincos(m,&d[0],&d[1]));
    SETW(d[2],w(o,YPOS));SETW(d[3],w(o,XPOS));SWAP(d[0]);SWAP(d[1]);d[0]=asr32(d[0],5);d[1]=asr32(d[1],5);
    d[4]=d[0];d[5]=d[1];d[0]+=d[0];d[1]+=d[1];
    for(unsigned i=0;i<6;i++)save[i]=d[i];
    d[4]+=d[0];d[5]+=d[1];
    unsigned a2=0x18; /* sub2_x_pos */
    for(int pass=0;pass<2;pass++){
        for(unsigned k=0;k<3;k++){ /* loc_27224 / loc_27250 */
            uint32_t t4=d[4],t5=d[5];SWAP(d[4]);SWAP(d[5]);SETW(d[4],d[4]+d[2]);SETW(d[5],d[5]+d[3]);
            put(o,a2,(uint16_t)d[5]);put(o,a2+2u,(uint16_t)d[4]);a2+=4u;d[4]=t4;d[5]=t5;
            if(pass==0){d[4]+=d[0];d[5]+=d[1];}else{d[4]-=d[0];d[5]-=d[1];}
            a2+=2u;
        }
        if(pass==0){for(unsigned i=0;i<6;i++)d[i]=save[i];d[4]=0u-d[4];d[5]=0u-d[5];d[4]-=d[0];d[5]-=d[1];}
    }
    return S3K_OK;
}
static S3kResult tilting_bridge(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user){
    /* Register model: entered from Process_Sprites with d0 = object code address; other registers 0
     * (only the upper word of d1 in loc_271E0 is truly inherited from the previous object; taken as 0). */
    uint8_t *o=R(a);Regs r={{code,0,0,0,0,0,0,0}};
    if(code==0x271e0u){ /* loc_271E0: */
        o[0x42]=R(w(o,0x3c))[0x42];
        TRY(bridge_child_sprites(m,o,&r));
        return s3k_sprite_onscreen_test(m,a);
    }
    if(code==0x27106u){ /* Obj_LBZUnusedTiltingBridge */
        s3k_put32(o+MAPS,0x2264e0u);put(o,ART,0x43c3);o[RENDER]|=4u;o[WIDTH]=0x40;o[HEIGHT]=0x40;put(o,PRIORITY,0x200);
        o[0x42]=0x80;o[FRAME]=1;
        uint32_t a1;int found;uint16_t n;TRY(s3k_allocate_object_after(m,a,&a1,&n,&found));SETW(r.d[0],n);
        if(found){
            uint8_t *c=R(a1);
            s3k_put32(c,0x271e0u);s3k_put32(c+MAPS,0x2264e0u);put(c,ART,0x43c3);c[RENDER]|=4u;c[WIDTH]=0x40;c[HEIGHT]=0x40;
            put(c,PRIORITY,0x200);put(c,XPOS,w(o,XPOS));put(c,YPOS,w(o,YPOS));c[0x42]=0x80;c[RENDER]|=0x40u;put(c,0x16,6);
            put(c,0x3c,(uint16_t)a);
        }
        /* loc_27190: */ o[0x42]=0x10;s3k_put32(o,0x2719cu);
    }
    /* loc_2719C: */
    uint8_t held=*R(CTRL_2);
    if(held&(1u<<4))o[0x42]=0;
    /* loc_271AA: */ if(held&(1u<<5))o[0x42]=(uint8_t)(o[0x42]+1u);
    /* loc_271B8: */ if(held&(1u<<6))o[0x42]=(uint8_t)(o[0x42]-1u);
    /* loc_271C6: */
    r.d[1]=o[WIDTH];r.d[2]=8;SETW(r.d[3],r.d[2]);SETW(r.d[3],r.d[3]+1u);SETW(r.d[4],w(o,XPOS));
    /* sub_27270 (non-FixBugs: a2 = $30 / $34 absolute, not $30(a0)/$34(a0)) */
    r.d[6]=3; /* p1_standing_bit */
    uint32_t s1=r.d[1],s2=r.d[2],s3=r.d[3];
    TRY(bridge_player(m,a,0x30u,PLAYER_1,&r,bus,user));
    r.d[1]=s1;r.d[2]=s2;r.d[3]=s3;SETB(r.d[6],(r.d[6]&255u)+1u);
    TRY(bridge_player(m,a,0x34u,PLAYER_2,&r,bus,user));
    return s3k_sprite_onscreen_test(m,a);
}

/* ===================== Obj_LBZUnusedForceFall (57154) ===================== */
static void force_fall_player(uint8_t *q,uint16_t d1,uint16_t d2,uint16_t d3,uint16_t d4){ /* sub_29570 */
    uint16_t x=w(q,XPOS),y=w(q,YPOS);
    if(x<d1||x>=d2||y<d3||y>=d4||q[ANIM]==0x1a)return;
    put(q,XVEL,0);put(q,YVEL,0x400);put(q,GVEL,0);q[STATUS]|=2u;q[JUMPING]=0;q[STATUS]&=(uint8_t)~8u;q[STATUS]&=(uint8_t)~4u;q[ANIM]=0x1a;
}
static S3kResult force_fall(S3kMemory *m,uint32_t code,uint32_t a){
    uint8_t *o=R(a);
    if(code==0x29518u){ /* Obj_LBZUnusedForceFall */
        o[RENDER]=4;o[WIDTH]=0x10;o[HEIGHT]=0x80;o[PRIORITY]=0;put(o,0x2e,(uint16_t)(o[SUBTYPE]<<3));s3k_put32(o,0x29542u);
    }
    /* loc_29542: */
    uint16_t x=w(o,XPOS),y=w(o,YPOS),r=w(o,0x2e);
    force_fall_player(R(PLAYER_1),(uint16_t)(x-0x10u),(uint16_t)(x+0x10u),(uint16_t)(y-r),(uint16_t)(y+r));
    force_fall_player(R(PLAYER_2),(uint16_t)(x-0x10u),(uint16_t)(x+0x10u),(uint16_t)(y-r),(uint16_t)(y+r));
    return s3k_delete_sprite_if_not_in_range(m,a);
}

/* ===================== unused tunnel-exhaust smoke (57738-57810) ===================== */
static void exhaust_blow(uint8_t *o,uint8_t *q){ /* sub_29C4C */
    if(q[OBJCTRL])return;
    put(q,YPOS,w(o,YPOS));
    if(w(q,XVEL)==0xf000u)return;
    q[ANIM]=0x1a;q[JUMPING]=0;put(q,GVEL,0);put(q,XVEL,0xf000);put(q,YVEL,0);q[STATUS]&=(uint8_t)~0x20u;q[STATUS]|=2u;
}
static S3kResult exhaust(S3kMemory *m,uint32_t code,uint32_t a){
    uint8_t *o=R(a);
    if(code==0x29c00u){ /* loc_29C00: */
        if(!(*R(LEVEL_FRAME_COUNTER+1u)&1u))o[RENDER]^=2u;
        /* loc_29C10: */ s3k_move_sprite2((S3kObject *)(void *)o);
        put(o,0x2e,(uint16_t)(w(o,0x2e)-1u));if(w(o,0x2e)&0x8000u)put(o,XPOS,0x7ff0);
        /* loc_29C22: */
        if(o[CPROP]){
            uint8_t old=o[CPROP];o[CPROP]&=(uint8_t)~1u;if(old&1u)exhaust_blow(o,R(PLAYER_1));
            /* loc_29C38: */ old=o[CPROP];o[CPROP]&=(uint8_t)~2u;if(old&2u)exhaust_blow(o,R(PLAYER_2));
        }
        /* loc_29C46: */ return s3k_sprite_check_delete_touch3(m,a);
    }
    if(code==0x29b3cu){ /* unused entry after Obj_TunnelExSmoke */
        s3k_put32(o+MAPS,0x29c8au);put(o,ART,0x42ea);o[WIDTH]=0x10;o[HEIGHT]=0x10;o[RENDER]|=4u;put(o,PRIORITY,0x180);
        put(o,0x30,120);s3k_put32(o,0x29b6eu);
    }
    /* loc_29B6E: */
    if(!o[0x32]){
        put(o,0x2e,(uint16_t)(w(o,0x2e)-1u));
        if(w(o,0x2e)&0x8000u){
            put(o,0x2e,3);
            uint32_t a1;int found;TRY(allocate(m,a,&a1,&found));
            if(found){
                uint8_t *c=R(a1);
                s3k_put32(c,0x29c00u);put(c,XPOS,w(o,XPOS));put(c,YPOS,w(o,YPOS));s3k_put32(c+MAPS,0x29c8au);put(c,ART,0x42ea);
                c[WIDTH]=0x10;c[HEIGHT]=0x10;put(c,PRIORITY,0x380);c[RENDER]|=4u;c[RENDER]|=1u;put(c,XVEL,0xf800);
                put(c,0x2e,(uint16_t)((o[SUBTYPE]+1u)*2u));put(c,XPOS,(uint16_t)(w(c,XPOS)+0x10u));c[CFLAGS]=0xc6;
            }
        }
    }
    /* loc_29BE8: */
    put(o,0x30,(uint16_t)(w(o,0x30)-1u));
    if(w(o,0x30)&0x8000u){put(o,0x30,120);o[0x32]^=0xffu;}
    /* loc_29BFA: */ return s3k_delete_sprite_if_not_in_range(m,a);
}

/* ===================== unused 2P position icon (74983-75060) ===================== */
static S3kResult position_icon(S3kMemory *m,uint32_t code,uint32_t a){
    uint8_t *o=R(a);uint16_t d0,d1;
    if(code==0x37fecu){ /* unused entry after Map_2PItemIcon */
        s3k_put32(o+MAPS,0x380c6u);put(o,ART,0x875e);put(o,PRIORITY,0);o[WIDTH]=4;o[HEIGHT]=4;
        if(o[SUBTYPE]){
            if(!*R(NOT_GHOST_FLAG))return s3k_delete_sprite(m,a);
            /* loc_3801E: */
            put(o,XPOS,0x90);put(o,YPOS,0x84);put(o,0x30,s3k_be16(R(PLAYER_2+XPOS)));o[RENDER]|=0x10u;o[FRAME]=2;
            s3k_put32(o,0x380bcu);code=0x380bcu;
        }else{ /* loc_38044: */
            put(o,XPOS,0x90);put(o,YPOS,0xe8);put(o,0x30,s3k_be16(R(PLAYER_1+XPOS)));o[RENDER]|=8u;o[FRAME]=1;
            s3k_put32(o,0x38068u);code=0x38068u;
        }
    }
    if(code==0x380bcu){d0=s3k_be16(R(PLAYER_2+XPOS));d1=s3k_be16(R(SAVED2_X_POS));} /* loc_380BC */
    else{d0=s3k_be16(R(PLAYER_1+XPOS));d1=s3k_be16(R(SAVED_X_POS));} /* loc_38068 */
    /* loc_38070: */
    if(s3k_be16(R(EVENTS_BG+0x14u))){put(o,0x34,0);put(o,0x30,d1);}
    /* loc_38080: */
    d1=d0;{uint16_t old=w(o,0x30);int borrow=d0<old;d0=(uint16_t)(d0-old);
    if(d0){
        if(!borrow){ /* loc_38096: */ if(!((int16_t)d0<0x200))d0=(uint16_t)(d0-0x400u);}
        else if(!((int16_t)d0>=-0x200))d0=(uint16_t)(d0+0x400u);
        /* loc_380A0: */ put(o,0x34,(uint16_t)(w(o,0x34)+d0));put(o,0x30,d1);
    }}
    /* loc_380A8: */
    put(o,XPOS,(uint16_t)((uint16_t)(sw(o,0x34)>>6)+0x90u));
    return s3k_draw_sprite(m,a);
}

/* ===================== Obj_LRZSolidRock (89494) ===================== */
static void solid_rock_move(uint8_t *o,uint32_t *code){ /* sub_441F2 */
    uint8_t d2=0x60;uint16_t d1;
    if(!o[0x30]){
        d1=(uint16_t)(w(o,0x34)+2u);if(!d1)*code=0x44176u;
        /* loc_4420A: */ put(o,0x34,d1);put(o,0x32,(uint16_t)(w(o,0x32)+d1));
        if(!(d2>o[0x32]))o[0x30]=1;
    }else{ /* loc_44220: */
        d1=(uint16_t)(w(o,0x34)-2u);if(!d1)*code=0x441a6u;
        /* loc_4422E: */ put(o,0x34,d1);put(o,0x32,(uint16_t)(w(o,0x32)+d1));
        if(!(d2<=o[0x32]))o[0x30]=0;
    }
    /* loc_44242: */
    uint16_t d0;
    if(!(o[SUBTYPE]&0x80u))d0=(uint16_t)(o[0x32]-0x60u);
    else d0=(uint16_t)((w(o,0x32)>>7)-0xc0u); /* loc_44266: */
    if(o[STATUS]&1u)d0=(uint16_t)-d0;
    put(o,YPOS,(uint16_t)(d0+w(o,0x46)));
}
static S3kResult solid_rock(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user){
    uint8_t *o=R(a);
    if(code==0x440f2u){ /* Obj_LRZSolidRock */
        s3k_put32(o+MAPS,0x44286u);put(o,ART,0x6090);o[RENDER]|=4u;o[WIDTH]=0x18;o[HEIGHT]=0x10;put(o,PRIORITY,0x200);
        put(o,0x46,w(o,YPOS));s3k_put32(o,0x44176u);
        uint16_t d0=o[SUBTYPE]&0x80u?(uint16_t)-0xc0:(uint16_t)-0x60;
        /* loc_44132: */
        uint16_t respawn=w(o,RESPAWN);int open;
        if(respawn&&(*R(respawn)&1u))open=!(o[SUBTYPE]&0x40u);
        else open=!!(o[SUBTYPE]&0x40u); /* loc_4415E: */
        if(open){ /* loc_44148: */
            d0=(uint16_t)-d0;put(o,0x32,(uint16_t)-0x3f6e);o[0x30]=1;s3k_put32(o,0x441a6u);
        }
        /* loc_44166: */
        if(o[STATUS]&1u)d0=(uint16_t)-d0;
        put(o,YPOS,(uint16_t)(w(o,YPOS)+d0));return S3K_OK;
    }
    int move=code==0x441d2u;
    uint8_t trig=*R(LEVEL_TRIGGER_ARRAY+(o[SUBTYPE]&15u));
    if(code==0x44176u&&(trig&1u)){ /* loc_44176 */
        s3k_put32(o,0x441d2u);TRY(s3k_play_sfx(m,0x8f,bus,user)); /* sfx_DoorOpen */
        uint16_t respawn=w(o,RESPAWN);if(respawn)*R(respawn)|=1u;
        move=1;
    }else if(code==0x441a6u&&(trig&0x80u)){ /* loc_441A6 */
        s3k_put32(o,0x441d2u);TRY(s3k_play_sfx(m,0x8f,bus,user));
        uint16_t respawn=w(o,RESPAWN);if(respawn)*R(respawn)&=(uint8_t)~1u;
        move=1;
    }
    if(move){ /* loc_441D2: */
        uint32_t next=s3k_be32(o);solid_rock_move(o,&next);s3k_put32(o,next);
    }
    /* loc_441D6: */
    TRY(solid_full(m,a,0x23,0x10,0x11,w(o,XPOS),bus,user));
    return s3k_sprite_onscreen_test(m,a);
}

/* ===================== unused Obj_CNZEndBoss child (146470-146500) ===================== */
static S3kResult cnz_child_callback(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter){
    (void)user;(void)counter;uint8_t *o=R(*address);
    if(code==0x6eb34u){ /* loc_6EB34 */
        o[FRAME]=9;uint8_t d0=(uint8_t)(o[0x39]+1u);o[0x39]=d0;d0&=3u;o[RENDER]&=0xfcu;o[RENDER]|=d0;return S3K_OK;
    }
    if(code==0x852a0u)return s3k_go_delete_sprite(m,*address);
    return S3K_UNMAPPED;
}
static S3kResult cnz_child_cleanup(S3kMemory *m,uint32_t a){ /* sub_6EC1E */
    uint8_t *p=R(w(R(a),PARENT3));
    if((p[0x38]&0x80u)||(p[STATUS]&0x80u))return s3k_go_delete_sprite(m,a); /* loc_6EC34 */
    return S3K_OK;
}
static S3kResult cnz_child(S3kMemory *m,uint32_t code,uint32_t a){
    uint8_t *o=R(a);
    if(code==0x6eb54u){ /* unused entry after loc_6EB34 */
        uint32_t table=0x6edc0u;TRY(s3k_set_up_obj_attributes(m,a,&table,1)); /* ObjDat3_6EDC0 */
        o[SHIELD]|=0x20u;s3k_put32(o+0x34,0x6eb34u);
        if(o[SUBTYPE]){s3k_put32(o+0x30,0x6ee3bu);s3k_put32(o,0x6eb8cu);return cnz_child_cleanup(m,a);} /* byte_6EE3B */
        /* loc_6EB84: */ s3k_put32(o+0x30,0x6ee32u); /* byte_6EE32 */
        code=0x6eb8cu;
    }
    if(code==0x6eb8cu){ /* loc_6EB8C: */
        s3k_put32(o,0x6eb96u);return cnz_child_cleanup(m,a);
    }
    /* loc_6EB96: */
    TRY(s3k_refresh_child_position(m,a));
    uint32_t object=a;uint16_t counter=0;int changed;
    TRY(s3k_animate_raw_multi_delay(m,&object,0,1,&counter,cnz_child_callback,NULL,&changed));
    TRY(cnz_child_cleanup(m,a));
    return s3k_draw_and_touch_sprite(m,a);
}

S3kResult s3k_unused_objects_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    code&=0xffffffu;*handled=1;
    switch(code){
    case 0x1eb36u:case 0x1eb82u:case 0x25368u:case 0x253c2u:case 0x25af6u:case 0x25b5cu:case 0x27106u:case 0x2719cu:case 0x271e0u:
    case 0x29518u:case 0x29542u:case 0x29b3cu:case 0x29b6eu:case 0x29c00u:case 0x37fecu:case 0x38068u:case 0x380bcu:
    case 0x440f2u:case 0x44176u:case 0x441a6u:case 0x441d2u:case 0x6eb54u:case 0x6eb8cu:case 0x6eb96u:break;
    default:*handled=0;return S3K_OK;
    }
    if((object&0xffffffu)<0xff0000u||(object&65535u)>65536u-74u)return S3K_UNMAPPED;
    switch(code){
    case 0x1eb36u:case 0x1eb82u:return lava_marker(m,code,object);
    case 0x25368u:case 0x253c2u:return bar_platform(m,code,object,bus,user);
    case 0x25af6u:case 0x25b5cu:return elevator(m,code,object,bus,user);
    case 0x27106u:case 0x2719cu:case 0x271e0u:return tilting_bridge(m,code,object,bus,user);
    case 0x29518u:case 0x29542u:return force_fall(m,code,object);
    case 0x29b3cu:case 0x29b6eu:case 0x29c00u:return exhaust(m,code,object);
    case 0x37fecu:case 0x38068u:case 0x380bcu:return position_icon(m,code,object);
    case 0x440f2u:case 0x44176u:case 0x441a6u:case 0x441d2u:return solid_rock(m,code,object,bus,user);
    default:return cnz_child(m,code,object);
    }
}
