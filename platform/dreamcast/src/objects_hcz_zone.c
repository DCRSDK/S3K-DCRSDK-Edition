/* Hydrocity Zone zone objects (sonic3k.asm labels kept in comments): Obj_HCZWaterRush, Obj_HCZWaterWall
 * (horizontal and vertical geyser, debris, droplets), Obj_HCZCGZFan (HCZ fan + block, CGZ fan), Obj_HCZLargeFan,
 * Obj_HCZHandLauncher, Obj_HCZConveyorBelt, Obj_HCZConveryorSpike, Obj_HCZSnakeBlocks, Obj_HCZSpinningColumn,
 * Obj_HCZTwistingLoop, Obj_TensionBridge (HCZ/ICZ/LRZ variants and collapse pieces), Obj_WaterDrop and
 * Obj_HCZWaterSplash with every routine installed in their code pointers. FixBugs=0 (all original quirks kept). */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_hcz.h"
#include "s3k_hcz_zone.h"

typedef struct { S3kMemory *m;S3kZ80Bus bus;void *user;S3kResult err; } Z;
#define CK(expr) do {S3kResult ck_=(expr);if (ck_!=S3K_OK && z->err==S3K_OK) z->err=ck_;} while (0)

/* Object status table offsets (sonic3k.constants.asm) and local fields. */
enum { F_RENDER=4,F_ROUTINE=5,F_HEIGHT=6,F_WIDTH=7,F_PRIORITY=8,F_ART=0x0a,F_MAP=0x0c,F_X=0x10,F_Y=0x14,F_XVEL=0x18,F_YVEL=0x1a,
       F_GVEL=0x1c,F_YRAD=0x1e,F_XRAD=0x1f,F_ANIM=0x20,F_PANIM=0x21,F_FRAME=0x22,F_AFRAME=0x23,F_ATIMER=0x24,F_ANGLE=0x26,
       F_FLIPANGLE=0x27,F_COLFLAGS=0x28,F_COLPROP=0x29,F_STATUS=0x2a,F_SUBTYPE=0x2c,F_OBJCTRL=0x2e,F_DJFLAG=0x2f,F_FLIPSREM=0x30,
       F_FLIPSPEED=0x31,F_MOVELOCK=0x32,F_STICK=0x3c,F_JUMPING=0x40,F_INTERACT=0x42,F_DEFYRAD=0x44,F_DEFXRAD=0x45,F_RESPAWN=0x48,
       F_CHARID=0x38,F_CHILDSPR=0x16,F_SUB2X=0x18,F_SUB2Y=0x1a,F_SUB2FRAME=0x1d,F_SUBSIZE=6 };
enum { ST_INAIR=0x02,ST_ROLL=0x04,ST_ONOBJ=0x08,ST_ROLLJUMP=0x10,ST_PUSH=0x20,ST_FACING=0x01,ST_UNDERWATER=0x40,
       P1_STAND=0x08,P2_STAND=0x10,BTN_ABC=0x70 };
#define PLAYER(i) ((i)?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1)

static uint8_t *P(Z *z,uint32_t a) {return z->m->ram+(a&0xffffu);}
static uint16_t W(const uint8_t *o,unsigned f) {return s3k_be16(o+f);}
static void SW(uint8_t *o,unsigned f,uint16_t v) {s3k_put16(o+f,v);}
static uint32_t LG(const uint8_t *o,unsigned f) {return s3k_be32(o+f);}
static void SL(uint8_t *o,unsigned f,uint32_t v) {s3k_put32(o+f,v);}
static uint16_t RW(Z *z,uint32_t ram) {return s3k_be16(P(z,ram));}
static uint32_t ref(uint16_t w) {return 0xffff0000u|w;}                   /* movea.w on a RAM pointer */
static int neg16(uint16_t v) {return (v&0x8000u)!=0;}
static uint16_t arttile(unsigned tile,unsigned pal,unsigned pri) {return (uint16_t)(((pri&1u)<<15)|((pal&3u)<<13)|(tile&0x7ffu));}
static uint8_t rom8(Z *z,uint32_t a) {
    if (a>=z->m->rom.size) {if (z->err==S3K_OK) z->err=S3K_TRUNCATED;return 0;}
    return z->m->rom.bytes[a];
}
static uint16_t rom16(Z *z,uint32_t a) {return (uint16_t)((rom8(z,a)<<8)|rom8(z,a+1u));}
static void draw(Z *z,uint32_t a0) {CK(s3k_draw_sprite(z->m,a0));}
static void delete_current(Z *z,uint32_t a0) {CK(s3k_delete_sprite(z->m,a0));}
static void onscreen(Z *z,uint32_t a0) {CK(s3k_sprite_onscreen_test(z->m,a0));}
static void onscreen2(Z *z,uint32_t a0,uint16_t x) {CK(s3k_sprite_onscreen_test2(z->m,a0,x));}
static void delete_if_not_in_range(Z *z,uint32_t a0) {CK(s3k_delete_sprite_if_not_in_range(z->m,a0));}
static void move_sprite(Z *z,uint32_t a0) {s3k_move_sprite((S3kObject *)(void *)P(z,a0));}
static void move_sprite2(Z *z,uint32_t a0) {s3k_move_sprite2((S3kObject *)(void *)P(z,a0));}
static int alloc_after(Z *z,uint32_t a0,uint32_t *a1) {                   /* AllocateObjectAfterCurrent: 1 = Z set (found) */
    uint16_t counter;int found=0;CK(s3k_allocate_object_after(z->m,a0,a1,&counter,&found));return found;
}
static int alloc_object(Z *z,uint32_t *a1) {                              /* AllocateObject */
    uint16_t counter;int found=0;CK(s3k_allocate_object(z->m,a1,&counter,&found));return found;
}
static void sfx(Z *z,unsigned id) {CK(s3k_play_sfx(z->m,(uint8_t)id,z->bus,z->user));}
static uint32_t random_number(Z *z) {                                     /* Random_Number: returns d0 */
    uint32_t seed=s3k_be32(P(z,S3K_RAM_RNG_SEED));uint32_t d0=s3k_random_number(&seed);s3k_put32(P(z,S3K_RAM_RNG_SEED),seed);return d0;
}
static void sine_cosine(Z *z,uint16_t angle,int16_t *sine,int16_t *cosine) {   /* GetSineCosine (d0 = sin, d1 = cos, words) */
    int32_t s=0,c=0;CK(s3k_sine_cosine(&z->m->rom,(uint16_t)(angle&0xffu),&s,&c));*sine=(int16_t)s;*cosine=(int16_t)c;
}
static void clear_respawn(Z *z,const uint8_t *o) {                        /* move.w respawn_addr,d0 / beq / bclr #7,(a2) */
    uint16_t r=W(o,F_RESPAWN);if (r) *P(z,ref(r))&=0x7fu;
}
static void delete_with_respawn(Z *z,uint32_t a0) {clear_respawn(z,P(z,a0));delete_current(z,a0);}
static void solid_full(Z *z,uint32_t a0,uint16_t d1,uint16_t d2,uint16_t d3,uint16_t d4) {   /* jsr SolidObjectFull */
    S3kSolidResult r;CK(s3k_solid_object_full(z->m,a0,d1,d2,d3,d4,0,z->bus,z->user,&r));
}
/* The common "moveq #0,d1 / move.b width_pixels,d1 / addi.w #$B,d1 / moveq #0,d2 / move.b height_pixels,d2 / move.w d2,d3 / addq.w #1,d3 /
 * move.w x_pos(a0),d4 / jsr SolidObjectFull" sequence. */
static void solid_full_obj(Z *z,uint32_t a0) {
    const uint8_t *o=P(z,a0);uint16_t d2=o[F_HEIGHT];
    cpu_time(4,12,8,4,12,4,4,12,20);                                                /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull */
    solid_full(z,a0,(uint16_t)(o[F_WIDTH]+0xbu),d2,(uint16_t)(d2+1u),W(o,F_X));
}
static void solid_top(Z *z,uint32_t a0,uint16_t d1,uint16_t d3,uint16_t d4) {                 /* jsr SolidObjectTop */
    CK(s3k_solid_object_top(z->m,a0,d1,d3,d4,z->bus,z->user));
}
static void animate_sprite(Z *z,uint32_t a0,uint32_t table,int irregular) {
    CK(s3k_animate_sprite(&z->m->rom,(S3kObject *)(void *)P(z,a0),table,irregular));
}
static void queue_kos(Z *z,uint32_t source,uint16_t destination) {CK(s3k_queue_kos_module(z->m,source,destination));}
static void player_dplc(Z *z,uint32_t player) {CK(s3k_perform_player_dplc(z->m,player,P(z,player)[F_FRAME]));}
static void set_code(Z *z,uint32_t a0,uint32_t code) {SL(P(z,a0),0,code);}
static void set_map_art(uint8_t *o,uint32_t map,uint16_t art) {SL(o,F_MAP,map);SW(o,F_ART,art);}

/* ---- Obj_HCZWaterRush / Obj_HCZWaterWall ----------------------------------------------------------------------- */
static void water_rush_2fe34(Z *z,uint32_t a0);
static void water_rush_2fe5e(Z *z,uint32_t a0);
static void water_rush_2febe(Z *z,uint32_t a0);
static void water_rush_2fed2(Z *z,uint32_t a0);
static void water_wall_30106(Z *z,uint32_t a0);

static void obj_hcz_water_rush(Z *z,uint32_t a0) {                       /* Obj_HCZWaterRush */
    uint8_t *o=P(z,a0);uint32_t a1;
    cpu_time(24,20,16,16,16,16,16,16,20);                                           /* TONGARA-EXTRAS: 68000 time: move.l, ori.b, move.w, move.b, move.w, move.b, move.b, move.b, jsr AllocateObjectAfterCurrent */
    SL(o,F_MAP,S3K_ROM_MAP_HCZWATERRUSH);o[F_RENDER]|=4;SW(o,F_ART,arttile(S3K_ARTTILE_HCZWATERRUSH,2,0));o[F_RENDER]=4;
    SW(o,F_PRIORITY,0x80);o[F_WIDTH]=0x40;o[F_HEIGHT]=0x20;o[F_FRAME]=2;
    int got=alloc_after(z,a0,&a1);
    cpu_time(got?12:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.w */
    if (got) {
        cpu_time(20,20,20,20,24,16,16,16,16,16,16,12);                              /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, subi.w, move.l, move.w, move.b, move.b, move.b, move.w, move.b, move.w */
        uint8_t *q=P(z,a1);
        SL(q,0,S3K_ROM_LOC_2FEB2);SW(q,F_X,W(o,F_X));SW(q,F_Y,W(o,F_Y));SW(q,F_X,(uint16_t)(W(q,F_X)-0x30u));
        SL(q,F_MAP,S3K_ROM_MAP_HCZWATERRUSHBLOCK);SW(q,F_ART,arttile(S3K_ARTTILE_HCZMISC+0xau,2,0));
        q[F_WIDTH]=0x10;q[F_HEIGHT]=0x20;q[F_RENDER]=4;SW(q,F_PRIORITY,0x280);q[F_FRAME]=1;SW(o,0x3c,(uint16_t)a1);
    }
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_2FE28: move.b, move.l */
    *P(z,S3K_RAM__UNKF7C7)=3;                                              /* loc_2FE28 */
    set_code(z,a0,S3K_ROM_LOC_2FE34);water_rush_2fe34(z,a0);
}
static void water_rush_2fe34(Z *z,uint32_t a0) {                          /* loc_2FE34 */
    uint8_t *o=P(z,a0);
    cpu_time(12,*P(z,S3K_RAM_LEVEL_TRIGGER_ARRAY)?8:10);                            /* TONGARA-EXTRAS: 68000 time: loc_2FE34: tst.b, beq.s */
    if (*P(z,S3K_RAM_LEVEL_TRIGGER_ARRAY)) cpu_time(16,16,20,16,16);                /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.l, move.b, move.b */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2FE58: jmp Sprite_OnScreen_Test */
    if (*P(z,S3K_RAM_LEVEL_TRIGGER_ARRAY)) {
        o[F_FRAME]=3;o[F_ATIMER]=1;set_code(z,a0,S3K_ROM_LOC_2FE5E);*P(z,S3K_RAM__UNKF7C7)=0;*P(z,S3K_RAM_PALETTE_CYCLE_COUNTERS)=1;
    }
    onscreen(z,a0);                                                        /* loc_2FE58 */
}
static void water_rush_2fe5e(Z *z,uint32_t a0) {                          /* loc_2FE5E */
    uint8_t *o=P(z,a0);
    o[F_ATIMER]=(uint8_t)(o[F_ATIMER]-1u);
    cpu_time(16,(o[F_ATIMER]&0x80u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_2FE5E: subq.b, bpl.s */
    if (o[F_ATIMER]&0x80u) {                                               /* subq.b / bpl: negative -> advance the frame */
        o[F_ATIMER]=1;o[F_FRAME]=(uint8_t)(o[F_FRAME]+1u);
        cpu_time(16,16,16,o[F_FRAME]==2?8:10);                                      /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, bne.s */
        if (o[F_FRAME]==2) {
            SW(o,F_X,(uint16_t)(W(o,F_X)+0x20u));
            cpu_time(20,16,W(o,F_X)==0x580?8:10);                                   /* TONGARA-EXTRAS: 68000 time: addi.w, cmpi.w, bne.s */
            if (W(o,F_X)==0x580) {                                                  /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,W(o,F_Y)==0x5a0?8:10);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
                if (W(o,F_Y)==0x5a0) cpu_time(20,20);                               /* TONGARA-EXTRAS: 68000 time: subi.w, subi.w */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if (W(o,F_X)==0x580 && W(o,F_Y)==0x5a0) {SW(o,F_X,(uint16_t)(W(o,F_X)-0x20u));SW(o,F_Y,(uint16_t)(W(o,F_Y)-0x20u));}
        }
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_2FE98: andi.b */
        o[F_FRAME]&=1u;                                                    /* loc_2FE98 */
    }
    cpu_time(16,W(o,F_X)>=0x980?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_2FE9E: cmpi.w, blo.s */
    if (W(o,F_X)>=0x980) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2FEAC: jmp Sprite_OnScreen_Test */
    if (W(o,F_X)>=0x980) SW(o,F_X,0x7f00);                                 /* loc_2FE9E */
    onscreen(z,a0);                                                        /* loc_2FEAC */
}
static void water_rush_2feb2(Z *z,uint32_t a0) {                          /* loc_2FEB2 (the rising block) */
    cpu_time(12,*P(z,S3K_RAM_LEVEL_TRIGGER_ARRAY)?8:10);                            /* TONGARA-EXTRAS: 68000 time: loc_2FEB2: tst.b, beq.s */
    if (*P(z,S3K_RAM_LEVEL_TRIGGER_ARRAY)) cpu_time(20);                            /* TONGARA-EXTRAS: 68000 time: move.l */
    if (*P(z,S3K_RAM_LEVEL_TRIGGER_ARRAY)) {set_code(z,a0,S3K_ROM_LOC_2FEBE);water_rush_2febe(z,a0);return;}
    water_rush_2fed2(z,a0);
}
static void water_rush_2febe(Z *z,uint32_t a0) {                          /* loc_2FEBE */
    uint8_t *o=P(z,a0);
    SW(o,F_Y,(uint16_t)(W(o,F_Y)-0x10u));
    cpu_time(20,16,W(o,F_Y)==0x560?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_2FEBE: subi.w, cmpi.w, bne.s */
    if (W(o,F_Y)==0x560) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
    if (W(o,F_Y)==0x560) SW(o,F_X,0x7f00);
    water_rush_2fed2(z,a0);
}
static void water_rush_2fed2(Z *z,uint32_t a0) {                          /* loc_2FED2 */
    solid_full_obj(z,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    onscreen(z,a0);
}

static void water_wall_30106(Z *z,uint32_t a0) {                          /* loc_30106 */
    uint8_t *o=P(z,a0);
    SW(o,0x30,(uint16_t)(W(o,0x30)-1u));
    cpu_time(16,neg16(W(o,0x30))?10:8);                                             /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
    if (!neg16(W(o,0x30))) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(20);                                                              /* TONGARA-EXTRAS: 68000 time: jsr LoadEnemyArt */
    if (neg16(W(o,0x30))) {CK(s3k_load_enemy_art(z->m));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        delete_current(z,a0);}   /* loc_3010E */
}
static void wall_debris_setup(Z *z,uint32_t a1,uint16_t x,uint16_t y,uint16_t priority,uint32_t *table,uint8_t frame) {
    uint8_t *q=P(z,a1);uint32_t a3=*table;
    SL(q,0,S3K_ROM_LOC_3011A);SL(q,F_MAP,S3K_ROM_MAP_HCZWATERWALLDEBRIS);SW(q,F_ART,arttile(S3K_ARTTILE_HCZGEYSER+0x58u,2,0));
    q[F_RENDER]=0x84;
    SW(q,F_X,(uint16_t)(x+(uint16_t)(int16_t)(int8_t)rom8(z,a3)));a3++;
    SW(q,F_Y,(uint16_t)(y+(uint16_t)(int16_t)(int8_t)rom8(z,a3)));a3++;
    SW(q,F_PRIORITY,priority);q[F_WIDTH]=0x18;q[F_HEIGHT]=0x18;
    SW(q,F_XVEL,rom16(z,a3));a3+=2u;SW(q,F_YVEL,rom16(z,a3));a3+=2u;q[F_FRAME]=frame;*table=a3;
}
static void water_wall_7c(Z *z,uint32_t a0);
static void water_wall_3003c(Z *z,uint32_t a0);
static void water_wall_30338(Z *z,uint32_t a0);
static void water_wall_3041a(Z *z,uint32_t a0);
static void water_wall_302e6(Z *z,uint32_t a0);
static void water_wall_2ff2a(Z *z,uint32_t a0);

static void obj_hcz_water_wall(Z *z,uint32_t a0) {                        /* Obj_HCZWaterWall */
    uint8_t *o=P(z,a0);
    cpu_time(12,o[F_SUBTYPE]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[F_SUBTYPE]) cpu_time(20,16);                                              /* TONGARA-EXTRAS: 68000 time: move.l, rts */
    if (o[F_SUBTYPE]) {set_code(z,a0,S3K_ROM_LOC_30294);return;}
    cpu_time(12,8,W(P(z,S3K_RAM_PLAYER_1),F_Y)<0x500?8:10);                         /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, bhs.s */
    if (W(P(z,S3K_RAM_PLAYER_1),F_Y)<0x500) cpu_time(12);                           /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if (W(P(z,S3K_RAM_PLAYER_1),F_Y)<0x500) {delete_current(z,a0);return;}       /* loc_2FF04 */
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    queue_kos(z,S3K_ROM_ARTKOSM_HCZGEYSERHORZ,(uint16_t)(S3K_ARTTILE_HCZGEYSER*32u));   /* loc_2FF14 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    set_code(z,a0,S3K_ROM_LOC_2FF2A);water_wall_2ff2a(z,a0);
}
static void water_wall_2ff2a(Z *z,uint32_t a0) {                          /* loc_2FF2A */
    uint8_t *o=P(z,a0);
    cpu_time(12,*P(z,S3K_RAM_KOS_MODULES_LEFT)?8:10);                               /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (*P(z,S3K_RAM_KOS_MODULES_LEFT)) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: rts */
    if (*P(z,S3K_RAM_KOS_MODULES_LEFT)) return;
    cpu_time(20,16,24,16,16,16,20,16,8,16,16,16,20);                                /* TONGARA-EXTRAS: 68000 time: ori.b to move.l */
    o[F_RENDER]|=4;SW(o,F_PRIORITY,0x300);set_map_art(o,S3K_ROM_MAP_HCZWATERWALL,arttile(S3K_ARTTILE_HCZGEYSER,2,0));   /* loc_2FF32 */
    o[F_WIDTH]=0x80;o[F_HEIGHT]=0x20;o[F_RENDER]|=0x40;SW(o,F_CHILDSPR,1);
    SW(o,F_SUB2X,W(o,F_X));SW(o,F_SUB2Y,W(o,F_Y));SW(o,0x30,0x20);
    set_code(z,a0,S3K_ROM_LOC_2FF7C);water_wall_7c(z,a0);
}
static void water_wall_7c(Z *z,uint32_t a0) {                             /* loc_2FF7C */
    uint8_t *o=P(z,a0);
    uint16_t d0=(uint16_t)(W(P(z,S3K_RAM_PLAYER_1),F_X)-0x60u);
    cpu_time(12,8,12,d0>=W(o,F_X)?12:10);                                           /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, cmp.w, blo.w */
    if (d0>=W(o,F_X)) {                                                    /* cmp.w x_pos(a0),d0 / blo.w loc_30006 */
        cpu_time(20,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, moveq, jsr Play_SFX */
        set_code(z,a0,S3K_ROM_LOC_3003C);sfx(z,S3K_SFX_GEYSER);
        cpu_time(12,12,8,12,4);                                                     /* TONGARA-EXTRAS: 68000 time: lea, move.w, addi.w, move.w, moveq */
        uint32_t a3=S3K_ROM_BYTE_3000C;uint16_t d2=(uint16_t)(W(o,F_X)+0x60u),d3=W(o,F_Y);
        for (int d1=7;d1>=0;d1--) {                                        /* moveq #8-1,d1 / dbf */
            uint32_t a1;
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
            int found=alloc_after(z,a0,&a1);
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if (!found) break;
            cpu_time(20,24,16,16,8,4,4,12,8,4,4,12,16,16,16,16,16,12,d1?10:14);     /* TONGARA-EXTRAS: 68000 time: move.l to dbf */
            wall_debris_setup(z,a1,d2,d3,0x380,&a3,(uint8_t)d1);
        }
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    onscreen(z,a0);                                                        /* loc_30006 */
}
static void wall_chunk_setup(Z *z,uint32_t a0,uint32_t a1,uint16_t d2) {   /* sub_304DA */
    uint8_t *o=P(z,a0),*q=P(z,a1);
    cpu_time(20,28,16,20,20,20,16,16,16,16,14,8,(d2>>4)&3u?10:8);                   /* TONGARA-EXTRAS: 68000 time: sub_304DA: move.l to move.w, lsr.w, andi.w, bne.s */
    if (!((d2>>4)&3u)) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_30524: move.b, rts */
    SL(q,0,S3K_ROM_LOC_301DE);SL(q,F_MAP,LG(o,F_MAP));q[F_RENDER]=0x84;SW(q,F_X,W(o,F_X));SW(q,F_Y,W(o,F_Y));
    SW(q,F_Y,(uint16_t)(W(q,F_Y)-0x50u));SW(q,F_PRIORITY,0x380);q[F_WIDTH]=0x18;q[F_HEIGHT]=0x18;
    SW(q,F_ART,arttile(S3K_ARTTILE_HCZGEYSER+0x30u,2,0));
    d2=(uint16_t)((d2>>4)&3u);
    if (d2==0) SW(q,F_ART,arttile(S3K_ARTTILE_BUBBLES,0,0));
    q[F_ANIM]=(uint8_t)d2;
}
static void water_wall_3003c(Z *z,uint32_t a0) {                          /* loc_3003C */
    uint8_t *o=P(z,a0);uint32_t a1;
    cpu_time(12,W(o,0x30)?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (W(o,0x30)) cpu_time(16,16);                                                 /* TONGARA-EXTRAS: 68000 time: subq.w, addq.w */
    if (W(o,0x30)) {SW(o,0x30,(uint16_t)(W(o,0x30)-1u));SW(o,F_X,(uint16_t)(W(o,F_X)+8u));}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
    int found=alloc_after(z,a0,&a1);
    cpu_time(found?12:10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.w */
    if (found) {
        uint8_t *q=P(z,a1);
        cpu_time(20,28,16,20,20,12,20);                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.b, move.w, move.w, move.w, jsr Random_Number */
        SL(q,0,S3K_ROM_LOC_301DE);SL(q,F_MAP,LG(o,F_MAP));q[F_RENDER]=0x84;SW(q,F_X,W(o,F_X));SW(q,F_Y,W(o,F_Y));
        uint16_t d0=(uint16_t)random_number(z),d1=d0;                      /* move.w (Level_frame_counter).w,d0 is overwritten by Random_Number */
        cpu_time(4,8,12,8,16,20,16,14,8,(d1>>4)&3u?10:8);                           /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, lsl.w, subi.w, add.w, addi.w, move.w, lsr.w, andi.w, bne.s */
        if (!((d1>>4)&3u)) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,16,16,16,16,16);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.b, move.b, move.w, move.w */
        d0=(uint16_t)(((d0&0xfu)<<3)-0x50u);SW(q,F_X,(uint16_t)(W(q,F_X)+d0));SW(q,F_Y,(uint16_t)(W(q,F_Y)+0x18u));
        SW(q,F_ART,arttile(S3K_ARTTILE_HCZGEYSER+0x30u,2,0));
        d1=(uint16_t)((d1>>4)&3u);
        if (d1==0) SW(q,F_ART,arttile(S3K_ARTTILE_BUBBLES,0,0));
        q[F_ANIM]=(uint8_t)d1;SW(q,F_PRIORITY,0x380);q[F_WIDTH]=0x18;q[F_HEIGHT]=0x18;SW(q,F_XVEL,0x400);SW(q,F_YVEL,0);
    }
    cpu_time(8,16,16,12,o[F_RENDER]&0x80u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, tst.b, bmi.s */
    if (o[F_RENDER]&0x80u) cpu_time(12);                                            /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    SW(o,F_SUB2X,W(o,F_X));SW(o,F_SUB2Y,W(o,F_Y));                         /* loc_300C8 */
    if (o[F_RENDER]&0x80u) {onscreen(z,a0);return;}
    cpu_time(16,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: clr.b, move.w, jsr Play_SFX */
    *P(z,S3K_RAM_PALETTE_CYCLE_COUNTERS)=0;sfx(z,S3K_SFX_CMD_MUTEPSG);
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, jsr Play_SFX */
    sfx(z,S3K_SFX_CMD_STOPSFX);
    cpu_time(16,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.l, rts */
    SW(o,0x30,150);set_code(z,a0,S3K_ROM_LOC_30106);
}
static void water_wall_debris(Z *z,uint32_t a0) {                         /* loc_3011A */
    uint8_t *o=P(z,a0);uint32_t a1;
    o[F_ATIMER]=(uint8_t)(o[F_ATIMER]-1u);
    cpu_time(16,o[F_ATIMER]&0x80u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if (o[F_ATIMER]&0x80u) cpu_time(16,16,20);                                      /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, andi.b */
    if (o[F_ATIMER]&0x80u) {o[F_ATIMER]=2;o[F_FRAME]=(uint8_t)((o[F_FRAME]+1u)&7u);}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(z,a0);SW(o,F_YVEL,(uint16_t)(W(o,F_YVEL)+0x38u));
    uint16_t d0=RW(z,S3K_RAM_WATER_LEVEL);
    cpu_time(20,12,12,d0>=W(o,F_Y)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: addi.w, move.w, cmp.w, bhs.s */
    if (d0>=W(o,F_Y)) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (d0>=W(o,F_Y)) {draw(z,a0);return;}                                 /* bhs.s loc_301A2 */
    cpu_time(16,16,16,20,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, asr, asr, move.l, jsr AllocateObjectAfterCurrent */
    SW(o,F_YVEL,0);SW(o,F_XVEL,(uint16_t)((int16_t)W(o,F_XVEL)>>1));SW(o,F_XVEL,(uint16_t)((int16_t)W(o,F_XVEL)>>1));
    set_code(z,a0,S3K_ROM_LOC_301A8);
    int found=alloc_after(z,a0,&a1);
    cpu_time(found?12:10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.w */
    if (found) {
        uint8_t *q=P(z,a1);
        cpu_time(20,24,16,16,20,20,16,16,16,16);                                    /* TONGARA-EXTRAS: 68000 time: move.l to move.b */
        SL(q,0,S3K_ROM_LOC_3023E);set_map_art(q,S3K_ROM_MAP_HCZWATERWALL,arttile(S3K_ARTTILE_HCZGEYSER+0x30u,1,0));
        q[F_RENDER]=0x84;SW(q,F_X,W(o,F_X));SW(q,F_Y,RW(z,S3K_RAM_WATER_LEVEL));SW(q,F_PRIORITY,0x200);q[F_WIDTH]=0x18;q[F_HEIGHT]=0x18;q[F_ANIM]=8;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    draw(z,a0);                                                            /* loc_301A2 */
}
static void water_wall_301a8(Z *z,uint32_t a0) {                          /* loc_301A8 */
    uint8_t *o=P(z,a0);
    o[F_ATIMER]=(uint8_t)(o[F_ATIMER]-1u);
    cpu_time(16,o[F_ATIMER]&0x80u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if (o[F_ATIMER]&0x80u) cpu_time(16,16,20);                                      /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, andi.b */
    if (o[F_ATIMER]&0x80u) {o[F_ATIMER]=9;o[F_FRAME]=(uint8_t)((o[F_FRAME]+1u)&7u);}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(z,a0);SW(o,F_YVEL,(uint16_t)(W(o,F_YVEL)+8u));
    cpu_time(20,12,o[F_RENDER]&0x80u?12:10,12);                                     /* TONGARA-EXTRAS: 68000 time: addi.w, tst.b, bpl.w, jmp Draw_Sprite or Delete_Current_Sprite */
    if (!(o[F_RENDER]&0x80u)) {delete_current(z,a0);return;}               /* bpl.w loc_301D8 */
    draw(z,a0);
}
static void water_wall_301de(Z *z,uint32_t a0) {                          /* loc_301DE */
    uint8_t *o=P(z,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(z,a0);SW(o,F_YVEL,(uint16_t)(W(o,F_YVEL)+0x28u));
    uint16_t d0=RW(z,S3K_RAM_WATER_LEVEL);
    cpu_time(20,12,12,d0>=W(o,F_Y)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: addi.w, move.w, cmp.w, bhs.s */
    if (d0<W(o,F_Y)) cpu_time(12,20,16);                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.l, addq.b */
    if (d0<W(o,F_Y)) {SW(o,F_Y,d0);set_code(z,a0,S3K_ROM_LOC_3021C);o[F_ANIM]=(uint8_t)(o[F_ANIM]+4u);}
    cpu_time(12,o[F_RENDER]&0x80u?12:10);                                           /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
    if (!(o[F_RENDER]&0x80u)) cpu_time(12);                                         /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if (!(o[F_RENDER]&0x80u)) {delete_current(z,a0);return;}               /* loc_30202 */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
    animate_sprite(z,a0,S3K_ROM_ANI_HCZWATERWALL,0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    draw(z,a0);
}
static void water_wall_3021c(Z *z,uint32_t a0) {                          /* loc_3021C */
    cpu_time(12,P(z,a0)[F_RENDER]&0x80u?12:10);                                     /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
    if (!(P(z,a0)[F_RENDER]&0x80u)) cpu_time(12);                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if (!(P(z,a0)[F_RENDER]&0x80u)) {delete_current(z,a0);return;}
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
    animate_sprite(z,a0,S3K_ROM_ANI_HCZWATERWALL,0);
    cpu_time(12,P(z,a0)[F_ROUTINE]?10:12,12);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w, jmp Delete_Current_Sprite or Draw_Sprite */
    if (P(z,a0)[F_ROUTINE]) {delete_current(z,a0);return;}
    draw(z,a0);
}
static void water_wall_3023e(Z *z,uint32_t a0) {                          /* loc_3023E */
    cpu_time(12,P(z,a0)[F_RENDER]&0x80u?12:10);                                     /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
    if (!(P(z,a0)[F_RENDER]&0x80u)) cpu_time(12);                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if (!(P(z,a0)[F_RENDER]&0x80u)) {delete_current(z,a0);return;}
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_SpriteIrregularDelay */
    animate_sprite(z,a0,S3K_ROM_ANI_HCZWATERWALL,1);
    cpu_time(12,P(z,a0)[F_ROUTINE]?10:12,12);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w, jmp Delete_Current_Sprite or Draw_Sprite */
    if (P(z,a0)[F_ROUTINE]) {delete_current(z,a0);return;}
    draw(z,a0);
}
static void water_wall_30294(Z *z,uint32_t a0) {                          /* loc_30294 (vertical geyser: subtype != 0) */
    uint8_t *o=P(z,a0);const uint8_t *p1=P(z,S3K_RAM_PLAYER_1);
    uint16_t d0=(uint16_t)(W(p1,F_X)+0x30u-W(o,F_X));
    cpu_time(12,8,12,8,d0>=0x60?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_30294: move.w, addi.w, sub.w, cmpi.w, bhs.s */
    if (d0<0x60) {
        d0=(uint16_t)(W(p1,F_Y)+0x40u-W(o,F_Y));
        cpu_time(12,8,12,8,d0<0x10?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, sub.w, cmpi.w, blo.s */
        if (d0<0x10) {
            cpu_time(12,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_302BE: lea, move.w, jsr Queue_Kos_Module */
            queue_kos(z,S3K_ROM_ARTKOSM_HCZGEYSERVERT,(uint16_t)(S3K_ARTTILE_HCZGEYSER*32u));   /* loc_302BE */
            cpu_time(16,16,16,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.l */
            o[F_FRAME]=1;P(z,S3K_RAM_PLAYER_1)[F_OBJCTRL]=0x81;P(z,S3K_RAM_PLAYER_2)[F_OBJCTRL]=0x81;
            set_code(z,a0,S3K_ROM_LOC_302E6);water_wall_302e6(z,a0);return;
        }
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_302B8: jmp Delete_Sprite_If_Not_In_Range */
    delete_if_not_in_range(z,a0);                                          /* loc_302B8 */
}
static void water_wall_302e6(Z *z,uint32_t a0) {                          /* loc_302E6 */
    uint8_t *o=P(z,a0),*p1=P(z,S3K_RAM_PLAYER_1),*p2=P(z,S3K_RAM_PLAYER_2);
    cpu_time(12,*P(z,S3K_RAM_KOS_MODULES_LEFT)?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_302E6: tst.b, beq.s */
    if (*P(z,S3K_RAM_KOS_MODULES_LEFT)) {
        cpu_time(20,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: subi.w, subi.w, rts */
        SW(p1,F_Y,(uint16_t)(W(p1,F_Y)-8u));SW(p2,F_Y,(uint16_t)(W(p2,F_Y)-8u));return;
    }
    cpu_time(20,16,24,16,16,16,16,16,16,20);                                        /* TONGARA-EXTRAS: 68000 time: loc_302FA: ori.b to move.l */
    o[F_RENDER]|=4;SW(o,F_PRIORITY,0x300);set_map_art(o,S3K_ROM_MAP_HCZWATERWALL,arttile(S3K_ARTTILE_HCZGEYSER,2,0));   /* loc_302FA */
    o[F_WIDTH]=0x20;o[F_HEIGHT]=0x60;SW(o,0x30,0x60);p1[F_ANIM]=0x1c;p2[F_ANIM]=0x1c;
    set_code(z,a0,S3K_ROM_LOC_30338);water_wall_30338(z,a0);
}
static void water_wall_30338(Z *z,uint32_t a0) {                          /* loc_30338 */
    uint8_t *o=P(z,a0),*p1=P(z,S3K_RAM_PLAYER_1),*p2=P(z,S3K_RAM_PLAYER_2);
    cpu_time(12,W(o,0x30)?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_30338: tst.w, beq.s */
    if (W(o,0x30)) cpu_time(16,16);                                                 /* TONGARA-EXTRAS: 68000 time: subq.w, subq.w */
    if (W(o,0x30)) {SW(o,0x30,(uint16_t)(W(o,0x30)-1u));SW(o,F_Y,(uint16_t)(W(o,F_Y)-8u));}
    cpu_time(20,20,16,W(o,0x30)>0x28?10:12);                                        /* TONGARA-EXTRAS: 68000 time: loc_30346: subi.w, subi.w, cmpi.w, bhi.w */
    if (W(o,0x30)>0x28) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_303E8: rts */
    SW(p1,F_Y,(uint16_t)(W(p1,F_Y)-8u));SW(p2,F_Y,(uint16_t)(W(p2,F_Y)-8u));   /* loc_30346 */
    if (W(o,0x30)>0x28) return;
    cpu_time(16,16,20,4,20);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.l, moveq, jsr Play_SFX */
    p1[F_ANIM]=0x1a;p2[F_ANIM]=0x1a;set_code(z,a0,S3K_ROM_LOC_3041A);sfx(z,S3K_SFX_GEYSER);
    cpu_time(16,12,12,12,8,4);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, lea, move.w, move.w, subi.w, moveq */
    *P(z,S3K_RAM_PALETTE_CYCLE_COUNTERS)=1;
    uint32_t a3=S3K_ROM_BYTE_303EA;uint16_t d2=W(o,F_X),d3=(uint16_t)(W(o,F_Y)-0x80u);
    for (int d1=7;d1>=0;d1--) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_30390: jsr AllocateObjectAfterCurrent */
        uint32_t a1;int found=alloc_after(z,a0,&a1);
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_303E8: rts */
        if (!found) return;                                                /* locret_303E8 */
        cpu_time(20,24,16,16,8,4,4,12,8,4,4,12,16,16,16,16,16,12,d1?10:14);         /* TONGARA-EXTRAS: 68000 time: move.l to dbf */
        wall_debris_setup(z,a1,d2,d3,0x280,&a3,(uint8_t)d1);
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_303E8: rts */
}
static void water_wall_3041a(Z *z,uint32_t a0) {                          /* loc_3041A */
    uint8_t *o=P(z,a0);uint32_t a1;
    cpu_time(12,W(o,0x30)?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_3041A: tst.w, beq.s */
    if (W(o,0x30)) {
        cpu_time(16,16,W(o,0x30)==1?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, bne.s */
        SW(o,F_YVEL,0xf600);SW(o,0x30,(uint16_t)(W(o,0x30)-1u));
        if (W(o,0x30)==0) {
            cpu_time(20,8,16,16,16,16,8,16,16,16,16,16);                            /* TONGARA-EXTRAS: 68000 time: move.l to move.w */
            set_code(z,a0,S3K_ROM_LOC_3052A);
            for (int i=0;i<2;i++) {
                uint8_t *p=P(z,PLAYER(i));p[F_OBJCTRL]=0;SW(p,F_XVEL,0);SW(p,F_YVEL,0xf400);p[F_JUMPING]=0;
            }
            SW(o,F_YVEL,0xf800);
        }
    }
    cpu_time(20,20,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_30470: subi.w, subi.w, jsr MoveSprite2 */
    SW(P(z,S3K_RAM_PLAYER_1),F_Y,(uint16_t)(W(P(z,S3K_RAM_PLAYER_1),F_Y)-0xau));      /* loc_30470 */
    SW(P(z,S3K_RAM_PLAYER_2),F_Y,(uint16_t)(W(P(z,S3K_RAM_PLAYER_2),F_Y)-0xau));
    move_sprite2(z,a0);
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: addi.w, jsr AllocateObjectAfterCurrent */
    SW(o,F_YVEL,(uint16_t)(W(o,F_YVEL)+0x48u));
    int found=alloc_after(z,a0,&a1);
    cpu_time(found?12:10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.w */
    if (found) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Random_Number */
        uint32_t r=random_number(z);uint16_t d1=(uint16_t)r,d2=(uint16_t)r;
        cpu_time(4,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bsr.s sub_304DA */
        wall_chunk_setup(z,a0,a1,d2);
        cpu_time(20,8,18,12,16,4,20);                                               /* TONGARA-EXTRAS: 68000 time: addi.w, andi.w, lsl.w, move.w, move.w, move.w, jsr AllocateObjectAfterCurrent */
        uint8_t *q=P(z,a1);SW(q,F_X,(uint16_t)(W(q,F_X)+0x10u));
        d1=(uint16_t)((d1&0xfu)<<6);SW(q,F_XVEL,d1);SW(q,F_YVEL,0xf900);
        d2=(uint16_t)r;
        int found2=alloc_after(z,a0,&a1);
        cpu_time(found2?12:10);                                                     /* TONGARA-EXTRAS: 68000 time: bne.w */
        if (found2) {
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.s sub_304DA */
            wall_chunk_setup(z,a0,a1,d2);
            cpu_time(20,4,12,16);                                                   /* TONGARA-EXTRAS: 68000 time: subi.w, neg.w, move.w, move.w */
            q=P(z,a1);SW(q,F_X,(uint16_t)(W(q,F_X)-0x10u));
            d1=(uint16_t)(0u-d1);SW(q,F_XVEL,d1);SW(q,F_YVEL,0xf900);
        }
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_304D4: jmp Sprite_OnScreen_Test */
    onscreen(z,a0);                                                        /* loc_304D4 */
}
static void water_wall_3052a(Z *z,uint32_t a0) {                          /* loc_3052A */
    uint8_t *o=P(z,a0);
    cpu_time(12,(o[F_RENDER]&0x80u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_3052A: tst.b, bmi.s */
    if (o[F_RENDER]&0x80u) cpu_time(20);                                            /* TONGARA-EXTRAS: 68000 time: loc_3056E: jsr MoveSprite2 */
    if (o[F_RENDER]&0x80u) {move_sprite2(z,a0);
        cpu_time(20,12);                                                            /* TONGARA-EXTRAS: 68000 time: addi.w, jmp Sprite_OnScreen_Test */
        SW(o,F_YVEL,(uint16_t)(W(o,F_YVEL)+0x48u));onscreen(z,a0);return;}   /* loc_3056E */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, jsr Play_SFX */
    sfx(z,S3K_SFX_CMD_STOPSFX);
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, jsr Play_SFX */
    sfx(z,S3K_SFX_CMD_MUTEPSG);
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, jsr Play_SFX */
    sfx(z,S3K_SFX_CMD_STOPSFX);
    cpu_time(16,12,W(o,F_RESPAWN)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.w, beq.s */
    if (W(o,F_RESPAWN)) cpu_time(4,16);                                             /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    cpu_time(16,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_30560: move.w, move.l, rts */
    *P(z,S3K_RAM_PALETTE_CYCLE_COUNTERS)=0;clear_respawn(z,o);SW(o,0x30,0x1e);set_code(z,a0,S3K_ROM_LOC_30106);
}

/* ---- Obj_HCZCGZFan / Obj_HCZLargeFan -------------------------------------------------------------------------------- */
static void cgz_fan_3064e(Z *z,uint32_t a0);
static void cgz_fan_30850(Z *z,uint32_t a0);
static void cgz_fan_309cc(Z *z,uint32_t a0);
static void large_fan_3093c(Z *z,uint32_t a0);
static void large_fan_3097e(Z *z,uint32_t a0);

static void cgz_fan_setup(Z *z,uint32_t a1) {                             /* loc_30602 (a1 = the fan object) */
    uint8_t *q=P(z,a1);
    cpu_time(24,16,20,16,16,16,20,12,8,4,14,12,8,12,20,16);                         /* TONGARA-EXTRAS: 68000 time: move.l to move.l, rts */
    set_map_art(q,S3K_ROM_MAP_HCZFAN,arttile(S3K_ARTTILE_HCZMISC+0x41u,1,0));
    q[F_RENDER]|=4;SW(q,F_PRIORITY,0x200);q[F_WIDTH]=0x10;q[F_HEIGHT]=0xc;SW(q,0x40,W(q,F_X));
    uint16_t d0=(uint16_t)(((q[F_SUBTYPE]&0xfu)+8u)<<4);SW(q,0x36,d0);SW(q,0x38,(uint16_t)(d0+0x30u));
    set_code(z,a1,S3K_ROM_LOC_3064E);
}
static void obj_hcz_cgz_fan(Z *z,uint32_t a0) {                           /* Obj_HCZCGZFan */
    uint8_t *o=P(z,a0);uint32_t a1=a0;
    cpu_time(12,RW(z,S3K_RAM_COMPETITION_MODE)?10:12);                              /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (RW(z,S3K_RAM_COMPETITION_MODE)) {cgz_fan_309cc(z,a0);return;}
    cpu_time(4,12,o[F_SUBTYPE]&0x80u?8:10);                                         /* TONGARA-EXTRAS: 68000 time: movea.l, tst.b, bpl.s */
    if (o[F_SUBTYPE]&0x80u) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        int found=alloc_after(z,a0,&a1);
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if (!found) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
        if (!found) return;                                                /* bne.w locret_3064C */
        uint8_t *q=P(z,a1);
        cpu_time(20,20,20,20,20,24,16,16,16,16,16,12,12,8,4,12,20,20,20);           /* TONGARA-EXTRAS: 68000 time: move.l to bset */
        set_code(z,a0,S3K_ROM_LOC_30850);SW(q,F_X,W(o,F_X));SW(o,0x40,W(o,F_X));SW(q,F_Y,W(o,F_Y));
        SW(o,F_Y,(uint16_t)(W(o,F_Y)+0x1cu));set_map_art(o,S3K_ROM_MAP_HCZWATERRUSHBLOCK,arttile(S3K_ARTTILE_HCZMISC+0xau,2,0));
        o[F_WIDTH]=0x10;o[F_HEIGHT]=0x10;o[F_RENDER]=4;SW(o,F_PRIORITY,0x280);SW(o,0x3c,(uint16_t)a1);
        SW(o,0x3a,(uint16_t)((o[F_SUBTYPE]&0x30u)*2u));
        q[F_SUBTYPE]=o[F_SUBTYPE];q[F_SUBTYPE]&=(uint8_t)~0x20u;q[F_SUBTYPE]|=0x10u;
    }
    cgz_fan_setup(z,a1);
}
static void cgz_fan_player(Z *z,uint32_t a0,uint32_t a1) {                /* loc_3077E */
    uint8_t *o=P(z,a0),*p=P(z,a1);
    cpu_time(16,p[F_ROUTINE]>=4?10:12);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    if (p[F_ROUTINE]>=4) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (p[F_ROUTINE]>=4) return;
    uint16_t d0=(uint16_t)(W(p,F_X)-W(o,F_X)+0x18u);
    cpu_time(12,12,8,8,d0>=0x30?10:12);                                             /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
    if (d0>=0x30) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0>=0x30) return;
    uint16_t d1=(uint16_t)(P(z,S3K_RAM_OSCILLATING_TABLE)[0x16]+W(p,F_Y)+W(o,0x36));
    cpu_time(4,12,12,12,12,d1<W(o,F_Y)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, add.w, add.w, sub.w, bcs.s */
    if (d1<W(o,F_Y)) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if (d1<W(o,F_Y)) return;                                               /* bcs */
    d1=(uint16_t)(d1-W(o,F_Y));
    cpu_time(12,d1>=W(o,0x38)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
    if (d1>=W(o,0x38)) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    if (d1>=W(o,0x38)) return;
    cpu_time(12,p[F_OBJCTRL]?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (p[F_OBJCTRL]) cpu_time(16,16);                                              /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    if (p[F_OBJCTRL]) {SW(p,F_GVEL,1);return;}                             /* loc_3081E */
    uint16_t base=W(o,0x36);
    cpu_time(12,d1<base?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: sub.w, bcs.s */
    if (d1>=base) cpu_time(4,4);                                                    /* TONGARA-EXTRAS: 68000 time: not.w, add.w */
    if (d1>=base) {d1=(uint16_t)(d1-base);d1=(uint16_t)~d1;d1=(uint16_t)(d1+d1);}   /* sub.w / bcs loc_307C6 / not.w / add.w */
    else d1=(uint16_t)(d1-base);
    cpu_time(12,4,18,16,20,20,16,16,16,16,o[F_SUBTYPE]&0x40u?10:8);                 /* TONGARA-EXTRAS: 68000 time: add.w, neg.w, asr.w, add.w, bset, bclr, move.w, move.b, move.b, btst, bne.s */
    if (o[F_SUBTYPE]&0x40u) cpu_time(16,16,16);                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.b, rts */
    d1=(uint16_t)(d1+base);d1=(uint16_t)(0u-d1);d1=(uint16_t)((int16_t)d1>>6);
    SW(p,F_Y,(uint16_t)(W(p,F_Y)+d1));
    p[F_STATUS]|=ST_INAIR;p[F_STATUS]&=(uint8_t)~ST_ROLLJUMP;SW(p,F_YVEL,0);p[F_DJFLAG]=0;p[F_JUMPING]=0;
    if (o[F_SUBTYPE]&0x40u) {SW(p,F_GVEL,1);p[F_ANIM]=0xf;return;}         /* loc_30826 */
    cpu_time(16,12,p[F_FLIPANGLE]?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, bne.s */
    if (p[F_FLIPANGLE]) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(16,16,16,16,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.b, rts */
    SW(p,F_GVEL,1);
    if (p[F_FLIPANGLE]) return;
    p[F_FLIPANGLE]=1;p[F_ANIM]=0;p[F_FLIPSREM]=0x7f;p[F_FLIPSPEED]=8;
}
static void cgz_fan_bubble(Z *z,uint32_t a0) {
    uint32_t a1;uint8_t *o=P(z,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    int found=alloc_object(z,&a1);
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (!found) return;                                                    /* bne.s loc_30774 */
    uint8_t *q=P(z,a1);
    cpu_time(20,24,16,16,16,16,16,20,20);                                           /* TONGARA-EXTRAS: 68000 time: move.l to jsr Random_Number */
    set_code(z,a1,S3K_ROM_LOC_30834);set_map_art(q,S3K_ROM_MAP_BUBBLER,arttile(S3K_ARTTILE_BUBBLES,0,0));
    q[F_RENDER]=0x84;q[F_WIDTH]=4;q[F_WIDTH]=4;                            /* FixBugs=0: the height is never set */
    SW(q,F_PRIORITY,0x300);SW(q,F_X,W(o,F_X));
    uint16_t d0=(uint16_t)(random_number(z)&0xfu);d0=(uint16_t)(d0-8u);SW(q,F_X,(uint16_t)(W(q,F_X)+d0));
    cpu_time(8,4,16,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: andi.w, subq.w, add.w, move.w, move.w */
    SW(q,F_Y,W(o,F_Y));SW(q,F_YVEL,0xf800);
}
static void cgz_fan_3064e(Z *z,uint32_t a0) {                             /* loc_3064E */
    uint8_t *o=P(z,a0);
    int to_306a2=0;
    cpu_time(12,10,o[F_SUBTYPE]&0x20u?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.b, btst, beq.s */
    if (o[F_SUBTYPE]&0x20u) {
        cpu_time(12,*P(z,S3K_RAM_LEVEL_TRIGGER_ARRAY)?12:10);                       /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
        if (!*P(z,S3K_RAM_LEVEL_TRIGGER_ARRAY)) goto loc_30774;
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: bclr, bset */
        o[F_SUBTYPE]&=(uint8_t)~0x20u;o[F_SUBTYPE]|=0x10u;
    }
    cpu_time(12,o[0x42]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!o[0x42]) cpu_time(16,o[F_SUBTYPE]&0x10u?10:8);                             /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (o[0x42]) to_306a2=1;                                               /* loc_3066C */
    else if (o[F_SUBTYPE]&0x10u) to_306a2=0;
    else {
        SW(o,0x30,(uint16_t)(W(o,0x30)-1u));
        cpu_time(16,neg16(W(o,0x30))?8:10);                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if (neg16(W(o,0x30))) {
            SW(o,0x34,0);SW(o,0x30,2*60);
            int old=o[0x32]&1;o[0x32]^=1u;
            cpu_time(16,16,20,old?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bchg, beq.s */
            if (old) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: move.w */
            if (old) SW(o,0x30,3*60);
        }
        cpu_time(12,o[0x32]?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
        if (o[0x32]) to_306a2=1;                           /* loc_3069A */
    }
    if (to_306a2) {                                                        /* loc_306A2 */
        o[F_ATIMER]=(uint8_t)(o[F_ATIMER]-1u);
        cpu_time(16,o[F_ATIMER]&0x80u?12:10);                                       /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.w */
        if (!(o[F_ATIMER]&0x80u)) goto loc_30774;
        cpu_time(16,W(o,0x34)>=0x400?10:12);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w */
        if (W(o,0x34)>=0x400) goto loc_30774;
        cpu_time(20,20,10);                                                         /* TONGARA-EXTRAS: 68000 time: addi.w, move.b, bra.s */
        SW(o,0x34,(uint16_t)(W(o,0x34)+0x2au));o[F_ATIMER]=o[0x34];
    } else {                                                               /* loc_306C2 */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bsr.w */
        cgz_fan_player(z,a0,S3K_RAM_PLAYER_1);
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bsr.w */
        cgz_fan_player(z,a0,S3K_RAM_PLAYER_2);
        o[F_ATIMER]=(uint8_t)(o[F_ATIMER]-1u);
        cpu_time(16,o[F_ATIMER]&0x80u?12:10);                                       /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.w */
        if (!(o[F_ATIMER]&0x80u)) goto loc_306f2;
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        o[F_ATIMER]=0;
    }
    cpu_time(16,16,(uint8_t)(o[F_FRAME]+1u)>=5u?8:10);                              /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, blo.s */
    if ((uint8_t)(o[F_FRAME]+1u)>=5u) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: move.b */
    o[F_FRAME]=(uint8_t)(o[F_FRAME]+1u);                                   /* loc_306E0 */
    if (o[F_FRAME]>=5) o[F_FRAME]=0;
loc_306f2:
    cpu_time(12,o[F_RENDER]&0x80u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
    if (o[F_RENDER]&0x80u) {
        cpu_time(12,4,8,(P(z,S3K_RAM_LEVEL_FRAME_COUNTER)[1]+1u)&0xfu?10:8);        /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, andi.b, bne.s */
        if (!((P(z,S3K_RAM_LEVEL_FRAME_COUNTER)[1]+1u)&0xfu)) cpu_time(4,20);       /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if (((P(z,S3K_RAM_LEVEL_FRAME_COUNTER)[1]+1u)&0xfu)==0) sfx(z,S3K_SFX_FANSMALL);   /* loc_3070C follows */
    }
    cpu_time(16,o[F_SUBTYPE]&0x40u?8:10);                                           /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (o[F_SUBTYPE]&0x40u) {
        cpu_time(12,8,P(z,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&3u?10:8);                 /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
        if ((P(z,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&3u)==0) cgz_fan_bubble(z,a0);
    }
loc_30774:
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jmp Sprite_OnScreen_Test2 */
    onscreen2(z,a0,W(o,0x40));
}
static void cgz_fan_30834(Z *z,uint32_t a0) {                             /* loc_30834 (fan bubble) */
    cpu_time(12,12,RW(z,S3K_RAM_WATER_LEVEL)>=W(P(z,a0),F_Y)?10:8);                 /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhs.s */
    if (RW(z,S3K_RAM_WATER_LEVEL)>=W(P(z,a0),F_Y)) cpu_time(12);                    /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if (RW(z,S3K_RAM_WATER_LEVEL)>=W(P(z,a0),F_Y)) {delete_current(z,a0);return;}   /* bhs.s loc_3084A */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(z,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    draw(z,a0);
}
static void cgz_fan_30850(Z *z,uint32_t a0) {                             /* loc_30850 (the fan's block) */
    uint8_t *o=P(z,a0);uint32_t a1=ref(W(o,0x3c));uint8_t *q=P(z,a1);
    uint16_t d0=(uint16_t)(W(P(z,S3K_RAM_PLAYER_1),F_Y)-W(o,F_Y));
    int borrow=W(P(z,S3K_RAM_PLAYER_1),F_Y)<W(o,F_Y);
    cpu_time(12,12,12,borrow?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, sub.w, bcs.s */
    if (borrow) {
        cpu_time(8,(int16_t)d0>=-0x30?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
        if ((int16_t)d0>=-0x30) goto loc_308b8;                            /* loc_3088E */
        cpu_time(12,q[0x42]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (q[0x42]) cpu_time(16,16,4,20);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.b, moveq, jsr Play_SFX */
        if (q[0x42]) {q[0x42]=0;q[F_ATIMER]=0;sfx(z,S3K_SFX_FANLATCH);}
        cpu_time(12,W(o,0x30)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (W(o,0x30)) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: subq.w */
        if (W(o,0x30)) SW(o,0x30,(uint16_t)(W(o,0x30)-8u));                /* loc_308AE */
    } else {
        cpu_time(8,(int16_t)d0<0x20?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
        if ((int16_t)d0<0x20) goto loc_308b8;
        cpu_time(12,q[0x42]?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!q[0x42]) cpu_time(16,16,4,20);                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.w, moveq, jsr Play_SFX */
        if (!q[0x42]) {q[0x42]=1;SW(q,0x34,0);sfx(z,S3K_SFX_FANLATCH);}
        cpu_time(12,12,W(o,0x3a)!=W(o,0x30)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, beq.s */
        if (W(o,0x3a)!=W(o,0x30)) cpu_time(16,10);                                  /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
        if (W(o,0x3a)!=W(o,0x30)) SW(o,0x30,(uint16_t)(W(o,0x30)+8u));     /* loc_3087E */
    }
loc_308b8:
    cpu_time(12,16,o[F_STATUS]&ST_FACING?8:10);                                     /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
    if (o[F_STATUS]&ST_FACING) cpu_time(4);                                         /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,12,12);                                                             /* TONGARA-EXTRAS: 68000 time: add.w, move.w, move.w */
    d0=W(o,0x30);if (o[F_STATUS]&ST_FACING) d0=(uint16_t)(0u-d0);
    d0=(uint16_t)(d0+W(o,0x40));SW(o,F_X,d0);SW(q,F_X,d0);
    solid_full_obj(z,a0);
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jmp Sprite_OnScreen_Test2 */
    onscreen2(z,a0,W(o,0x40));
}
static void large_fan_loc_30926(Z *z,uint32_t a0) {
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: loc_30926: lea, move.w, jsr Queue_Kos_Module */
    queue_kos(z,S3K_ROM_ARTKOSM_HCZLARGEFAN,(uint16_t)(S3K_ARTTILE_HCZLARGEFAN*32u));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    set_code(z,a0,S3K_ROM_LOC_3093C);large_fan_3093c(z,a0);
}
static void obj_hcz_large_fan(Z *z,uint32_t a0) {                         /* Obj_HCZLargeFan */
    uint8_t *o=P(z,a0),*p1=P(z,S3K_RAM_PLAYER_1);
    uint16_t d0=(uint16_t)(W(p1,F_X)-0x20u);
    cpu_time(12,8,12,d0<W(o,F_X)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: Obj_HCZLargeFan: move.w, subi.w, cmp.w, blo.s */
    if (!(d0<W(o,F_X))) {                                                  /* blo.s loc_3091A */
        d0=(uint16_t)(W(p1,F_Y)-0x20u-W(o,F_Y));
        cpu_time(12,8,12,8,d0<0x40?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, sub.w, cmpi.w, blo.s */
        if (d0<0x40) {large_fan_loc_30926(z,a0);return;}
    }
    cpu_time(16,12);                                                                /* TONGARA-EXTRAS: 68000 time: loc_3091A: move.b, jmp Delete_Sprite_If_Not_In_Range */
    *P(z,S3K_RAM__UNKF7C7)=3;delete_if_not_in_range(z,a0);                 /* loc_3091A */
}
static void large_fan_3093c(Z *z,uint32_t a0) {                           /* loc_3093C */
    uint8_t *o=P(z,a0);
    cpu_time(12,*P(z,S3K_RAM_KOS_MODULES_LEFT)?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_3093C: tst.b, beq.s */
    if (*P(z,S3K_RAM_KOS_MODULES_LEFT)) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: rts */
    if (*P(z,S3K_RAM_KOS_MODULES_LEFT)) return;
    cpu_time(20,16,24,16,16,16,16,4,20);                                            /* TONGARA-EXTRAS: 68000 time: loc_30944: ori.b to moveq, jsr Play_SFX */
    o[F_RENDER]|=4;SW(o,F_PRIORITY,0x200);set_map_art(o,S3K_ROM_MAP_HCZLARGEFAN,arttile(S3K_ARTTILE_HCZLARGEFAN,1,0));
    o[F_WIDTH]=0x18;o[F_HEIGHT]=0x20;SW(o,0x30,8);sfx(z,S3K_SFX_FANLATCH);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    set_code(z,a0,S3K_ROM_LOC_3097E);large_fan_3097e(z,a0);
}
static void large_fan_3097e(Z *z,uint32_t a0) {                           /* loc_3097E */
    uint8_t *o=P(z,a0);
    cpu_time(12,W(o,0x30)?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_3097E: tst.w, beq.s */
    if (W(o,0x30)) cpu_time(16,16,W(o,0x30)==1?8:10);                               /* TONGARA-EXTRAS: 68000 time: addq.w, subq.w, bne.s */
    if (W(o,0x30)==1) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b */
    if (W(o,0x30)) {
        SW(o,F_Y,(uint16_t)(W(o,F_Y)+8u));SW(o,0x30,(uint16_t)(W(o,0x30)-1u));
        if (W(o,0x30)==0) *P(z,S3K_RAM__UNKF7C7)=0;
    }
    cpu_time(12,8,(P(z,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&0xfu)?10:8);                 /* TONGARA-EXTRAS: 68000 time: loc_30994: move.b, andi.b, bne.s */
    if (!(P(z,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&0xfu)) cpu_time(4,20);                /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if ((P(z,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&0xfu)==0) sfx(z,S3K_SFX_FANBIG);   /* loc_30994 */
    o[F_ATIMER]=(uint8_t)(o[F_ATIMER]-1u);                                 /* loc_309A6 */
    cpu_time(16,(o[F_ATIMER]&0x80u)?12:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_309A6: subq.b, bpl.w */
    if (o[F_ATIMER]&0x80u) {                                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,16,(uint8_t)(o[F_FRAME]+1u)<5?10:8);                         /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, blo.s */
        if ((uint8_t)(o[F_FRAME]+1u)>=5) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: move.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_309C6: jmp Sprite_OnScreen_Test */
    if (o[F_ATIMER]&0x80u) {
        o[F_ATIMER]=0;o[F_FRAME]=(uint8_t)(o[F_FRAME]+1u);
        if (o[F_FRAME]>=5) o[F_FRAME]=0;
    }
    onscreen(z,a0);                                                        /* loc_309C6 */
}
/* competition-mode CGZ fan */
static void cgz_fan_30a38(Z *z,uint32_t a0,uint32_t a1) {                /* sub_30A38 */
    uint8_t *o=P(z,a0),*p=P(z,a1);
    cpu_time(16,p[F_ROUTINE]>=4?10:12);                                             /* TONGARA-EXTRAS: 68000 time: sub_30A38: cmpi.b, bhs.w */
    if (p[F_ROUTINE]<4) cpu_time(12,p[F_OBJCTRL]?10:12);                            /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if (p[F_ROUTINE]>=4 || p[F_OBJCTRL]) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (p[F_ROUTINE]>=4 || p[F_OBJCTRL]) return;
    uint16_t d0=(uint16_t)(W(p,F_X)-W(o,F_X)+0x14u);
    cpu_time(12,12,8,8,d0>=0x28?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
    if (d0>=0x28) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0>=0x28) return;
    uint16_t d1=(uint16_t)(P(z,S3K_RAM_OSCILLATING_TABLE)[0x16]+W(p,F_Y)+W(o,0x36));
    cpu_time(4,12,12,12,12,d1<W(o,F_Y)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, add.w, add.w, sub.w, bcs.s */
    if (d1<W(o,F_Y)) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if (d1<W(o,F_Y)) return;
    d1=(uint16_t)(d1-W(o,F_Y));
    cpu_time(12,d1>=W(o,0x38)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
    if (d1>=W(o,0x38)) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    if (d1>=W(o,0x38)) return;
    uint16_t base=W(o,0x36);
    cpu_time(12,d1<base?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: sub.w, bcs.s */
    if (d1>=base) cpu_time(4,4);                                                    /* TONGARA-EXTRAS: 68000 time: not.w, add.w */
    cpu_time(12,4,18,16,20,20,16,16,16,16,12,p[F_FLIPANGLE]?10:8);                  /* TONGARA-EXTRAS: 68000 time: add.w, neg.w, asr.w, add.w, bset, bclr, move.w, move.b, move.b, move.w, tst.b, bne.s */
    if (!p[F_FLIPANGLE]) cpu_time(16,16,16,16);                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (d1>=base) {d1=(uint16_t)(d1-base);d1=(uint16_t)~d1;d1=(uint16_t)(d1+d1);}
    else d1=(uint16_t)(d1-base);
    d1=(uint16_t)(d1+base);d1=(uint16_t)(0u-d1);d1=(uint16_t)((int16_t)d1>>6);
    SW(p,F_Y,(uint16_t)(W(p,F_Y)+d1));
    p[F_STATUS]|=ST_INAIR;p[F_STATUS]&=(uint8_t)~ST_ROLLJUMP;SW(p,F_YVEL,0);p[F_DJFLAG]=0;p[F_JUMPING]=0;SW(p,F_GVEL,1);
    if (p[F_FLIPANGLE]) return;
    p[F_FLIPANGLE]=1;p[F_ANIM]=0;p[F_FLIPSREM]=0x7f;p[F_FLIPSPEED]=8;
}
static void cgz_fan_30a10(Z *z,uint32_t a0) {                             /* loc_30A10 */
    uint8_t *o=P(z,a0);
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_30A38 */
    cgz_fan_30a38(z,a0,S3K_RAM_PLAYER_1);
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_30A38 */
    cgz_fan_30a38(z,a0,S3K_RAM_PLAYER_2);
    cpu_time(16,16,(uint8_t)(o[F_FRAME]+1u)<3?10:8);                                /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, blo.s */
    if ((uint8_t)(o[F_FRAME]+1u)>=3) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: move.b */
    o[F_FRAME]=(uint8_t)(o[F_FRAME]+1u);if (o[F_FRAME]>=3) o[F_FRAME]=0;
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    draw(z,a0);
}
static void cgz_fan_309cc(Z *z,uint32_t a0) {                             /* loc_309CC */
    uint8_t *o=P(z,a0);
    cpu_time(24,16,20,16,16,16,12,8,4,14,12,8,12,20);                               /* TONGARA-EXTRAS: 68000 time: loc_309CC: move.l to move.l */
    set_map_art(o,S3K_ROM_MAP_CGZFAN,arttile(S3K_ARTTILE_CGZMISC,3,0));o[F_RENDER]|=4;SW(o,F_PRIORITY,0x200);
    o[F_WIDTH]=0x10;o[F_HEIGHT]=4;
    uint16_t d0=(uint16_t)(((o[F_SUBTYPE]&0xfu)+8u)<<4);SW(o,0x36,d0);SW(o,0x38,(uint16_t)(d0+0x30u));
    set_code(z,a0,S3K_ROM_LOC_30A10);cgz_fan_30a10(z,a0);
}

/* ---- Obj_HCZHandLauncher --------------------------------------------------------------------------------------------- */
static void hand_launcher_30b58(Z *z,uint32_t a0);
static void hand_launcher_30c06(Z *z,uint32_t a0);
static void hand_launcher_30dec(Z *z,uint32_t a0);
static void obj_hcz_hand_launcher(Z *z,uint32_t a0) {                     /* Obj_HCZHandLauncher */
    uint8_t *o=P(z,a0);uint32_t a1;
    cpu_time(20,16,24,16,16,16,20,16,16,20,20);                                     /* TONGARA-EXTRAS: 68000 time: ori.b to bset, jsr AllocateObjectAfterCurrent */
    o[F_RENDER]|=4;SW(o,F_PRIORITY,0x200);set_map_art(o,S3K_ROM_MAP_HCZHANDLAUNCHER,arttile(S3K_ARTTILE_HCZMISC+0x1au,1,0));
    o[F_WIDTH]=0x20;o[F_HEIGHT]=0x40;SW(o,0x32,W(o,F_Y));o[F_FRAME]=6;SW(o,0x30,0x50);o[F_STATUS]|=0x80u;
    int got=alloc_after(z,a0,&a1);
    cpu_time(got?8:10);                                                             /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (got) {
        cpu_time(20,24,16,20,16,16,16,20,20,12);                                    /* TONGARA-EXTRAS: 68000 time: move.l to move.w a0 */
        uint8_t *q=P(z,a1);
        set_code(z,a1,S3K_ROM_LOC_30DEC);set_map_art(q,S3K_ROM_MAP_HCZHANDLAUNCHER,arttile(S3K_ARTTILE_HCZMISC+0x1au,1,0));
        q[F_RENDER]=o[F_RENDER];q[F_WIDTH]=0x20;q[F_WIDTH]=0x30;           /* FixBugs=0: overwrites the width, the height stays 0 */
        SW(q,F_PRIORITY,0x280);SW(q,F_X,W(o,F_X));SW(q,F_Y,W(o,F_Y));SW(q,0x3c,(uint16_t)a0);
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_30B52: move.l */
    set_code(z,a0,S3K_ROM_LOC_30B58);hand_launcher_30b58(z,a0);            /* loc_30B52 */
}
static void hand_launcher_30c8c(Z *z,uint32_t a0,uint32_t a1,unsigned d6) {   /* sub_30C8C */
    uint8_t *o=P(z,a0),*p=P(z,a1);uint8_t bit=(uint8_t)(1u<<(d6&7u));
    cpu_time(16,(o[0x35]&bit)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: sub_30C8C: bclr, beq.s */
    if (o[0x35]&bit) {
        cpu_time(16,16,16,16,(o[F_STATUS]&ST_FACING)?8:10);                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, btst, beq.s */
        if (o[F_STATUS]&ST_FACING) cpu_time(16,16);                                 /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
        cpu_time(16,16,20,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_30CB4: move.b, move.b, bclr, bclr, rts */
        o[0x35]&=(uint8_t)~bit;
        SW(p,F_GVEL,0x1000);SW(p,F_XVEL,0x1000);SW(p,F_YVEL,0);
        if (o[F_STATUS]&ST_FACING) {SW(p,F_GVEL,(uint16_t)(0u-W(p,F_GVEL)));SW(p,F_XVEL,(uint16_t)(0u-W(p,F_XVEL)));}
        p[F_ANIM]=0;p[F_OBJCTRL]=0;p[F_STATUS]&=(uint8_t)~ST_ONOBJ;o[F_STATUS]&=(uint8_t)~bit;return;
    }
    cpu_time(16,(o[F_STATUS]&bit)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_30CCC: bclr, beq.s */
    if (o[F_STATUS]&bit) cpu_time(20,20);                                           /* TONGARA-EXTRAS: 68000 time: bclr, bset */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_30CDE: rts */
    if (o[F_STATUS]&bit) {o[F_STATUS]&=(uint8_t)~bit;p[F_STATUS]&=(uint8_t)~ST_ONOBJ;p[F_STATUS]|=ST_INAIR;}   /* loc_30CCC */
}
static void hand_launcher_30c7c(Z *z,uint32_t a0) {                       /* sub_30C7C */
    cpu_time(8,4,18);                                                               /* TONGARA-EXTRAS: 68000 time: sub_30C7C: lea, moveq, bsr.w sub_30C8C */
    hand_launcher_30c8c(z,a0,S3K_RAM_PLAYER_1,3);
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    hand_launcher_30c8c(z,a0,S3K_RAM_PLAYER_2,4);
}
static void hand_launcher_30cf8(Z *z,uint32_t a0,uint32_t a1,unsigned d6,uint8_t d0) {   /* sub_30CF8 */
    uint8_t *o=P(z,a0),*p=P(z,a1);uint8_t bit=(uint8_t)(1u<<(d6&7u));
    cpu_time(12,(o[0x35]&bit)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: sub_30CF8: btst, beq.s */
    if (o[0x35]&bit) {
        cpu_time(8,(d0&BTN_ABC)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: andi.b, beq.s */
        if (!(d0&BTN_ABC)) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_30D4C: rts */
        d0&=BTN_ABC;if (!d0) return;
        cpu_time(16,16,16,16,16,16,(o[F_STATUS]&ST_FACING)?8:10);                   /* TONGARA-EXTRAS: 68000 time: bclr, bclr, move.w, move.w, move.w, btst, beq.s */
        if (o[F_STATUS]&ST_FACING) cpu_time(16,16);                                 /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
        o[0x35]&=(uint8_t)~bit;o[F_STATUS]&=(uint8_t)~bit;
        SW(p,F_GVEL,0x800);SW(p,F_XVEL,0x800);SW(p,F_YVEL,0xfc00);
        if (o[F_STATUS]&ST_FACING) {SW(p,F_GVEL,(uint16_t)(0u-W(p,F_GVEL)));SW(p,F_XVEL,(uint16_t)(0u-W(p,F_XVEL)));}
        cpu_time(16,20,20,12,o[0x35]?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_30D2E: move.b, bclr, bset, tst.b, bne.s */
        if (!o[0x35]) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_30D4C: rts */
        p[F_OBJCTRL]=0;p[F_STATUS]&=(uint8_t)~ST_ONOBJ;p[F_STATUS]|=ST_INAIR;
        if (!o[0x35]) o[0x34]=0;
        return;
    }
    cpu_time(12,(o[F_STATUS]&bit)?12:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_30D4E: btst, beq.w */
    if (!(o[F_STATUS]&bit)) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: locret_30DEA: rts */
    if (!(o[F_STATUS]&bit)) return;                                        /* loc_30D4E */
    cpu_time(12,o[0x34]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!o[0x34]) {
        uint16_t t=(uint16_t)(W(p,F_X)+8u-W(o,F_X));
        cpu_time(12,8,12,8,t>=2*8?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, sub.w, cmpi.w, bhs.s */
        if (t>=2*8) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_30DEA: rts */
        if (t>=2*8) return;
    }
    cpu_time(12,p[F_OBJCTRL]?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_30D6E: tst.b, bne.s */
    if (p[F_OBJCTRL]) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: locret_30DEA: rts */
    if (p[F_OBJCTRL]) return;                                              /* loc_30D6E */
    cpu_time(12,RW(z,S3K_RAM_DEBUG_PLACEMENT_MODE)?10:8);                           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (RW(z,S3K_RAM_DEBUG_PLACEMENT_MODE)) cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: locret_30DEA: rts */
    if (RW(z,S3K_RAM_DEBUG_PLACEMENT_MODE)) return;
    cpu_time(16,4,20);                                                              /* TONGARA-EXTRAS: 68000 time: bset, moveq, jsr Play_SFX */
    o[0x35]|=bit;sfx(z,S3K_SFX_ROLL);
    cpu_time(16,16,16,20,20,LG(p,0)==S3K_ROM_OBJ_TAILS?8:10);                       /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, bclr, cmpi.l, bne.s */
    if (LG(p,0)==S3K_ROM_OBJ_TAILS) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16,20,20,16,16,20,16,(o[F_STATUS]&ST_FACING)?8:10);                    /* TONGARA-EXTRAS: 68000 time: loc_30DAC: move.b, bclr, move.w, subq.w, move.w, bclr, btst, beq.s */
    if (o[F_STATUS]&ST_FACING) cpu_time(16,16,20);                                  /* TONGARA-EXTRAS: 68000 time: addq.w, neg.w, bset */
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_30DE4: move.b, rts */
    p[F_ANIM]=0;p[F_YRAD]=0x13;p[F_XRAD]=9;p[F_STATUS]&=(uint8_t)~ST_ROLL;
    if (LG(p,0)==S3K_ROM_OBJ_TAILS) p[F_YRAD]=0xf;
    p[F_OBJCTRL]=1;p[F_STATUS]&=(uint8_t)~ST_PUSH;SW(p,F_X,W(o,F_X));SW(p,F_X,(uint16_t)(W(p,F_X)-2u));
    SW(p,F_GVEL,0x1000);p[F_STATUS]&=(uint8_t)~ST_FACING;
    if (o[F_STATUS]&ST_FACING) {
        SW(p,F_X,(uint16_t)(W(p,F_X)+2*2u));SW(p,F_GVEL,(uint16_t)(0u-W(p,F_GVEL)));p[F_STATUS]|=ST_FACING;
    }
    o[0x34]=1;
}
static void hand_launcher_30ce0(Z *z,uint32_t a0) {                       /* sub_30CE0 */
    cpu_time(8,4,12,18);                                                            /* TONGARA-EXTRAS: 68000 time: sub_30CE0: lea, moveq, move.b, bsr.w sub_30CF8 */
    hand_launcher_30cf8(z,a0,S3K_RAM_PLAYER_1,3,*P(z,S3K_RAM_CTRL_1_PRESSED_LOGICAL));
    cpu_time(8,4,12);                                                               /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.b */
    hand_launcher_30cf8(z,a0,S3K_RAM_PLAYER_2,4,*P(z,S3K_RAM_CTRL_2_PRESSED_LOGICAL));
}
static void hand_launcher_solid(Z *z,uint32_t a0) {
    solid_top(z,a0,0x20,0x11,W(P(z,a0),F_X));
}
static void hand_launcher_30b58(Z *z,uint32_t a0) {                       /* loc_30B58 */
    uint8_t *o=P(z,a0);
    uint16_t d1=(uint16_t)(W(o,F_X)-0x20u);
    uint16_t d0=(uint16_t)(W(P(z,S3K_RAM_PLAYER_1),F_X)-d1);
    int near=(d0<0x40);
    cpu_time(12,8,12,4,8,near?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_30B58: move.w, subi.w, move.w, sub.w, cmpi.w, blo.s */
    if (!near) cpu_time(12,4,8,(uint16_t)(W(P(z,S3K_RAM_PLAYER_2),F_X)-d1)<0x40?8:10);/* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmpi.w, bhs.s */
    if (!near) {d0=(uint16_t)(W(P(z,S3K_RAM_PLAYER_2),F_X)-d1);near=(d0<0x40);}
    if (!near) {                                                           /* loc_30BD6 */
        cpu_time(16,W(o,0x30)==0x50?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_30BD6: cmpi.w, beq.s */
        if (W(o,0x30)!=0x50) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: addq.w */
        if (W(o,0x30)!=0x50) SW(o,0x30,(uint16_t)(W(o,0x30)+8u));
    } else {
        int to_30bd0=1;
        cpu_time(12,o[0x34]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_30B78: tst.b, beq.s */
        if (o[0x34]) {                                                     /* loc_30B78 */
            cpu_time(16,16,12,W(o,0x36)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w, tst.w, beq.s */
            if (W(o,0x36)) {                                                        /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,10);                                                    /* TONGARA-EXTRAS: 68000 time: subq.w, bra.s */
            } else {                                                                /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,W(o,0x30)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_30B96: tst.w, beq.s */
                if (W(o,0x30)) cpu_time(16,10);                                     /* TONGARA-EXTRAS: 68000 time: subq.w, bra.s */
                else cpu_time(20,16,10);                                            /* TONGARA-EXTRAS: 68000 time: loc_30BA2: move.l, move.w, bra.s */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            o[F_FRAME]=7;SW(o,F_PRIORITY,0x80);
            if (W(o,0x36)) SW(o,0x36,(uint16_t)(W(o,0x36)-1u));
            else if (W(o,0x30)) SW(o,0x30,(uint16_t)(W(o,0x30)-8u));
            else {set_code(z,a0,S3K_ROM_LOC_30C06);SW(o,0x36,60-1);}
        } else {                                                           /* loc_30BB0 */
            cpu_time(16,16,16,16,W(o,0x30)>0x18?8:10);                              /* TONGARA-EXTRAS: 68000 time: loc_30BB0: move.w, move.b, move.w, cmpi.w, bls.s */
            if (W(o,0x30)>0x18) cpu_time(16,10);                                    /* TONGARA-EXTRAS: 68000 time: subq.w, bra.s */
            SW(o,0x36,20-1);o[F_FRAME]=6;SW(o,F_PRIORITY,0x200);
            if (W(o,0x30)>0x18) {SW(o,0x30,(uint16_t)(W(o,0x30)-8u));to_30bd0=0;}
        }
        if (to_30bd0) cpu_time(18);                                                 /* TONGARA-EXTRAS: 68000 time: loc_30BD0: bsr.w sub_30CE0 */
        if (to_30bd0) hand_launcher_30ce0(z,a0);                           /* loc_30BD0 */
        if (to_30bd0) cpu_time(10);                                                 /* TONGARA-EXTRAS: 68000 time: bra.s */
    }
    cpu_time(12,12,12,8,8,12,20);                                                   /* TONGARA-EXTRAS: 68000 time: loc_30BE2: move.w, add.w, move.w, move.w, move.w, move.w, jsr SolidObjectTop */
    SW(o,F_Y,(uint16_t)(W(o,0x30)+W(o,0x32)));                             /* loc_30BE2 */
    hand_launcher_solid(z,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    onscreen(z,a0);
}
static void hand_launcher_30c06(Z *z,uint32_t a0) {                       /* loc_30C06 */
    uint8_t *o=P(z,a0);
    cpu_time(12,W(o,0x36)?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_30C06: tst.w, beq.s */
    if (W(o,0x36)) cpu_time(16,18);                                                 /* TONGARA-EXTRAS: 68000 time: subq.w, bsr.w sub_30CE0 */
    if (W(o,0x36)) {SW(o,0x36,(uint16_t)(W(o,0x36)-1u));hand_launcher_30ce0(z,a0);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
    }
    else if (W(o,0x30)==0x50) {
        cpu_time(16,8,16,20,4,20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_30C16: cmpi.w, bne.s, move.b, move.l, moveq, jsr Play_SFX */
        o[0x34]=0;set_code(z,a0,S3K_ROM_LOC_30B58);sfx(z,S3K_SFX_DASH);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
    } else {                                                               /* loc_30C34 */
        cpu_time(16,10,16,W(o,0x30)==0x18?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_30C16: cmpi.w, bne.s, loc_30C34: cmpi.w, bne.s */
        if (W(o,0x30)==0x18) cpu_time(18);                                          /* TONGARA-EXTRAS: 68000 time: bsr.w sub_30C7C */
        if (W(o,0x30)==0x18) {hand_launcher_30c7c(z,a0);
            cpu_time(16,16);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
            o[F_FRAME]=6;SW(o,F_PRIORITY,0x200);}
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: loc_30C4C: addq.w */
        SW(o,0x30,(uint16_t)(W(o,0x30)+8u));                               /* loc_30C4C */
    }
    cpu_time(12,12,12,16,W(o,0x30)>0x18?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_30C50: move.w, add.w, move.w, cmpi.w, bhi.s */
    SW(o,F_Y,(uint16_t)(W(o,0x30)+W(o,0x32)));                             /* loc_30C50 */
    if (W(o,0x30)<=0x18) cpu_time(8,8,12,20);                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, jsr SolidObjectTop */
    if (W(o,0x30)<=0x18) hand_launcher_solid(z,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_30C76: jmp Sprite_OnScreen_Test */
    onscreen(z,a0);
}
static void hand_launcher_30dec(Z *z,uint32_t a0) {                       /* loc_30DEC */
    uint8_t *o=P(z,a0),*q=P(z,ref(W(o,0x3c)));
    cpu_time(12,20,16,W(q,0x30)>0x18?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_30DEC: movea.w, move.w, cmpi.w, bls.s */
    if (W(q,0x30)>0x18) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
    SW(o,F_Y,W(q,F_Y));
    if (W(q,0x30)>0x18) return;
    cpu_time(16,16,(uint8_t)(o[F_FRAME]+1u)<6?10:8);                                /* TONGARA-EXTRAS: 68000 time: loc_30E00: addq.b, cmpi.b, blo.s */
    if ((uint8_t)(o[F_FRAME]+1u)>=6) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_30E12: jmp Sprite_OnScreen_Test */
    o[F_FRAME]=(uint8_t)(o[F_FRAME]+1u);if (o[F_FRAME]>=6) o[F_FRAME]=0;   /* loc_30E00 */
    onscreen(z,a0);
}

/* ---- Obj_HCZConveyorBelt / Obj_HCZConveryorSpike --------------------------------------------------------------------- */
static void conveyor_belt_311c4(Z *z,uint32_t a0);
static void conveyor_spike_315d2(Z *z,uint32_t a0);
static void conveyor_spike_31580(Z *z,uint32_t a0);
static void conveyor_spike_3159e(Z *z,uint32_t a0);
static void conveyor_spike_315ee(Z *z,uint32_t a0);
static void conveyor_spike_31626(Z *z,uint32_t a0);

static void obj_hcz_conveyor_belt(Z *z,uint32_t a0) {                     /* Obj_HCZConveyorBelt */
    uint8_t *o=P(z,a0);uint8_t *arr=P(z,S3K_RAM_CONVEYOR_BELT_LOAD_ARRAY)+o[F_SUBTYPE];
    cpu_time(8,4,12,14,*arr?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.b, tst.b, beq.s */
    if (*arr) {                                                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,W(o,F_RESPAWN)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if (W(o,F_RESPAWN)) cpu_time(4,16);                                         /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (*arr) {delete_with_respawn(z,a0);return;}                          /* loc_31180 */
    cpu_time(18,8,10,12,8,12,16,o[F_STATUS]&ST_FACING?10:8);                        /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, lsl.w, lea, move.w, move.w, btst, bne.s */
    if (!(o[F_STATUS]&ST_FACING)) cpu_time(4);                                      /* TONGARA-EXTRAS: 68000 time: subq.w */
    cpu_time(12,8,12,16,o[F_STATUS]&ST_FACING?8:10);                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, btst, beq.s */
    if (o[F_STATUS]&ST_FACING) cpu_time(4);                                         /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.l */
    *arr=1;
    uint32_t a1=S3K_ROM_WORD_31124+(uint32_t)((o[F_SUBTYPE]&0xfu)<<2);
    uint16_t d0=rom16(z,a1);SW(o,0x3c,d0);
    if (!(o[F_STATUS]&ST_FACING)) d0=(uint16_t)(d0-8u);
    SW(o,0x40,d0);
    d0=rom16(z,a1+2u);SW(o,0x3e,d0);
    if (o[F_STATUS]&ST_FACING) d0=(uint16_t)(d0+8u);
    SW(o,0x42,d0);
    set_code(z,a0,S3K_ROM_LOC_311C4);conveyor_belt_311c4(z,a0);
}
static void conveyor_belt_player_frame(Z *z,uint32_t a1) {                /* moveq #0,d0 / move.b mapping_frame(a1),d0 / Perform_Player_DPLC */
    player_dplc(z,a1);
}
static void conveyor_belt_3145a(Z *z,uint32_t a0,uint32_t a1,uint8_t *a2) {   /* sub_3145A */
    uint8_t *o=P(z,a0),*p=P(z,a1);uint8_t d0;
    cpu_time(12,W(p,F_GVEL)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (W(p,F_GVEL)==0) {
        d0=a2[4];
        cpu_time(12,d0?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
        if (d0) {
            cpu_time(d0&0x80u?8:10,8);                                              /* TONGARA-EXTRAS: 68000 time: bpl.s, addi.b or subi.b */
            if (d0&0x80u) {                                                         /* TONGARA-EXTRAS: 68000 time */
                cpu_time(d0+6u>0xffu?8:10);                                         /* TONGARA-EXTRAS: 68000 time: bcc.s */
                if (d0+6u>0xffu) cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: moveq */
                cpu_time(10);                                                       /* TONGARA-EXTRAS: 68000 time: bra.s */
            } else {                                                                /* TONGARA-EXTRAS: 68000 time */
                cpu_time(d0<6u?8:10);                                               /* TONGARA-EXTRAS: 68000 time: bcc.s */
                if (d0<6u) cpu_time(4);                                             /* TONGARA-EXTRAS: 68000 time: moveq */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.b */
            if (d0&0x80u) {unsigned s=(unsigned)d0+6u;d0=(uint8_t)s;if (s>0xffu) d0=0;}   /* addi.b / bcc */
            else {int borrow=d0<6u;d0=(uint8_t)(d0-6u);if (borrow) d0=0;}                   /* subi.b / bcc */
            a2[4]=d0;
        }
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
    } else {                                                               /* loc_31480 */
        SW(p,F_GVEL,0);d0=(uint8_t)(a2[4]-0x80u);
        cpu_time(16,12,8,d0?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: clr.w, move.b, subi.b, beq.s */
        if (d0) {
            cpu_time(d0&0x80u?8:10,8);                                              /* TONGARA-EXTRAS: 68000 time: bpl.s, addi.b or subi.b */
            if (d0&0x80u) {                                                         /* TONGARA-EXTRAS: 68000 time */
                cpu_time(d0+6u>0xffu?8:10);                                         /* TONGARA-EXTRAS: 68000 time: bcc.s */
                if (d0+6u>0xffu) cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: moveq */
                cpu_time(10);                                                       /* TONGARA-EXTRAS: 68000 time: bra.s */
            } else {                                                                /* TONGARA-EXTRAS: 68000 time */
                cpu_time(d0<6u?8:10);                                               /* TONGARA-EXTRAS: 68000 time: bcc.s */
                if (d0<6u) cpu_time(4);                                             /* TONGARA-EXTRAS: 68000 time: moveq */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,12);                                                         /* TONGARA-EXTRAS: 68000 time: addi.b, move.b */
            if (!(d0&0x80u)) {int borrow=d0<6u;d0=(uint8_t)(d0-6u);if (borrow) d0=0;}
            else {unsigned s=(unsigned)d0+6u;d0=(uint8_t)s;if (s>0xffu) d0=0;}
            d0=(uint8_t)(d0+0x80u);a2[4]=d0;
        }
    }
    cpu_time(4,12,14,12,14,12,8,14,4,12,12,16);                                     /* TONGARA-EXTRAS: 68000 time: moveq to rts */
    d0=(uint8_t)(a2[4]>>4);d0=(uint8_t)(d0+a2[8]);                         /* loc_314AA */
    p[F_FRAME]=rom8(z,S3K_ROM_BYTE_314D2+d0);
    uint16_t d1=(uint16_t)(int16_t)(int8_t)rom8(z,S3K_ROM_BYTE_314F2+(d0&0xfu));
    SW(p,F_Y,(uint16_t)(d1+W(o,F_Y)));
}
static void conveyor_belt_player(Z *z,uint32_t a0,uint32_t a1,uint8_t *a2,uint16_t d1) {   /* sub_31226 */
    uint8_t *o=P(z,a0),*p=P(z,a1);
    cpu_time(8,a2[0]?12:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
    if (!a2[0]) goto loc_31322;
    cpu_time(12,RW(z,S3K_RAM_DEBUG_PLACEMENT_MODE)?10:12);                          /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (!RW(z,S3K_RAM_DEBUG_PLACEMENT_MODE)) cpu_time(16,p[F_ROUTINE]>=4?10:12);    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    if (RW(z,S3K_RAM_DEBUG_PLACEMENT_MODE) || p[F_ROUTINE]>=4) goto loc_312d4;
    cpu_time(10,d1&0x0400u?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (d1&0x0400u) {                                                      /* button_left+8 */
        SW(p,F_X,(uint16_t)(W(p,F_X)-1u));a2[6]=(uint8_t)(a2[6]-1u);
        cpu_time(16,16,a2[6]&0x80u?8:10);                                           /* TONGARA-EXTRAS: 68000 time: subq.w, subq.b, bpl.s */
        if (a2[6]&0x80u) cpu_time(16,20,20);                                        /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, andi.b */
        if (a2[6]&0x80u) {a2[6]=7;a2[8]=(uint8_t)(a2[8]+0x10u);a2[8]&=0x10u;}
    }
    cpu_time(10,d1&0x0800u?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (d1&0x0800u) {                                                      /* loc_31260 */
        SW(p,F_X,(uint16_t)(W(p,F_X)+1u));a2[6]=(uint8_t)(a2[6]-1u);
        cpu_time(16,16,a2[6]&0x80u?8:10);                                           /* TONGARA-EXTRAS: 68000 time: addq.w, subq.b, bpl.s */
        if (a2[6]&0x80u) cpu_time(16,20,20);                                        /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, andi.b */
        if (a2[6]&0x80u) {a2[6]=7;a2[8]=(uint8_t)(a2[8]+0x10u);a2[8]&=0x10u;}
    }
    cpu_time(8,d1&BTN_ABC?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: andi.w, bne.w */
    if (d1&BTN_ABC) {                                                      /* loc_312C0 */
        cpu_time(16,16,p[F_STATUS]&ST_UNDERWATER?8:10);                             /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
        if (p[F_STATUS]&ST_UNDERWATER) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: move.w */
        SW(p,F_YVEL,0xfb00);
        if (p[F_STATUS]&ST_UNDERWATER) SW(p,F_YVEL,0xfe00);
    } else {
        cpu_time(4,16,o[F_STATUS]&ST_FACING?8:10);                                  /* TONGARA-EXTRAS: 68000 time: moveq, btst, beq.s */
        if (o[F_STATUS]&ST_FACING) cpu_time(4);                                     /* TONGARA-EXTRAS: 68000 time: neg.w */
        uint16_t d0=2;if (o[F_STATUS]&ST_FACING) d0=(uint16_t)(0u-d0);
        SW(p,F_X,(uint16_t)(W(p,F_X)+d0));d0=W(p,F_X);
        cpu_time(16,12,12,d0<W(o,0x40)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: add.w, move.w, cmp.w, blo.s */
        if (d0>=W(o,0x40)) cpu_time(12,d0>=W(o,0x42)?10:8);                         /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
        if (d0>=W(o,0x40) && d0<W(o,0x42)) {
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w sub_3145A */
            conveyor_belt_3145a(z,a0,a1,a2);
            cpu_time(4,12,12,20);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.l, jsr Perform_Player_DPLC */
            conveyor_belt_player_frame(z,a1);
            cpu_time(12,16);                                                        /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
            return;
        }
    }
loc_312d4:
    cpu_time(12,16,16,p[F_STATUS]&ST_UNDERWATER?8:10);                              /* TONGARA-EXTRAS: 68000 time: clr.b, move.b, btst, beq.s */
    if (p[F_STATUS]&ST_UNDERWATER) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(20,20,16,16,16,16,20,20,16,16);                                        /* TONGARA-EXTRAS: 68000 time: andi.b to rts */
    a2[0]=0;a2[2]=60;if (p[F_STATUS]&ST_UNDERWATER) a2[2]=90;
    p[F_OBJCTRL]&=0xfcu;p[F_STATUS]|=ST_INAIR;p[F_JUMPING]=1;p[F_YRAD]=0xe;p[F_XRAD]=7;p[F_ANIM]=2;
    p[F_STATUS]|=ST_ROLL;p[F_STATUS]&=(uint8_t)~ST_ROLLJUMP;p[F_FLIPANGLE]=0;
    return;
loc_31322:
    cpu_time(12,a2[2]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (a2[2]) cpu_time(16,16);                                                     /* TONGARA-EXTRAS: 68000 time: subq.b, rts */
    if (a2[2]) {a2[2]=(uint8_t)(a2[2]-1u);return;}
    {
        uint16_t d0=W(p,F_X);
        int dbg=RW(z,S3K_RAM_DEBUG_PLACEMENT_MODE)!=0,routine=p[F_ROUTINE]>=4,control=p[F_OBJCTRL]!=0; /* TONGARA-EXTRAS: 68000 time */
        (void)dbg;(void)routine;(void)control;                                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,d0<W(o,0x40)?10:12);                                         /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.w */
        if (d0>=W(o,0x40)) cpu_time(12,d0>=W(o,0x42)?10:12);                        /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.w */
        if (d0<W(o,0x40) || d0>=W(o,0x42)) cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: rts */
        if (d0<W(o,0x40) || d0>=W(o,0x42)) return;
        cpu_time(16,W(p,F_GVEL)==1?10:12);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.w */
        if (W(p,F_GVEL)==1) {                                              /* loc_313D6 */
            d0=(uint16_t)(W(o,F_Y)-0x14u);
            cpu_time(12,8,12,d0>=W(p,F_Y)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, cmp.w, bhs.s */
            if (d0>=W(p,F_Y)) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
            if (d0>=W(p,F_Y)) return;
            d0=(uint16_t)(d0+0x10u);
            cpu_time(8,12,d0<W(p,F_Y)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: addi.w, cmp.w, blo.s */
            if (d0<W(p,F_Y)) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
            if (d0<W(p,F_Y)) return;
            cpu_time(12,dbg?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
            if (!dbg) {                                                             /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,routine?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
                if (!routine) cpu_time(12,control?10:8);                            /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if (dbg || routine || control) cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: rts */
            if (RW(z,S3K_RAM_DEBUG_PLACEMENT_MODE) || p[F_ROUTINE]>=4 || p[F_OBJCTRL]) return;
            cpu_time(16,16,16,20,12,8,12,16,16,16,16,16,16,12,4,12,12,20);          /* TONGARA-EXTRAS: 68000 time: clr.w to jsr Perform_Player_DPLC */
            SW(p,F_XVEL,0);SW(p,F_YVEL,0);SW(p,F_GVEL,0);p[F_RENDER]&=0xfcu;
            SW(p,F_Y,(uint16_t)(W(o,F_Y)-0x14u));p[F_ANIM]=0;p[F_OBJCTRL]=3;p[F_FRAME]=0x65;
            a2[4]=0x80;a2[6]=0;a2[8]=0;a2[0]=1;conveyor_belt_player_frame(z,a1);
            cpu_time(12,16);                                                        /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
            return;
        }
        d0=(uint16_t)(W(o,F_Y)+0x14u);
        cpu_time(12,8,12,d0>=W(p,F_Y)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bhs.s */
        if (d0>=W(p,F_Y)) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
        if (d0>=W(p,F_Y)) return;
        d0=(uint16_t)(d0+0x10u);
        cpu_time(8,12,d0<W(p,F_Y)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: addi.w, cmp.w, blo.s */
        if (d0<W(p,F_Y)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
        if (d0<W(p,F_Y)) return;
        cpu_time(12,dbg?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!dbg) {                                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,routine?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
            if (!routine) {                                                         /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,control?10:8);                                          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
                if (!control) cpu_time(12,neg16(W(p,F_YVEL))?10:8);                 /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (dbg || routine || control || neg16(W(p,F_YVEL))) cpu_time(16);          /* TONGARA-EXTRAS: 68000 time: rts */
        if (RW(z,S3K_RAM_DEBUG_PLACEMENT_MODE) || p[F_ROUTINE]>=4 || p[F_OBJCTRL]) return;
        if (neg16(W(p,F_YVEL))) return;
        cpu_time(16,16,16,20,12,8,12,16,16,16,16,16,16,12,4,12,12,20);              /* TONGARA-EXTRAS: 68000 time: clr.w to jsr Perform_Player_DPLC */
        SW(p,F_XVEL,0);SW(p,F_YVEL,0);SW(p,F_GVEL,0);p[F_RENDER]&=0xfcu;
        SW(p,F_Y,(uint16_t)(W(o,F_Y)+0x14u));p[F_ANIM]=0;p[F_OBJCTRL]=3;p[F_FRAME]=0x63;
        a2[4]=0;a2[6]=0;a2[8]=0;a2[0]=1;conveyor_belt_player_frame(z,a1);
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    }
}
static void conveyor_belt_311c4(Z *z,uint32_t a0) {                       /* loc_311C4 */
    uint8_t *o=P(z,a0);
    cpu_time(8,8,12,4,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, moveq, bsr.s */
    conveyor_belt_player(z,a0,S3K_RAM_PLAYER_1,o+0x32,RW(z,S3K_RAM_CTRL_1_LOGICAL));
    cpu_time(8,8,12,4,18);                                                          /* TONGARA-EXTRAS: 68000 time: addq.w, lea, move.w, moveq, bsr.s */
    conveyor_belt_player(z,a0,S3K_RAM_PLAYER_2,o+0x33,RW(z,S3K_RAM_CTRL_2_LOGICAL));
    uint16_t d1=RW(z,S3K_RAM_CAMERA_X_POS_COARSE_BACK);
    uint16_t d0=(uint16_t)((W(o,0x3c)&0xff80u)-0x280u);
    cpu_time(12,12,8,8,4,d1<d0?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, andi.w, subi.w, cmp.w, blo.s */
    if (d1>=d0) {
        d0=(uint16_t)(W(o,0x3e)&0xff80u);
        cpu_time(12,8,4,d1>d0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, cmp.w, bhi.s */
        if (!(d1>d0)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(d1>d0)) return;
    }
    cpu_time(8,4,12,18,12,W(o,F_RESPAWN)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.b, move.b, move.w, beq.s */
    if (W(o,F_RESPAWN)) cpu_time(4,16);                                             /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    *(P(z,S3K_RAM_CONVEYOR_BELT_LOAD_ARRAY)+o[F_SUBTYPE])=0;               /* loc_31204 */
    delete_with_respawn(z,a0);
}

static void obj_hcz_conveyor_spike(Z *z,uint32_t a0) {                    /* Obj_HCZConveryorSpike */
    uint8_t *o=P(z,a0);
    cpu_time(4,12,8,10,8,12,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_HCZConveryorSpike: moveq, move.b, andi.w, lsl.w, lea, lea, move.w, move.w */
    uint32_t a1=S3K_ROM_WORD_31124+(uint32_t)((o[F_SUBTYPE]&0xfu)<<2);
    SW(o,0x3c,rom16(z,a1));SW(o,0x3e,rom16(z,a1+2u));
    cpu_time(24,16,20,16,16,16,16,20,20,16,(o[F_STATUS]&ST_FACING)?8:10);           /* TONGARA-EXTRAS: 68000 time: move.l to btst, beq.s */
    set_map_art(o,S3K_ROM_MAP_HCZCONVEYORSPIKE,arttile(S3K_ARTTILE_HCZSPIKEBALL,1,0));o[F_RENDER]|=4;SW(o,F_PRIORITY,0x280);
    o[F_WIDTH]=0xc;o[F_HEIGHT]=0xc;o[F_COLFLAGS]=0x8b;SW(o,0x30,W(o,F_X));SW(o,0x32,W(o,F_Y));
    if (o[F_STATUS]&ST_FACING) {
        cpu_time(20,20,10);                                                         /* TONGARA-EXTRAS: 68000 time: addi.w, move.l, bra.w loc_315D2 */
        SW(o,F_Y,(uint16_t)(W(o,F_Y)+0x18u));set_code(z,a0,S3K_ROM_LOC_315D2);conveyor_spike_315d2(z,a0);return;
    }
    cpu_time(20,16,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_3156E: subi.w, move.w, move.l */
    SW(o,F_Y,(uint16_t)(W(o,F_Y)-0x18u));SW(o,F_ANGLE,0x40);
    set_code(z,a0,S3K_ROM_LOC_31580);conveyor_spike_31580(z,a0);
}
static void conveyor_spike_31580(Z *z,uint32_t a0) {                      /* loc_31580 */
    uint8_t *o=P(z,a0);
    cpu_time(16,12,12,(uint16_t)(W(o,F_X)+2u)==W(o,0x3e)?8:10);                     /* TONGARA-EXTRAS: 68000 time: loc_31580: addq.w, move.w, cmp.w, bne.s */
    SW(o,F_X,(uint16_t)(W(o,F_X)+2u));
    if (W(o,F_X)==W(o,0x3e)) cpu_time(20,20);                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3159A: bra.w loc_31626 */
    if (W(o,F_X)==W(o,0x3e)) {set_code(z,a0,S3K_ROM_LOC_3159E);SW(o,0x30,W(o,F_X));}
    conveyor_spike_31626(z,a0);                                            /* loc_3159A */
}
static void conveyor_spike_3159e(Z *z,uint32_t a0) {                      /* loc_3159E */
    uint8_t *o=P(z,a0);
    SW(o,F_ANGLE,(uint16_t)(W(o,F_ANGLE)-2u));SW(o,F_ANGLE,(uint16_t)(W(o,F_ANGLE)&0x7eu));
    uint16_t d0=W(o,F_ANGLE);
    cpu_time(16,20,12,d0?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_3159E: subq.w, andi.w, move.w, bne.s */
    if (d0==0) cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(8,14,14,12,12,12,12,10);                                               /* TONGARA-EXTRAS: 68000 time: loc_315B4: lea, move.w, move.w, add.w, add.w, move.w, move.w, bra.s */
    if (d0==0) set_code(z,a0,S3K_ROM_LOC_315D2);
    uint16_t d1=rom16(z,S3K_ROM_WORD_31664+d0),d2=rom16(z,S3K_ROM_WORD_31664+d0+0x20u);   /* loc_315B4 */
    d1=(uint16_t)(d1+W(o,0x30));d2=(uint16_t)(d2+W(o,0x32));SW(o,F_X,d1);SW(o,F_Y,d2);
    conveyor_spike_31626(z,a0);
}
static void conveyor_spike_315d2(Z *z,uint32_t a0) {                      /* loc_315D2 */
    uint8_t *o=P(z,a0);
    cpu_time(16,12,12,(uint16_t)(W(o,F_X)-2u)==W(o,0x3c)?8:10);                     /* TONGARA-EXTRAS: 68000 time: loc_315D2: subq.w, move.w, cmp.w, bne.s */
    SW(o,F_X,(uint16_t)(W(o,F_X)-2u));
    if (W(o,F_X)==W(o,0x3c)) cpu_time(20,20);                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_315EC: bra.s loc_31626 */
    if (W(o,F_X)==W(o,0x3c)) {set_code(z,a0,S3K_ROM_LOC_315EE);SW(o,0x30,W(o,F_X));}
    conveyor_spike_31626(z,a0);                                            /* loc_315EC */
}
static void conveyor_spike_315ee(Z *z,uint32_t a0) {                      /* loc_315EE */
    uint8_t *o=P(z,a0);
    SW(o,F_ANGLE,(uint16_t)(W(o,F_ANGLE)-2u));SW(o,F_ANGLE,(uint16_t)(W(o,F_ANGLE)&0x7eu));
    uint16_t d0=W(o,F_ANGLE);
    cpu_time(16,20,12,16,W(o,F_ANGLE)==0x40?8:10);                                  /* TONGARA-EXTRAS: 68000 time: loc_315EE: subq.w, andi.w, move.w, cmpi.w, bne.s */
    if (W(o,F_ANGLE)==0x40) cpu_time(20);                                           /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(8,14,14,12,12,12,12);                                                  /* TONGARA-EXTRAS: 68000 time: loc_3160A: lea, move.w, move.w, add.w, add.w, move.w, move.w */
    if (W(o,F_ANGLE)==0x40) set_code(z,a0,S3K_ROM_LOC_31580);
    uint16_t d1=rom16(z,S3K_ROM_WORD_31664+d0),d2=rom16(z,S3K_ROM_WORD_31664+d0+0x20u);   /* loc_3160A */
    d1=(uint16_t)(d1+W(o,0x30));d2=(uint16_t)(d2+W(o,0x32));SW(o,F_X,d1);SW(o,F_Y,d2);
    conveyor_spike_31626(z,a0);
}
static void conveyor_spike_31626(Z *z,uint32_t a0) {                      /* loc_31626 */
    uint8_t *o=P(z,a0);
    uint16_t d1=RW(z,S3K_RAM_CAMERA_X_POS_COARSE_BACK);
    uint16_t d0=(uint16_t)((W(o,0x3c)&0xff80u)-0x280u);
    cpu_time(12,12,8,8,4,d1>=d0?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_31626: move.w, move.w, andi.w, subi.w, cmp.w, blo.s */
    if (d1>=d0) {
        d0=(uint16_t)(W(o,0x3e)&0xff80u);
        cpu_time(12,8,4,d1>d0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, cmp.w, bhi.s */
        if (!(d1>d0)) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
        if (!(d1>d0)) {CK(s3k_add_sprite_to_collision_list(z->m,a0));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
            draw(z,a0);return;}
    }
    cpu_time(12,W(o,F_RESPAWN)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_31652: move.w, beq.s */
    if (W(o,F_RESPAWN)) cpu_time(4,16);                                             /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3165E: jmp Delete_Current_Sprite */
    delete_with_respawn(z,a0);                                             /* loc_31652 */
}

/* ---- Obj_HCZSnakeBlocks ----------------------------------------------------------------------------------------------- */
static void snake_blocks_25724(Z *z,uint32_t a0);
static void obj_hcz_snake_blocks(Z *z,uint32_t a0) {                      /* Obj_HCZSnakeBlocks */
    uint8_t *o=P(z,a0);
    cpu_time(24,16,16,16,16,16,16,20,20,20,4,12,(o[F_SUBTYPE]&0x80u)?8:10);         /* TONGARA-EXTRAS: 68000 time: move.l to move.b, bpl.s */
    if (o[F_SUBTYPE]&0x80u) cpu_time(4);                                            /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,8,12,16,20,20);                                                     /* TONGARA-EXTRAS: 68000 time: loc_25706: move.b, andi.b, move.b, move.w, move.w, move.l */
    set_map_art(o,S3K_ROM_MAP_HCZFLOATINGPLATFORM,arttile(S3K_ARTTILE_HCZ2BLOCKPLAT,0,0));o[F_RENDER]=4;SW(o,F_PRIORITY,0x180);
    o[F_WIDTH]=0x10;o[F_HEIGHT]=0x10;o[F_FRAME]=1;SW(o,0x30,W(o,F_X));SW(o,0x34,W(o,F_Y));o[0x2e]=o[F_STATUS];
    uint8_t d1=o[F_SUBTYPE];
    o[0x40]=(d1&0x80u)?0xffu:1u;                                           /* moveq #1,d0 / neg.w d0 -> low byte $FF */
    d1&=0x7fu;o[F_ANGLE]=d1;SW(o,0x42,0x280);SW(o,0x44,W(o,F_X));
    set_code(z,a0,S3K_ROM_LOC_25724);snake_blocks_25724(z,a0);
}
static void snake_blocks_25770(Z *z,uint32_t a0) {                        /* sub_25770 */
    uint8_t *o=P(z,a0);uint8_t d0=o[0x40];
    uint16_t d2;int16_t s,c;
    cpu_time(12,(d0&0x80u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: sub_25770: move.b, bpl.s */
    if (d0&0x80u) {
        unsigned sum=(unsigned)o[F_ANGLE]+d0;o[F_ANGLE]=(uint8_t)sum;
        cpu_time(16,sum>0xffu?10:8);                                                /* TONGARA-EXTRAS: 68000 time: add.b, bcs.s */
        if (sum<=0xffu) cpu_time(16,20);                                            /* TONGARA-EXTRAS: 68000 time: subq.b, andi.b */
        cpu_time(8,12,8,o[F_ANGLE]>=0x80u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_25786: move.w, move.b, cmpi.b, bhs.s */
        if (o[F_ANGLE]<0x80u) cpu_time(8,10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
        if (sum<=0xffu) {o[0x2e]=(uint8_t)(o[0x2e]-1u);o[0x2e]&=3u;}       /* bcs.s loc_25786 */
    } else {
        o[F_ANGLE]=(uint8_t)(o[F_ANGLE]+d0);
        cpu_time(16,o[F_ANGLE]?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_2579A: add.b, bne.s */
        if (o[F_ANGLE]==0) cpu_time(16,20);                                         /* TONGARA-EXTRAS: 68000 time: addq.b, andi.b */
        cpu_time(8,12,8,o[F_ANGLE]>=0x80u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_257AA: move.w, move.b, cmpi.b, bhs.s */
        if (o[F_ANGLE]<0x80u) cpu_time(8);                                          /* TONGARA-EXTRAS: 68000 time: move.b */
        if (o[F_ANGLE]==0) {o[0x2e]=(uint8_t)(o[0x2e]+1u);o[0x2e]&=3u;}
    }
    d2=0x40;d0=o[F_ANGLE];if (d0<0x80u) d0=0x80u;                          /* loc_25786 / loc_257AA */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_257BC: jsr GetSineCosine */
    sine_cosine(z,d0,&s,&c);
    uint16_t d1=(uint16_t)((int16_t)c>>2);
    uint8_t d3=o[0x2e]&3u;
    cpu_time(10,12,8,d3?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: asr.w, move.b, andi.b, bne.s */
    if (d3==1) cpu_time(4,8);                                                       /* TONGARA-EXTRAS: 68000 time: loc_257E2: subq.b, bne.s */
    if (d3>=2) cpu_time(4,10,4,d3==2?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_257E2: subq.b, bne.s, loc_257F8: subq.b, bne.s */
    if (d3==0) cpu_time(12,12,4,12,12,16);                                          /* TONGARA-EXTRAS: 68000 time: add.w, move.w, neg.w, add.w, move.w, rts */
    if (d3==1) cpu_time(12,12,12,12,16);                                            /* TONGARA-EXTRAS: 68000 time: add.w, move.w, add.w, move.w, rts */
    if (d3==2) cpu_time(4,12,12,12,12,16);                                          /* TONGARA-EXTRAS: 68000 time: neg.w, add.w, move.w, add.w, move.w, rts */
    if (d3==3) cpu_time(4,12,12,4,12,12,16);                                        /* TONGARA-EXTRAS: 68000 time: loc_25810: neg.w, add.w, move.w, neg.w, add.w, move.w, rts */
    if (d3==0) {
        SW(o,F_X,(uint16_t)(d1+W(o,0x30)));d2=(uint16_t)(0u-d2);SW(o,F_Y,(uint16_t)(d2+W(o,0x34)));
    } else if (d3==1) {
        SW(o,F_Y,(uint16_t)(d1+W(o,0x34)));SW(o,F_X,(uint16_t)(d2+W(o,0x30)));
    } else if (d3==2) {
        d1=(uint16_t)(0u-d1);SW(o,F_X,(uint16_t)(d1+W(o,0x30)));SW(o,F_Y,(uint16_t)(d2+W(o,0x34)));
    } else {
        d1=(uint16_t)(0u-d1);SW(o,F_Y,(uint16_t)(d1+W(o,0x34)));d2=(uint16_t)(0u-d2);SW(o,F_X,(uint16_t)(d2+W(o,0x30)));
    }
}
static void snake_blocks_25724(Z *z,uint32_t a0) {                        /* loc_25724 */
    uint8_t *o=P(z,a0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_25724: bsr.s sub_25770 */
    snake_blocks_25770(z,a0);solid_full_obj(z,a0);
    uint16_t d0=(uint16_t)((W(o,0x44)&0xff80u)-RW(z,S3K_RAM_CAMERA_X_POS_COARSE_BACK));
    cpu_time(12,8,12,12,d0>W(o,0x42)?10:12);                                        /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmp.w, bhi.w */
    if (d0>W(o,0x42)) {                                                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,W(o,F_RESPAWN)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_2575E: move.w, beq.s */
        if (W(o,F_RESPAWN)) cpu_time(4,16);                                         /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite or Draw_Sprite */
    if (d0>W(o,0x42)) {delete_with_respawn(z,a0);return;}                  /* loc_2575E */
    draw(z,a0);
}

/* ---- Obj_HCZSpinningColumn -------------------------------------------------------------------------------------------- */
static void spinning_column_326b6(Z *z,uint32_t a0);
static void obj_hcz_spinning_column(Z *z,uint32_t a0) {                   /* Obj_HCZSpinningColumn */
    uint8_t *o=P(z,a0);
    cpu_time(24,16,16,16,16,16,20,20,12,4,4,8,12,8,12,16,8,(o[F_SUBTYPE]&0xf0u)==0xe0?8:10);/* TONGARA-EXTRAS: 68000 time: move.l to cmpi.w, bne.s */
    if ((o[F_SUBTYPE]&0xf0u)==0xe0) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_326B0: move.l */
    set_map_art(o,S3K_ROM_MAP_HCZSPINNINGCOLUMN,arttile(S3K_ARTTILE_HCZ2BLOCKPLAT+0x18u,2,0));o[F_RENDER]=4;SW(o,F_PRIORITY,0x280);
    o[F_WIDTH]=0x10;o[F_HEIGHT]=0x20;SW(o,0x2e,W(o,F_X));SW(o,0x30,W(o,F_Y));
    uint16_t d0=o[F_SUBTYPE],d1=d0;d0=(uint16_t)(d0+d0);d0&=6u;SW(o,0x3a,d0);
    d1&=0xf0u;SW(o,0x40,d1);SW(o,0x42,1);
    if (d1==0xe0) SW(o,0x42,(uint16_t)(0u-W(o,0x42)));
    set_code(z,a0,S3K_ROM_LOC_326B6);spinning_column_326b6(z,a0);
}
static void spinning_column_32712(Z *z,uint32_t a0) {                     /* sub_32712 */
    uint8_t *o=P(z,a0);uint16_t d0=W(o,0x3a);
    cpu_time(12,14,14);                                                             /* TONGARA-EXTRAS: 68000 time: sub_32712: move.w, move.w, jmp */
    if (d0==0) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: locret_32724: rts */
    if (d0==0) return;                                                     /* locret_32724 */
    if (d0==2) {                                                           /* loc_32726 */
        uint16_t d1=W(o,0x42);
        cpu_time(12,neg16(d1)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_32726: move.w, bmi.s */
        if (!neg16(d1)) {
            d0=(uint16_t)(W(o,0x40)+d1);
            cpu_time(12,4,8,d0==0xe0?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, add.w, cmpi.w, bne.s */
            if (d0==0xe0) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: loc_3273C: bra.s */
            if (d0==0xe0) SW(o,0x42,(uint16_t)(0u-W(o,0x42)));
        } else {
            d0=(uint16_t)(W(o,0x40)+d1);
            cpu_time(12,4,d0?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_3273E: move.w, add.w, bne.s */
            if (d0==0) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: neg.w */
            if (d0==0) SW(o,0x42,(uint16_t)(0u-W(o,0x42)));
        }
        cpu_time(12,8,16,(o[F_STATUS]&ST_FACING)?8:10);                             /* TONGARA-EXTRAS: 68000 time: loc_3274A: move.w, subi.w, btst, beq.s */
        if (o[F_STATUS]&ST_FACING) cpu_time(4);                                     /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,12,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_3275C: add.w, move.w, rts */
        SW(o,0x40,d0);d0=(uint16_t)(d0-0x70u);
        if (o[F_STATUS]&ST_FACING) d0=(uint16_t)(0u-d0);
        SW(o,F_X,(uint16_t)(d0+W(o,0x2e)));
    } else if (d0==4) {                                                    /* loc_32766 */
        cpu_time(4,12,16,(o[F_STATUS]&ST_FACING)?8:10);                             /* TONGARA-EXTRAS: 68000 time: loc_32766: moveq, move.b, btst, beq.s */
        if (o[F_STATUS]&ST_FACING) cpu_time(4,8);                                   /* TONGARA-EXTRAS: 68000 time: neg.w, addi.w */
        cpu_time(12,12,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_3277A: add.w, move.w, rts */
        d0=P(z,S3K_RAM_OSCILLATING_TABLE)[0x1e];
        if (o[F_STATUS]&ST_FACING) {d0=(uint16_t)(0u-d0);d0=(uint16_t)(d0+0x80u);}
        SW(o,F_Y,(uint16_t)(d0+W(o,0x30)));
    }
    /* $3A = 6 would jump through the opcode word that follows the table (unreachable: subtype & 3 != 3 in the game data) */
}
static void twist_frame(Z *z,uint32_t a1,uint8_t d0b) {                   /* loc_32610 (loc_3260A enters with d0 = 1(a2)) */
    uint8_t *p=P(z,a1);
    uint32_t d0=(uint8_t)(d0b+0xbu);
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: loc_32610: addi.b */
    cpu_divu(d0,0x16,4);                                                            /* TONGARA-EXTRAS: 68000 time: divu.w */
    d0/=0x16u;
    cpu_time(22,20,14,16,4,12,12,20);                                               /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, move.b, or.b, moveq, move.b, move.l, jsr Perform_Player_DPLC */
    p[F_FRAME]=rom8(z,S3K_ROM_PLAYERTWISTFRAMES+d0);
    p[F_RENDER]&=0xfcu;p[F_RENDER]|=rom8(z,S3K_ROM_PLAYERTWISTFLIP+d0);
    player_dplc(z,a1);
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
}
static void spinning_column_player(Z *z,uint32_t a0,uint32_t a1,uint8_t *a2,unsigned d6,uint16_t d5) {   /* sub_32784 */
    uint8_t *o=P(z,a0),*p=P(z,a1);uint8_t bit=(uint8_t)(1u<<(d6&7u));
    cpu_time(8,a2[0]?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: sub_32784: move.b, bne.s */
    if (a2[0]==0) {
        cpu_time(12,(o[F_STATUS]&bit)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (!(o[F_STATUS]&bit)) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_327FA: rts */
        if (!(o[F_STATUS]&bit)) return;
        a2[1]=0;uint16_t d0=(uint16_t)(W(p,F_X)-W(o,F_X));
        cpu_time(16,12,12,neg16(d0)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.w, sub.w, bpl.s */
        if (neg16(d0)) cpu_time(4,16);                                              /* TONGARA-EXTRAS: 68000 time: neg.w, move.b */
        cpu_time(12,16,16,16,16,20,20,20,20,20,20,16,16,12,10,4,12);                /* TONGARA-EXTRAS: 68000 time: loc_327A6: move.b to move.b, bra.w loc_3260A, loc_3260A: moveq, move.b */
        if (!neg16(d0)) {} else {d0=(uint16_t)(0u-d0);a2[1]=0x80;}
        a2[2]=(uint8_t)d0;SW(p,F_XVEL,0);SW(p,F_YVEL,0);SW(p,F_GVEL,0);p[F_OBJCTRL]=3;
        p[F_YRAD]=p[F_DEFYRAD];p[F_XRAD]=p[F_DEFXRAD];
        p[F_STATUS]&=(uint8_t)~(ST_ROLL|ST_INAIR|ST_PUSH|ST_ROLLJUMP);
        p[F_JUMPING]=0;p[F_ANIM]=0;a2[0]=1;twist_frame(z,a1,a2[1]);return;
    }
    cpu_time(12,(p[F_RENDER]&0x80u)?12:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_327FC: tst.b, bpl.w */
    if (p[F_RENDER]&0x80u) cpu_time(16,p[F_ROUTINE]>=4?10:12);                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    if (!(p[F_RENDER]&0x80u) || p[F_ROUTINE]>=4) goto loc_328ac;           /* loc_327FC */
    cpu_time(12,(o[F_STATUS]&bit)?12:10);                                           /* TONGARA-EXTRAS: 68000 time: btst, beq.w */
    if (!(o[F_STATUS]&bit)) goto loc_328be;
    cpu_time(12,a2[2]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (a2[2]) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: subq.b */
    if (a2[2]) a2[2]=(uint8_t)(a2[2]-1u);
    {
        cpu_time(4,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_32820: moveq, move.b, jsr GetSineCosine */
        int16_t s,c;sine_cosine(z,a2[1],&s,&c);
        uint16_t d0=(uint16_t)(s+0x100);d0=(uint16_t)((int16_t)d0>>2);a2[3]=(uint8_t)d0;
        uint16_t d2=s3k_be16(a2+2);
        cpu_time(8,10,12,4,12);                                                     /* TONGARA-EXTRAS: 68000 time: addi.w, asr.w, move.b, moveq, move.w */
        cpu_muls((int16_t)d2,0);                                                    /* TONGARA-EXTRAS: 68000 time: muls.w */
        cpu_time(4,12,12,16,16,12,neg16(W(o,F_YVEL))?8:10);                         /* TONGARA-EXTRAS: 68000 time: swap, add.w, move.w, addq.b, move.w, move.w, bpl.s */
        if (neg16(W(o,F_YVEL))) cpu_time(4);                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
        int32_t prod=(int32_t)(int16_t)d2*(int32_t)c;
        uint16_t d1=(uint16_t)((uint32_t)prod>>16);
        SW(p,F_X,(uint16_t)(d1+W(o,F_X)));a2[1]=(uint8_t)(a2[1]+2u);SW(p,F_GVEL,0);
        d0=W(o,F_YVEL);if (neg16(d0)) d0=(uint16_t)(0u-d0);
        cpu_time(16,(p[F_STATUS]&ST_INAIR)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_3285A: btst, bne.s */
        if (!(p[F_STATUS]&ST_INAIR)) {                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,d0>=0x480?8:10);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
            if (d0>=0x480) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,(d5&BTN_ABC)?12:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_3286E: andi.b, beq.w */
        if (!(d5&BTN_ABC)) cpu_time(4,12);                                          /* TONGARA-EXTRAS: 68000 time: loc_3260A: moveq, move.b */
        if (!(p[F_STATUS]&ST_INAIR) && d0>=0x480) SW(p,F_GVEL,0x800);
        if (!(d5&BTN_ABC)) {twist_frame(z,a1,a2[1]);return;}               /* loc_3286E / loc_3260A */
        cpu_time(16,16,16,16,20,20,20,16,16);                                       /* TONGARA-EXTRAS: 68000 time: move.b to move.w */
        p[F_JUMPING]=1;p[F_YRAD]=0xe;p[F_XRAD]=7;p[F_ANIM]=2;p[F_STATUS]|=ST_ROLL;
        SW(p,F_YVEL,W(o,F_YVEL));SW(p,F_YVEL,(uint16_t)(W(p,F_YVEL)+0xf980u));SW(p,F_XVEL,0);SW(p,F_GVEL,0);
    }
loc_328ac:
    cpu_time(20,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_328AC: bset, move.w, move.b */
    p[F_STATUS]|=ST_INAIR;SW(p,F_PRIORITY,0x100);p[F_OBJCTRL]=0;
loc_328be:
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_328BE: move.b, rts */
    a2[0]=0;
}
static void spinning_column_326b6(Z *z,uint32_t a0) {                     /* loc_326B6 */
    uint8_t *o=P(z,a0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_326B6: bsr.s sub_32712 */
    spinning_column_32712(z,a0);
    cpu_time(8,8,4,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, move.w, bsr.w sub_32784 */
    spinning_column_player(z,a0,S3K_RAM_PLAYER_1,o+0x32,3,RW(z,S3K_RAM_CTRL_1_LOGICAL));
    cpu_time(8,8,4,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: addq.w, lea, moveq, move.w, bsr.w sub_32784 */
    spinning_column_player(z,a0,S3K_RAM_PLAYER_2,o+0x36,4,RW(z,S3K_RAM_CTRL_2_LOGICAL));
    cpu_time(8,8,8,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, jsr SolidObjectFull */
    solid_full(z,a0,0x1b,0x20,0x21,W(o,F_X));
    o[F_ATIMER]=(uint8_t)(o[F_ATIMER]-1u);
    cpu_time(16,(o[F_ATIMER]&0x80u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if (o[F_ATIMER]&0x80u) {                                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,o[F_FRAME]==0?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.b, subq.b, bcc.s */
        if (o[F_FRAME]==0) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: move.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: loc_32708: move.w, jmp Sprite_OnScreen_Test2 */
    if (o[F_ATIMER]&0x80u) {
        o[F_ATIMER]=7;int borrow=(o[F_FRAME]==0);o[F_FRAME]=(uint8_t)(o[F_FRAME]-1u);
        if (borrow) o[F_FRAME]=2;
    }
    onscreen2(z,a0,W(o,0x2e));                                             /* loc_32708 */
}

/* ---- Obj_HCZTwistingLoop ---------------------------------------------------------------------------------------------- */
static void twisting_loop_3909c(Z *z,uint32_t a0);
static void obj_hcz_twisting_loop(Z *z,uint32_t a0) {                     /* Obj_HCZTwistingLoop */
    uint8_t *o=P(z,a0);uint32_t a1=S3K_ROM_WORD_3903C+(uint32_t)((o[F_SUBTYPE]&0x7fu)<<3);
    cpu_time(12,8,12,12,16,16,24,20);                                               /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, lsl.w, lea, move.w, move.w, move.l, move.l */
    SW(o,0x30,rom16(z,a1));SW(o,0x32,rom16(z,a1+2u));
    SL(o,0x40,((uint32_t)rom16(z,a1+4u)<<16)|rom16(z,a1+6u));
    set_code(z,a0,S3K_ROM_LOC_3909C);twisting_loop_3909c(z,a0);
}
static void twisting_loop_39208(Z *z,uint32_t a1) {                       /* sub_39208 */
    uint8_t *p=P(z,a1);int16_t s,c;
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: sub_39208: move.b, jsr GetSineCosine */
    sine_cosine(z,p[F_ANGLE],&s,&c);
    cpu_muls((int16_t)W(p,F_GVEL),8);                                               /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12);                                                                /* TONGARA-EXTRAS: 68000 time: asr.l, move.w */
    cpu_muls((int16_t)W(p,F_GVEL),8);                                               /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: asr.l, move.w, move.b, jsr GetSineCosine */
    int32_t d1=(int32_t)(int16_t)W(p,F_GVEL)*(int32_t)c;d1>>=8;SW(p,F_XVEL,(uint16_t)d1);
    int32_t d0=(int32_t)(int16_t)W(p,F_GVEL)*(int32_t)s;d0>>=8;SW(p,F_YVEL,(uint16_t)d0);
    sine_cosine(z,p[F_ANGLE],&s,&c);
    cpu_muls(0x50,4);                                                               /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12,neg16(W(p,F_GVEL))?10:8);                                        /* TONGARA-EXTRAS: 68000 time: asr.l, tst.w, bmi.s */
    d0=(int32_t)s*0x50;d0>>=8;
    if (!neg16(W(p,F_GVEL))) {
        cpu_time(4,neg16((uint16_t)d0)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if (neg16((uint16_t)d0)) cpu_time(12);                                      /* TONGARA-EXTRAS: 68000 time: asr.l */
        if (neg16((uint16_t)d0)) d0>>=2;
        cpu_time(16,(int16_t)W(p,F_GVEL)>=0x1800?10:8);                             /* TONGARA-EXTRAS: 68000 time: loc_39242: cmpi.w, bge.s */
        if ((int16_t)W(p,F_GVEL)>=0x1800) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: locret_3925A: rts */
        if ((int16_t)W(p,F_GVEL)>=0x1800) return;
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: add.w, rts */
        SW(p,F_GVEL,(uint16_t)(W(p,F_GVEL)+(uint16_t)d0));
    } else {                                                               /* loc_39250 */
        cpu_time(4,neg16((uint16_t)d0)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_39250: tst.w, bmi.s */
        if (!neg16((uint16_t)d0)) cpu_time(12);                                     /* TONGARA-EXTRAS: 68000 time: asr.l */
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_39256: add.w, rts */
        if (!neg16((uint16_t)d0)) d0>>=2;
        SW(p,F_GVEL,(uint16_t)(W(p,F_GVEL)+(uint16_t)d0));
    }
}
static void twisting_loop_start(Z *z,uint32_t a0,uint32_t a1,uint8_t *a4) {   /* shared tail of loc_39158 / loc_39198 */
    uint8_t *o=P(z,a0),*p=P(z,a1);
    cpu_time(12,16,16,16,16,16,20,20,16,12,12,12,16);                               /* TONGARA-EXTRAS: 68000 time: loc_39158: addq.b to move.w, rts */
    a4[0]=(uint8_t)(a4[0]+2u);p[F_OBJCTRL]=1;p[F_ANIM]=2;p[F_YRAD]=0xe;p[F_XRAD]=7;p[F_ANIM]=2;
    p[F_STATUS]|=ST_ROLL;p[F_STATUS]&=(uint8_t)~ST_PUSH;p[F_ANGLE]=0x28;
    SW(a4,2,(uint16_t)(W(p,F_Y)-W(o,0x32)));
}
static void twisting_loop_move(Z *z,uint32_t a0,uint32_t a1,uint8_t *a4,uint16_t x) { /* common tail: y = 2(a4)+$32, 2(a4) += y_vel<<8 */
    uint8_t *o=P(z,a0),*p=P(z,a1);
    cpu_time(12,12,12,12,12,12,4,24,24,16);                                         /* TONGARA-EXTRAS: 68000 time: add.w, move.w, move.w, add.w, move.w, move.w, ext.l, asl.l, add.l, rts */
    SW(p,F_X,x);SW(p,F_Y,(uint16_t)(W(a4,2)+W(o,0x32)));
    int32_t d0=(int32_t)(int16_t)W(p,F_YVEL);d0=(int32_t)((uint32_t)d0<<8);
    SL(a4,2,(uint32_t)((int32_t)LG(a4,2)+d0));
}
static void twisting_loop_state(Z *z,uint32_t a0,uint32_t a1,uint8_t *a4) {   /* off_390F2 dispatch */
    uint8_t *o=P(z,a0),*p=P(z,a1);int16_t s,c;uint16_t d0;
    switch (a4[0]) {
    case 0:                                                                /* loc_39102 */
        cpu_time(12,RW(z,S3K_RAM_DEBUG_PLACEMENT_MODE)?10:12);                      /* TONGARA-EXTRAS: 68000 time: loc_39102: tst.w, bne.w */
        if (RW(z,S3K_RAM_DEBUG_PLACEMENT_MODE)) cpu_time(16);                       /* TONGARA-EXTRAS: 68000 time: locret_39196: rts */
        if (RW(z,S3K_RAM_DEBUG_PLACEMENT_MODE)) return;
        cpu_time(12,(o[F_SUBTYPE]&0x80u)?10:12);                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.w */
        if (o[F_SUBTYPE]&0x80u) {                                          /* loc_39198 */
            d0=(uint16_t)(W(p,F_X)-W(o,F_X)+0x10u);
            cpu_time(12,12,8,8,d0>=0x20?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_39198: move.w, sub.w, addi.w, cmpi.w, bhs.s */
            if (d0>=0x20) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_39196: rts */
            if (d0>=0x20) return;
            uint16_t d1=(uint16_t)(W(p,F_Y)-W(o,F_Y)+0x10u);
            cpu_time(12,12,8,8,d1>=0x10?10:8);                                      /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
            if (d1>=0x10) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_39196: rts */
            if (d1>=0x10) return;
            cpu_time(12,p[F_OBJCTRL]?10:8);                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if (p[F_OBJCTRL]) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_39196: rts */
            if (p[F_OBJCTRL]) return;
            cpu_time(12,!neg16(W(p,F_GVEL))?10:8);                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
            if (!neg16(W(p,F_GVEL))) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: locret_39196: rts */
            if (!neg16(W(p,F_GVEL))) return;                               /* tst.w / bpl */
            twisting_loop_start(z,a0,a1,a4);return;
        }
        d0=(uint16_t)(W(p,F_X)-W(o,F_X)+8u);
        cpu_time(12,12,8,8,d0>=0x10?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
        if (d0>=0x10) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: locret_39196: rts */
        if (d0>=0x10) return;
        {
            uint16_t d1=(uint16_t)(W(p,F_Y)-W(o,F_Y));
            cpu_time(12,12,8,d1>=0x30?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmpi.w, bhs.s */
            if (d1>=0x30) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_39196: rts */
            if (d1>=0x30) return;
            cpu_time(12,p[F_OBJCTRL]?10:8);                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if (p[F_OBJCTRL]) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_39196: rts */
            if (p[F_OBJCTRL]) return;
            cpu_time(16,(o[F_STATUS]&ST_FACING)?8:10);                              /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if (o[F_STATUS]&ST_FACING) {
                cpu_time(12,!neg16(W(p,F_GVEL))?10:8);                              /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
                if (!neg16(W(p,F_GVEL))) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: locret_39196: rts */
                if (!neg16(W(p,F_GVEL))) return;
                cpu_time(12,!neg16(W(p,F_XVEL))?10:8);                              /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
                if (!neg16(W(p,F_XVEL))) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: locret_39196: rts */
                if (!neg16(W(p,F_XVEL))) return;
                cpu_time(16,10);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w, bra.s */
                SW(p,F_GVEL,(uint16_t)(0u-W(p,F_GVEL)));
            } else {
                cpu_time(12,neg16(W(p,F_GVEL))?10:8);                               /* TONGARA-EXTRAS: 68000 time: loc_39152: tst.w, bmi.s */
                if (neg16(W(p,F_GVEL))) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: locret_39196: rts */
                if (neg16(W(p,F_GVEL))) return;
            }
            twisting_loop_start(z,a0,a1,a4);                               /* loc_39158 */
        }
        return;
    case 2:                                                                /* loc_3925C */
        d0=(uint16_t)(W(a4,2)-0x16u);
        cpu_time(12,8,W(a4,2)<0x16u?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_3925C: move.w, subi.w, bcc.s */
        if (W(a4,2)<0x16u) {
            cpu_time(12,neg16(W(p,F_GVEL))?8:10);                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
            if (neg16(W(p,F_GVEL))) {
                cpu_time(12,16,16,10);                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, bra.w sub_39208 */
                a4[0]=0;p[F_OBJCTRL]=0;p[F_ANGLE]=0x70;twisting_loop_39208(z,a1);return;
            }
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: loc_39280: moveq */
            d0=0;
        }
        cpu_mulu(0xdd,4);                                                           /* TONGARA-EXTRAS: 68000 time: mulu.w */
        cpu_time(22,20);                                                            /* TONGARA-EXTRAS: 68000 time: lsr.w, jsr GetSineCosine */
        d0=(uint16_t)((uint16_t)((uint32_t)d0*0xddu)>>8);
        sine_cosine(z,d0,&s,&c);
        cpu_muls(-0x2800,4);                                                        /* TONGARA-EXTRAS: 68000 time: muls.w */
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: swap */
        twisting_loop_move(z,a0,a1,a4,(uint16_t)((((int32_t)s*(int32_t)(int16_t)0xd800)>>16)+W(o,0x30)));
        return;
    case 4:                                                                /* loc_392B6 */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_392B6: move.w */
        cpu_mulu(0xaa,4);                                                           /* TONGARA-EXTRAS: 68000 time: mulu.w */
        cpu_time(22,20);                                                            /* TONGARA-EXTRAS: 68000 time: asr.w, jsr GetSineCosine */
        d0=(uint16_t)((uint32_t)W(a4,2)*0xaau);d0=(uint16_t)((int16_t)d0>>8);
        sine_cosine(z,d0,&s,&c);
        cpu_muls(-0x2800,4);                                                        /* TONGARA-EXTRAS: 68000 time: muls.w */
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: swap */
        twisting_loop_move(z,a0,a1,a4,(uint16_t)((((int32_t)s*(int32_t)(int16_t)0xd800)>>16)+W(o,0x30)));
        return;
    case 6:                                                                /* loc_392EE */
        cpu_time(12,8);                                                             /* TONGARA-EXTRAS: 68000 time: loc_392EE: move.w, subi.w */
        cpu_muls(0xaa,4);                                                           /* TONGARA-EXTRAS: 68000 time: muls.w */
        cpu_time(24);                                                               /* TONGARA-EXTRAS: 68000 time: asr.l */
        d0=(uint16_t)(W(a4,2)-0xc0u);
        twisting_loop_move(z,a0,a1,a4,(uint16_t)((uint16_t)((((int32_t)(int16_t)d0*0xaa)>>8))+W(o,0x30)));
        return;
    case 8:                                                                /* loc_3931E */
        cpu_time(12,8);                                                             /* TONGARA-EXTRAS: 68000 time: loc_3931E: move.w, subi.w */
        cpu_mulu(0xaa,4);                                                           /* TONGARA-EXTRAS: 68000 time: mulu.w */
        cpu_time(22,20);                                                            /* TONGARA-EXTRAS: 68000 time: asr.w, jsr GetSineCosine */
        d0=(uint16_t)(W(a4,2)-0x180u);d0=(uint16_t)((uint32_t)d0*0xaau);d0=(uint16_t)((int16_t)d0>>8);
        sine_cosine(z,d0,&s,&c);
        cpu_muls(-0x2800,4);                                                        /* TONGARA-EXTRAS: 68000 time: muls.w */
        cpu_time(4,8);                                                              /* TONGARA-EXTRAS: 68000 time: swap, addi.w */
        twisting_loop_move(z,a0,a1,a4,(uint16_t)((((int32_t)s*(int32_t)(int16_t)0xd800)>>16)+0x100u+W(o,0x30)));
        return;
    case 0xa:case 0xc:case 0xe: {                                          /* loc_3935E / loc_3938E / loc_393BE */
        cpu_time(12,8);                                                             /* TONGARA-EXTRAS: 68000 time: loc_3935E: move.w, subi.w */
        cpu_muls(0xaa,4);                                                           /* TONGARA-EXTRAS: 68000 time: muls.w */
        cpu_time(24);                                                               /* TONGARA-EXTRAS: 68000 time: asr.l */
        uint16_t sub=(a4[0]==0xe)?0x540u:0x240u;
        d0=(uint16_t)(W(a4,2)-sub);
        twisting_loop_move(z,a0,a1,a4,(uint16_t)((uint16_t)((((int32_t)(int16_t)d0*0xaa)>>8))+W(o,0x30)));
        return;
    }
    default:return;
    }
}
static void twisting_loop_390c2(Z *z,uint32_t a0,uint32_t a1,uint8_t *a4) {   /* sub_390C2 */
    cpu_time(4,8,14,22);                                                            /* TONGARA-EXTRAS: 68000 time: sub_390C2: moveq, move.b, move.w, jsr */
    twisting_loop_state(z,a0,a1,a4);
    cpu_time(8,a4[0]?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!a4[0]) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_390F0: rts */
    if (!a4[0]) return;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_39208 */
    twisting_loop_39208(z,a1);
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.w */
    cpu_divu(W(a4,2),0x60,4);                                                       /* TONGARA-EXTRAS: 68000 time: divu.w */
    uint32_t d0=W(a4,2);d0/=0x60u;
    a4[0]=rom8(z,LG(P(z,a0),0x40)+(d0&0xffffu));
    cpu_time(16,18,a4[0]?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: movea.l, move.b, bne.s */
    if (!a4[0]) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_390F0: rts */
    if (a4[0]) return;
    P(z,a1)[F_OBJCTRL]=0;
}
static void twisting_loop_3909c(Z *z,uint32_t a0) {                       /* loc_3909C */
    uint8_t *o=P(z,a0);
    cpu_time(8,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3909C: lea, lea, bsr.s sub_390C2 */
    twisting_loop_390c2(z,a0,S3K_RAM_PLAYER_1,o+0x34);
    cpu_time(8,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, bsr.s sub_390C2 */
    twisting_loop_390c2(z,a0,S3K_RAM_PLAYER_2,o+0x3a);
    cpu_time(12,12,(uint8_t)(o[0x34]+o[0x3a])?8:10);                                /* TONGARA-EXTRAS: 68000 time: move.b, add.b, beq.s */
    cpu_time((uint8_t)(o[0x34]+o[0x3a])?16:12);                                     /* TONGARA-EXTRAS: 68000 time: rts or loc_390BC: jmp Delete_Sprite_If_Not_In_Range */
    if ((uint8_t)(o[0x34]+o[0x3a])==0) delete_if_not_in_range(z,a0);       /* loc_390BC */
}

/* ---- Obj_WaterDrop ----------------------------------------------------------------------------------------------------- */
static void water_drop_38336(Z *z,uint32_t a0);
static void water_drop_382ba(Z *z,uint32_t a0);
static void obj_water_drop(Z *z,uint32_t a0) {                           /* Obj_WaterDrop */
    uint8_t *o=P(z,a0);
    cpu_time(24,16,20,16,16,16,16,16,16,20);                                        /* TONGARA-EXTRAS: 68000 time: move.l to move.l */
    set_map_art(o,S3K_ROM_MAP_HCZWATERDROP,arttile(S3K_ARTTILE_HCZ2SLIDE,1,0));o[F_RENDER]|=4;SW(o,F_PRIORITY,0);
    o[F_WIDTH]=8;o[F_HEIGHT]=8;o[F_XRAD]=8;o[F_YRAD]=7;o[F_FRAME]=6;set_code(z,a0,S3K_ROM_LOC_382BA);water_drop_382ba(z,a0);
}
static void water_drop_382ba(Z *z,uint32_t a0) {                          /* loc_382BA */
    uint8_t *o=P(z,a0);uint32_t a1;
    SW(o,0x30,(uint16_t)(W(o,0x30)-1u));
    cpu_time(16,neg16(W(o,0x30))?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_382BA: subq.w, bpl.s */
    if (neg16(W(o,0x30))) {
        cpu_time(4,12,10,12,12,(o[F_RENDER]&0x80u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, lsl.w, move.w, tst.b, bpl.s */
        SW(o,0x30,(uint16_t)((unsigned)o[F_SUBTYPE]<<2));
        if (o[F_RENDER]&0x80u) {
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
            int found=alloc_after(z,a0,&a1);
            cpu_time(found?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: bne.w */
            if (found) {
                cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: moveq */
                uint8_t *q=P(z,a1);
                for (int d0=F_SUBTYPE;d0>=0;d0-=2) {
                    cpu_time(24,4,d0>=2?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_382DE: move.w, subq.w, bcc.s */
                    q[d0]=o[d0];q[d0+1]=o[d0+1];}   /* move.w (a0,d0.w),(a1,d0.w) */
                cpu_time(20,16,4);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.b, moveq */
                set_code(z,a1,S3K_ROM_LOC_382FC);q[F_COLFLAGS]=0xc7;
            }
        }
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_382F6: jmp Sprite_OnScreen_Test */
    onscreen(z,a0);                                                        /* loc_382F6 */
}
static void water_drop_38382(Z *z,uint32_t a0,uint32_t a2) {              /* sub_38382 */
    uint8_t *o=P(z,a0),*p=P(z,a2);
    cpu_time(16,p[F_ANIM]==5?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: sub_38382: cmpi.b, bne.s */
    if (p[F_ANIM]==5) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16,20,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_38390: move.b, move.l, move.b, move.b, rts */
    if (p[F_ANIM]==5) p[F_PANIM]=0;
    o[F_ANIM]=1;set_code(z,a0,S3K_ROM_LOC_38336);o[F_COLFLAGS]=0;o[F_ROUTINE]=2;
}
static void water_drop_382fc(Z *z,uint32_t a0) {                          /* loc_382FC */
    uint8_t *o=P(z,a0);
    cpu_time(12,o[F_ROUTINE]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_382FC: tst.b, beq.s */
    if (o[F_ROUTINE]) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(z,a0);
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: addi.w, jsr ObjCheckFloorDist */
        SW(o,F_YVEL,(uint16_t)(W(o,F_YVEL)+8u));
        int16_t d1;uint8_t angle;CK(s3k_object_floor_distance(z->m,a0,0,0,&d1,&angle));
        cpu_time(4,d1<0?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if (d1<0) {
            cpu_time(16,16,16,20,16,16);                                            /* TONGARA-EXTRAS: 68000 time: add.w, clr.w, move.w, move.l, move.b, clr.b */
            SW(o,F_Y,(uint16_t)(W(o,F_Y)+(uint16_t)d1));SW(o,F_YVEL,0);
            o[F_ANIM]=1;o[F_PANIM]=1;set_code(z,a0,S3K_ROM_LOC_38336);o[F_ATIMER]=1;o[F_AFRAME]=0;
        }
    }
    water_drop_38336(z,a0);
}
static void water_drop_38336(Z *z,uint32_t a0) {                          /* loc_38336 */
    uint8_t *o=P(z,a0);
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_38336: lea, jsr Animate_Sprite */
    animate_sprite(z,a0,S3K_ROM_ANI_HCZWATERDROP,0);
    cpu_time(16,o[F_ROUTINE]==4?8:10);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (o[F_ROUTINE]==4) cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if (o[F_ROUTINE]==4) {delete_current(z,a0);return;}
    cpu_time(12,o[F_COLPROP]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_38350: tst.b, beq.s */
    if (o[F_COLPROP]) {                                                    /* loc_38350 */
        cpu_time(8,20,(o[F_COLPROP]&1u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: lea, bclr, beq.s */
        if (o[F_COLPROP]&1u) cpu_time(18);                                          /* TONGARA-EXTRAS: 68000 time: bsr.s sub_38382 */
        if (o[F_COLPROP]&1u) {o[F_COLPROP]&=(uint8_t)~1u;water_drop_38382(z,a0,S3K_RAM_PLAYER_1);}
        cpu_time(8,20,(o[F_COLPROP]&2u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_38364: lea, bclr, beq.s */
        if (o[F_COLPROP]&2u) cpu_time(18);                                          /* TONGARA-EXTRAS: 68000 time: bsr.s sub_38382 */
        if (o[F_COLPROP]&2u) {o[F_COLPROP]&=(uint8_t)~2u;water_drop_38382(z,a0,S3K_RAM_PLAYER_2);}   /* loc_38364 */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: loc_38372: clr.b */
        o[F_COLPROP]=0;                                                    /* loc_38372 */
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_38376: jsr Add_SpriteToCollisionResponseList */
    CK(s3k_add_sprite_to_collision_list(z->m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    draw(z,a0);              /* loc_38376 */
}

/* ---- Obj_HCZWaterSplash ------------------------------------------------------------------------------------------------- */
static void water_splash_38464(Z *z,uint32_t a0);
static void water_splash_384b2(Z *z,uint32_t a0);
static void obj_hcz_water_splash(Z *z,uint32_t a0) {                      /* Obj_HCZWaterSplash */
    uint8_t *o=P(z,a0);
    cpu_time(12,o[F_SUBTYPE]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[F_SUBTYPE]) {                                                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(24,16,12,*P(z,S3K_RAM_CURRENT_ACT)?8:10);                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, tst.b, beq.s */
        if (*P(z,S3K_RAM_CURRENT_ACT)) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(20,16,16,16,16,16,20,16,8,16,16,12,16,16,12,20,10);                /* TONGARA-EXTRAS: 68000 time: ori.b to move.l, bra.w */
    } else {                                                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(24,16,20,16,16,16,16,20);                                          /* TONGARA-EXTRAS: 68000 time: move.l to move.l */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (o[F_SUBTYPE]) {
        set_map_art(o,S3K_ROM_MAP_HCZWATERSPLASH2,arttile(S3K_ARTTILE_HCZ2WATERSPLASH2,0,0));
        if (*P(z,S3K_RAM_CURRENT_ACT)) SW(o,F_ART,arttile(S3K_ARTTILE_HCZ1WATERSPLASH2,0,0));
        o[F_RENDER]|=4;SW(o,F_PRIORITY,0x300);o[F_WIDTH]=0xa0;o[F_HEIGHT]=0x80;o[0x31]=0xff;o[F_STATUS]=0;
        o[F_RENDER]|=0x40;SW(o,F_CHILDSPR,2);
        SW(o,F_SUB2X,W(o,F_X));SW(o,F_SUB2Y,W(o,F_Y));SW(o,0x1c,5);
        SW(o,0x1e,W(o,F_X));SW(o,0x20,W(o,F_Y));SW(o,0x22,(5u<<8)|5u);
        set_code(z,a0,S3K_ROM_LOC_384B2);water_splash_384b2(z,a0);return;
    }
    set_map_art(o,S3K_ROM_MAP_HCZWATERSPLASH,arttile(S3K_ARTTILE_HCZWATERSPLASH,2,0));o[F_RENDER]|=4;SW(o,F_PRIORITY,0x300);
    o[F_WIDTH]=0x28;o[F_HEIGHT]=0x20;o[0x30]=0xff;set_code(z,a0,S3K_ROM_LOC_38464);water_splash_38464(z,a0);
}
static void water_splash_38464(Z *z,uint32_t a0) {                        /* loc_38464 */
    uint8_t *o=P(z,a0);
    o[F_ATIMER]=(uint8_t)(o[F_ATIMER]-1u);
    cpu_time(16,o[F_ATIMER]&0x80u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if (o[F_ATIMER]&0x80u) cpu_time(16,16,20);                                      /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, andi.b */
    if (o[F_ATIMER]&0x80u) {o[F_ATIMER]=7;o[F_FRAME]=(uint8_t)(o[F_FRAME]+1u);o[F_FRAME]&=3u;}
    cpu_time(12,o[F_RENDER]&0x80u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
    if (o[F_RENDER]&0x80u) {                                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,12,12,o[F_FRAME]==o[0x30]?10:8);                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b, cmp.b, beq.s */
        if (o[F_FRAME]!=o[0x30]) cpu_time(12,22,4,4,4,16,8,8,20);                   /* TONGARA-EXTRAS: 68000 time: move.b, lsl.w, move.w, add.w, add.w, addi.l, move.w, move.w, jsr Add_To_DMA_Queue */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (o[F_RENDER]&0x80u) {
        uint32_t d1=o[F_FRAME];
        if (d1!=o[0x30]) {
            o[0x30]=(uint8_t)d1;d1<<=8;uint16_t d0=(uint16_t)(d1+d1);d1=(uint16_t)(d1+d0);   /* *$300 */
            d1+=S3K_ROM_ARTUNC_HCZWATERSPLASH;int queued;
            CK(s3k_dma_queue_add(z->m,d1,(uint16_t)(S3K_ARTTILE_HCZWATERSPLASH*32u),0x180,&queued));
        }
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    onscreen(z,a0);                                                        /* loc_384AC */
}
/* sub_3857E: one player (a1), sprite record at a2 (x, y, frame at +5), standing bit d6, held controls d5 */
static void water_splash_3857e(Z *z,uint32_t a0,uint32_t a1,uint8_t *a2,unsigned d6,uint16_t d5) {
    uint8_t *o=P(z,a0),*p=P(z,a1);uint8_t bit=(uint8_t)(1u<<(d6&7u));
    uint16_t water=RW(z,S3K_RAM_WATER_LEVEL);
    cpu_time(12,o[F_STATUS]&bit?10:8);                                              /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(o[F_STATUS]&bit)) {
        cpu_time(12,W(p,F_YVEL)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (W(p,F_YVEL)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
        if (W(p,F_YVEL)) return;
        uint16_t d1=(uint16_t)(p[F_YRAD]+W(p,F_Y)+1u);
        cpu_time(4,12,12,4,12,d1!=water?10:8);                                      /* TONGARA-EXTRAS: 68000 time: moveq, move.b, add.w, addq.w, cmp.w, bne.s */
        if (d1!=water) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
        if (d1!=water) return;
        uint16_t d0=W(p,F_XVEL);if (neg16(d0)) d0=(uint16_t)(0u-d0);
        cpu_time(12,neg16(W(p,F_XVEL))?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
        if (neg16(W(p,F_XVEL))) cpu_time(4);                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(8,d0<0x700?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (d0<0x700) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
        if (d0<0x700) return;
        cpu_time(16,16,20,16,20,12,neg16(W(p,F_XVEL))?8:10);                        /* TONGARA-EXTRAS: 68000 time: bset, move.w, move.w, move.b, bclr, tst.w, bpl.s */
        if (neg16(W(p,F_XVEL))) cpu_time(20);                                       /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        o[F_STATUS]|=bit;SW(a2,0,W(p,F_X));SW(a2,2,water);a2[5]=0;
        p[F_STATUS]&=(uint8_t)~ST_FACING;
        if (neg16(W(p,F_XVEL))) p[F_STATUS]|=ST_FACING;
        return;
    }
    cpu_time(4,8,d5&BTN_ABC?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, bne.s */
    if (d5&BTN_ABC) goto loc_38652;                                        /* loc_385D2 */
    {
        uint16_t d0=(uint16_t)(water-p[F_YRAD]-1u);
        cpu_time(12,4,12,4,4,12,d0>W(p,F_Y)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: move.w, moveq, move.b, sub.w, subq.w, cmp.w, bhi.s */
        if (d0>W(p,F_Y)) goto loc_38646;
        uint16_t d1=W(p,F_XVEL);if (neg16(d1)) d1=(uint16_t)(0u-d1);
        cpu_time(12,neg16(W(p,F_XVEL))?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
        if (neg16(W(p,F_XVEL))) cpu_time(4);                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(8,d1<0x700?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (d1<0x700) goto loc_38646;
        cpu_time(12,16,16,20,16,p[F_STATUS]&ST_INAIR?8:10);                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, btst, beq.s */
        if (p[F_STATUS]&ST_INAIR) cpu_time(8,d5&0x0c00u?10:8);                      /* TONGARA-EXTRAS: 68000 time: andi.w, bne.s */
        if (!(p[F_STATUS]&ST_INAIR) || (d5&0x0c00u)) cpu_time(16);                  /* TONGARA-EXTRAS: 68000 time: rts */
        SW(p,F_Y,d0);SW(p,F_YVEL,0);SW(a2,0,W(p,F_X));SW(a2,2,water);
        if (!(p[F_STATUS]&ST_INAIR)) return;
        if (d5&0x0c00u) return;
        d1=0xc;d0=W(p,F_XVEL);
        cpu_time(8,12,d0?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, beq.s */
        if (d0==0) goto loc_38646;
        cpu_time(neg16(d0)?10:8,4);                                                 /* TONGARA-EXTRAS: 68000 time: bmi.s, sub.w or add.w */
        int clamp=neg16(d0)?(unsigned)d0+d1>0xffffu:d0<d1;                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(clamp?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bcc.s */
        if (clamp) cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,10,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, bra.s, rts */
        if (!neg16(d0)) {int borrow=d0<d1;d0=(uint16_t)(d0-d1);if (borrow) d0=0;}
        else {unsigned s=(unsigned)d0+d1;d0=(uint16_t)s;if (s>0xffffu) d0=0;}
        SW(p,F_XVEL,d0);return;
    }
loc_38646:
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: bclr, move.b, rts */
    o[F_STATUS]&=(uint8_t)~bit;a2[5]=5;return;
loc_38652:
    cpu_time(16,16,16,20,16,16,16,16,20,16);                                        /* TONGARA-EXTRAS: 68000 time: bclr to bset, rts */
    o[F_STATUS]&=(uint8_t)~bit;a2[5]=5;SW(p,F_YVEL,0xf980);p[F_STATUS]|=ST_INAIR;p[F_JUMPING]=1;p[F_YRAD]=0xe;p[F_XRAD]=7;
    p[F_ANIM]=2;p[F_STATUS]|=ST_ROLL;
}
static void water_splash_38534(Z *z,uint32_t a0) {                        /* sub_38534 */
    uint8_t *o=P(z,a0);
    cpu_time(8,8,4,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, move.w, bsr.s */
    water_splash_3857e(z,a0,S3K_RAM_PLAYER_1,o+F_SUB2X,3,RW(z,S3K_RAM_CTRL_1_LOGICAL));
    cpu_time(20,16,P(z,S3K_RAM_PLAYER_1)[F_STATUS]&ST_FACING?8:10);                 /* TONGARA-EXTRAS: 68000 time: bclr, btst, beq.s */
    if (P(z,S3K_RAM_PLAYER_1)[F_STATUS]&ST_FACING) cpu_time(20);                    /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(8,8,4,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, move.w, bsr.s */
    o[F_RENDER]&=(uint8_t)~1u;
    if (P(z,S3K_RAM_PLAYER_1)[F_STATUS]&ST_FACING) o[F_RENDER]|=1u;
    uint8_t *a2=o+0x1e;                                                    /* sub3_x_pos */
    water_splash_3857e(z,a0,S3K_RAM_PLAYER_2,a2,4,RW(z,S3K_RAM_CTRL_2_LOGICAL));
    uint8_t d0=(uint8_t)(o[F_RENDER]+P(z,S3K_RAM_PLAYER_2)[F_STATUS]);
    cpu_time(12,12,8,d0&1u?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, add.b, andi.b, beq.s */
    if (d0&1u) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0&1u) a2[5]=5;
}
static void water_splash_384b2(Z *z,uint32_t a0) {                        /* loc_384B2 */
    uint8_t *o=P(z,a0);
    cpu_time(20,20,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bsr.s */
    SW(o,F_X,W(P(z,S3K_RAM_PLAYER_1),F_X));SW(o,F_Y,RW(z,S3K_RAM_WATER_LEVEL));
    water_splash_38534(z,a0);
    cpu_time(12,o[F_STATUS]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[F_STATUS]) {
        uint8_t d0=(uint8_t)(P(z,S3K_RAM_LEVEL_FRAME_COUNTER)[1]+2u);d0&=0xfu;
        cpu_time(12,4,8,d0?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, andi.b, bne.s */
        if (!d0) cpu_time(4,20);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if (d0==0) sfx(z,S3K_SFX_WATERSKID);
        o[F_ATIMER]=(uint8_t)(o[F_ATIMER]-1u);                             /* loc_384DA */
        cpu_time(16,o[F_ATIMER]&0x80u?8:10);                                        /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
        if (o[F_ATIMER]&0x80u) {                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,16,16,(uint8_t)(o[0x30]+1u)>=5u?8:10);                      /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, blo.s */
            if ((uint8_t)(o[0x30]+1u)>=5u) cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: move.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (o[F_ATIMER]&0x80u) {
            o[F_ATIMER]=2;o[0x30]=(uint8_t)(o[0x30]+1u);
            if (o[0x30]>=5) o[0x30]=0;
        }
    }
    uint32_t d1=o[0x30];                                                   /* loc_384F8 */
    cpu_time(4,12,12,d1==o[0x31]?10:8);                                             /* TONGARA-EXTRAS: 68000 time: moveq, move.b, cmp.b, beq.s */
    if (d1!=o[0x31]) {                                                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,20,4,4,4,16,8,12,*P(z,S3K_RAM_CURRENT_ACT)?8:10);               /* TONGARA-EXTRAS: 68000 time: move.b, lsl.w, move.w, add.w, add.w, addi.l, move.w, tst.b, beq.s */
        if (*P(z,S3K_RAM_CURRENT_ACT)) cpu_time(8);                                 /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jsr Add_To_DMA_Queue */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (d1!=o[0x31]) {
        o[0x31]=(uint8_t)d1;d1<<=7;uint16_t d0=(uint16_t)(d1+d1);d1=(uint16_t)(d1+d0);   /* *$180 */
        d1+=S3K_ROM_ARTUNC_HCZWATERSPLASH2;
        uint16_t d2=(uint16_t)(S3K_ARTTILE_HCZ2WATERSPLASH2*32u);
        if (*P(z,S3K_RAM_CURRENT_ACT)) d2=(uint16_t)(S3K_ARTTILE_HCZ1WATERSPLASH2*32u);
        int queued;CK(s3k_dma_queue_add(z->m,d1,d2,0xc0,&queued));
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    onscreen(z,a0);                                                        /* loc_3852E */
}

/* ---- Obj_TensionBridge (HCZ / ICZ / LRZ) ------------------------------------------------------------------------------- */
static void bridge_387e0(Z *z,uint32_t a0);
static void bridge_387b6(Z *z,uint32_t a0);
static void bridge_38882(Z *z,uint32_t a0);
static void bridge_38946(Z *z,uint32_t a0);
static void bridge_38950(Z *z,uint32_t a0);
static void bridge_3883a(Z *z,uint32_t a0);
/* sub_38756: creates one sub-sprite carrier (d1 sprites starting at x=*d3, y=d2); returns allocation success, a1 as left by the allocator */
static int bridge_38756(Z *z,uint32_t a0,uint32_t *a1,uint16_t d1,uint16_t *d3,uint16_t d2) {
    uint8_t *o=P(z,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_38756: jsr AllocateObjectAfterCurrent */
    int ok=alloc_after(z,a0,a1);
    cpu_time(ok?8:10);                                                              /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (!ok) cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: locret_387B4: rts */
    if (!ok) return 0;
    cpu_time(20,20,20,28,20,20,20,20,16,16,12,4,8);                                 /* TONGARA-EXTRAS: 68000 time: move.l to lea */
    uint8_t *q=P(z,*a1);
    set_code(z,*a1,S3K_ROM_LOC_3887C);SW(q,F_X,W(o,F_X));SW(q,F_Y,W(o,F_Y));SL(q,F_MAP,LG(o,F_MAP));SW(q,F_ART,W(o,F_ART));
    q[F_RENDER]=o[F_RENDER];SW(q,F_PRIORITY,W(o,F_PRIORITY));q[F_RENDER]|=0x40;q[F_WIDTH]=0x40;q[F_HEIGHT]=8;
    SW(q,F_CHILDSPR,d1);
    uint8_t *a2=q+F_SUB2X;
    for (int n=(int)((uint8_t)(d1-1u));n>=0;n--) {                          /* subq.b #1,d1 / dbf */
        cpu_time(8,8,12,8,n?10:14);                                                 /* TONGARA-EXTRAS: 68000 time: loc_387A4: move.w, move.w, move.w, addi.w, dbf */
        SW(a2,0,*d3);SW(a2,2,d2);SW(a2,4,0);a2+=6;*d3=(uint16_t)(*d3+0x10u);
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_387B4: rts */
    return 1;
}
static void obj_tension_bridge(Z *z,uint32_t a0) {                        /* Obj_TensionBridge */
    uint8_t *o=P(z,a0);
    cpu_time(20,24,16,16,16,*P(z,S3K_RAM_CURRENT_ZONE)==5?8:10);                    /* TONGARA-EXTRAS: 68000 time: Obj_TensionBridge: move.l, move.l, move.w, move.w, cmpi.b, bne.s */
    set_code(z,a0,S3K_ROM_LOC_387E0);set_map_art(o,S3K_ROM_MAP_TENSIONBRIDGE,arttile(S3K_ARTTILE_HCZ2BLOCKPLAT+0x10u,2,0));
    SW(o,F_PRIORITY,0x200);
    if (*P(z,S3K_RAM_CURRENT_ZONE)==5) {
        cpu_time(20,24,16,12,(o[F_SUBTYPE]&0x80u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, tst.b, bpl.s */
        if (o[F_SUBTYPE]&0x80u) cpu_time(20,20);                                    /* TONGARA-EXTRAS: 68000 time: move.l, andi.b */
        set_code(z,a0,S3K_ROM_LOC_38882);set_map_art(o,S3K_ROM_MAP_ICZTENSIONBRIDGE,arttile(S3K_ARTTILE_ICZMISC1,2,0));
        if (o[F_SUBTYPE]&0x80u) {set_code(z,a0,S3K_ROM_LOC_38946);o[F_SUBTYPE]&=0x7fu;}
    }
    cpu_time(16,*P(z,S3K_RAM_CURRENT_ZONE)==9?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_386D0: cmpi.b, bne.s */
    if (*P(z,S3K_RAM_CURRENT_ZONE)==9) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: move.w */
    if (*P(z,S3K_RAM_CURRENT_ZONE)==9) SW(o,F_ART,arttile(0x113,3,1));     /* loc_386D0 */
    cpu_time(12,(o[F_SUBTYPE]&0x80u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_386DE: tst.b, bpl.s */
    if (o[F_SUBTYPE]&0x80u) cpu_time(20,20);                                        /* TONGARA-EXTRAS: 68000 time: move.l, andi.b */
    if (o[F_SUBTYPE]&0x80u) {set_code(z,a0,S3K_ROM_LOC_387B6);o[F_SUBTYPE]&=0x7fu;}   /* loc_386DE */
    cpu_time(16,16,16,12,12,12,8,4,8,4,8,14,4,4,8,18);                              /* TONGARA-EXTRAS: 68000 time: loc_386F0: move.b to move.w, bsr.s sub_38756 */
    o[F_RENDER]=4;o[F_WIDTH]=0x80;o[F_HEIGHT]=8;
    uint16_t d2=W(o,F_Y);SW(o,0x3c,d2);uint16_t d3=W(o,F_X);
    uint16_t sub=o[F_SUBTYPE];
    uint16_t d0=(uint16_t)((sub>>1)<<4);d3=(uint16_t)(d3-d0);
    uint32_t a1=0;
    bridge_38756(z,a0,&a1,8,&d3,d2);
    {
        cpu_time(12,4,12,16,4,4,sub>8u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, move.w, move.l, swap, subq.w, bls.s */
        uint8_t *q=P(z,a1);
        d0=(uint16_t)(W(q,0x30)-8u);SW(q,F_X,d0);SL(o,0x30,a1);
    }
    uint16_t d1=(uint16_t)(sub-8u);
    if (sub>8u) {                                                          /* subq.w #8,d1 / bls */
        uint16_t d4=d1;
        cpu_time(4,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, bsr.s sub_38756 */
        bridge_38756(z,a0,&a1,d1,&d3,d2);
        cpu_time(16,4,4,4,14,4,12);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.w, add.w, add.w, move.w, subq.w, move.w */
        SL(o,0x34,a1);
        d0=(uint16_t)(d4+d4+d4);
        {
            uint8_t *q=P(z,a1);d0=W(q,F_SUB2X+d0);d0=(uint16_t)(d0-8u);SW(q,F_X,d0);
        }
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_38752: bra.w loc_387E0 */
    bridge_387e0(z,a0);                                                    /* loc_38752 */
}
/* sub_1E410 (and its loc_1E44C / loc_1E45A / loc_1E4D6 tail) followed by RideObject_SetRide */
static void bridge_ride(Z *z,uint32_t a0,uint32_t a1,uint16_t d0,unsigned d6) {   /* loc_1E45A: d0 = platform top - ... */
    uint8_t *p=P(z,a1);
    uint16_t d2=W(p,F_Y);uint16_t d1=(uint16_t)((int16_t)(int8_t)p[F_YRAD]);
    d1=(uint16_t)(d1+d2+4u);
    uint16_t res=(uint16_t)(d0-d1);
    cpu_time(12,12,4,4,4,4,d0>d1?10:12);                                            /* TONGARA-EXTRAS: 68000 time: loc_1E45A: move.w, move.b, ext.w, add.w, addq.w, sub.w, bhi.w */
    if (d0>d1) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
    if (d0>d1) return;                                                     /* bhi */
    cpu_time(8,res<0xfff0u?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
    if (res<0xfff0u) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
    if (res<0xfff0u) return;                                               /* blo */
    cpu_time(12,(p[F_OBJCTRL]&0x80u)?10:12);                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.w */
    if (p[F_OBJCTRL]&0x80u) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
    if (p[F_OBJCTRL]&0x80u) return;
    cpu_time(16,p[F_ROUTINE]>=6?10:12);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    if (p[F_ROUTINE]>=6) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
    if (p[F_ROUTINE]>=6) return;
    cpu_time(4,4,12);                                                               /* TONGARA-EXTRAS: 68000 time: add.w, addq.w, move.w */
    d2=(uint16_t)(d2+res+3u);SW(p,F_Y,d2);
    CK(s3k_ride_object_set_ride(z->m,a0,a1,d6,z->bus,z->user));
}
static void bridge_1e410(Z *z,uint32_t a0,uint32_t a1,uint16_t d1,uint16_t d2,uint16_t d3,unsigned d6) {
    uint8_t *o=P(z,a0),*p=P(z,a1);
    cpu_time(12,neg16(W(p,F_YVEL))?10:12);                                          /* TONGARA-EXTRAS: 68000 time: sub_1E410: tst.w, bmi.w */
    if (neg16(W(p,F_YVEL))) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
    if (neg16(W(p,F_YVEL))) return;
    uint16_t d0=(uint16_t)(W(p,F_X)-W(o,F_X)+d1);
    cpu_time(12,12,4,neg16(d0)?10:12);                                              /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, bmi.w */
    if (neg16(d0)) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
    if (neg16(d0)) return;
    cpu_time(4,d0>=d2?10:12);                                                       /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.w */
    if (d0>=d2) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
    if (d0>=d2) return;
    cpu_time(10,12,*P(z,S3K_RAM_REVERSE_GRAVITY_FLAG)?10:12);                       /* TONGARA-EXTRAS: 68000 time: bra.s loc_1E44C, loc_1E44C: tst.b, bne.w */
    if (*P(z,S3K_RAM_REVERSE_GRAVITY_FLAG)) {                              /* loc_1E4D6 */
        d0=(uint16_t)(W(o,F_Y)+d3);
        uint16_t y=W(p,F_Y);uint16_t r=(uint16_t)((int16_t)(int8_t)p[F_YRAD]);
        r=(uint16_t)(0u-r);r=(uint16_t)(r+y-4u);
        uint16_t res=(uint16_t)(r-d0);
        cpu_time(12,4,12,12,4,4,4,4,4,r>d0?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_1E4D6: move.w, add.w, move.w, move.b, ext.w, neg.w, add.w, subq.w, sub.w, bhi.s */
        if (r>d0) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
        if (r>d0) return;
        cpu_time(8,res<0xfff0u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (res<0xfff0u) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
        if (res<0xfff0u) return;
        cpu_time(12,(p[F_OBJCTRL]&0x80u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
        if (p[F_OBJCTRL]&0x80u) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
        if (p[F_OBJCTRL]&0x80u) return;
        cpu_time(16,p[F_ROUTINE]>=6?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if (p[F_ROUTINE]>=6) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
        if (p[F_ROUTINE]>=6) return;
        cpu_time(4,4,12,10);                                                        /* TONGARA-EXTRAS: 68000 time: sub.w, subq.w, move.w, bra.s RideObject_SetRide */
        y=(uint16_t)(y-res-4u);SW(p,F_Y,y);
        CK(s3k_ride_object_set_ride(z->m,a0,a1,d6,z->bus,z->user));
        return;
    }
    cpu_time(12,4);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, sub.w */
    d0=(uint16_t)(W(o,F_Y)-d3);
    bridge_ride(z,a0,a1,d0,d6);
}
/* sub_38AA2 / sub_38B44 / sub_38BEA pieces */
static int bridge_in_range(Z *z,uint32_t a0,uint32_t a1,uint16_t d1,uint16_t d2,uint16_t *d0) {
    uint8_t *o=P(z,a0),*p=P(z,a1);
    if (p[F_STATUS]&ST_INAIR) return 0;
    *d0=(uint16_t)(W(p,F_X)-W(o,F_X)+d1);
    if (neg16(*d0)) return 0;
    return *d0<d2;
}
static uint32_t bridge_piece(Z *z,uint8_t *o,uint16_t *d0,uint16_t *y) {  /* a2 = $30/$34(a0); d0 index, returns sub2_y_pos(a2,d0*6) */
    uint32_t a2=LG(o,0x30);
    if (*d0>=8u) {a2=LG(o,0x34);*d0=(uint16_t)(*d0-8u);}
    uint16_t off=(uint16_t)(*d0*6u);
    *y=W(P(z,a2),F_SUB2Y+off);return a2;
}
static void bridge_38aa2(Z *z,uint32_t a0,uint32_t a1,uint16_t d1,uint16_t d2,uint16_t d3,unsigned d6,unsigned d5) {
    uint8_t *o=P(z,a0),*p=P(z,a1);uint8_t bit=(uint8_t)(1u<<(d6&7u));uint16_t d0;
    int air=(p[F_STATUS]&ST_INAIR)!=0;uint16_t dx=(uint16_t)(W(p,F_X)-W(o,F_X)+d1);(void)air;(void)dx; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,(o[F_STATUS]&bit)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: sub_38AA2: btst, beq.s */
    if (o[F_STATUS]&bit) {
        cpu_time(16,air?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (!air) {                                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,12,12,4,neg16(dx)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, add.w, bmi.s */
            if (!neg16(dx)) cpu_time(4,dx<d2?10:8);                                 /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (bridge_in_range(z,a0,a1,d1,d2,&d0)) {
            cpu_time(14,14,16,8,(d0>>4)>=8?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_38AD0: lsr.w, move.b, movea.l, cmpi.w, blo.s */
            if ((d0>>4)>=8) cpu_time(16,8);                                         /* TONGARA-EXTRAS: 68000 time: movea.l, subi.w */
            cpu_time(4,4,4,4,14,4,4,12,4,12,4,16);                                  /* TONGARA-EXTRAS: 68000 time: loc_38AE8: add.w, move.w, add.w, add.w, move.w, subq.w, moveq, move.b, sub.w, move.w, moveq, rts */
            d0=(uint16_t)(d0>>4);o[d5]=(uint8_t)d0;
            uint16_t y;bridge_piece(z,o,&d0,&y);
            d0=(uint16_t)(y-8u);d0=(uint16_t)(d0-p[F_YRAD]);SW(p,F_Y,d0);return;
        }
        cpu_time(20,16,4,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_38AC2: bclr, bclr, moveq, rts */
        p[F_STATUS]&=(uint8_t)~ST_ONOBJ;o[F_STATUS]&=(uint8_t)~bit;return;  /* loc_38AC2 */
    }
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_38B06: move.w, jsr sub_1E410 */
    bridge_1e410(z,a0,a1,d1,d2,d3,d6);                                     /* loc_38B06 */
    cpu_time(8,12,(o[F_STATUS]&bit)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
    if (o[F_STATUS]&bit) cpu_time(4,12,12,4,14,14);                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, add.w, lsr.w, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_38B28: rts */
    if (o[F_STATUS]&bit) {
        d0=(uint16_t)(W(p,F_X)-W(o,F_X)+d1);d0=(uint16_t)(d0>>4);o[d5]=(uint8_t)d0;
    }
}
static void bridge_38a88(Z *z,uint32_t a0,uint16_t d1,uint16_t d2,uint16_t d3) {
    cpu_time(8,4,4);                                                                /* TONGARA-EXTRAS: 68000 time: sub_38A88: lea, moveq, moveq */
    cpu_movem_l(4,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s sub_38AA2 */
    bridge_38aa2(z,a0,S3K_RAM_PLAYER_2,d1,d2,d3,4,0x3b);
    cpu_movem_l(4,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(8,4,4);                                                                /* TONGARA-EXTRAS: 68000 time: lea, subq.b, moveq */
    bridge_38aa2(z,a0,S3K_RAM_PLAYER_1,d1,d2,d3,3,0x3f);
}
static void bridge_38ba8(Z *z,uint32_t a0,uint32_t a1,uint16_t d1,uint16_t d2,unsigned d6) {
    uint8_t *o=P(z,a0),*p=P(z,a1);
    cpu_time(12,neg16(W(p,F_YVEL))?10:8);                                           /* TONGARA-EXTRAS: 68000 time: sub_38BA8: tst.w, bmi.s */
    if (neg16(W(p,F_YVEL))) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: locret_38BD6: rts */
    if (neg16(W(p,F_YVEL))) return;
    uint16_t d0=(uint16_t)(W(p,F_X)-W(o,F_X)+d1);
    cpu_time(12,12,4,neg16(d0)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, bmi.s */
    if (neg16(d0)) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_38BD6: rts */
    if (neg16(d0)) return;
    cpu_time(4,d0>=d2?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
    if (d0>=d2) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_38BD6: rts */
    if (d0>=d2) return;
    cpu_time(14,4,4,4,4,4,12,4,12);                                                 /* TONGARA-EXTRAS: 68000 time: lsr.w, move.w, add.w, add.w, neg.w, addq.w, move.w, sub.w, jmp loc_1E45A */
    d0=(uint16_t)(d0>>4);uint16_t d3=d0;d0=(uint16_t)(d0+d0);d3=(uint16_t)(d3+d0);
    d3=(uint16_t)(0u-d3);d3=(uint16_t)(d3+8u);
    d0=(uint16_t)(W(o,F_Y)-d3);
    bridge_ride(z,a0,a1,d0,d6);                                            /* jmp loc_1E45A */
}
static void bridge_38b44(Z *z,uint32_t a0,uint32_t a1,uint16_t d1,uint16_t d2,unsigned d6,unsigned d5) {
    uint8_t *o=P(z,a0),*p=P(z,a1);uint8_t bit=(uint8_t)(1u<<(d6&7u));uint16_t d0;(void)d5;
    int air=(p[F_STATUS]&ST_INAIR)!=0;uint16_t dx=(uint16_t)(W(p,F_X)-W(o,F_X)+d1);(void)air;(void)dx; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,(o[F_STATUS]&bit)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: sub_38B44: btst, beq.s */
    if (o[F_STATUS]&bit) {
        cpu_time(16,air?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (!air) {                                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,12,12,4,neg16(dx)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, add.w, bmi.s */
            if (!neg16(dx)) cpu_time(4,dx<d2?10:8);                                 /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (bridge_in_range(z,a0,a1,d1,d2,&d0)) {
            cpu_time(14,16,8,(d0>>4)>=8?8:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_38B72: lsr.w, movea.l, cmpi.w, blo.s */
            if ((d0>>4)>=8) cpu_time(16,8);                                         /* TONGARA-EXTRAS: 68000 time: movea.l, subi.w */
            cpu_time(4,4,4,4,14,4,4,12,4,12,4,16);                                  /* TONGARA-EXTRAS: 68000 time: loc_38B86: add.w, move.w, add.w, add.w, move.w, subq.w, moveq, move.b, sub.w, move.w, moveq, rts */
            d0=(uint16_t)(d0>>4);uint16_t y;bridge_piece(z,o,&d0,&y);
            d0=(uint16_t)(y-8u);d0=(uint16_t)(d0-p[F_YRAD]);SW(p,F_Y,d0);return;
        }
        cpu_time(20,16,4,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_38B64: bclr, bclr, moveq, rts */
        p[F_STATUS]&=(uint8_t)~ST_ONOBJ;o[F_STATUS]&=(uint8_t)~bit;return;  /* loc_38B64 */
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_38BA4: bsr.s sub_38BA8 */
    bridge_38ba8(z,a0,a1,d1,d2,d6);                                        /* loc_38BA4 */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
}
static void bridge_38b2a(Z *z,uint32_t a0,uint16_t d1,uint16_t d2) {
    cpu_time(8,4,4);                                                                /* TONGARA-EXTRAS: 68000 time: sub_38B2A: lea, moveq, moveq */
    cpu_movem_l(4,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s sub_38B44 */
    bridge_38b44(z,a0,S3K_RAM_PLAYER_2,d1,d2,4,0x3b);
    cpu_movem_l(4,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(8,4,4);                                                                /* TONGARA-EXTRAS: 68000 time: lea, subq.b, moveq */
    bridge_38b44(z,a0,S3K_RAM_PLAYER_1,d1,d2,3,0x3f);
}
static void bridge_38bea(Z *z,uint32_t a0,uint32_t a1,uint16_t d1,uint16_t d2,unsigned d6,unsigned d5) {
    uint8_t *o=P(z,a0);uint16_t d0;
    const uint8_t *p=P(z,a1);                                                       /* TONGARA-EXTRAS: 68000 time */
    int air=(p[F_STATUS]&ST_INAIR)!=0;uint16_t dx=(uint16_t)(W(p,F_X)-W(o,F_X)+d1);(void)air;(void)dx; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,(o[F_STATUS]&(uint8_t)(1u<<(d6&7u)))?8:10);                         /* TONGARA-EXTRAS: 68000 time: sub_38BEA: btst, beq.s */
    if (!(o[F_STATUS]&(uint8_t)(1u<<(d6&7u)))) cpu_time(16);                        /* TONGARA-EXTRAS: 68000 time: locret_38C10: rts */
    if (!(o[F_STATUS]&(uint8_t)(1u<<(d6&7u)))) return;
    cpu_time(16,air?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!air) {                                                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,12,12,4,neg16(dx)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, add.w, bmi.s */
        if (!neg16(dx)) {                                                           /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,dx>=d2?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
            if (dx<d2) cpu_time(14,14);                                             /* TONGARA-EXTRAS: 68000 time: lsr.w, move.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_38C10: rts */
    if (!bridge_in_range(z,a0,a1,d1,d2,&d0)) return;
    o[d5]=(uint8_t)(d0>>4);
}
static void bridge_38bd8(Z *z,uint32_t a0,uint16_t d1,uint16_t d2) {
    cpu_time(8,4,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: sub_38BD8: lea, moveq, moveq, bsr.s sub_38BEA */
    bridge_38bea(z,a0,S3K_RAM_PLAYER_2,d1,d2,4,0x3b);
    cpu_time(8,4,4);                                                                /* TONGARA-EXTRAS: 68000 time: lea, subq.b, moveq */
    bridge_38bea(z,a0,S3K_RAM_PLAYER_1,d1,d2,3,0x3f);
}
/* sub_38C8E / sub_38C12: the wobble animation of the sub-sprite frames */
static void bridge_38c8e(Z *z,uint8_t *a1,uint8_t *a2,uint8_t d0) {
    (void)z;
    cpu_time(8,d0>=8u?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: sub_38C8E: cmpi.b, bhs.s */
    if (d0<8u) {unsigned off=(unsigned)d0*6u;
        cpu_time(4,4,4,4,14,a1[off]?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.w, add.w, add.w, add.w, tst.b, bne.s */
        if (!a1[off]) cpu_time(18);                                                 /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_38CA8: rts */
        if (!a1[off]) a1[off]=1;
        return;}
    unsigned off=(unsigned)(d0-8u)*6u;
    cpu_time(4,4,4,4,4,14,a2[off]?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_38CAA: subq.w, move.w, add.w, add.w, add.w, tst.b, bne.s */
    if (!a2[off]) cpu_time(18);                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_38CC0: rts */
    if (!a2[off]) a2[off]=1;
}
static void bridge_38c12(Z *z,uint32_t a0) {
    uint8_t *o=P(z,a0);
    uint32_t b1=LG(o,0x30)+F_SUB2FRAME,b2=LG(o,0x34)+F_SUB2FRAME;
    cpu_time(16,8,16,8,4,4,12,8,(o[F_STATUS]&P1_STAND)?8:10);                       /* TONGARA-EXTRAS: 68000 time: sub_38C12: movea.l, lea, movea.l, lea, moveq, moveq, move.b, andi.w, beq.s */
    if (o[F_STATUS]&P1_STAND) {                                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,W(P(z,S3K_RAM_PLAYER_1),F_XVEL)?8:10);                          /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (W(P(z,S3K_RAM_PLAYER_1),F_XVEL)) cpu_time(12,18);                       /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w sub_38C8E */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if ((o[F_STATUS]&P1_STAND) && W(P(z,S3K_RAM_PLAYER_1),F_XVEL)) bridge_38c8e(z,P(z,b1),P(z,b2),o[0x3f]);
    cpu_time(12,8,(o[F_STATUS]&P2_STAND)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_38C3E: move.b, andi.w, beq.s */
    if (o[F_STATUS]&P2_STAND) {                                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,W(P(z,S3K_RAM_PLAYER_2),F_XVEL)?8:10);                          /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (W(P(z,S3K_RAM_PLAYER_2),F_XVEL)) cpu_time(12,18);                       /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w sub_38C8E */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if ((o[F_STATUS]&P2_STAND) && W(P(z,S3K_RAM_PLAYER_2),F_XVEL)) bridge_38c8e(z,P(z,b1),P(z,b2),o[0x3b]);
    cpu_time(16,8,8,4,12,4);                                                        /* TONGARA-EXTRAS: 68000 time: loc_38C56: movea.l, lea, lea, moveq, move.b, subq.b */
    uint32_t a1=LG(o,0x30),a2=a1+0x4d;a1+=F_SUB2FRAME;
    int d1=(int)(uint8_t)(o[F_SUBTYPE]-1u);
    for (;;) {                                                             /* loc_38C6A (dbf over the low word) */
        uint8_t *f=P(z,a1);
        cpu_time(8,*f?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_38C6A: tst.b, beq.s */
        if (*f) {                                                                   /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,12,(uint8_t)(*f+1u)<0xc?10:8);                              /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, blo.s */
            if ((uint8_t)(*f+1u)>=0xc) cpu_time(12);                                /* TONGARA-EXTRAS: 68000 time: move.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,6,(uint16_t)(a1+6u)==(uint16_t)a2?8:10);                         /* TONGARA-EXTRAS: 68000 time: loc_38C7A: addq.w, cmpa.w, bne.s */
        if ((uint16_t)(a1+6u)==(uint16_t)a2) cpu_time(16,8);                        /* TONGARA-EXTRAS: 68000 time: movea.l, lea */
        cpu_time(d1?10:14);                                                         /* TONGARA-EXTRAS: 68000 time: loc_38C88: dbf */
        if (*f) {*f=(uint8_t)(*f+1u);if (*f>=0xc) *f=0;}
        a1+=6;                                                             /* addq.w #next_subspr,a1 */
        if ((uint16_t)a1==(uint16_t)a2) a1=LG(o,0x34)+F_SUB2FRAME;
        if (--d1<0) break;
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
}
/* sub_38CC2 / sub_38D74: bend the bridge under the player's weight */
static void bridge_bend(Z *z,uint32_t a0,int ramp) {
    uint8_t *o=P(z,a0);int16_t s,c;
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: sub_38CC2: move.b, jsr GetSineCosine */
    sine_cosine(z,o[0x3e],&s,&c);uint16_t d4=(uint16_t)s;
    cpu_time(4,12,4,12,14,4,12,4,4,4,12,14,8,14,12);                                /* TONGARA-EXTRAS: 68000 time: move.w, lea, moveq, move.b, lsl.w, moveq, move.b, move.w, add.w, moveq, lea, move.b, andi.w, lsl.w, lea */
    if (ramp) cpu_time(12);                                                         /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16,8,8);                                                               /* TONGARA-EXTRAS: 68000 time: movea.l, lea, lea */
    uint16_t d0=(uint16_t)((unsigned)o[F_SUBTYPE]<<4);
    uint16_t d3=o[0x3f],d2=d3;d3=(uint16_t)(d3+d0);
    uint16_t d5=rom8(z,S3K_ROM_BYTE_38E2A-0x80u+d3);
    d3&=0xfu;d3=(uint16_t)(d3<<4);
    uint32_t a3=S3K_ROM_BRIDGEBENDDATA+d3;uint32_t a4=S3K_ROM_BRIDGEBENDDATA;
    uint16_t d6=W(o,0x3c);
    uint32_t a1=LG(o,0x30),a2=a1+0x4a;a1+=F_SUB2Y;
    int n=(int)d2;
    for (;;) {                                                             /* loc_38D08 / loc_38DBE */
        cpu_time(4,8,4);                                                            /* TONGARA-EXTRAS: 68000 time: loc_38D08: moveq, move.b, addq.w */
        cpu_mulu(d5,0);                                                             /* TONGARA-EXTRAS: 68000 time: mulu.w */
        cpu_mulu(d4,0);                                                             /* TONGARA-EXTRAS: 68000 time: mulu.w */
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: swap */
        if (ramp) cpu_time(4,4);                                                    /* TONGARA-EXTRAS: 68000 time: add.w, addq.w */
        else cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: add.w */
        cpu_time(8,8,6,(uint16_t)(a1+6u)==(uint16_t)a2?8:10);                       /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, cmpa.w, bne.s */
        if ((uint16_t)(a1+6u)==(uint16_t)a2) cpu_time(16,8);                        /* TONGARA-EXTRAS: 68000 time: movea.l, lea */
        cpu_time(n?10:14);                                                          /* TONGARA-EXTRAS: 68000 time: loc_38D28: dbf */
        uint32_t m=(uint32_t)rom8(z,a3++)+1u;
        m=(uint16_t)m*(uint32_t)d5;m=(uint16_t)m*(uint32_t)d4;
        uint16_t r=(uint16_t)(m>>16);
        if (ramp) {r=(uint16_t)(r+d6);d6=(uint16_t)(d6+3u);} else r=(uint16_t)(r+W(o,0x3c));
        SW(P(z,a1),0,r);a1+=6;
        if ((uint16_t)a1==(uint16_t)a2) a1=LG(o,0x34)+F_SUB2Y;
        if (--n<0) break;
    }
    d0=o[F_SUBTYPE];d3=o[0x3f];
    uint8_t b=(uint8_t)(d3+1u);b=(uint8_t)(b-d0);b=(uint8_t)(0u-b);
    cpu_time(4,12,4,12,4,4,4,(b&0x80u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, moveq, move.b, addq.b, sub.b, neg.b, bmi.s */
    if (b&0x80u) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: locret_38D72: rts */
    if (b&0x80u) return;
    cpu_time(4,14,12,8,4,b==0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.w, lsl.w, lea, adda.w, subq.w, bcs.s */
    if (b==0) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: locret_38D72: rts */
    d3=b;d2=d3;d3=(uint16_t)(d3<<4);a3=a4+d3;a3+=d2;
    if (d2==0) return;                                                     /* subq.w #1,d2 / bcs */
    n=(int)(d2-1u);
    for (;;) {                                                             /* loc_38D4E / loc_38E04 */
        cpu_time(4,10,4);                                                           /* TONGARA-EXTRAS: 68000 time: loc_38D4E: moveq, move.b, addq.w */
        cpu_mulu(d5,0);                                                             /* TONGARA-EXTRAS: 68000 time: mulu.w */
        cpu_mulu(d4,0);                                                             /* TONGARA-EXTRAS: 68000 time: mulu.w */
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: swap */
        if (ramp) cpu_time(4,4);                                                    /* TONGARA-EXTRAS: 68000 time: add.w, addq.w */
        else cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: add.w */
        cpu_time(8,8,6,(uint16_t)(a1+6u)==(uint16_t)a2?8:10);                       /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, cmpa.w, bne.s */
        if ((uint16_t)(a1+6u)==(uint16_t)a2) cpu_time(16,8);                        /* TONGARA-EXTRAS: 68000 time: movea.l, lea */
        cpu_time(n?10:14);                                                          /* TONGARA-EXTRAS: 68000 time: loc_38D6E: dbf */
        a3--;uint32_t m=(uint32_t)rom8(z,a3)+1u;
        m=(uint16_t)m*(uint32_t)d5;m=(uint16_t)m*(uint32_t)d4;
        uint16_t r=(uint16_t)(m>>16);
        if (ramp) {r=(uint16_t)(r+d6);d6=(uint16_t)(d6+3u);} else r=(uint16_t)(r+W(o,0x3c));
        SW(P(z,a1),0,r);a1+=6;
        if ((uint16_t)a1==(uint16_t)a2) a1=LG(o,0x34)+F_SUB2Y;
        if (--n<0) break;
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_38D72: rts */
}
static void bridge_387e0(Z *z,uint32_t a0) {                              /* loc_387E0 */
    uint8_t *o=P(z,a0);
    uint8_t d0=(uint8_t)(o[F_STATUS]&0x18u);
    cpu_time(12,8,d0?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: loc_387E0: move.b, andi.b, bne.s */
    if (!d0) {
        cpu_time(12,o[0x3e]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (o[0x3e]) cpu_time(16,10,18);                                            /* TONGARA-EXTRAS: 68000 time: subq.b, bra.s, loc_3881E: bsr.w sub_38CC2 */
        if (o[0x3e]) {o[0x3e]=(uint8_t)(o[0x3e]-4u);bridge_bend(z,a0,0);}   /* loc_387F6 skipped; loc_3881E */
        else goto loc_38822;
    } else {
        cpu_time(8,(d0&0x10u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_387F6: andi.b, beq.s */
        if (d0&0x10u) {
            uint8_t diff=(uint8_t)(o[0x3f]-o[0x3b]);
            cpu_time(12,12,diff?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.b, sub.b, beq.s */
            if (diff) {                                                             /* TONGARA-EXTRAS: 68000 time */
                cpu_time(o[0x3f]>=o[0x3b]?10:8);                                    /* TONGARA-EXTRAS: 68000 time: bcc.s */
                if (o[0x3f]<o[0x3b]) cpu_time(16,10);                               /* TONGARA-EXTRAS: 68000 time: addq.b, bra.s */
                else cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: loc_3880E: subq.b */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if (diff) {if (o[0x3f]>=o[0x3b]) o[0x3f]=(uint8_t)(o[0x3f]-1u);else o[0x3f]=(uint8_t)(o[0x3f]+1u);}
        }
        cpu_time(16,o[0x3e]==0x40?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_38812: cmpi.b, beq.s */
        if (o[0x3e]!=0x40) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: addq.b */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3881E: bsr.w sub_38CC2 */
        if (o[0x3e]!=0x40) o[0x3e]=(uint8_t)(o[0x3e]+4u);
        bridge_bend(z,a0,0);
    }
loc_38822:
    {
        cpu_time(4,12,12,4,4,4,4,12,18);                                            /* TONGARA-EXTRAS: 68000 time: loc_38822: moveq, move.b, lsl.w, move.w, addq.w, add.w, moveq, move.w, bsr.w sub_38A88 */
        uint16_t d1=(uint16_t)((unsigned)o[F_SUBTYPE]<<3),d2=d1;d1=(uint16_t)(d1+8u);d2=(uint16_t)(d2+d2);
        bridge_38a88(z,a0,d1,d2,8);
    }
    bridge_3883a(z,a0);
}
static void bridge_3883a(Z *z,uint32_t a0) {                              /* loc_3883A */
    uint8_t *o=P(z,a0);
    uint16_t d0=(uint16_t)((W(o,F_X)&0xff80u)-RW(z,S3K_RAM_CAMERA_X_POS_COARSE_BACK));
    cpu_time(12,8,12,8,d0>0x280?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_3883A: move.w, andi.w, sub.w, cmpi.w, bhi.s */
    if (d0<=0x280) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0<=0x280) return;
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_3884E: movea.l, jsr Delete_Referenced_Sprite */
    CK(s3k_delete_referenced_sprite(z->m,LG(o,0x30)));                     /* Delete_Referenced_Sprite */
    cpu_time(16,o[F_SUBTYPE]>8?8:10);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, bls.s */
    if (o[F_SUBTYPE]>8) cpu_time(16,20);                                            /* TONGARA-EXTRAS: 68000 time: movea.l, jsr Delete_Referenced_Sprite */
    if (o[F_SUBTYPE]>8) CK(s3k_delete_referenced_sprite(z->m,LG(o,0x34)));
    cpu_time(12,W(o,F_RESPAWN)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_3886A: move.w, beq.s */
    if (W(o,F_RESPAWN)) cpu_time(4,16);                                             /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_38876: jmp Delete_Current_Sprite */
    delete_with_respawn(z,a0);                                             /* loc_3886A */
}
static void bridge_3887c(Z *z,uint32_t a0) {                              /* loc_3887C */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3887C: jmp Draw_Sprite */
    draw(z,a0);
}
static void bridge_38882(Z *z,uint32_t a0) {                              /* loc_38882 (ICZ) */
    uint8_t *o=P(z,a0);
    uint8_t d0=(uint8_t)(o[F_STATUS]&0x18u);
    cpu_time(12,8,d0?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: loc_38882: move.b, andi.b, bne.s */
    if (!d0) {
        cpu_time(12,o[0x3e]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (o[0x3e]) cpu_time(16,10,18);                                            /* TONGARA-EXTRAS: 68000 time: subq.b, bra.s, loc_388C0: bsr.w sub_38CC2 */
        if (o[0x3e]) {o[0x3e]=(uint8_t)(o[0x3e]-4u);bridge_bend(z,a0,0);}
        else goto loc_388c4;
    } else {
        cpu_time(8,(d0&0x10u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_38898: andi.b, beq.s */
        if (d0&0x10u) {
            uint8_t diff=(uint8_t)(o[0x3f]-o[0x3b]);
            cpu_time(12,12,diff?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.b, sub.b, beq.s */
            if (diff) {                                                             /* TONGARA-EXTRAS: 68000 time */
                cpu_time(o[0x3f]>=o[0x3b]?10:8);                                    /* TONGARA-EXTRAS: 68000 time: bcc.s */
                if (o[0x3f]<o[0x3b]) cpu_time(16,10);                               /* TONGARA-EXTRAS: 68000 time: addq.b, bra.s */
                else cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: loc_388B0: subq.b */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if (diff) {if (o[0x3f]>=o[0x3b]) o[0x3f]=(uint8_t)(o[0x3f]-1u);else o[0x3f]=(uint8_t)(o[0x3f]+1u);}
        }
        cpu_time(16,o[0x3e]==0x40?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_388B4: cmpi.b, beq.s */
        if (o[0x3e]!=0x40) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: addq.b */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_388C0: bsr.w sub_38CC2 */
        if (o[0x3e]!=0x40) o[0x3e]=(uint8_t)(o[0x3e]+4u);
        bridge_bend(z,a0,0);
    }
loc_388c4:
    {
        cpu_time(4,12,12,4,4,4,4,12,18);                                            /* TONGARA-EXTRAS: 68000 time: loc_388C4: moveq, move.b, lsl.w, move.w, addq.w, add.w, moveq, move.w, bsr.w sub_38A88 */
        uint16_t d1=(uint16_t)((unsigned)o[F_SUBTYPE]<<3),d2=d1;d1=(uint16_t)(d1+8u);d2=(uint16_t)(d2+d2);
        bridge_38a88(z,a0,d1,d2,8);
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_38C12 */
    bridge_38c12(z,a0);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_3883A */
    bridge_3883a(z,a0);
}
static void bridge_388e4(Z *z,uint32_t a0) {                              /* loc_388E4 (collapsing piece) */
    uint8_t *o=P(z,a0);
    cpu_time(12,o[0x34]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_388E4: tst.b, beq.s */
    if (o[0x34]) cpu_time(16,12);                                                   /* TONGARA-EXTRAS: 68000 time: subq.b, jmp Draw_Sprite */
    if (o[0x34]) {o[0x34]=(uint8_t)(o[0x34]-1u);draw(z,a0);return;}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_388F4: jsr MoveSprite */
    move_sprite(z,a0);
    cpu_time(12,(o[F_RENDER]&0x80u)?8:10,12);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s, jmp Draw_Sprite or Delete_Current_Sprite */
    if (o[F_RENDER]&0x80u) {draw(z,a0);return;}
    delete_current(z,a0);                                                  /* loc_38906 */
}
static void bridge_3890c(Z *z,uint32_t a0) {                              /* loc_3890C */
    uint8_t *o=P(z,a0);
    cpu_time(12,o[0x34]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_3890C: tst.b, beq.s */
    if (o[0x34]) cpu_time(16,16);                                                   /* TONGARA-EXTRAS: 68000 time: subq.b, rts */
    if (o[0x34]) {o[0x34]=(uint8_t)(o[0x34]-1u);return;}
    cpu_time(20,(o[F_STATUS]&P1_STAND)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_38918: bclr, beq.s */
    if (o[F_STATUS]&P1_STAND) cpu_time(20,20);                                      /* TONGARA-EXTRAS: 68000 time: bclr, bset */
    if (o[F_STATUS]&P1_STAND) {
        o[F_STATUS]&=(uint8_t)~P1_STAND;
        P(z,S3K_RAM_PLAYER_1)[F_STATUS]&=(uint8_t)~ST_ONOBJ;P(z,S3K_RAM_PLAYER_1)[F_STATUS]|=ST_INAIR;
    }
    cpu_time(20,(o[F_STATUS]&P2_STAND)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_3892C: bclr, beq.s */
    if (o[F_STATUS]&P2_STAND) cpu_time(20,20);                                      /* TONGARA-EXTRAS: 68000 time: bclr, bset */
    if (o[F_STATUS]&P2_STAND) {                                            /* loc_3892C */
        o[F_STATUS]&=(uint8_t)~P2_STAND;
        P(z,S3K_RAM_PLAYER_2)[F_STATUS]&=(uint8_t)~ST_ONOBJ;P(z,S3K_RAM_PLAYER_2)[F_STATUS]|=ST_INAIR;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_38940: jmp Delete_Current_Sprite */
    delete_current(z,a0);                                                  /* loc_38940 */
}
/* sub_389DE: turns the sub-sprite carrier a3 into one free-falling object per sub-sprite (+ a small explosion each) */
static void bridge_389de(Z *z,uint32_t a0,uint32_t a3,uint32_t d4) {
    uint8_t *c=P(z,a3);uint32_t a4=S3K_ROM_BYTE_38A78;
    uint32_t a2=a3+F_SUB2X;
    int d6=(int)(uint16_t)(W(c,F_CHILDSPR)-1u);
    cpu_time(12,8,12,4,20,4,10);                                                    /* TONGARA-EXTRAS: 68000 time: sub_389DE: lea, lea, move.w, subq.w, bclr, movea.l, bra.s */
    c[F_RENDER]&=(uint8_t)~0x40u;
    uint32_t a1=a3;
    for (;;) {
        cpu_time(12,28,20,20,20,20,20,20,16,16,8,12,16,4,20);                       /* TONGARA-EXTRAS: 68000 time: loc_38A00: move.l to movea.l, jsr AllocateObjectAfterCurrent */
        uint8_t *q=P(z,a1);
        SL(q,0,d4);SL(q,F_MAP,LG(c,F_MAP));q[F_RENDER]=c[F_RENDER];SW(q,F_ART,W(c,F_ART));SW(q,F_PRIORITY,W(c,F_PRIORITY));
        q[F_WIDTH]=c[F_WIDTH];q[F_HEIGHT]=c[F_HEIGHT];SW(q,F_PRIORITY,W(c,F_PRIORITY));
        SW(q,F_X,W(P(z,a2),0));a2+=2;SW(q,F_Y,W(P(z,a2),0));a2+=2;
        uint16_t d0=W(P(z,a2),0);a2+=2;q[F_FRAME]=(uint8_t)d0;
        q[0x34]=rom8(z,a4);a4++;
        uint32_t a5=a1;
        int found=alloc_after(z,a0,&a1);
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) goto done;                                             /* bne.s loc_38A64 */
        {
            cpu_time(20,20,20,20,d6?10:14);                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b, dbf */
            uint8_t *e=P(z,a1),*f=P(z,a5);
            set_code(z,a1,S3K_ROM_LOC_1E6EC);SW(e,F_X,W(f,F_X));SW(e,F_Y,W(f,F_Y));e[F_ATIMER]=rom8(z,a4-1u);
        }
        if (--d6<0) break;                                                 /* dbf d6,loc_389F8 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_389F8: jsr AllocateObjectAfterCurrent */
        found=alloc_after(z,a0,&a1);
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) goto done;                                             /* loc_389F8 */
    }
done:
    cpu_time(16,16,4,12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_38A64: move.w, move.w, moveq, jmp Play_SFX */
    SW(c,F_SUB2X,0);SW(c,F_SUB2Y,0);sfx(z,S3K_SFX_BRIDGECOLLAPSE);
}
static void bridge_389c8(Z *z,uint32_t a0,uint32_t d4) {                  /* loc_389C8 */
    uint8_t *o=P(z,a0);
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_389C8: movea.l, bsr.s sub_389DE */
    bridge_389de(z,a0,LG(o,0x30),d4);
    cpu_time(16,o[F_SUBTYPE]>8?8:10);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, bls.s */
    if (o[F_SUBTYPE]>8) cpu_time(16,18);                                            /* TONGARA-EXTRAS: 68000 time: movea.l, bsr.s sub_389DE */
    if (o[F_SUBTYPE]>8) bridge_389de(z,a0,LG(o,0x34),d4);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_389DC: rts */
}
static void bridge_387b6(Z *z,uint32_t a0) {                              /* loc_387B6 */
    uint8_t *o=P(z,a0);
    cpu_time(12,8,8,12,8,*(P(z,S3K_RAM_LEVEL_TRIGGER_ARRAY)+(o[F_SUBTYPE]&0xfu))?8:10);/* TONGARA-EXTRAS: 68000 time: loc_387B6: move.b, andi.w, lea, lea, tst.b, beq.s */
    if (*(P(z,S3K_RAM_LEVEL_TRIGGER_ARRAY)+(o[F_SUBTYPE]&0xfu))) {
        cpu_time(20,16,12,10);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.l, bra.w loc_389C8 */
        set_code(z,a0,S3K_ROM_LOC_3890C);o[0x34]=0xe;
        bridge_389c8(z,a0,S3K_ROM_LOC_388E4);return;
    }
    bridge_387e0(z,a0);
}
static void bridge_38950(Z *z,uint32_t a0) {                              /* loc_38950 */
    uint8_t *o=P(z,a0);
    uint8_t d0=(uint8_t)(o[F_STATUS]&0x18u);
    cpu_time(12,8,d0?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: loc_38950: move.b, andi.b, bne.s */
    if (!d0) {
        cpu_time(12,o[0x3e]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (o[0x3e]) cpu_time(16,10,18);                                            /* TONGARA-EXTRAS: 68000 time: subq.b, bra.s, loc_389A4: bsr.w sub_38D74 */
        if (o[0x3e]) {o[0x3e]=(uint8_t)(o[0x3e]-4u);bridge_bend(z,a0,1);}
        else goto loc_389a8;
    } else {
        cpu_time(4,12,12,4,4,4,18);                                                 /* TONGARA-EXTRAS: 68000 time: loc_38966: moveq, move.b, lsl.w, move.w, addq.w, add.w, bsr.w sub_38BD8 */
        uint16_t d1=(uint16_t)((unsigned)o[F_SUBTYPE]<<3),d2=d1;d1=(uint16_t)(d1+8u);d2=(uint16_t)(d2+d2);
        bridge_38bd8(z,a0,d1,d2);
        cpu_time(12,8,(o[F_STATUS]&0x10u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
        if (o[F_STATUS]&0x10u) {
            uint8_t diff=(uint8_t)(o[0x3f]-o[0x3b]);
            cpu_time(12,12,diff?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.b, sub.b, beq.s */
            if (diff) {                                                             /* TONGARA-EXTRAS: 68000 time */
                cpu_time(o[0x3f]>=o[0x3b]?10:8);                                    /* TONGARA-EXTRAS: 68000 time: bcc.s */
                if (o[0x3f]<o[0x3b]) cpu_time(16,10);                               /* TONGARA-EXTRAS: 68000 time: addq.b, bra.s */
                else cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: loc_38994: subq.b */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if (diff) {if (o[0x3f]>=o[0x3b]) o[0x3f]=(uint8_t)(o[0x3f]-1u);else o[0x3f]=(uint8_t)(o[0x3f]+1u);}
        }
        cpu_time(16,o[0x3e]==0x40?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_38998: cmpi.b, beq.s */
        if (o[0x3e]!=0x40) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: addq.b */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_389A4: bsr.w sub_38D74 */
        if (o[0x3e]!=0x40) o[0x3e]=(uint8_t)(o[0x3e]+4u);
        bridge_bend(z,a0,1);
    }
loc_389a8:
    {
        cpu_time(4,12,12,4,4,4,4,12,18);                                            /* TONGARA-EXTRAS: 68000 time: loc_389A8: moveq, move.b, lsl.w, move.w, addq.w, add.w, moveq, move.w, bsr.w sub_38B2A */
        uint16_t d1=(uint16_t)((unsigned)o[F_SUBTYPE]<<3),d2=d1;d1=(uint16_t)(d1+8u);d2=(uint16_t)(d2+d2);
        bridge_38b2a(z,a0,d1,d2);
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_38C12 */
    bridge_38c12(z,a0);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_3883A */
    bridge_3883a(z,a0);
}
static void bridge_38946(Z *z,uint32_t a0) {                              /* loc_38946 */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_38946: bsr.w sub_38D74 */
    bridge_bend(z,a0,1);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    set_code(z,a0,S3K_ROM_LOC_38950);bridge_38950(z,a0);
}

/* ---- Object dispatcher --------------------------------------------------------------------------------------------------- */
S3kResult s3k_hcz_zone_objects_call(S3kMemory *m,uint32_t code,uint32_t a0,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    Z zs;zs.m=m;zs.bus=bus;zs.user=user;zs.err=S3K_OK;Z *z=&zs;*handled=1;
    switch (code) {
    case S3K_ROM_OBJ_HCZWATERRUSH:obj_hcz_water_rush(z,a0);break;
    case S3K_ROM_LOC_2FE34:water_rush_2fe34(z,a0);break;
    case S3K_ROM_LOC_2FE5E:water_rush_2fe5e(z,a0);break;
    case S3K_ROM_LOC_2FEB2:water_rush_2feb2(z,a0);break;
    case S3K_ROM_LOC_2FEBE:water_rush_2febe(z,a0);break;
    case S3K_ROM_OBJ_HCZWATERWALL:obj_hcz_water_wall(z,a0);break;
    case S3K_ROM_LOC_2FF2A:water_wall_2ff2a(z,a0);break;
    case S3K_ROM_LOC_2FF7C:water_wall_7c(z,a0);break;
    case S3K_ROM_LOC_3003C:water_wall_3003c(z,a0);break;
    case S3K_ROM_LOC_30106:water_wall_30106(z,a0);break;
    case S3K_ROM_LOC_3011A:water_wall_debris(z,a0);break;
    case S3K_ROM_LOC_301A8:water_wall_301a8(z,a0);break;
    case S3K_ROM_LOC_301DE:water_wall_301de(z,a0);break;
    case S3K_ROM_LOC_3021C:water_wall_3021c(z,a0);break;
    case S3K_ROM_LOC_3023E:water_wall_3023e(z,a0);break;
    case S3K_ROM_LOC_30294:water_wall_30294(z,a0);break;
    case S3K_ROM_LOC_302E6:water_wall_302e6(z,a0);break;
    case S3K_ROM_LOC_30338:water_wall_30338(z,a0);break;
    case S3K_ROM_LOC_3041A:water_wall_3041a(z,a0);break;
    case S3K_ROM_LOC_3052A:water_wall_3052a(z,a0);break;
    case S3K_ROM_OBJ_HCZCGZFAN:obj_hcz_cgz_fan(z,a0);break;
    case S3K_ROM_LOC_3064E:cgz_fan_3064e(z,a0);break;
    case S3K_ROM_LOC_30834:cgz_fan_30834(z,a0);break;
    case S3K_ROM_LOC_30850:cgz_fan_30850(z,a0);break;
    case S3K_ROM_LOC_30A10:cgz_fan_30a10(z,a0);break;
    case S3K_ROM_OBJ_HCZLARGEFAN:obj_hcz_large_fan(z,a0);break;
    case S3K_ROM_LOC_3093C:large_fan_3093c(z,a0);break;
    case S3K_ROM_LOC_3097E:large_fan_3097e(z,a0);break;
    case S3K_ROM_OBJ_HCZHANDLAUNCHER:obj_hcz_hand_launcher(z,a0);break;
    case S3K_ROM_LOC_30B58:hand_launcher_30b58(z,a0);break;
    case S3K_ROM_LOC_30C06:hand_launcher_30c06(z,a0);break;
    case S3K_ROM_LOC_30DEC:hand_launcher_30dec(z,a0);break;
    case S3K_ROM_OBJ_HCZCONVEYORBELT:obj_hcz_conveyor_belt(z,a0);break;
    case S3K_ROM_LOC_311C4:conveyor_belt_311c4(z,a0);break;
    case S3K_ROM_OBJ_HCZCONVERYORSPIKE:obj_hcz_conveyor_spike(z,a0);break;
    case S3K_ROM_LOC_31580:conveyor_spike_31580(z,a0);break;
    case S3K_ROM_LOC_3159E:conveyor_spike_3159e(z,a0);break;
    case S3K_ROM_LOC_315D2:conveyor_spike_315d2(z,a0);break;
    case S3K_ROM_LOC_315EE:conveyor_spike_315ee(z,a0);break;
    case S3K_ROM_OBJ_HCZSNAKEBLOCKS:obj_hcz_snake_blocks(z,a0);break;
    case S3K_ROM_LOC_25724:snake_blocks_25724(z,a0);break;
    case S3K_ROM_OBJ_HCZSPINNINGCOLUMN:obj_hcz_spinning_column(z,a0);break;
    case S3K_ROM_LOC_326B6:spinning_column_326b6(z,a0);break;
    case S3K_ROM_OBJ_HCZTWISTINGLOOP:obj_hcz_twisting_loop(z,a0);break;
    case S3K_ROM_LOC_3909C:twisting_loop_3909c(z,a0);break;
    case S3K_ROM_OBJ_TENSIONBRIDGE:obj_tension_bridge(z,a0);break;
    case S3K_ROM_LOC_387E0:bridge_387e0(z,a0);break;
    case S3K_ROM_LOC_387B6:bridge_387b6(z,a0);break;
    case S3K_ROM_LOC_3887C:bridge_3887c(z,a0);break;
    case S3K_ROM_LOC_38882:bridge_38882(z,a0);break;
    case S3K_ROM_LOC_388E4:bridge_388e4(z,a0);break;
    case S3K_ROM_LOC_3890C:bridge_3890c(z,a0);break;
    case S3K_ROM_LOC_38946:bridge_38946(z,a0);break;
    case S3K_ROM_LOC_38950:bridge_38950(z,a0);break;
    case S3K_ROM_OBJ_WATERDROP:obj_water_drop(z,a0);break;
    case S3K_ROM_LOC_382BA:water_drop_382ba(z,a0);break;
    case S3K_ROM_LOC_382FC:water_drop_382fc(z,a0);break;
    case S3K_ROM_LOC_38336:water_drop_38336(z,a0);break;
    case S3K_ROM_OBJ_HCZWATERSPLASH:obj_hcz_water_splash(z,a0);break;
    case S3K_ROM_LOC_38464:water_splash_38464(z,a0);break;
    case S3K_ROM_LOC_384B2:water_splash_384b2(z,a0);break;
    default:*handled=0;return S3K_OK;
    }
    return z->err;
}
