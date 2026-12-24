/* Mushroom Hill Zone scenery/platform objects (sonic3k.asm 81652-84520 plus Obj_MHZSwingVine 47004-47533):
 * Obj_MHZ_Pollen_Spawner / Obj_MHZ_Pollen, Obj_MHZTwistedVine, Obj_MHZMushroomCap, Obj_MHZPulleyLift, Obj_MHZCurledVine,
 * Obj_MHZStickyVine, Obj_MHZSwingBarHorizontal / Vertical, Obj_MHZMushroomPlatform, Obj_MHZMushroomParachute,
 * Obj_MHZMushroomCatapult, Obj_Updraft and Obj_MHZSwingVine (the AIZ/MHZ ride vine), every state routine they install in
 * their code pointer, the cheat-code sub_3E598 and all lookup tables (read from the supplied ROM at run time).
 * Original labels are kept in comments; FixBugs=0 quirks are preserved. Obj_BreakableWall (MHZ variant) is already native in
 * objects_aiz2objs.c (S3K_ROM_MAP_MHZBREAKABLEWALL branch). The mappings/animation scripts are ROM data used by the host. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_mhz_mb.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
enum { RENDER=4,ROUTINE=5,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,GVEL=0x1c,YRAD=0x1e,XRAD=0x1f,
       ANIM=0x20,PANIM=0x21,FRAME=0x22,ANIM_FRAME=0x23,ANIM_TIMER=0x24,ANGLE=0x26,FLIPANG=0x27,STATUS=0x2a,SUBTYPE=0x2c,
       FLIPTYPE=0x2d,OBJCTRL=0x2e,DJFLAG=0x2f,FLIPSREM=0x30,FLIPSPEED=0x31,MOVELOCK=0x32,CHARID=0x38,SPINDASH=0x3d,JUMPING=0x40,
       INTERACT=0x42,DEFYR=0x44,DEFXR=0x45,PARENT3=0x46,LRBSOLID=0x47,RESPAWN=0x48,CHILDSPR=0x16 };
enum { ST_FACING=1,ST_INAIR=2,ST_ROLL=4,ST_ONOBJ=8,ST_ROLLJUMP=0x10,ST_PUSH=0x20,ST_UNDERWATER=0x40 };
enum { SFX_RING_RIGHT=0x33,SFX_GRAB=0x4a,SFX_GROUND_SLIDE=0x7e,SFX_MUSHROOM_BOUNCE=0x87,SFX_PULLEY_MOVE=0x88,SFX_FLIPPER=0xae,
       SFX_WIND_QUIET=0xce };
#define ARTMHZ(n,pal,pri) ((uint16_t)(((unsigned)(pri)<<15)|((unsigned)(pal)<<13)|(0x347u+(unsigned)(n))))
#define P1 MB_RAM_PLAYER_1
#define P2 MB_RAM_PLAYER_2
typedef struct { S3kZ80Bus bus;void *user; } Host;
static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static uint32_t l32(const uint8_t *o,unsigned off) {return s3k_be32(o+off);}
static void p32(uint8_t *o,unsigned off,uint32_t v) {s3k_put32(o+off,v);}
static uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static uint32_t ref(uint16_t w) {return 0xffff0000u|w;}               /* movea.w on a RAM pointer */
static S3kResult rom8(S3kMemory *m,uint32_t a,uint8_t *v) {return s3k_read8(m,a,v);}
static S3kResult rom16(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t hi,lo;TRY(s3k_read8(m,a,&hi));TRY(s3k_read8(m,a+1u,&lo));*v=(uint16_t)(hi<<8|lo);return S3K_OK;
}
static S3kResult rom32(S3kMemory *m,uint32_t a,uint32_t *v) {
    uint16_t hi,lo;TRY(rom16(m,a,&hi));TRY(rom16(m,a+2u,&lo));*v=(uint32_t)hi<<16|lo;return S3K_OK;
}
/* Long at an address register that may hold a movea.w result: RAM or ROM. */
static S3kResult mem32(S3kMemory *m,uint32_t a,uint32_t *v) {
    if ((a&0xffffffu)>=0xff0000u) {*v=l32(RAM(m,a),0);return S3K_OK;}
    return rom32(m,a&0xffffffu,v);
}
static S3kResult sfx(S3kMemory *m,Host *h,uint8_t id) {return s3k_play_sfx(m,id,h->bus,h->user);}
static S3kResult dplc(S3kMemory *m,uint32_t player) {return s3k_perform_player_dplc(m,player,obj(m,player)[FRAME]);}
static S3kResult draw(S3kMemory *m,uint32_t a0) {return s3k_draw_sprite(m,a0);}
static S3kResult onscreen(S3kMemory *m,uint32_t a0) {return s3k_sprite_onscreen_test(m,a0);}
static S3kResult del(S3kMemory *m,uint32_t a) {return s3k_delete_sprite(m,a);}      /* Delete_Current/Referenced_Sprite */
static void move_sprite(S3kMemory *m,uint32_t a0) {s3k_move_sprite((S3kObject *)(void *)obj(m,a0));}
static void move_sprite2(S3kMemory *m,uint32_t a0) {s3k_move_sprite2((S3kObject *)(void *)obj(m,a0));}
static S3kResult alloc_after(S3kMemory *m,uint32_t a0,uint32_t *a1,int *found) {
    uint16_t counter;return s3k_allocate_object_after(m,a0,a1,&counter,found);
}
static uint32_t rnd(S3kMemory *m) {                                  /* Random_Number */
    uint32_t seed=l32(RAM(m,MB_RAM_RNG_SEED),0),r=s3k_random_number(&seed);p32(RAM(m,MB_RAM_RNG_SEED),0,seed);return r;
}
static S3kResult sincos(S3kMemory *m,uint8_t angle,int16_t *s,int16_t *c) {   /* GetSineCosine: d0 = sine, d1 = cosine */
    int32_t sv,cv;TRY(s3k_sine_cosine(&m->rom,angle,&sv,&cv));*s=(int16_t)sv;*c=(int16_t)cv;return S3K_OK;
}
static void clear_respawn(S3kMemory *m,const uint8_t *o) {            /* movea.w respawn_addr(a0),a2 / bclr #7,(a2) */
    uint16_t r=w16(o,RESPAWN);if (r&0x8000u) *RAM(m,r)&=0x7fu;       /* low words address the (read-only) cartridge */
}
/* "ptr in a word": a RAM byte pointer that writes ignored if it lands in ROM */
static int is_ram_word(uint16_t w) {return (w&0x8000u)!=0;}
static uint16_t ctrl1(S3kMemory *m) {return ram16(m,MB_RAM_CTRL_1_LOGICAL);}
static uint16_t ctrl2(S3kMemory *m) {return ram16(m,MB_RAM_CTRL_2_LOGICAL);}
static int debug_mode(S3kMemory *m) {return ram16(m,MB_RAM_DEBUG_PLACEMENT_MODE)!=0;}
/* The delete-or-leave tail shared by the vines: x & $FF80 - Camera_X_pos_coarse_back, > $280 deletes. */
static int out_of_range(S3kMemory *m,const uint8_t *o) {
    uint16_t d0=(uint16_t)((w16(o,X)&0xff80u)-ram16(m,MB_RAM_CAMERA_X_POS_COARSE_BACK));return d0>0x280u;
}
/* RideObject_SetRide */
static S3kResult ride(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned bit,Host *h) {
    return s3k_ride_object_set_ride(m,a0,a1,bit,h->bus,h->user);
}
/* loc_1E45A: landing test against surface d0, then RideObject_SetRide. */
static S3kResult land_on_surface(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned bit,uint16_t d0,Host *h) {
    uint8_t *p=obj(m,a1);uint16_t d2=w16(p,Y);
    uint16_t d1=(uint16_t)((uint16_t)(int16_t)(int8_t)p[YRAD]+d2+4u);
    cpu_time(12,12,4,4,4,4,d0>d1?10:12);                                            /* TONGARA-EXTRAS: 68000 time: loc_1E45A: move.w, move.b, ext.w, add.w, addq.w, sub.w, bhi.w */
    if (d0>d1) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
    if (d0>d1) return S3K_OK;                                          /* sub.w d1,d0 / bhi */
    d0=(uint16_t)(d0-d1);
    cpu_time(8,d0<0xfff0u?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
    if (d0<0xfff0u) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
    if (d0<0xfff0u) return S3K_OK;                                     /* cmpi.w #-$10 / blo */
    cpu_time(12,(p[OBJCTRL]&0x80u)?10:12);                                          /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.w */
    if (p[OBJCTRL]&0x80u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
    if (p[OBJCTRL]&0x80u) return S3K_OK;
    cpu_time(16,p[ROUTINE]>=6u?10:12);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    if (p[ROUTINE]>=6u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
    if (p[ROUTINE]>=6u) return S3K_OK;
    cpu_time(4,4,12);                                                               /* TONGARA-EXTRAS: 68000 time: add.w, addq.w, move.w */
    p16(p,Y,(uint16_t)(d2+d0+3u));
    return ride(m,a0,a1,bit,h);
}
/* Roll-jump takeoff shared by the pulley, parachute, swing bars and vine: bset InAir, jumping=1, y_radius=$E, x_radius=7,
 * anim=2, bset Roll */
static void roll_jump_flags(uint8_t *p) {
    p[STATUS]|=ST_INAIR;p[JUMPING]=1;p[YRAD]=0xe;p[XRAD]=7;p[ANIM]=2;p[STATUS]|=ST_ROLL;
}

/* ---- Obj_MHZ_Pollen_Spawner (81696) ---------------------------------------------------------------------------------- */
/* sub_3DB68: art/mappings of a freshly spawned leaf (a0 = spawner, a1 = leaf) */
static S3kResult pollen_setup(S3kMemory *m,uint32_t a0,uint32_t a1) {
    uint8_t *o=obj(m,a0),*c=obj(m,a1);
    cpu_time(12,*RAM(m,MB_RAM__UNKF7C1)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!*RAM(m,MB_RAM__UNKF7C1)) cpu_time(24,16,16);                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, rts */
    if (!*RAM(m,MB_RAM__UNKF7C1)) {
        p32(c,MAP,MB_ROM_MAP_MHZPOLLEN);p16(c,ART,ARTMHZ(0x21,3,1));return S3K_OK;
    }
    unsigned d0=o[0x32]&7u;o[0x32]++;                                  /* loc_3DB7E */
    uint8_t sel;TRY(rom8(m,MB_ROM_BYTE_3DBB0+d0,&sel));
    cpu_time(12,16,8,14,sel?10:8,24,16,16);                                         /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, andi.w, move.b, bne.s, move.l, move.w, rts */
    p32(c,MAP,sel?MB_ROM_MAP_MHZPOLLEN:MB_ROM_MAP_MHZBIGLEAVES);
    p16(c,ART,ARTMHZ(0x1c,3,1));return S3K_OK;
}
static void pollen_common(S3kMemory *m,uint8_t *c,uint8_t *a2) {
    (void)m;c[RENDER]|=4u;p16(c,PRIORITY,0);c[WIDTH]=4;c[HEIGHT]=4;p16(c,X,w16(a2,X));p16(c,Y,w16(a2,Y));
}
/* sub_3DA24: a2 = player, slot = $2E/$30 (a3 inside the spawner) */
static S3kResult pollen_player(S3kMemory *m,uint32_t a0,uint32_t a2,unsigned slot) {
    uint8_t *o=obj(m,a0),*p=obj(m,a2);
    cpu_time(16,p[0x46]!=0xcu?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (p[0x46]!=0xcu) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    if (p[0x46]!=0xcu) return S3K_OK;
    cpu_time(16,(p[STATUS]&ST_INAIR)?10:12);                                        /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (p[STATUS]&ST_INAIR) cpu_time(16,16);                                        /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    if (p[STATUS]&ST_INAIR) {p16(o,slot,w16(p,YVEL));return S3K_OK;}  /* loc_3DAC4 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Random_Number */
    uint32_t d0=rnd(m);
    cpu_time(8,(d0&3u)?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: andi.w, bne.s */
    if (d0&3u) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0&3u) return S3K_OK;
    uint16_t d2=w16(o,slot);int burst=0;
    cpu_time(8,d2?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if (d2) cpu_time(12,16,(p[STATUS]&ST_ONOBJ)?10:8);                              /* TONGARA-EXTRAS: 68000 time: move.w, btst, bne.s */
    if (d2 && !(p[STATUS]&ST_ONOBJ)) cpu_time(8,d2>=0x400u?10:8);                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (d2) {
        p16(o,slot,0);
        if (!(p[STATUS]&ST_ONOBJ) && d2>=0x400u) burst=1;
    }
    if (!burst) {
        cpu_time(12,(w16(p,XVEL)&0x8000u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
        if (w16(p,XVEL)&0x8000u) cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
        d2=w16(p,XVEL);if (d2&0x8000u) d2=(uint16_t)-d2;               /* loc_3DA58 */
        cpu_time(8,d2<0x500u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (d2<0x500u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
        if (d2<0x500u) return S3K_OK;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        uint32_t a1;int found;TRY(alloc_after(m,a0,&a1,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
        if (!found) return S3K_OK;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_3DB68 */
        TRY(pollen_setup(m,a0,a1));uint8_t *c=obj(m,a1);
        cpu_time(20,16,16,16,20,20,20,8,14,8,4,12,4,8,4,12,20,16,16);               /* TONGARA-EXTRAS: 68000 time: ori.b to rts */
        pollen_common(m,c,p);p16(c,Y,(uint16_t)(w16(p,Y)+0x10u));
        d2=(uint16_t)(d2-0x500u);d2=(uint16_t)(d2>>4);d2=(uint16_t)(d2+0x200u);d2=(uint16_t)-d2;
        p16(c,YVEL,d2);p16(c,0x34,(uint16_t)(((d0>>16)&3u)+2u));
        p32(c,0,MB_ROM_OBJ_MHZ_POLLEN);(*RAM(m,MB_RAM_MHZ_POLLEN_COUNTER))++;
        return S3K_OK;
    }
    d2=0x100;uint32_t a4=MB_ROM_WORD_3DB50;                            /* loc_3DACA */
    cpu_time(8,12,4);                                                               /* TONGARA-EXTRAS: 68000 time: move.w, lea, moveq */
    for (int i=0;i<6;i++) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        uint32_t a1;int found;TRY(alloc_after(m,a0,&a1,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) cpu_time(i<5?10:14);                                            /* TONGARA-EXTRAS: 68000 time: dbf */
        if (!found && i==5) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
        if (!found) continue;                                          /* loc_3DB4A: dbf d6 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_3DB68 */
        TRY(pollen_setup(m,a0,a1));uint8_t *c=obj(m,a1);
        cpu_time(20,16,16,16,20,20,20,20);                                          /* TONGARA-EXTRAS: 68000 time: ori.b, move.w, move.b, move.b, move.w, move.w, addi.w, jsr Random_Number */
        pollen_common(m,c,p);p16(c,Y,(uint16_t)(w16(p,Y)+0x18u));
        cpu_time(12,8,8,8,12,4,8,4,8,4,12,4,8,4,12,20,16,i<5?10:14);                /* TONGARA-EXTRAS: 68000 time: move.w to dbf */
        if (i==5) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
        uint32_t r=rnd(m);p16(c,ANGLE,(uint16_t)r);
        uint16_t tx,ty;TRY(rom16(m,a4,&tx));TRY(rom16(m,a4+2u,&ty));a4+=4u;
        uint16_t xv=(uint16_t)(((uint16_t)r&0x1ffu)-0x100u+tx);p16(c,XVEL,xv);
        uint16_t yv=(uint16_t)(-(uint16_t)((((uint16_t)(r>>16))&0xffu)+d2-ty));p16(c,YVEL,yv);
        p16(c,0x34,(uint16_t)((xv&3u)+2u));                            /* swap d0 / andi.w #3 acts on the x_vel word */
        p32(c,0,MB_ROM_LOC_3DC18);(*RAM(m,MB_RAM_MHZ_POLLEN_COUNTER))++;
    }
    return S3K_OK;
}
static S3kResult pollen_spawner(S3kMemory *m,uint32_t a0) {
    cpu_time(16,*RAM(m,MB_RAM_MHZ_POLLEN_COUNTER)>=0x10u?10:8);                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (*RAM(m,MB_RAM_MHZ_POLLEN_COUNTER)>=0x10u) cpu_time(16);                     /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,MB_RAM_MHZ_POLLEN_COUNTER)>=0x10u) return S3K_OK;
    cpu_time(8,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, bsr.s sub_3DA24 */
    TRY(pollen_player(m,a0,P1,0x2e));
    cpu_time(8,12,(obj(m,P2)[RENDER]&0x80u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: lea, tst.b, bpl.s */
    if (!(obj(m,P2)[RENDER]&0x80u)) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(obj(m,P2)[RENDER]&0x80u)) return S3K_OK;
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, bsr.s sub_3DA24 */
    TRY(pollen_player(m,a0,P2,0x30));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* sub_3DC3A */
static void pollen_animate(uint8_t *o) {
    o[ANIM_TIMER]--;
    cpu_time(16,(o[ANIM_TIMER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if (!(o[ANIM_TIMER]&0x80u)) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(o[ANIM_TIMER]&0x80u)) return;
    cpu_time(16,16,20,12,(w16(o,XVEL)&0x8000u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, andi.b, tst.w, bpl.s */
    if (w16(o,XVEL)&0x8000u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: addq.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    o[ANIM_TIMER]=7;o[FRAME]=(uint8_t)((o[FRAME]+1u)&1u);
    if (w16(o,XVEL)&0x8000u) o[FRAME]=(uint8_t)(o[FRAME]+2u);
}
/* Obj_MHZ_Pollen (3dbb8), loc_3DC18, loc_3DBE0 */
static S3kResult pollen(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint8_t *o=obj(m,a0);
    if (code==MB_ROM_OBJ_MHZ_POLLEN || code==MB_ROM_LOC_3DC18) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        uint16_t d0=w16(o,0x34);d0=(uint16_t)(d0+d0);d0=(uint16_t)(d0+d0);
        p16(o,YVEL,(uint16_t)(w16(o,YVEL)+d0));
        cpu_time(12,4,4,16,(w16(o,YVEL)&0x8000u)?10:8);                             /* TONGARA-EXTRAS: 68000 time: move.w, add.w, add.w, add.w, bmi.s */
        if (!(w16(o,YVEL)&0x8000u)) cpu_time(20);                                   /* TONGARA-EXTRAS: 68000 time: move.l */
        if (!(w16(o,YVEL)&0x8000u) && code==MB_ROM_OBJ_MHZ_POLLEN) cpu_time(20);    /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.s sub_3DC3A */
        if (!(w16(o,YVEL)&0x8000u)) {
            p32(o,0,MB_ROM_LOC_3DBE0);
            if (code==MB_ROM_OBJ_MHZ_POLLEN) o[ANGLE]=*RAM(m,MB_RAM_LEVEL_FRAME_COUNTER+1u);
        }
        pollen_animate(o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return draw(m,a0);                                             /* loc_3DBD8 / loc_3DC32 */
    }
    uint8_t ang=o[ANGLE];o[ANGLE]=(uint8_t)(ang+4u);                   /* loc_3DBE0 */
    cpu_time(12,16,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, jsr GetSineCosine */
    int16_t s,c;TRY(sincos(m,ang,&s,&c));p16(o,XVEL,(uint16_t)s);
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr MoveSprite2 */
    move_sprite2(m,a0);p16(o,YVEL,(uint16_t)(w16(o,YVEL)+w16(o,0x34)));
    cpu_time(12,16,12,(o[RENDER]&0x80u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: move.w, add.w, tst.b, bmi.s */
    if (!(o[RENDER]&0x80u)) cpu_time(16,16);                                        /* TONGARA-EXTRAS: 68000 time: move.w, subq.b */
    if (!(o[RENDER]&0x80u)) {p16(o,X,0x7f00);(*RAM(m,MB_RAM_MHZ_POLLEN_COUNTER))--;}
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s sub_3DC3A */
    pollen_animate(o);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return onscreen(m,a0);                                             /* loc_3DC10 */
}

/* ---- Obj_MHZTwistedVine (81892) -------------------------------------------------------------------------------------- */
static uint16_t abs16(uint16_t v) {return (v&0x8000u)?(uint16_t)-v:v;}
/* Shared tail of loc_3DD9E / loc_3DF48: leave the vine. Returns after clearing. */
static void vine_release(uint8_t *o,uint8_t *p,unsigned d6,uint8_t angle) {
    p[STATUS]&=(uint8_t)~ST_ONOBJ;o[STATUS]&=(uint8_t)~(1u<<d6);p[ANGLE]=angle;p[FLIPANG]=0;p[FLIPTYPE]=0;
}
/* sub_3DCD0 (right-hand vine: enter from the left, status bit 0 clear) */
static S3kResult twisted_vine_a(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned d6,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(12,(o[STATUS]&(1u<<d6))?10:12);                                        /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (o[STATUS]&(1u<<d6)) {                                          /* loc_3DD9E */
        uint16_t d0=abs16(w16(p,GVEL));
        cpu_time(12,(w16(p,GVEL)&0x8000u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_3DD9E: move.w, bpl.s */
        if (w16(p,GVEL)&0x8000u) cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(8,d0<0x500u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_3DDA6: cmpi.w, blo.s */
        if (d0<0x500u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: loc_3DE12: move.b */
        if (d0>=0x500u) cpu_time(16,(p[STATUS]&ST_INAIR)?10:8);                     /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (d0<0x500u) p[FLIPANG]=0;                                   /* loc_3DE12 */
        else if (!(p[STATUS]&ST_INAIR)) {
            d0=(uint16_t)(w16(p,X)-w16(o,X)+0x40u);
            cpu_time(12,12,8,(d0&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, bmi.s */
            if (d0&0x8000u) cpu_time(20,16,16,16,16,16);                            /* TONGARA-EXTRAS: 68000 time: loc_3DDF4: bclr, bclr, move.b, move.b, move.b, rts */
            if (d0&0x8000u) {vine_release(o,p,d6,0);return S3K_OK;}   /* loc_3DDF4 */
            cpu_time(8,d0<0x80u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
            if (d0<0x80u) {                                            /* loc_3DE36 */
                cpu_time(16,(p[STATUS]&ST_ONOBJ)?12:10);                            /* TONGARA-EXTRAS: 68000 time: loc_3DE36: btst, beq.w */
                if (!(p[STATUS]&ST_ONOBJ)) cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: locret_3DD9C: rts */
                if (!(p[STATUS]&ST_ONOBJ)) return S3K_OK;
                cpu_time(4,8,20);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, addi.b, jsr GetSineCosine */
                uint16_t d2=d0;int16_t s,c;TRY(sincos(m,(uint8_t)(d0+0x80u),&s,&c));
                cpu_time(4,14,12,4,12);                                             /* TONGARA-EXTRAS: 68000 time: move.w, asr.w, add.w, moveq, move.b */
                cpu_muls(c,0);                                                      /* TONGARA-EXTRAS: 68000 time: muls.w */
                cpu_time(22,4,12,12,16);                                            /* TONGARA-EXTRAS: 68000 time: asr.w, add.w, move.w, move.b, rts */
                uint16_t d3=(uint16_t)c,d1=(uint16_t)((int16_t)c>>4);
                d1=(uint16_t)(d1+w16(o,Y));
                int32_t prod=(int32_t)p[YRAD]*(int16_t)d3;             /* muls.w, then asr.w #8 on the low word */
                uint16_t d0b=(uint16_t)((int16_t)(uint16_t)prod>>8);
                p16(p,Y,(uint16_t)(d1+d0b));p[FLIPANG]=(uint8_t)d2;return S3K_OK;
            }
            cpu_time(20,16,16,16,16,16,16,20,16);                                   /* TONGARA-EXTRAS: 68000 time: bclr to rts */
            vine_release(o,p,d6,0x80);                                 /* x > $40 from centre */
            p16(p,GVEL,(uint16_t)-w16(p,GVEL));p16(p,XVEL,(uint16_t)-w16(p,XVEL));p[STATUS]|=ST_FACING;return S3K_OK;
        }
        cpu_time(20,16,16,16,16,16);                                                /* TONGARA-EXTRAS: 68000 time: loc_3DE18: bclr to rts */
        p[STATUS]&=(uint8_t)~ST_ONOBJ;o[STATUS]&=(uint8_t)~(1u<<d6);  /* loc_3DE18 */
        p[FLIPSREM]=0;p[FLIPSPEED]=4;p[FLIPTYPE]=0;return S3K_OK;
    }
    cpu_time(16,(p[STATUS]&ST_INAIR)?10:12);                                        /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (p[STATUS]&ST_INAIR) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: locret_3DD9C: rts */
    if (p[STATUS]&ST_INAIR) return S3K_OK;
    int16_t d0=(int16_t)(w16(p,X)-w16(o,X));int16_t xv=(int16_t)w16(p,XVEL);
    cpu_time(12,12,12,xv==0?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, tst.w, beq.w */
    if (xv==0) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: locret_3DD9C: rts */
    if (xv) cpu_time(xv<0?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: bmi.s */
    if (xv==0) return S3K_OK;
    if (xv>0) {
        cpu_time(8,d0>-0x30?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.w */
        if (!(d0>-0x30)) cpu_time(8,d0<-0x40?10:12);                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.w */
        if (d0>-0x30 || d0<-0x40) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: locret_3DD9C: rts */
        if (d0>-0x30 || d0<-0x40) return S3K_OK;
        cpu_time(12,12,8,8,(uint16_t)(w16(p,Y)-w16(o,Y)+0x30u)>=0x20u?10:12);       /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
        if ((uint16_t)(w16(p,Y)-w16(o,Y)+0x30u)<0x20u) cpu_time(12,p[OBJCTRL]?10:8);/* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if ((uint16_t)(w16(p,Y)-w16(o,Y)+0x30u)>=0x20u || p[OBJCTRL]) cpu_time(16); /* TONGARA-EXTRAS: 68000 time: locret_3DD9C: rts */
        uint16_t d1=(uint16_t)(w16(p,Y)-w16(o,Y)+0x30u);if (d1>=0x20u) return S3K_OK;
        if (p[OBJCTRL]) return S3K_OK;
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: bclr, jsr RideObject_SetRide */
        p[STATUS]&=(uint8_t)~ST_FACING;TRY(ride(m,a0,a1,d6,h));
        cpu_time(16,16,12,8,w16(p,GVEL)>=0x600u?10:8);                              /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, cmpi.w, bhs.s */
        if (w16(p,GVEL)<0x600u) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        p[FLIPTYPE]=0x80;p16(p,MOVELOCK,20);
        if (w16(p,GVEL)>=0x600u) return S3K_OK;
        p16(p,GVEL,0x600);return S3K_OK;
    }
    cpu_time(8,d0<0x30?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: loc_3DD48: cmpi.w, blt.s */
    if (!(d0<0x30)) cpu_time(8,d0>0x40?10:8);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.s */
    if (d0<0x30 || d0>0x40) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: locret_3DD9C: rts */
    if (d0<0x30 || d0>0x40) return S3K_OK;                            /* loc_3DD48 */
    cpu_time(12,12,8,8,(uint16_t)(w16(p,Y)-w16(o,Y)-0x10u)>=0x20u?10:8);            /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, subi.w, cmpi.w, bhs.s */
    if ((uint16_t)(w16(p,Y)-w16(o,Y)-0x10u)<0x20u) cpu_time(12,p[OBJCTRL]?10:8);    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if ((uint16_t)(w16(p,Y)-w16(o,Y)-0x10u)>=0x20u || p[OBJCTRL]) cpu_time(16);     /* TONGARA-EXTRAS: 68000 time: locret_3DD9C: rts */
    uint16_t d1=(uint16_t)(w16(p,Y)-w16(o,Y)-0x10u);if (d1>=0x20u) return S3K_OK;
    if (p[OBJCTRL]) return S3K_OK;
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: bset, jsr RideObject_SetRide */
    p[STATUS]|=ST_FACING;TRY(ride(m,a0,a1,d6,h));
    cpu_time(16,16,12,4,8,(uint16_t)-w16(p,GVEL)>=0x600u?10:8);                     /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, neg.w, cmpi.w, bhs.s */
    if ((uint16_t)-w16(p,GVEL)<0x600u) cpu_time(16,16);                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_3DD9C: rts */
    p[FLIPANG]=0x80;p[FLIPTYPE]=0x80;
    uint16_t g=(uint16_t)-w16(p,GVEL);if (g>=0x600u) return S3K_OK;
    p16(p,GVEL,(uint16_t)-0x600);p16(p,MOVELOCK,20);return S3K_OK;
}
/* sub_3DE80 (left-hand vine, status bit 0 set; mirror image of sub_3DCD0) */
static S3kResult twisted_vine_b(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned d6,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(12,(o[STATUS]&(1u<<d6))?10:12);                                        /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (o[STATUS]&(1u<<d6)) {                                          /* loc_3DF48 */
        uint16_t d0=abs16(w16(p,GVEL));
        cpu_time(12,(w16(p,GVEL)&0x8000u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_3DF48: move.w, bpl.s */
        if (w16(p,GVEL)&0x8000u) cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(8,d0<0x500u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_3DF50: cmpi.w, blo.s */
        if (d0<0x500u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: loc_3DFBE: move.b */
        if (d0>=0x500u) cpu_time(16,(p[STATUS]&ST_INAIR)?10:8);                     /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (d0<0x500u) p[FLIPANG]=0;                                   /* loc_3DFBE */
        else if (!(p[STATUS]&ST_INAIR)) {
            d0=(uint16_t)(w16(p,X)-w16(o,X)+0x40u);
            cpu_time(12,12,8,(d0&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, bmi.s */
            if (d0&0x8000u) cpu_time(20,16,16,16,16,16,16,20,16);                   /* TONGARA-EXTRAS: 68000 time: loc_3DF92: bclr to rts */
            if (d0&0x8000u) {                                          /* loc_3DF92 */
                vine_release(o,p,d6,0x80);
                p16(p,GVEL,(uint16_t)-w16(p,GVEL));p16(p,XVEL,(uint16_t)-w16(p,XVEL));p[STATUS]&=(uint8_t)~ST_FACING;return S3K_OK;
            }
            cpu_time(8,d0<0x80u?10:12);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
            if (d0>=0x80u) cpu_time(20,16,16,16,16,16);                             /* TONGARA-EXTRAS: 68000 time: bclr to rts */
            if (d0>=0x80u) {vine_release(o,p,d6,0);return S3K_OK;}
            cpu_time(16,(p[STATUS]&ST_ONOBJ)?12:10);                                /* TONGARA-EXTRAS: 68000 time: loc_3DFE2: btst, beq.w */
            if (!(p[STATUS]&ST_ONOBJ)) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: locret_3DEF2: rts */
            if (!(p[STATUS]&ST_ONOBJ)) return S3K_OK;                  /* loc_3DFE2 */
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, jsr GetSineCosine */
            uint16_t d2=d0;int16_t s,c;TRY(sincos(m,(uint8_t)d0,&s,&c));
            cpu_time(4,14,12,4,12);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, asr.w, add.w, moveq, move.b */
            cpu_muls(c,0);                                                          /* TONGARA-EXTRAS: 68000 time: muls.w */
            cpu_time(22,4,12,8,4,12,16);                                            /* TONGARA-EXTRAS: 68000 time: asr.w, add.w, move.w, subi.b, neg.b, move.b, rts */
            uint16_t d3=(uint16_t)c,d1=(uint16_t)((int16_t)c>>4);d1=(uint16_t)(d1+w16(o,Y));
            int32_t prod=(int32_t)p[YRAD]*(int16_t)d3;uint16_t d0b=(uint16_t)((int16_t)(uint16_t)prod>>8);
            p16(p,Y,(uint16_t)(d1+d0b));
            uint8_t b=(uint8_t)((uint8_t)d2-0x80u);p[FLIPANG]=(uint8_t)-b;return S3K_OK;
        }
        cpu_time(20,16,16,16,16,16);                                                /* TONGARA-EXTRAS: 68000 time: loc_3DFC4: bclr to rts */
        p[STATUS]&=(uint8_t)~ST_ONOBJ;o[STATUS]&=(uint8_t)~(1u<<d6);  /* loc_3DFC4 */
        p[FLIPSREM]=0;p[FLIPSPEED]=4;p[FLIPTYPE]=0;return S3K_OK;
    }
    cpu_time(16,(p[STATUS]&ST_INAIR)?10:12);                                        /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (p[STATUS]&ST_INAIR) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: locret_3DEF2: rts */
    if (p[STATUS]&ST_INAIR) return S3K_OK;
    int16_t d0=(int16_t)(w16(p,X)-w16(o,X));int16_t xv=(int16_t)w16(p,XVEL);
    cpu_time(12,12,12,xv==0?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, tst.w, beq.w */
    if (xv==0) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: locret_3DEF2: rts */
    if (xv) cpu_time(xv>0?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: bpl.s */
    if (xv==0) return S3K_OK;
    if (xv<0) {
        cpu_time(8,d0<0x30?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
        if (!(d0<0x30)) cpu_time(8,d0>0x40?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.s */
        if (d0<0x30 || d0>0x40) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_3DEF2: rts */
        if (d0<0x30 || d0>0x40) return S3K_OK;
        cpu_time(12,12,8,8,(uint16_t)(w16(p,Y)-w16(o,Y)+0x30u)>=0x20u?10:8);        /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
        if ((uint16_t)(w16(p,Y)-w16(o,Y)+0x30u)<0x20u) cpu_time(12,p[OBJCTRL]?10:8);/* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if ((uint16_t)(w16(p,Y)-w16(o,Y)+0x30u)>=0x20u || p[OBJCTRL]) cpu_time(16); /* TONGARA-EXTRAS: 68000 time: locret_3DEF2: rts */
        uint16_t d1=(uint16_t)(w16(p,Y)-w16(o,Y)+0x30u);if (d1>=0x20u) return S3K_OK;
        if (p[OBJCTRL]) return S3K_OK;
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: bset, jsr RideObject_SetRide */
        p[STATUS]|=ST_FACING;TRY(ride(m,a0,a1,d6,h));
        cpu_time(16,16,12,4,8,(uint16_t)-w16(p,GVEL)>=0x600u?10:8);                 /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, neg.w, cmpi.w, bhs.s */
        if ((uint16_t)-w16(p,GVEL)<0x600u) cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_3DEF2: rts */
        p[FLIPTYPE]=0x84;p16(p,MOVELOCK,20);
        uint16_t g=(uint16_t)-w16(p,GVEL);if (g>=0x600u) return S3K_OK;
        p16(p,GVEL,(uint16_t)-0x600);return S3K_OK;
    }
    cpu_time(8,d0>-0x30?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: loc_3DEF4: cmpi.w, bgt.s */
    if (!(d0>-0x30)) cpu_time(8,d0<-0x40?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
    if (d0>-0x30 || d0<-0x40) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_3DEF2: rts */
    if (d0>-0x30 || d0<-0x40) return S3K_OK;                          /* loc_3DEF4 */
    cpu_time(12,12,8,8,(uint16_t)(w16(p,Y)-w16(o,Y)-0x10u)>=0x20u?10:8);            /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, subi.w, cmpi.w, bhs.s */
    if ((uint16_t)(w16(p,Y)-w16(o,Y)-0x10u)<0x20u) cpu_time(12,p[OBJCTRL]?10:8);    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if ((uint16_t)(w16(p,Y)-w16(o,Y)-0x10u)>=0x20u || p[OBJCTRL]) cpu_time(16);     /* TONGARA-EXTRAS: 68000 time: locret_3DEF2: rts */
    uint16_t d1=(uint16_t)(w16(p,Y)-w16(o,Y)-0x10u);if (d1>=0x20u) return S3K_OK;
    if (p[OBJCTRL]) return S3K_OK;
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: bclr, jsr RideObject_SetRide */
    p[STATUS]&=(uint8_t)~ST_FACING;TRY(ride(m,a0,a1,d6,h));
    cpu_time(16,16,12,8,w16(p,GVEL)>=0x600u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, cmpi.w, bhs.s */
    if (w16(p,GVEL)>=0x600u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_3DEF2: rts */
    if (w16(p,GVEL)<0x600u) cpu_time(16,16,16);                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, rts */
    p[FLIPANG]=0x80;p[FLIPTYPE]=0x84;
    if (w16(p,GVEL)>=0x600u) return S3K_OK;
    p16(p,GVEL,0x600);p16(p,MOVELOCK,20);return S3K_OK;
}
static S3kResult twisted_vine(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==MB_ROM_OBJ_MHZTWISTEDVINE) {
        cpu_time(16,16,(o[STATUS]&1u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.b, btst, beq.s */
        if (o[STATUS]&1u) cpu_time(20,10);                                          /* TONGARA-EXTRAS: 68000 time: move.l, bra.w */
        if (!(o[STATUS]&1u)) cpu_time(20);                                          /* TONGARA-EXTRAS: 68000 time: loc_3DCB4: move.l */
        o[WIDTH]=0xd0;
        if (o[STATUS]&1u) {p32(o,0,MB_ROM_LOC_3DE6A);code=MB_ROM_LOC_3DE6A;}
        else {p32(o,0,MB_ROM_LOC_3DCBA);code=MB_ROM_LOC_3DCBA;}
    }
    if (code==MB_ROM_LOC_3DCBA) {
        cpu_time(8,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: loc_3DCBA: lea, moveq, bsr.s sub_3DCD0 */
        TRY(twisted_vine_a(m,a0,P1,3,h));
        cpu_time(8,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, addq.b, bsr.s sub_3DCD0 */
        TRY(twisted_vine_a(m,a0,P2,4,h));}
    else {
        cpu_time(8,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: loc_3DE6A: lea, moveq, bsr.s sub_3DE80 */
        TRY(twisted_vine_b(m,a0,P1,3,h));
        cpu_time(8,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, addq.b, bsr.s sub_3DE80 */
        TRY(twisted_vine_b(m,a0,P2,4,h));}
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,a0);
}

/* ---- Obj_MHZMushroomCap (82013) -------------------------------------------------------------------------------------- */
/* MHZMushroomCap_BounceCharacter: a1 = player, d5 = $30/$32 slot of the stored y_vel, d6 = standing bit */
static S3kResult cap_bounce(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned d5,unsigned d6,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(12,(o[STATUS]&(1u<<d6))?10:8);                                         /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(o[STATUS]&(1u<<d6))) cpu_time(22,16);                                     /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    if (!(o[STATUS]&(1u<<d6))) {p16(o,d5,w16(p,YVEL));return S3K_OK;}
    cpu_time(16,16,o[FRAME]!=3u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.b, bne.s */
    if (o[FRAME]!=3u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    o[ANIM]=1;
    if (o[FRAME]!=3u) return S3K_OK;
    cpu_time(14,8,4,(int16_t)w16(o,d5)<0x660?10:8);                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, cmp.w, blt.s */
    if (!((int16_t)w16(o,d5)<0x660)) cpu_time(8,4,(int16_t)w16(o,d5)<0x760?10:8);   /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blt.s */
    if (!((int16_t)w16(o,d5)<0x760)) cpu_time(8);                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(8,4,12,20,20,16,16,16,16,4,12);                                        /* TONGARA-EXTRAS: 68000 time: addi.w to jmp Play_SFX */
    int16_t d0=(int16_t)w16(o,d5),d1=0x660;
    if (!(d0<d1)) {d1=0x760;if (!(d0<d1)) d1=0x860;}
    d1=(int16_t)(d1+0x20);d1=(int16_t)-d1;
    p16(p,YVEL,(uint16_t)d1);p[STATUS]|=ST_INAIR;p[STATUS]&=(uint8_t)~ST_ONOBJ;p[JUMPING]=0;p[SPINDASH]=0;p[ANIM]=0x10;p[ROUTINE]=2;
    return sfx(m,h,SFX_MUSHROOM_BOUNCE);
}
static S3kResult mushroom_cap(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==MB_ROM_OBJ_MHZMUSHROOMCAP) {
        cpu_time(16,12,(o[SUBTYPE]&0x80u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.b, bpl.s */
        if (o[SUBTYPE]&0x80u) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(4,16,8,(o[SUBTYPE]&1u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w, andi.b, beq.s */
        if (o[SUBTYPE]&1u) cpu_time(16,16);                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.b */
        cpu_time(4,(o[SUBTYPE]&0x40u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: add.b, bpl.s */
        if (o[SUBTYPE]&0x40u) cpu_time(20);                                         /* TONGARA-EXTRAS: 68000 time: andi.w */
        cpu_time(24,20,16,16,20,20,20,20);                                          /* TONGARA-EXTRAS: 68000 time: move.l, ori.b, move.b, move.b, bset, move.w, move.w, move.l */
        p16(o,PRIORITY,0x80);uint8_t d0=o[SUBTYPE];
        if (d0&0x80u) p16(o,PRIORITY,0x300);
        uint8_t d1=d0;p16(o,ART,ARTMHZ(0x22,2,1));
        if (d0&1u) {p16(o,ART,ARTMHZ(0x52,2,1));o[0x36]=0x14;}
        d1=(uint8_t)(d1+d1);
        if (d1&0x80u) p16(o,ART,(uint16_t)(w16(o,ART)&0x7fffu));
        p32(o,MAP,MB_ROM_MAP_MHZMUSHROOMCAP);o[RENDER]|=4u;o[WIDTH]=0x20;o[HEIGHT]=0x10;o[STATUS]|=0x80u;
        p16(o,0x38,w16(o,X));p16(o,0x3a,w16(o,Y));p32(o,0,MB_ROM_OBJ_MHZMUSHROOMCAP_MAIN);
    }
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
    TRY(s3k_animate_sprite(&m->rom,(S3kObject *)(void *)o,MB_ROM_ANI_MHZMUSHROOMCAP,0));          /* Obj_MHZMushroomCap_Main */
    cpu_time(12,o[ROUTINE]?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[ROUTINE]) cpu_time(16,16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.b, clr.b */
    if (o[ROUTINE]) {p16(o,ANIM,0);o[ANIM_FRAME]=0;o[ROUTINE]=0;}
    cpu_time(18,4,12,12,12,8,4,12,12,8,4,12,12,16);                                 /* TONGARA-EXTRAS: 68000 time: bsr.s MHZMushroomCap_UpdatePosition, moveq to rts */
    uint8_t d0=(uint8_t)(*RAM(m,MB_RAM_ANIM_COUNTERS+0xfu)+o[0x36]);    /* MHZMushroomCap_UpdatePosition */
    uint8_t bx,by,bt;TRY(rom8(m,MB_ROM_MHZMUSHROOMCAP_POSITIONS+d0,&bx));TRY(rom8(m,MB_ROM_MHZMUSHROOMCAP_POSITIONS+d0+1u,&by));
    p16(o,X,(uint16_t)((int16_t)(int8_t)bx+(int16_t)w16(o,0x38)));p16(o,Y,(uint16_t)((int16_t)(int8_t)by+(int16_t)w16(o,0x3a)));
    cpu_time(8,4,12,14,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, moveq, move.b, move.b, move.w, jsr SolidObjectTop */
    TRY(rom8(m,MB_ROM_BYTE_3E0DA+o[FRAME],&bt));
    TRY(s3k_solid_object_top(m,a0,0x18,bt,w16(o,X),h->bus,h->user));
    cpu_time(8,4,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, moveq, moveq, bsr.w MHZMushroomCap_BounceCharacter */
    TRY(cap_bounce(m,a0,P1,0x30,3,h));
    cpu_time(8,4,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, moveq, moveq, bsr.w MHZMushroomCap_BounceCharacter */
    TRY(cap_bounce(m,a0,P2,0x32,4,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return onscreen(m,a0);
}

/* ---- Obj_MHZPulleyLift (82445) --------------------------------------------------------------------------------------- */
/* sub_3E598: the level-select/debug cheat code (up to three left, right and up presses; Player_1 only) */
static S3kResult pulley_cheat(S3kMemory *m,uint32_t a0,uint32_t a1,uint16_t d0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(10,a1!=P1?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: sub_3E598: cmpa.w, bne.s */
    if (a1==P1) cpu_time(4,(d0&0xffu)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (a1!=P1 || !(d0&0xffu)) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: locret_3E5E6: rts */
    if (a1!=P1 || !(d0&0xffu)) return S3K_OK;
    uint8_t want,next;unsigned d1=o[0x40];
    TRY(rom8(m,MB_ROM_BYTE_3E5E8+d1,&want));
    cpu_time(4,12,14,(uint8_t)d0==want?8:10);                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, cmp.b, bne.s */
    if ((uint8_t)d0==want) {
        o[0x40]++;TRY(rom8(m,MB_ROM_BYTE_3E5E8+d1+1u,&next));
        cpu_time(16,14,next?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: addq.b, move.b, bne.s */
        if (next) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: locret_3E5E6: rts */
        if (next) return S3K_OK;
        uint32_t a4=0xffff0000u|(uint16_t)MB_RAM_LEVEL_SELECT_FLAG;   /* subi.w #-Level_select_flag / movea.w */
        int cheat=1;
        cpu_time(4,8,4,12,ram16(m,MB_RAM_SK_ALONE_FLAG)?10:8);                      /* TONGARA-EXTRAS: 68000 time: moveq, subi.w, movea.w, tst.w, bne.s */
        if (!ram16(m,MB_RAM_SK_ALONE_FLAG)) cpu_time(8,ram16(m,a4)?8:10);           /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (!ram16(m,MB_RAM_SK_ALONE_FLAG) && ram16(m,a4)) cpu_time(8);             /* TONGARA-EXTRAS: 68000 time: addq.w */
        if (!ram16(m,MB_RAM_SK_ALONE_FLAG)) {
            if (!ram16(m,a4)) cheat=0; else a4=(uint32_t)(a4+2u);      /* Debug_cheat_flag */
        }
        if (cheat) {
            cpu_time(4,8,12,4,4,20);                                                /* TONGARA-EXTRAS: 68000 time: loc_3E5CC: moveq, move.b, move.b, move.w, moveq, jsr Play_SFX */
            *RAM(m,a4)=1;*RAM(m,a4+1u)=1;
            TRY(sfx(m,h,SFX_RING_RIGHT));
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: move.w */
        }
    }
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_3E5E0: move.b, rts */
    o[0x40]=0;                                                         /* loc_3E5E0 */
    return S3K_OK;
}
/* loc_3E658 tail: choose the hanging frame by arm extension and load its DPLC */
static S3kResult pulley_hang_frame(S3kMemory *m,uint32_t a0,uint32_t a1,uint8_t d1) {
    uint16_t d0=w16(obj(m,a0),0x34);
    cpu_time(12,d0?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: loc_3E658: move.w, beq.s */
    if (d0) cpu_time(8,8,d0<0x20u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.w, blo.s */
    if (d0>=0x20u) cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(12,4,12,12,20);                                                        /* TONGARA-EXTRAS: 68000 time: loc_3E66C: move.b, moveq, move.b, move.l, jsr Perform_Player_DPLC */
    if (d0) {d1=0x91;if (d0>=0x20u) d1=0x92;}
    obj(m,a1)[FRAME]=d1;S3kResult e=dplc(m,a1);
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    return e;
}
/* sub_3E508: a1 = player, a2 = state byte inside the lift, d0 = controls */
static S3kResult pulley_player(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t a2,uint16_t d0,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1),*s=obj(m,a2);uint8_t *a3=obj(m,ref(w16(o,PARENT3)));
    cpu_time(8,!s[0]?10:12);                                                        /* TONGARA-EXTRAS: 68000 time: sub_3E508: tst.b, beq.w */
    if (!s[0]) {                                                       /* loc_3E682 */
        cpu_time(12,s[2]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_3E682: tst.b, beq.s */
        if (s[2]) cpu_time(16,s[2]!=1u?10:12);                                      /* TONGARA-EXTRAS: 68000 time: subq.b, bne.w */
        if (s[2]>1u) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_3E71E: rts */
        if (s[2]) {s[2]--;if (s[2]) return S3K_OK;}
        uint16_t dx=(uint16_t)(w16(p,X)-w16(o,X)+0x10u);
        cpu_time(12,12,8,8,dx>=0x20u?10:12);                                        /* TONGARA-EXTRAS: 68000 time: loc_3E690: move.w, sub.w, addi.w, cmpi.w, bhs.w */
        if (dx>=0x20u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_3E71E: rts */
        if (dx>=0x20u) return S3K_OK;
        uint16_t dy=(uint16_t)(w16(p,Y)-w16(o,Y)-0x30u);
        cpu_time(12,12,8,8,dy>=0x18u?10:12);                                        /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, subi.w, cmpi.w, bhs.w */
        if (dy>=0x18u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_3E71E: rts */
        if (dy>=0x18u) return S3K_OK;
        cpu_time(12,p[OBJCTRL]?10:8);                                               /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!p[OBJCTRL]) cpu_time(16,p[ROUTINE]>=4u?10:8);                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if (!p[OBJCTRL] && p[ROUTINE]<4u) cpu_time(12,debug_mode(m)?10:8);          /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!(p[OBJCTRL] || p[ROUTINE]>=4u || debug_mode(m))) cpu_time(12,!w16(p,YVEL)?10:8);/* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (!(p[OBJCTRL] || p[ROUTINE]>=4u || debug_mode(m)) && w16(p,YVEL)) cpu_time((w16(p,YVEL)&0x8000u)?10:8);/* TONGARA-EXTRAS: 68000 time: bmi.s */
        if (p[OBJCTRL] || p[ROUTINE]>=4u || debug_mode(m) || !w16(p,YVEL) || (w16(p,YVEL)&0x8000u)) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: locret_3E71E: rts */
        if (p[OBJCTRL] || p[ROUTINE]>=4u || debug_mode(m)) return S3K_OK;
        if (!w16(p,YVEL) || (w16(p,YVEL)&0x8000u)) return S3K_OK;
        cpu_time(16,16,16,20,20,20,16,16,16,20,12,8,4,20);                          /* TONGARA-EXTRAS: 68000 time: clr.w to jsr Play_SFX */
        p16(p,XVEL,0);p16(p,YVEL,0);p16(p,GVEL,0);p16(p,X,w16(o,X));p16(p,Y,(uint16_t)(w16(o,Y)+0x42u));
        p[ANIM]=0x14;p[SPINDASH]=0;p[OBJCTRL]=3;p[RENDER]&=0xfdu;s[0]=1;
        TRY(sfx(m,h,SFX_GRAB));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_3E658 */
        return pulley_hang_frame(m,a0,a1,0x90);
    }
    cpu_time(12,(p[RENDER]&0x80u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
    if (p[RENDER]&0x80u) cpu_time(16,p[ROUTINE]>=4u?10:8);                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if ((p[RENDER]&0x80u) && p[ROUTINE]<4u) cpu_time(12,debug_mode(m)?10:8);        /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!(p[RENDER]&0x80u) || p[ROUTINE]>=4u || debug_mode(m)) cpu_time(16,12,16,16);/* TONGARA-EXTRAS: 68000 time: loc_3E58A: clr.b, clr.b, move.b, rts */
    if (!(p[RENDER]&0x80u) || p[ROUTINE]>=4u || debug_mode(m)) {      /* loc_3E58A */
        p[OBJCTRL]=0;s[0]=0;s[2]=0x3c;return S3K_OK;
    }
    cpu_time(4,8,(d0&0x70u)?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, andi.b, beq.w */
    if (d0&0x70u) {                                                    /* jump off */
        cpu_time(16,12,16,8,(d0&0x0f00u)?12:10);                                    /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, move.b, andi.w, beq.w */
        if (d0&0x0f00u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(10,(d0&0x0400u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_3E546: btst, beq.s */
        if (d0&0x0400u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(10,(d0&0x0800u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_3E552: btst, beq.s */
        if (d0&0x0800u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16,20,16,16,16,16,20,16);                                          /* TONGARA-EXTRAS: 68000 time: loc_3E55E: move.w to rts */
        p[OBJCTRL]=0;s[0]=0;s[2]=0x12;
        if (d0&0x0f00u) s[2]=0x3c;
        if (d0&0x0400u) p16(p,XVEL,(uint16_t)-0x200);
        if (d0&0x0800u) p16(p,XVEL,0x200);
        p16(p,YVEL,(uint16_t)-0x380);roll_jump_flags(p);return S3K_OK;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3E5F2: bsr.s sub_3E598 */
    TRY(pulley_cheat(m,a0,a1,d0,h));                                   /* loc_3E5F2 */
    cpu_time(10,(d0&0x0400u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (d0&0x0400u) cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(10,(d0&0x0800u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_3E600: btst, beq.s */
    if (d0&0x0800u) cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: bclr */
    cpu_time(12,8,20,16,8,10,(d0&0x0200u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_3E60C: move.b, andi.b, andi.b, or.b, move.b, btst, beq.s */
    if (d0&0x0200u) cpu_time(16,8);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(10,(d0&2u)?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_3E632: btst, beq.s */
    if (d0&2u) cpu_time(12,a3[SUBTYPE]?8:10);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (d0&2u && a3[SUBTYPE]) cpu_time(4,20);                                       /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if (d0&0x0400u) p[STATUS]|=ST_FACING;
    if (d0&0x0800u) p[STATUS]&=(uint8_t)~ST_FACING;
    p[RENDER]=(uint8_t)((p[RENDER]&0xfcu)|(p[STATUS]&1u));
    uint8_t d1=0x90;
    if (d0&0x0200u) {o[0x3a]=1;d1=0x91;}
    if (d0&2u && a3[SUBTYPE]) TRY(sfx(m,h,SFX_PULLEY_MOVE));
    cpu_time(20,20,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_3E646: move.w, move.w, addi.w */
    p16(p,X,w16(o,X));p16(p,Y,(uint16_t)(w16(o,Y)+0x42u));
    return pulley_hang_frame(m,a0,a1,d1);
}
static S3kResult pulley_arm(S3kMemory *m,uint32_t a0,Host *h) {        /* loc_3E472 */
    uint8_t *o=obj(m,a0);o[0x3a]=0;uint32_t a3a=ref(w16(o,PARENT3));uint8_t *a3=obj(m,a3a);
    p16(o,Y,(uint16_t)(w16(o,0x34)-6u+w16(a3,Y)));
    cpu_time(16,12,12,4,12,12,18);                                                  /* TONGARA-EXTRAS: 68000 time: loc_3E472: move.b, movea.w, move.w, subq.w, add.w, move.w, bsr.s sub_3E4EC */
    cpu_time(12,8,8,12,18);                                                         /* TONGARA-EXTRAS: 68000 time: sub_3E4EC: movea.w, lea, lea, move.w, bsr.s sub_3E508 */
    TRY(pulley_player(m,a0,P2,a0+0x31u,ctrl2(m),h));                   /* sub_3E4EC */
    cpu_time(8,8,12);                                                               /* TONGARA-EXTRAS: 68000 time: lea, subq.w, move.w */
    TRY(pulley_player(m,a0,P1,a0+0x30u,ctrl1(m),h));
    uint16_t d1=0x18;
    cpu_time(4,12,o[0x3a]?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, tst.b, beq.s */
    if (o[0x3a]) cpu_time(12,a3[SUBTYPE]?8:10);                                     /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[0x3a] && a3[SUBTYPE]) cpu_time(16,w16(o,0x34)==0x40u?10:8);               /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
    if (o[0x3a] && a3[SUBTYPE] && w16(o,0x34)!=0x40u) cpu_time(16,4,10);            /* TONGARA-EXTRAS: 68000 time: addq.w, moveq, bra.s */
    if (!o[0x3a]) cpu_time(12,w16(o,0x34)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_3E4AA: tst.w, beq.s */
    if (!o[0x3a] && w16(o,0x34)) cpu_time(16,4);                                    /* TONGARA-EXTRAS: 68000 time: subq.w, moveq */
    if (o[0x3a]) {
        if (a3[SUBTYPE] && w16(o,0x34)!=0x40u) {p16(o,0x34,(uint16_t)(w16(o,0x34)+4u));d1=0x1c;}
    } else if (w16(o,0x34)) {p16(o,0x34,(uint16_t)(w16(o,0x34)-4u));d1=0x14;}
    p16(RAM(m,a3a+w16(o,0x36)),0,w16(o,0x34));                         /* move.w $34(a0),(a3,d0.w) */
    cpu_time(12,22,16,12,d1>w16(o,0x34)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_3E4B6: move.w, move.w, move.b, cmp.w, bhi.s */
    if (!(d1>w16(o,0x34))) cpu_time(16,8,12,(uint16_t)(d1+0x10u)>w16(o,0x34)?10:8); /* TONGARA-EXTRAS: 68000 time: move.b, addi.w, cmp.w, bhi.s */
    if (!((uint16_t)(d1+0x10u)>w16(o,0x34))) cpu_time(16);                          /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: loc_3E4E2: move.w, jmp Sprite_OnScreen_Test2 */
    o[FRAME]=3;
    if (!(d1>w16(o,0x34))) {
        o[FRAME]=2;d1=(uint16_t)(d1+0x10u);
        if (!(d1>w16(o,0x34))) o[FRAME]=7;
    }
    return s3k_sprite_onscreen_test2(m,a0,w16(o,0x2e));
}
static S3kResult pulley_make_arm(S3kMemory *m,uint32_t a0,int right,int *made) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
    uint8_t *o=obj(m,a0);uint32_t a1;int found;TRY(alloc_after(m,a0,&a1,&found));*made=found;
    if (!right) cpu_time(found?12:10);                                              /* TONGARA-EXTRAS: 68000 time: bne.w */
    if (right) cpu_time(found?8:10);                                                /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (found && !right) cpu_time(20,20,20,20,20,20,28,20,20,20,16,16,12,16,16);    /* TONGARA-EXTRAS: 68000 time: move.l to move.w */
    if (found && right) cpu_time(20,20,20,20,20,20,28,20,20,20,20,16,16,16,16,12);  /* TONGARA-EXTRAS: 68000 time: move.l to move.w */
    if (!found) return S3K_OK;
    uint8_t *c=obj(m,a1);
    p32(c,0,MB_ROM_LOC_3E472);p16(c,X,w16(o,X));p16(c,Y,w16(o,Y));p16(c,0x2e,w16(o,X));
    if (right) p16(c,X,(uint16_t)(w16(c,X)+0x32u)); else p16(c,X,(uint16_t)(w16(c,X)-0x32u));
    p16(c,Y,(uint16_t)(w16(c,Y)+0x3au));
    p32(c,MAP,l32(o,MAP));p16(c,ART,w16(o,ART));c[RENDER]|=4u;if (right) c[RENDER]|=1u;
    p16(c,PRIORITY,w16(o,PRIORITY));c[WIDTH]=0xc;c[HEIGHT]=0x30;
    if (right) {c[FRAME]=2;p16(c,0x36,0x36);p16(c,PARENT3,(uint16_t)a0);}
    else {p16(c,PARENT3,(uint16_t)a0);c[FRAME]=2;p16(c,0x36,0x34);}
    return S3K_OK;
}
static S3kResult pulley_lift(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint8_t *o=obj(m,a0);
    if (code==MB_ROM_OBJ_MHZPULLEYLIFT) {
        p32(o,MAP,MB_ROM_MAP_MHZPULLEYLIFT);p16(o,ART,ARTMHZ(0xdd,0,0));o[RENDER]|=4u;p16(o,PRIORITY,0x280);o[WIDTH]=0x40;o[HEIGHT]=0x80;
        o[RENDER]|=0x40u;p16(o,0x3c,w16(o,Y));p16(o,CHILDSPR,3);
        cpu_time(24,16,20,16,16,16,20,20,4,12,4,8,8);                               /* TONGARA-EXTRAS: 68000 time: move.l to lea */
        uint32_t a2=a0+0x18u,a3=MB_ROM_WORD_3E29E;
        for (int i=0;i<3;i++) {
            cpu_time(8,12,8,8,12,8,12,i<2?10:14);                                   /* TONGARA-EXTRAS: 68000 time: loc_3E280: move.w, add.w, move.w, move.w, add.w, move.w, move.w, dbf */
            uint16_t t0,t1,t2;TRY(rom16(m,a3,&t0));TRY(rom16(m,a3+2u,&t1));TRY(rom16(m,a3+4u,&t2));a3+=6u;
            p16(RAM(m,a2),0,(uint16_t)(t0+w16(o,X)));p16(RAM(m,a2),2,(uint16_t)(t1+w16(o,Y)));p16(RAM(m,a2),4,t2);a2+=6u;
        }
        cpu_time(16,10);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
        o[FRAME]=4;                                                    /* loc_3E2B0 */
        int made;TRY(pulley_make_arm(m,a0,0,&made));
        if (made) TRY(pulley_make_arm(m,a0,1,&made));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3E378: move.l */
        p32(o,0,MB_ROM_LOC_3E37E);                                     /* loc_3E378 */
    }
    uint8_t *a2=o+0x18;                                                /* loc_3E37E */
    uint16_t d0=(uint16_t)(w16(o,0x34)+w16(o,0x36));d0=(uint16_t)(d0>>1);uint16_t d2=d0;
    d0=(uint16_t)-d0;d0=(uint16_t)(d0+0x40u);a2[5]=0;
    cpu_time(8,12,12,8,4,4,8,16,8,d0>0x20u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_3E37E: lea, move.w, add.w, lsr.w, move.w, neg.w, addi.w, move.b, cmpi.w, bhi.s */
    if (!(d0>0x20u)) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: move.b */
    if (!(d0>0x20u)) a2[5]=1;
    uint16_t d1=d0,d3=d2;
    int z=d2==w16(o,0x38);int borrow=d2<w16(o,0x38);d2=(uint16_t)(d2-w16(o,0x38));
    cpu_time(4,4,12,z?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: loc_3E3A6: move.w, move.w, sub.w, beq.s */
    if (!z) cpu_time(borrow?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: bcc.s */
    if (!z) {
        if (borrow) {
            cpu_time(8,d2==(uint16_t)-4?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
            if (d2==(uint16_t)-4) {
                d0=(uint16_t)(d0+w16(o,Y));d0&=0xe;
                cpu_time(12,8,8,d0==2?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_3E3CC: add.w, andi.w, cmpi.w, beq.s */
                if (d0!=2) cpu_time(8,d0!=4?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
                if (d0==2) cpu_time(16,10);                                         /* TONGARA-EXTRAS: 68000 time: loc_3E3C6: subq.w, bra.s */
                if (d0==4) cpu_time(16,10);                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bra.s */
                if (d0==2) p16(o,Y,(uint16_t)(w16(o,Y)-2u));
                else if (d0==4) p16(o,Y,(uint16_t)(w16(o,Y)-4u));
            } else {
                d0=(uint16_t)(d0+w16(o,Y));d0&=0xe;
                cpu_time(12,8,8,d0!=2?10:8);                                        /* TONGARA-EXTRAS: 68000 time: add.w, andi.w, cmpi.w, bne.s */
                if (d0==2) cpu_time(16,10);                                         /* TONGARA-EXTRAS: 68000 time: loc_3E3C6: subq.w, bra.s */
                if (d0==2) p16(o,Y,(uint16_t)(w16(o,Y)-2u));
            }
        } else {
            int tail=1;uint16_t y;
            cpu_time(8,d2==4?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_3E3E6: cmpi.w, beq.s */
            if (d2==4) {
                d0=(uint16_t)(d0+w16(o,Y)+2u);y=d0;d0&=0xe;           /* loc_3E40E */
                cpu_time(12,4,4,8,d0?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_3E40E: add.w, addq.w, move.w, andi.w, beq.s */
                if (d0) cpu_time(4,4,10,4,8,((uint16_t)(y-2u)&0xeu)?10:8);          /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, bra.s, loc_3E3F0: move.w, andi.w, bne.s */
                if (d0) {y=(uint16_t)(y-2u);d0=y;d0&=0xe;if (d0) tail=0; }
            } else {d0=(uint16_t)(d0+w16(o,Y));y=d0;d0&=0xe;if (d0) tail=0;}
            if (d2!=4) cpu_time(12,4,8,d0?10:8);                                    /* TONGARA-EXTRAS: 68000 time: add.w, loc_3E3F0: move.w, andi.w, bne.s */
            if (tail) cpu_time(12,y==w16(o,0x3c)?10:8);                             /* TONGARA-EXTRAS: 68000 time: loc_3E3F8: cmp.w, beq.s */
            if (tail && y!=w16(o,0x3c)) cpu_time(12,12,o[SUBTYPE]?8:10);            /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, beq.s */
            if (tail && y!=w16(o,0x3c) && o[SUBTYPE]) cpu_time(16,10);              /* TONGARA-EXTRAS: 68000 time: subq.b, bra.s */
            if (tail) {                                                 /* loc_3E3F8 */
                if (y!=w16(o,0x3c)) {
                    p16(o,0x3c,y);if (o[SUBTYPE]) o[SUBTYPE]--;
                }
            }
        }
    }
    cpu_time(12,12,4,12,8,12,12,8,14,8,4,4,12,12,12,12,12);                         /* TONGARA-EXTRAS: 68000 time: loc_3E422: move.w to jmp Sprite_OnScreen_Test */
    p16(o,0x38,d3);                                                    /* loc_3E422 */
    d1=(uint16_t)(d1+w16(o,Y));d0=d1;p16(a2,2,d0);d0=(uint16_t)(d0+0x38u);p16(a2,8,d0);p16(a2,0xe,d0);
    d1&=0xfu;uint8_t t;TRY(rom8(m,MB_ROM_BYTE_3E462+d1,&t));d1=(uint16_t)(t+0x10u);
    d0=(uint16_t)(-d1+w16(o,X));p16(a2,6,d0);d1=(uint16_t)(d1+w16(o,X));p16(a2,0xc,d1);
    return onscreen(m,a0);
}

/* ---- Obj_MHZCurledVine (82812) --------------------------------------------------------------------------------------- */
/* sub_3E9C6: a0 = vine, a1 = player, a2 = the 8-segment display child, d1 = $40, d2 = width, d5 = $36/$37 slot, d6 = bit */
static S3kResult curled_vine_player(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t a2,uint16_t d1,uint16_t d2,unsigned d5,unsigned d6,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1),*c=obj(m,a2);
    cpu_time(12,(o[STATUS]&(1u<<d6))?8:10);                                         /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (o[STATUS]&(1u<<d6)) {
        uint16_t d0=(uint16_t)(w16(p,X)-w16(o,X)+d1);
        cpu_time(16,(p[STATUS]&ST_INAIR)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (!(p[STATUS]&ST_INAIR)) cpu_time(4,12,12,4,(d0&0x8000u)?10:8);           /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, add.w, bmi.s */
        if (!(p[STATUS]&ST_INAIR) && !(d0&0x8000u)) cpu_time(4,d0<d2?10:8);         /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
        if (!(p[STATUS]&ST_INAIR) && !(d0&0x8000u) && d0<d2) {
            cpu_time(14,14,4,4,4,4,14,4,4,12,4,12,4,16);                            /* TONGARA-EXTRAS: 68000 time: loc_3E9FA: lsr.w to rts */
            d0=(uint16_t)(d0>>4);o[d5]=(uint8_t)d0;                    /* loc_3E9FA */
            d0=(uint16_t)(d0*6u);d0=w16(c,0x1au+d0);                    /* $1A(a2,d0.w) */
            d0=(uint16_t)(d0-8u);p16(p,Y,(uint16_t)(d0-p[YRAD]));return S3K_OK;
        }
        cpu_time(20,16,18,4,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_3E9E6: bclr, bclr, move.b, moveq, rts */
        p[STATUS]&=(uint8_t)~ST_ONOBJ;o[STATUS]&=(uint8_t)~(1u<<d6);o[d5]=0;return S3K_OK;   /* loc_3E9E6 */
    }
    cpu_time(12,(w16(p,YVEL)&0x8000u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_3EA1E: tst.w, bmi.s */
    if (w16(p,YVEL)&0x8000u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_3EA4A: rts */
    if (w16(p,YVEL)&0x8000u) return S3K_OK;                           /* loc_3EA1E */
    uint16_t d0=(uint16_t)(w16(p,X)-w16(o,X)+d1);
    cpu_time(12,12,4,(d0&0x8000u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, bmi.s */
    if (!(d0&0x8000u)) cpu_time(4,d0>=d2?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
    if ((d0&0x8000u) || d0>=d2) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_3EA4A: rts */
    if ((d0&0x8000u) || d0>=d2) return S3K_OK;
    cpu_time(14,4,4,4,4,14,4,12);                                                   /* TONGARA-EXTRAS: 68000 time: lsr.w, add.w, move.w, add.w, add.w, move.w, subq.w, jmp loc_1E45A */
    d0=(uint16_t)(d0>>4);d0=(uint16_t)(d0*6u);d0=w16(c,0x1au+d0);d0=(uint16_t)(d0-8u);
    return land_on_surface(m,a0,a1,d6,d0,h);                           /* jmp loc_1E45A */
}
/* sub_3E9AC + the delete test; d2 = width, d1 = $40, d3 = 8, d4 = x_pos (unused by sub_3E9C6) */
static S3kResult vine_children_delete(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,w16(o,RESPAWN)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if (w16(o,RESPAWN)) cpu_time(4,16);                                             /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    clear_respawn(m,o);                                                /* loc_3E98A / loc_3EC0E */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: movea.w, jsr Delete_Referenced_Sprite */
    TRY(s3k_delete_referenced_sprite(m,ref(w16(o,PARENT3))));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    return del(m,a0);
}
static S3kResult curled_vine(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==MB_ROM_OBJ_MHZCURLEDVINE) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        uint32_t a1;int found;TRY(alloc_after(m,a0,&a1,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: loc_3E89C: jmp Delete_Current_Sprite */
        if (!found) return del(m,a0);                                  /* loc_3E89C */
        cpu_time(20,20,20,24,16,20,16,16,16,20,16,24,20,12,20,10);                  /* TONGARA-EXTRAS: 68000 time: move.l to bra.s */
        uint8_t *c=obj(m,a1);
        p32(c,0,MB_ROM_LOC_3E9A6);p16(c,X,w16(o,X));p16(c,Y,w16(o,Y));p32(c,MAP,MB_ROM_MAP_MHZCURLEDVINE);p16(c,ART,ARTMHZ(0xc,2,0));
        c[RENDER]|=4u;p16(c,PRIORITY,0x280);c[WIDTH]=0x40;c[HEIGHT]=0x30;c[RENDER]|=0x40u;p16(c,CHILDSPR,8);
        p32(o,0x32,0xfff40000u);o[STATUS]|=0x80u;p16(o,PARENT3,(uint16_t)a1);p32(o,0,MB_ROM_LOC_3E8A2);
        code=MB_ROM_LOC_3E8A2;
    }
    if (code==MB_ROM_LOC_3E9A6) cpu_time(12);                                       /* TONGARA-EXTRAS: 68000 time: loc_3E9A6: jmp Draw_Sprite */
    if (code==MB_ROM_LOC_3E9A6) return draw(m,a0);
    uint32_t a1=ref(w16(o,PARENT3));uint8_t *c=obj(m,a1);               /* loc_3E8A2 */
    uint16_t d1=0,d2=0;
    cpu_time(12,4,4,12,8,(o[STATUS]&0x18u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_3E8A2: movea.w, moveq, moveq, move.b, andi.b, beq.s */
    if (o[STATUS]&0x18u) cpu_time(12,12,4,o[0x37]<o[0x36]?10:8);                    /* TONGARA-EXTRAS: 68000 time: move.b, move.b, cmp.b, blo.s */
    if ((o[STATUS]&0x18u) && !(o[0x37]<o[0x36])) cpu_time(4);                       /* TONGARA-EXTRAS: 68000 time: move.b */
    if (o[STATUS]&0x18u) cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: loc_3E8C2: addq.b */
    cpu_time(14,8,10,18,10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_3E8C4: move.b, move.w, lsl.w, move.l, bra.s */
    if (o[STATUS]&0x18u) {
        d1=o[0x36];d2=o[0x37];
        if (!(d2<d1)) d1=d2;                                            /* cmp.b d1,d2 / blo */
        d1=(uint8_t)(d1+1u);                                            /* loc_3E8C2: addq.b #1,d1 */
    }
    uint8_t t;TRY(rom8(m,MB_ROM_BYTE_3E8F6+d1,&t));uint16_t d2w=t;     /* byte_3E8F6 (pushed on the stack) */
    d1=(uint16_t)(d1<<2);uint32_t d0;TRY(rom32(m,MB_ROM_DWORD_3E8D2+d1,&d0));
    uint32_t d4=l32(o,0x32);                                           /* loc_3E900 */
    cpu_time(16,6,d4==d0?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_3E900: move.l, cmp.l, beq.s */
    if (d4!=d0) cpu_time(d4<d0?10:8);                                               /* TONGARA-EXTRAS: 68000 time: bcs.s */
    if (d4>d0) cpu_time(16,10);                                                     /* TONGARA-EXTRAS: 68000 time: subi.l, bra.s */
    if (d4<d0) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_3E912: addi.l */
    cpu_time(16,4,10,12,12,8,12,4,8,12,10);                                         /* TONGARA-EXTRAS: 68000 time: loc_3E918: move.l to bra.s */
    if (d4!=d0) {if (d4<d0) d4+=0x10000u; else d4-=0x10000u;}
    p32(o,0x32,d4);
    uint32_t dd1=(uint32_t)((int32_t)d4>>1);
    uint16_t x=(uint16_t)(w16(o,X)-0x38u),y=w16(o,Y);uint32_t d5=0xa0000u;
    uint8_t *a2=c+0x18;
    for (int i=0;i<8;i++) {
        if (i) cpu_time(12,4,4,4,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_3E93C: move.l, swap, move.w, swap, jsr GetSineCosine */
        if (i) {
            int16_t s,co;TRY(sincos(m,(uint8_t)(d5>>16),&s,&co));
            cpu_time(14,14,4,4);                                                    /* TONGARA-EXTRAS: 68000 time: asr.w, asr.w, add.w, add.w */
            x=(uint16_t)(x+(uint16_t)((int16_t)co>>4));y=(uint16_t)(y+(uint16_t)((int16_t)s>>4));
        }
        cpu_time(8,8,8,8,12,8,i<7?10:14);                                           /* TONGARA-EXTRAS: 68000 time: loc_3E952: move.w, move.w, addq.w, add.l, move.l, add.l, dbf */
        p16(a2,0,x);p16(a2,2,y);a2+=6;d5+=d4;d4+=dd1;                   /* d1 pops back its saved copy */
    }
    cpu_time(8,8,4,12,4,18);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, move.w, movea.l, bsr.w sub_3E9AC */
    cpu_time(8,4,4);                                                                /* TONGARA-EXTRAS: 68000 time: sub_3E9AC: lea, moveq, moveq */
    cpu_movem_l(4,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s sub_3E9C6 */
    TRY(curled_vine_player(m,a0,P2,a1,0x40,d2w,0x37,4,h));            /* sub_3E9AC: Player_2 first ($37), then Player_1 ($36) */
    cpu_movem_l(4,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(8,4,4);                                                                /* TONGARA-EXTRAS: 68000 time: lea, subq.b, moveq */
    TRY(curled_vine_player(m,a0,P1,a1,0x40,d2w,0x36,3,h));
    cpu_time(12,8,12,8,out_of_range(m,o)?10:12);                                    /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if (!out_of_range(m,o)) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
    if (out_of_range(m,o)) return vine_children_delete(m,a0);
    return S3K_OK;
}

/* ---- Obj_MHZStickyVine (83030) --------------------------------------------------------------------------------------- */
/* sub_3EC2A: lay the eight display segments from the vine towards the target (d0/d1 = 16.16 target); returns d1/d2 = deltas */
static void sticky_segments(S3kMemory *m,uint32_t a0,uint32_t d0,uint32_t d1,uint32_t *dx,uint32_t *dy) {
    uint8_t *o=obj(m,a0),*a2=obj(m,ref(w16(o,PARENT3)));
    uint32_t d2=l32(o,X),d3=l32(o,Y);
    cpu_time(12,16,16,8,8);                                                         /* TONGARA-EXTRAS: 68000 time: sub_3EC2A: movea.w, move.l, move.l, sub.l, sub.l */
    cpu_movem_l(2,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(14,14,8,4,10);                                                         /* TONGARA-EXTRAS: 68000 time: asr.l, asr.l, lea, moveq, bra.s */
    d0-=d2;d1-=d3;*dx=d0;*dy=d1;
    uint32_t sx=(uint32_t)((int32_t)d0>>3),sy=(uint32_t)((int32_t)d1>>3);
    unsigned a3=0x48;
    for (int i=0;i<8;i++) {
        if (i) cpu_time(8,8);                                                       /* TONGARA-EXTRAS: 68000 time: loc_3EC4A: add.l, add.l */
        cpu_time(8,4,8,4,4,8,4,i<7?10:14);                                          /* TONGARA-EXTRAS: 68000 time: loc_3EC4E: subq.w, swap, move.w, swap, swap, move.w, swap, dbf */
        if (i) {d2+=sx;d3+=sy;}
        a3-=2;a3-=2;p16(a2,a3,(uint16_t)(d3>>16));a3-=2;p16(a2,a3,(uint16_t)(d2>>16));
    }
    cpu_movem_l(2,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
}
/* sub_3EC66 (a1 = player, d1/d2 = deltas from sub_3EC2A) */
static S3kResult sticky_pull(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t dx,uint32_t dy) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    uint16_t x=(uint16_t)(dx>>16),y=(uint16_t)(dy>>16);                /* swap d1 / swap d2 */
    uint16_t d3=abs16(x),d4=abs16(y);d3=(uint16_t)(d3+d4);d3=(uint16_t)(d3+d3);
    cpu_time(4,4,4,(x&0x8000u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: sub_3EC66: swap, swap, move.w, bpl.s */
    if (x&0x8000u) cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(4,(y&0x8000u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_3EC70: move.w, bpl.s */
    if (y&0x8000u) cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(4,4,20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3EC76: add.w, add.w, jsr GetArcTan */
    uint16_t angle;TRY(s3k_arctan(&m->rom,x,y,&angle));                /* GetArcTan */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr GetSineCosine */
    int16_t s,c;TRY(sincos(m,(uint8_t)angle,&s,&c));
    cpu_muls((int16_t)d3,0);                                                        /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_muls((int16_t)d3,0);                                                        /* TONGARA-EXTRAS: 68000 time: muls.w */
    uint32_t d1=(uint32_t)((int32_t)c*(int16_t)d3),d0=(uint32_t)((int32_t)s*(int16_t)d3);   /* muls.w d3,d1 / d0 */
    if (dcrsdk_game_genie(m,DCRSDK_GG_MHZ_VINES_DONT_PULL)) return S3K_OK;   /* TONGARA-EXTRAS: Game Genie codes */
    cpu_time(10,12,24,16,(p[STATUS]&ST_INAIR)?8:10);                                /* TONGARA-EXTRAS: 68000 time: asl.l, asl.l, sub.l, btst, beq.s */
    d0<<=1;d1<<=2;
    p32(p,X,l32(p,X)-d1);
    if (p[STATUS]&ST_INAIR) {
        cpu_time(24,12,(w16(p,YVEL)&0x8000u)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: sub.l, tst.w, bmi.s */
        if (!(w16(p,YVEL)&0x8000u)) cpu_time(16,10);                                /* TONGARA-EXTRAS: 68000 time: asr, bra.s */
        p32(p,Y,l32(p,Y)-d0);
        if (!(w16(p,YVEL)&0x8000u)) p16(p,XVEL,(uint16_t)((int16_t)w16(p,XVEL)>>1));
    } else {                                                           /* loc_3ECAA */
        cpu_time(24,4,(((uint16_t)((int32_t)d1>>8))&0x8000u)?8:10);                 /* TONGARA-EXTRAS: 68000 time: loc_3ECAA: asr.l, tst.w, bpl.s */
        if (((uint16_t)((int32_t)d1>>8))&0x8000u) cpu_time(4);                      /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,(w16(p,GVEL)&0x8000u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_3ECB2: move.w, bpl.s */
        if (w16(p,GVEL)&0x8000u) cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
        uint16_t e1=(uint16_t)((int32_t)d1>>8);e1=abs16(e1);
        uint16_t e0=abs16(w16(p,GVEL));
        cpu_time(8,e0<0x200u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_3ECBA: cmpi.w, blo.s */
        if (e0>=0x200u) cpu_time(8,4,(uint16_t)(e0-0x10u)>=e1?10:8);                /* TONGARA-EXTRAS: 68000 time: subi.w, cmp.w, bhs.s */
        if (e0>=0x200u && !((uint16_t)(e0-0x10u)>=e1)) cpu_time(16);                /* TONGARA-EXTRAS: 68000 time: asr */
        if (e0>=0x200u) {
            e0=(uint16_t)(e0-0x10u);
            if (!(e0>=e1)) p16(p,GVEL,(uint16_t)((int16_t)w16(p,GVEL)>>1));
        }
    }
    cpu_time(12,o[0x3d]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_3ECCC: tst.b, beq.s */
    if (o[0x3d]) cpu_time(12,p[SPINDASH]?10:8);                                     /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (o[0x3d] && !p[SPINDASH]) cpu_time(16,o[0x3e]!=1u?10:8);                     /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if (o[0x3d] && !p[SPINDASH] && o[0x3e]==1u) cpu_time(28,28,16,16,16,20);        /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, move.b, move.b, move.l */
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_3ED02: bclr, rts */
    if (o[0x3d] && !p[SPINDASH]) {                                     /* loc_3ECCC */
        o[0x3e]--;
        if (!o[0x3e]) {
            p32(o,0x30,l32(p,X));p32(o,0x34,l32(p,Y));p16(o,YVEL,(uint16_t)-0x600);o[0x3d]=0;o[0x3e]=0;p32(o,0,MB_ROM_LOC_3EB50);
        }
    }
    p[STATUS]&=(uint8_t)~ST_PUSH;return S3K_OK;                       /* loc_3ED02 */
}
/* loc_3EADA */
static void sticky_grab(S3kMemory *m,uint32_t a0,uint32_t a1) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    int far=(uint16_t)(w16(p,X)-w16(o,X)+0xcu)>=0x18u;(void)far;                    /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,8,8,far?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: loc_3EADA: move.w, sub.w, addi.w, cmpi.w, bhs.w */
    if (far) cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: locret_3EB24: rts */
    if ((uint16_t)(w16(p,X)-w16(o,X)+0xcu)>=0x18u) return;
    cpu_time(12,12,8,8,(uint16_t)(w16(p,Y)-w16(o,Y)+0x18u)>=0x30u?10:12);           /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
    if ((uint16_t)(w16(p,Y)-w16(o,Y)+0x18u)>=0x30u) cpu_time(16);                   /* TONGARA-EXTRAS: 68000 time: locret_3EB24: rts */
    if ((uint16_t)(w16(p,Y)-w16(o,Y)+0x18u)>=0x30u) return;
    cpu_time(12,debug_mode(m)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!debug_mode(m)) cpu_time(16,p[ROUTINE]>=4u?10:12);                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    if (!debug_mode(m) && p[ROUTINE]<4u) cpu_time(12,p[OBJCTRL]?10:12);             /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if (!(debug_mode(m) || p[ROUTINE]>=4u || p[OBJCTRL])) cpu_time(20,16);          /* TONGARA-EXTRAS: 68000 time: move.l, move.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_3EB24: rts */
    if (debug_mode(m) || p[ROUTINE]>=4u || p[OBJCTRL]) return;
    p32(o,0,MB_ROM_LOC_3EB26);p32(o,0x2e,a1);
}
static S3kResult sticky_vine(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint8_t *o=obj(m,a0);
    if (code==MB_ROM_OBJ_MHZSTICKYVINE) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        uint32_t a1;int found;TRY(alloc_after(m,a0,&a1,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: loc_3EAC4: jmp Delete_Current_Sprite */
        if (!found) return del(m,a0);                                  /* loc_3EAC4 */
        cpu_time(20,20,20,24,16,20,16,16,16,20,4,12,4,8);                           /* TONGARA-EXTRAS: 68000 time: move.l to lea */
        for (int i=0;i<8;i++) cpu_time(16,16,12,i<7?10:14);                         /* TONGARA-EXTRAS: 68000 time: loc_3EAA8: move.w, move.w, move.w, dbf */
        cpu_time(12,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.l, rts */
        uint8_t *c=obj(m,a1);
        p32(c,0,MB_ROM_LOC_3ED0A);p16(c,X,w16(o,X));p16(c,Y,w16(o,Y));p32(c,MAP,MB_ROM_MAP_MHZSTICKYVINE);p16(c,ART,ARTMHZ(0xc3,2,0));
        c[RENDER]|=4u;p16(c,PRIORITY,0x200);c[WIDTH]=0x80;c[HEIGHT]=0x80;c[RENDER]|=0x40u;p16(c,CHILDSPR,8);
        for (int i=0;i<8;i++) {p16(c,0x18u+6u*(unsigned)i,w16(o,X));p16(c,0x1au+6u*(unsigned)i,w16(o,Y));p16(c,0x1cu+6u*(unsigned)i,0);}
        p16(o,PARENT3,(uint16_t)a1);p32(o,0,MB_ROM_LOC_3EACA);return S3K_OK;
    }
    if (code==MB_ROM_LOC_3ED0A) cpu_time(12);                                       /* TONGARA-EXTRAS: 68000 time: loc_3ED0A: jmp Draw_Sprite */
    if (code==MB_ROM_LOC_3ED0A) return draw(m,a0);
    if (code==MB_ROM_LOC_3EACA) {
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_3EACA: lea, bsr.s loc_3EADA */
        sticky_grab(m,a0,P1);
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bsr.s loc_3EADA */
        sticky_grab(m,a0,P2);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_3EBF8 */
    } else if (code==MB_ROM_LOC_3EB26) {
        uint32_t a1=l32(o,0x2e);uint8_t *p=obj(m,a1);
        cpu_time(16,12,p[SPINDASH]?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_3EB26: movea.l, tst.b, beq.s */
        if (p[SPINDASH]) cpu_time(16,16);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
        cpu_time(16,16,18);                                                         /* TONGARA-EXTRAS: 68000 time: loc_3EB3C: move.l, move.l, bsr.w sub_3EC2A */
        if (p[SPINDASH]) {o[0x3d]=1;o[0x3e]=0x10;}
        uint32_t dx,dy;sticky_segments(m,a0,l32(p,X),l32(p,Y),&dx,&dy);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_3EC66 */
        TRY(sticky_pull(m,a0,a1,dx,dy));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_3EBF8 */
    } else {                                                           /* loc_3EB50 */
        cpu_time(16,16,16,18);                                                      /* TONGARA-EXTRAS: 68000 time: loc_3EB50: movea.l, move.l, move.l, bsr.w sub_3EC2A */
        uint32_t dx,dy;sticky_segments(m,a0,l32(o,0x30),l32(o,0x34),&dx,&dy);
        uint16_t d0=(uint16_t)(w16(o,0x30)-w16(o,X));
        int borrow=w16(o,0x30)<w16(o,X);
        cpu_time(12,12,d0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, beq.s */
        if (d0) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(borrow?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: bcc.s */
            if (borrow) { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(4,d0>=0xfffeu?8:10);                                       /* TONGARA-EXTRAS: 68000 time: addq.w, bcc.s */
                if (d0>=0xfffeu) cpu_time(4,10);                                    /* TONGARA-EXTRAS: 68000 time: moveq, bra.s */
            } else { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(4,d0<2u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_3EB74: subq.w, bcc.s */
                if (d0<2u) cpu_time(4);                                             /* TONGARA-EXTRAS: 68000 time: moveq */
            } /* TONGARA-EXTRAS: 68000 time */
        } /* TONGARA-EXTRAS: 68000 time */
        if (d0) {
            if (borrow) {if (d0>=0xfffeu) d0=0; else d0=(uint16_t)(d0+2u);}   /* addq.w #2 / bcc */
            else {if (d0<2u) d0=0; else d0=(uint16_t)(d0-2u);}                /* subq.w #2 / bcc */
        }
        p16(o,0x30,(uint16_t)(d0+w16(o,X)));
        uint16_t d1=(uint16_t)(w16(o,0x34)-w16(o,Y));borrow=w16(o,0x34)<w16(o,Y);
        cpu_time(4,12,12,12,12,d1?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_3EB7A: move.w, add.w, move.w, move.w, sub.w, beq.s */
        if (d1) cpu_time(borrow?8:10);                                              /* TONGARA-EXTRAS: 68000 time: bcc.s */
        if (d1) {
            if (borrow) {
                uint16_t d2=w16(o,YVEL);p16(o,YVEL,(uint16_t)(d2+0x38u));
                p32(o,0x34,l32(o,0x34)+(uint32_t)((int32_t)(int16_t)d2<<8));
                cpu_time(12,20,4,24,24,12,12,w16(o,0x34)<w16(o,Y)?10:8);            /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, ext.l, asl.l, add.l, move.w, cmp.w, blo.s */
                if (!(w16(o,0x34)<w16(o,Y))) cpu_time(20,16,10);                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bra.s */
                if (!(w16(o,0x34)<w16(o,Y))) {p16(o,0x34,w16(o,Y));p16(o,YVEL,0);}
            } else if (w16(o,YVEL)&0x8000u) {                          /* loc_3EBBA */
                cpu_time(12,8,12,20,4,24,24,10);                                    /* TONGARA-EXTRAS: 68000 time: loc_3EBBA: tst.w, bpl.s, move.w, addi.w, ext.l, asl.l, add.l, bra.s */
                uint16_t d2=w16(o,YVEL);p16(o,YVEL,(uint16_t)(d2+0x38u));
                p32(o,0x34,l32(o,0x34)+(uint32_t)((int32_t)(int16_t)d2<<8));
            } else {                                                   /* loc_3EBD4 */
                p16(o,0x34,(uint16_t)(w16(o,0x34)-2u));
                cpu_time(12,10,16,12,12,w16(o,0x34)<w16(o,Y)?8:10);                 /* TONGARA-EXTRAS: 68000 time: loc_3EBBA: tst.w, bpl.s, loc_3EBD4: subq.w, move.w, cmp.w, bhs.s */
                if (w16(o,0x34)<w16(o,Y)) cpu_time(20,16);                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
                if (w16(o,0x34)<w16(o,Y)) {p16(o,0x34,w16(o,Y));p16(o,YVEL,0);}
            }
        }
        cpu_time(4,(d1|d0)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_3EBEE: or.w, bne.s */
        if (!(d1|d0)) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
        if (!(d1|d0)) p32(o,0,MB_ROM_LOC_3EACA);                       /* loc_3EBEE */
        (void)dx;(void)dy;
    }
    cpu_time(12,8,12,8,out_of_range(m,o)?10:12);                                    /* TONGARA-EXTRAS: 68000 time: loc_3EBF8: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if (!out_of_range(m,o)) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
    if (out_of_range(m,o)) return vine_children_delete(m,a0);          /* loc_3EBF8 */
    return S3K_OK;
}

/* ---- Obj_MHZSwingBarHorizontal (83151) ------------------------------------------------------------------------------- */
/* Common "let go" tail: loc_3EE2C / loc_3F17A (reached from a jump press, an interrupt or a bad state) */
static void bar_drop(uint8_t *p,uint8_t *s) {
    cpu_time(12,16,16,(p[STATUS]&ST_UNDERWATER)?8:10);                              /* TONGARA-EXTRAS: 68000 time: clr.b, move.b, btst, beq.s */
    if (p[STATUS]&ST_UNDERWATER) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(20,20,16,16,16,16,20,20,16,16);                                        /* TONGARA-EXTRAS: 68000 time: andi.b to rts */
    s[0]=0;s[2]=(p[STATUS]&ST_UNDERWATER)?60:30;
    p[OBJCTRL]&=0xfcu;p[STATUS]|=ST_INAIR;p[JUMPING]=1;p[YRAD]=0xe;p[XRAD]=7;p[ANIM]=2;p[STATUS]|=ST_ROLL;
    p[STATUS]&=(uint8_t)~ST_ROLLJUMP;p[FLIPANG]=0;
}
/* loc_3EE8C */
static void bar_release(uint8_t *p,uint8_t *s) {
    cpu_time(12,16,20,20,16,16,16,20,16,16,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_3EE8C: clr.b to rts */
    s[0]=0;s[2]=8;p[OBJCTRL]&=0xfcu;p[STATUS]|=ST_INAIR;p[JUMPING]=0;p[SPINDASH]=0;p[ROUTINE]=2;p[STATUS]&=(uint8_t)~ST_ROLLJUMP;
    p[DJFLAG]=0;p[FLIPANG]=0;
}
/* sub_3EFBA: swinging animation. a3 = the saved y_vel word, s = player state block */
static S3kResult bar_swing_frame(S3kMemory *m,uint32_t a0,uint32_t a1,const uint8_t *a3,uint8_t *s) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);int16_t v=(int16_t)w16(a3,0);
    cpu_time(12,v<=-0x400?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, ble.s */
    if (v>-0x400) cpu_time(12,v>=0x400?10:8);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
    if (v>-0x400 && v<0x400) {
        uint8_t d0=s[4];
        cpu_time(12,d0?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
        if (d0) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time((d0&0x80u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: bpl.s */
            if (d0&0x80u) { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(8,d0+6u>0xffu?8:10);                                       /* TONGARA-EXTRAS: 68000 time: addi.b, bcc.s */
                if (d0+6u>0xffu) cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: moveq */
                cpu_time(10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_3EFD6: bra.s */
            } else { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(8,d0<6u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_3EFD8: subi.b, bcc.s */
                if (d0<6u) cpu_time(4);                                             /* TONGARA-EXTRAS: 68000 time: moveq */
            } /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_3EFE0: move.b */
        } /* TONGARA-EXTRAS: 68000 time */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3EFE4: bra.s */
        if (d0) {
            if (d0&0x80u) {uint16_t t=(uint16_t)(d0+6u);d0=t>0xffu?0:(uint8_t)t;}      /* addi.b #6 / bcc */
            else {d0=d0<6u?0:(uint8_t)(d0-6u);}                                         /* subi.b #6 / bcc */
            s[4]=d0;
        }
    } else s[4]=(uint8_t)(s[4]+0xcu);                                  /* loc_3EFE6 */
    if (!(v>-0x400 && v<0x400)) cpu_time(12,8,12);                                  /* TONGARA-EXTRAS: 68000 time: loc_3EFE6: move.b, addi.b, move.b */
    cpu_time(4,12,14,12,14,12,8,14,4,12,12,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_3EFF2: moveq to rts */
    unsigned d0=(uint8_t)((s[4]>>4)+s[8]);                             /* lsr.b #4 / add.b */
    uint8_t t;TRY(rom8(m,MB_ROM_RAWANI_3F01A+d0,&t));p[FRAME]=t;
    d0&=0xfu;TRY(rom8(m,MB_ROM_BYTE_3F03A+d0,&t));
    p16(p,Y,(uint16_t)((int16_t)(int8_t)t+(int16_t)w16(o,Y)));return S3K_OK;
}
/* sub_3ED6E: s = player state block (0 state, 2 timer, 4/6/8 swing variables), a3 = y_vel store */
static S3kResult bar_h_player(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t sa,uint32_t a3a,uint16_t d1,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1),*s=obj(m,sa),*a3=obj(m,a3a);
    cpu_time(8,!s[0]?10:12);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
    if (!s[0]) {                                                       /* loc_3EECE */
        cpu_time(12,s[2]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (s[2]) cpu_time(16,16);                                                  /* TONGARA-EXTRAS: 68000 time: subq.b, rts */
        if (s[2]) {s[2]--;return S3K_OK;}
        int far=(uint16_t)(w16(p,X)-w16(o,X)+0x16u)>=0x2cu;(void)far;               /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,8,8,far?10:12);                                              /* TONGARA-EXTRAS: 68000 time: loc_3EEDA: move.w, sub.w, addi.w, cmpi.w, bhs.w */
        if (far) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: locret_3EFB8: rts */
        if ((uint16_t)(w16(p,X)-w16(o,X)+0x16u)>=0x2cu) return S3K_OK;
        uint16_t d0=(uint16_t)(w16(o,Y)+0x14u);
        cpu_time(12,8,12,d0>=w16(p,Y)?10:12);                                       /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bhs.w */
        if (d0>=w16(p,Y)) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_3EFB8: rts */
        if (d0>=w16(p,Y)) return S3K_OK;
        cpu_time(8,12,(uint16_t)(d0+0x10u)<w16(p,Y)?10:12);                         /* TONGARA-EXTRAS: 68000 time: addi.w, cmp.w, bcs.w */
        if ((uint16_t)(d0+0x10u)<w16(p,Y)) cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: locret_3EFB8: rts */
        d0=(uint16_t)(d0+0x10u);if (d0<w16(p,Y)) return S3K_OK;
        cpu_time(12,debug_mode(m)?10:12);                                           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
        if (!debug_mode(m)) cpu_time(16,p[ROUTINE]>=4u?10:12);                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
        if (!debug_mode(m) && p[ROUTINE]<4u) cpu_time(12,p[OBJCTRL]?10:12);         /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
        if (debug_mode(m) || p[ROUTINE]>=4u || p[OBJCTRL]) cpu_time(16);            /* TONGARA-EXTRAS: 68000 time: locret_3EFB8: rts */
        if (debug_mode(m) || p[ROUTINE]>=4u || p[OBJCTRL]) return S3K_OK;
        cpu_time(16,16,16,16,20,12,8,12,16,16,16,16,16,16);                         /* TONGARA-EXTRAS: 68000 time: move.w to move.b */
        p16(a3,0,w16(p,YVEL));p16(p,XVEL,0);p16(p,YVEL,0);p16(p,GVEL,0);p[RENDER]&=0xfcu;
        p16(p,Y,(uint16_t)(w16(o,Y)+0x14u));p[ANIM]=0;p[OBJCTRL]=3;p[FRAME]=0x94;s[4]=0;s[6]=0;s[8]=0;
        cpu_time(12,(int16_t)w16(a3,0)>-0x400?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.s */
        if ((int16_t)w16(a3,0)<=-0x400) cpu_time(16,16,16,10);                      /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, bra.s */
        if ((int16_t)w16(a3,0)>-0x400) cpu_time(12,(int16_t)w16(a3,0)<0x400?10:8);  /* TONGARA-EXTRAS: 68000 time: loc_3EF84: cmpi.w, blt.s */
        if ((int16_t)w16(a3,0)>=0x400) cpu_time(16,16,16);                          /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b */
        if ((int16_t)w16(a3,0)<=-0x400) {p[FRAME]=0x95;s[4]=0x20;s[8]=0x10;}
        else if ((int16_t)w16(a3,0)>=0x400) {p[FRAME]=0x95;s[4]=0x21;s[8]=0x10;}   /* loc_3EF84 */
        cpu_time(12,4,12,12,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_3EF9C: move.b, moveq, move.b, move.l, jsr Perform_Player_DPLC */
        s[0]=1;TRY(dplc(m,a1));
        cpu_time(12,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: movea.l, moveq, jsr Play_SFX */
        S3kResult e=sfx(m,h,SFX_GRAB);          /* loc_3EF9C */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_3EFB8: rts */
        return e;
    }
    int drop=debug_mode(m) || p[ROUTINE]>=4u;
    cpu_time(12,debug_mode(m)?10:12);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (!debug_mode(m)) cpu_time(16,p[ROUTINE]>=4u?10:12);                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    if (!drop) {
        cpu_time(10,(d1&0x0400u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (d1&0x0400u) {                                              /* left */
            uint16_t d0=(uint16_t)(w16(o,X)-0x16u);
            cpu_time(12,8,12,(int16_t)d0<(int16_t)w16(p,X)?8:10);                   /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, cmp.w, bge.s */
            if ((int16_t)d0<(int16_t)w16(p,X)) {
                p16(p,X,(uint16_t)(w16(p,X)-1u));s[6]--;
                cpu_time(16,16,(s[6]&0x80u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: subq.w, subq.b, bpl.s */
                if (s[6]&0x80u) cpu_time(16,20,20);                                 /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, andi.b */
                if (s[6]&0x80u) {s[6]=7;s[8]=(uint8_t)((s[8]+0x10u)&0x10u);}
            }
        }
        cpu_time(10,(d1&0x0800u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_3EDB6: btst, beq.s */
        if (d1&0x0800u) {                                              /* right */
            uint16_t d0=(uint16_t)(w16(o,X)+0x15u);
            cpu_time(12,8,12,(int16_t)d0>(int16_t)w16(p,X)?8:10);                   /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, ble.s */
            if ((int16_t)d0>(int16_t)w16(p,X)) {
                p16(p,X,(uint16_t)(w16(p,X)+1u));s[6]--;
                cpu_time(16,16,(s[6]&0x80u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: addq.w, subq.b, bpl.s */
                if (s[6]&0x80u) cpu_time(16,20,20);                                 /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, andi.b */
                if (s[6]&0x80u) {s[6]=7;s[8]=(uint8_t)((s[8]+0x10u)&0x10u);}
            }
        }
        cpu_time(8,(d1&0x70u)?10:12);                                               /* TONGARA-EXTRAS: 68000 time: loc_3EDE6: andi.w, bne.w */
        if (!(d1&0x70u)) {
            cpu_time(16,s[4]==0x28u?10:12);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
            if (s[4]==0x28u) {                                         /* loc_3EE7A */
                cpu_time(16,8,4,8,4,12);                                            /* TONGARA-EXTRAS: 68000 time: loc_3EE7A: move.w, move.w, move.w, asr.w, add.w, move.w */
                p16(p,ANIM,0x1000);uint16_t d0=w16(a3,0);d0=(uint16_t)(d0+(uint16_t)((int16_t)d0>>1));p16(p,YVEL,d0);
                bar_release(p,s);return S3K_OK;
            }
            cpu_time(16,s[4]==5u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
            if (s[4]==5u) cpu_time(16,16,10);                                       /* TONGARA-EXTRAS: 68000 time: loc_3EEC2: move.w, move.w, bra.s */
            if (s[4]==5u) {p16(p,ANIM,0);p16(p,YVEL,w16(a3,0));bar_release(p,s);return S3K_OK;}   /* loc_3EEC2 */
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w sub_3EFBA */
            TRY(bar_swing_frame(m,a0,a1,a3,s));
            cpu_time(4,12,12,20);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.l, jsr Perform_Player_DPLC */
            S3kResult e=dplc(m,a1);
            cpu_time(12,16);                                                        /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
            return e;
        }
        cpu_time(16,16,(p[STATUS]&ST_UNDERWATER)?8:10);                             /* TONGARA-EXTRAS: 68000 time: loc_3EE18: move.w, btst, beq.s */
        if (p[STATUS]&ST_UNDERWATER) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: move.w */
        p16(p,YVEL,(uint16_t)-0x500);                                  /* loc_3EE18 */
        if (p[STATUS]&ST_UNDERWATER) p16(p,YVEL,(uint16_t)-0x200);
    }
    bar_drop(p,s);return S3K_OK;                                       /* loc_3EE2C */
}
static S3kResult swing_bar_h(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==MB_ROM_OBJ_MHZSWINGBARHORIZONTAL) {
        cpu_time(24,16,20,16,16,16,20);                                             /* TONGARA-EXTRAS: 68000 time: move.l to move.l */
        p32(o,MAP,MB_ROM_MAP_MHZSWINGBARHORIZONTAL);p16(o,ART,ARTMHZ(0xac,0,0));o[RENDER]|=4u;p16(o,PRIORITY,0x280);o[WIDTH]=0x20;o[HEIGHT]=4;
        p32(o,0,MB_ROM_LOC_3ED46);
    }
    cpu_time(8,8,8,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: loc_3ED46: lea, lea, lea, move.w, bsr.s sub_3ED6E */
    TRY(bar_h_player(m,a0,P1,a0+0x30u,a0+0x3au,ctrl1(m),h));
    cpu_time(8,8,8,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: addq.w, lea, lea, move.w, bsr.s sub_3ED6E */
    TRY(bar_h_player(m,a0,P2,a0+0x31u,a0+0x3cu,ctrl2(m),h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return onscreen(m,a0);
}

/* ---- Obj_MHZSwingBarVertical (83423) --------------------------------------------------------------------------------- */
/* sub_3F11C */
static S3kResult bar_v_frame(S3kMemory *m,uint32_t a0,uint32_t a1,const uint8_t *s) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);unsigned d0=(unsigned)(s[4]>>4);uint8_t t;
    cpu_time(4,12,14,14,12,14,4,16,(p[RENDER]&1u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: sub_3F11C: moveq, move.b, lsr.b, move.b, move.b, move.b, ext.w, btst, beq.s */
    if (p[RENDER]&1u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,12,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_3F13C: add.w, move.w, rts */
    TRY(rom8(m,MB_ROM_RAWANI_3F146+d0,&t));p[FRAME]=t;TRY(rom8(m,MB_ROM_BYTE_3F156+d0,&t));
    uint16_t d1=(uint16_t)(int16_t)(int8_t)t;if (p[RENDER]&1u) d1=(uint16_t)-d1;
    p16(p,X,(uint16_t)(d1+w16(o,X)));return S3K_OK;
}
static S3kResult bar_v_player(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t sa,uint16_t d1,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1),*s=obj(m,sa);
    cpu_time(8,!s[0]?10:12);                                                        /* TONGARA-EXTRAS: 68000 time: sub_3F0D8: tst.b, beq.w */
    if (!s[0]) {                                                       /* loc_3F246 */
        cpu_time(12,s[2]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_3F246: tst.b, beq.s */
        if (s[2]) cpu_time(16,16);                                                  /* TONGARA-EXTRAS: 68000 time: subq.b, rts */
        if (s[2]) {s[2]--;return S3K_OK;}
        int16_t xv=(int16_t)w16(p,XVEL);int16_t d2;
        cpu_time(12,xv<0?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_3F252: move.w, bpl.s */
        if (xv<0) {                                                    /* loc_3F252 */
            cpu_time(8,xv>-0x400?10:12);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.w */
            if (xv>-0x400) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_3F35E: rts */
            if (xv>-0x400) return S3K_OK;
            int far=(uint16_t)(w16(p,X)-w16(o,X)+0x28u)>=0x18u;(void)far;           /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,12,8,8,far?10:12);                                          /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
            if (!far) cpu_time(12,12,8,8,(uint16_t)(w16(p,Y)-w16(o,Y)+0x20u)>=0x40u?10:12);/* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
            if (far || (uint16_t)(w16(p,Y)-w16(o,Y)+0x20u)>=0x40u) cpu_time(16);    /* TONGARA-EXTRAS: 68000 time: locret_3F35E: rts */
            if ((uint16_t)(w16(p,X)-w16(o,X)+0x28u)>=0x18u) return S3K_OK;
            if ((uint16_t)(w16(p,Y)-w16(o,Y)+0x20u)>=0x40u) return S3K_OK;
            cpu_time(4,10);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, bra.s */
            d2=-0x12;
        } else {                                                       /* loc_3F28C */
            cpu_time(8,xv<0x400?10:12);                                             /* TONGARA-EXTRAS: 68000 time: loc_3F28C: cmpi.w, blt.w */
            if (xv<0x400) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_3F35E: rts */
            if (xv<0x400) return S3K_OK;
            int far=(uint16_t)(w16(p,X)-w16(o,X)-0x10u)>=0x18u;(void)far;           /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,12,8,8,far?10:12);                                          /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, subi.w, cmpi.w, bhs.w */
            if (!far) cpu_time(12,12,8,8,(uint16_t)(w16(p,Y)-w16(o,Y)+0x20u)>=0x40u?10:12);/* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
            if (far || (uint16_t)(w16(p,Y)-w16(o,Y)+0x20u)>=0x40u) cpu_time(16);    /* TONGARA-EXTRAS: 68000 time: locret_3F35E: rts */
            if ((uint16_t)(w16(p,X)-w16(o,X)-0x10u)>=0x18u) return S3K_OK;
            if ((uint16_t)(w16(p,Y)-w16(o,Y)+0x20u)>=0x40u) return S3K_OK;
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: moveq */
            d2=0x12;
        }
        cpu_time(12,debug_mode(m)?10:12);                                           /* TONGARA-EXTRAS: 68000 time: loc_3F2BE: tst.w, bne.w */
        if (!debug_mode(m)) cpu_time(16,p[ROUTINE]>=4u?10:12);                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
        if (!debug_mode(m) && p[ROUTINE]<4u) cpu_time(12,p[OBJCTRL]?10:12);         /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
        if (!debug_mode(m) && p[ROUTINE]<4u && !p[OBJCTRL]) cpu_time(16,(p[STATUS]&ST_INAIR)?10:12);/* TONGARA-EXTRAS: 68000 time: btst, bne.w */
        if (debug_mode(m) || p[ROUTINE]>=4u || p[OBJCTRL] || (p[STATUS]&ST_INAIR)) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: locret_3F35E: rts */
        if (debug_mode(m) || p[ROUTINE]>=4u || p[OBJCTRL] || (p[STATUS]&ST_INAIR)) return S3K_OK;   /* loc_3F2BE */
        if (dcrsdk_game_genie(m,DCRSDK_GG_MHZ_POLES_DONT_GRAB)) return S3K_OK;   /* TONGARA-EXTRAS: Game Genie codes */
        cpu_time(16,16,16,20,12,20,20,20,(p[STATUS]&ST_ROLL)?8:10);                 /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, clr.w, andi.b, move.b, move.b, move.b, bclr, beq.s */
        if (p[STATUS]&ST_ROLL) cpu_time(12,4,16);                                   /* TONGARA-EXTRAS: 68000 time: sub.b, ext.w, add.w */
        cpu_time(12,4,12,16,16,16,16,12,4,d2<0?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_3F316: move.w to bpl.s */
        if (d2<0) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(4,12,12,20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_3F346: moveq, move.b, move.l, jsr Perform_Player_DPLC */
        p16(p,XVEL,0);p16(p,YVEL,0);p16(p,GVEL,0);p[RENDER]&=0xfcu;
        uint8_t d0=p[YRAD];p[YRAD]=p[DEFYR];p[XRAD]=p[DEFXR];
        int wasroll=(p[STATUS]&ST_ROLL)!=0;p[STATUS]&=(uint8_t)~ST_ROLL;
        if (wasroll) {d0=(uint8_t)(d0-p[DEFYR]);p16(p,Y,(uint16_t)(w16(p,Y)+(uint16_t)(int16_t)(int8_t)d0));}
        p16(p,X,(uint16_t)(w16(o,X)+(uint16_t)d2));p[ANIM]=0;p[OBJCTRL]=3;p[FRAME]=0x62;s[4]=8;s[0]=1;
        if (d2<0) p[RENDER]|=1u;
        TRY(dplc(m,a1));
        cpu_time(12,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: movea.l, moveq, jsr Play_SFX */
        S3kResult e=sfx(m,h,SFX_GRAB);
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_3F35E: rts */
        return e;
    }
    int drop=debug_mode(m) || p[ROUTINE]>=4u;
    cpu_time(12,debug_mode(m)?10:12);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (!debug_mode(m)) cpu_time(16,p[ROUTINE]>=4u?10:12);                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    if (!drop) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,(d1&0x70u)?10:12);                                               /* TONGARA-EXTRAS: 68000 time: andi.w, bne.w */
        if (d1&0x70u) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,16,(p[STATUS]&ST_UNDERWATER)?8:10);                         /* TONGARA-EXTRAS: 68000 time: loc_3F166: move.w, btst, beq.s */
            if (p[STATUS]&ST_UNDERWATER) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: move.w */
        } else cpu_time(16,s[4]==0xf8u?10:12);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
    } /* TONGARA-EXTRAS: 68000 time */
    if (!drop) {
        if (d1&0x70u) {p16(p,YVEL,(uint16_t)-0x500);if (p[STATUS]&ST_UNDERWATER) p16(p,YVEL,(uint16_t)-0x200);}   /* loc_3F166 */
        else {
            if (s[4]!=0xf8u) cpu_time(20,18);                                       /* TONGARA-EXTRAS: 68000 time: addi.b, bsr.s sub_3F11C */
            if (s[4]!=0xf8u) {s[4]=(uint8_t)(s[4]+8u);TRY(bar_v_frame(m,a0,a1,s));
                cpu_time(4,12,12,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_3F10A: moveq, move.b, move.l, jsr Perform_Player_DPLC */
                S3kResult e=dplc(m,a1);
                cpu_time(12,16);                                                    /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
                return e;}
            cpu_time(16,12,16,20,20,16,20,16,(p[RENDER]&1u)?8:10);                  /* TONGARA-EXTRAS: 68000 time: loc_3F1C8: move.w, clr.b, move.b, andi.b, move.w, move.w, bclr, btst, beq.s */
            if (p[RENDER]&1u) cpu_time(20,16);                                      /* TONGARA-EXTRAS: 68000 time: bset, neg.w */
            cpu_time(16,20,16,16,16,20,16,16,16,16,p[CHARID]!=1u?10:12);            /* TONGARA-EXTRAS: 68000 time: loc_3F200: move.w to bne.w */
            if (p[CHARID]==1u) cpu_time(16,10);                                     /* TONGARA-EXTRAS: 68000 time: move.b, bra.w */
            cpu_time(4,12,12,20);                                                   /* TONGARA-EXTRAS: 68000 time: loc_3F10A: moveq, move.b, move.l, jsr Perform_Player_DPLC */
            p16(p,ANIM,0);s[0]=0;s[2]=8;p[OBJCTRL]&=0xfcu;p16(p,X,w16(o,X));p16(p,XVEL,0x1000);   /* loc_3F1C8 */
            p[STATUS]&=(uint8_t)~ST_FACING;
            if (p[RENDER]&1u) {p[STATUS]|=ST_FACING;p16(p,XVEL,(uint16_t)-w16(p,XVEL));}
            p16(p,MOVELOCK,15);p16(p,GVEL,w16(p,XVEL));p[JUMPING]=0;p[SPINDASH]=0;p[ROUTINE]=2;p[STATUS]&=(uint8_t)~ST_ROLLJUMP;
            p[DJFLAG]=0;p[FLIPANG]=0;p[FRAME]=0x24;
            if (p[CHARID]==1u) p[FRAME]=0xe;
            S3kResult e=dplc(m,a1);                                    /* loc_3F10A */
            cpu_time(12,16);                                                        /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
            return e;
        }
    }
    bar_drop(p,s);return S3K_OK;                                       /* loc_3F17A */
}
static S3kResult swing_bar_v(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==MB_ROM_OBJ_MHZSWINGBARVERTICAL) {
        cpu_time(24,16,20,16,16,16,20,20);                                          /* TONGARA-EXTRAS: 68000 time: move.l to move.l */
        p32(o,MAP,MB_ROM_MAP_MHZSWINGBARVERTICAL);p16(o,ART,ARTMHZ(0xac,0,0));o[RENDER]|=4u;p16(o,PRIORITY,0x80);o[WIDTH]=4;o[HEIGHT]=0x20;
        o[STATUS]|=0x80u;p32(o,0,MB_ROM_LOC_3F08C);
    }
    cpu_time(4,12,8,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_3F08C: moveq, move.b, move.w, move.w, jsr SolidObjectTop */
    TRY(s3k_solid_object_top(m,a0,o[WIDTH],0x21,w16(o,X),h->bus,h->user));
    cpu_time(8,8,12,18);                                                            /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, bsr.s sub_3F0D8 */
    TRY(bar_v_player(m,a0,P1,a0+0x30u,ctrl1(m),h));
    cpu_time(8,8,12,18);                                                            /* TONGARA-EXTRAS: 68000 time: addq.w, lea, move.w, bsr.s sub_3F0D8 */
    TRY(bar_v_player(m,a0,P2,a0+0x31u,ctrl2(m),h));
    cpu_time(12,o[0x30]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[0x30]) cpu_time(16,20,20);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w */
    if (o[0x30]) {
        *RAM(m,MB_RAM_SCROLL_FORCE_POSITIONS)=1;
        p16(RAM(m,MB_RAM_SCROLL_FORCED_X_POS),0,w16(o,X));p16(RAM(m,MB_RAM_SCROLL_FORCED_Y_POS),0,w16(obj(m,P1),Y));
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3F0D2: jmp Sprite_OnScreen_Test */
    return onscreen(m,a0);
}

/* ---- Obj_MHZMushroomPlatform (83549) --------------------------------------------------------------------------------- */
static S3kResult mushroom_platform(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==MB_ROM_OBJ_MHZMUSHROOMPLATFORM) {
        cpu_time(24,16,20,16,16,16,20);                                             /* TONGARA-EXTRAS: 68000 time: move.l to move.l */
        p32(o,MAP,MB_ROM_MAP_MHZMUSHROOMPLATFORM);p16(o,ART,ARTMHZ(0x86,2,0));o[RENDER]|=4u;p16(o,PRIORITY,0x280);o[WIDTH]=0x20;o[HEIGHT]=0x20;
        p32(o,0,MB_ROM_LOC_3F39C);
    }
    cpu_time(12,o[OBJCTRL]?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_3F39C: tst.b, beq.s */
    if (o[OBJCTRL]) cpu_time(12,o[DJFLAG]?8:10);                                    /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[OBJCTRL] && o[DJFLAG]) cpu_time(16,10);                                   /* TONGARA-EXTRAS: 68000 time: subq.b, bra.s */
    if (o[OBJCTRL]) {                                                  /* loc_3F39C */
        if (o[DJFLAG]) o[DJFLAG]--;
        else {
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_3F3AE: jsr MoveSprite2 */
#if S3K_TONGARA_EXTRAS
            if (!dcrsdk_game_genie(m,DCRSDK_GG_MHZ_PLATFORMS_STAY_UP)) { move_sprite2(m,a0);p16(o,YVEL,(uint16_t)(w16(o,YVEL)+0x28u)); }   /* TONGARA-EXTRAS: Game Genie codes */
            cpu_time(20,20);                                                        /* TONGARA-EXTRAS: 68000 time: addi.w, jsr CheckPlayerReleaseFromObj */
            TRY(s3k_check_player_release_from_obj(m,a0));                           /* TONGARA-EXTRAS: Game Genie codes */
#else
            move_sprite2(m,a0);p16(o,YVEL,(uint16_t)(w16(o,YVEL)+0x28u));TRY(s3k_check_player_release_from_obj(m,a0));
#endif
            cpu_time(12,(o[RENDER]&0x80u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
            if (!(o[RENDER]&0x80u)) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: move.w */
            if (!(o[RENDER]&0x80u)) p16(o,X,0x7f00);
        }
    }
    cpu_time(4,12,12,12,20);                                                        /* TONGARA-EXTRAS: 68000 time: loc_3F3CC: moveq, move.b, lea, move.w, jsr SolidObjectTopSloped2 */
    TRY(s3k_solid_object_top_sloped2(m,a0,o[WIDTH],MB_ROM_BYTE_3F42A,w16(o,X),h->bus,h->user));      /* loc_3F3CC */
    cpu_time(12,8,(o[STATUS]&0x18u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
    if (o[STATUS]&0x18u) cpu_time(16,12,o[SUBTYPE]?8:10);                           /* TONGARA-EXTRAS: 68000 time: move.b, tst.b, beq.s */
    if ((o[STATUS]&0x18u) && o[SUBTYPE]) cpu_time(12,o[OBJCTRL]?10:8);              /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if ((o[STATUS]&0x18u) && o[SUBTYPE] && !o[OBJCTRL]) cpu_time(16,16);            /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    if (o[STATUS]&0x18u) {
        o[ANIM]=1;
        if (o[SUBTYPE] && !o[OBJCTRL]) {o[OBJCTRL]=1;o[DJFLAG]=0x10;}
    }
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_3F40A: lea, jsr Animate_Sprite */
    TRY(s3k_animate_sprite(&m->rom,(S3kObject *)(void *)o,MB_ROM_ANI_MHZMUSHROOMPLATFORM,0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return onscreen(m,a0);
}

/* ---- Obj_MHZMushroomParachute (83639) -------------------------------------------------------------------------------- */
/* sub_3F5C2: a1 = player, sa = byte pair $30/$31 inside the parachute, d0 = controls */
static S3kResult parachute_player(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t sa,uint16_t d0,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1),*s=obj(m,sa);
    cpu_time(8,!s[0]?10:12);                                                        /* TONGARA-EXTRAS: 68000 time: sub_3F5C2: tst.b, beq.w */
    if (!s[0]) {                                                       /* loc_3F6FE */
        cpu_time(12,s[2]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_3F6FE: tst.b, beq.s */
        if (s[2]) cpu_time(16,s[2]!=1u?10:12);                                      /* TONGARA-EXTRAS: 68000 time: subq.b, bne.w */
        if (s[2]>1u) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_3F7AC: rts */
        if (s[2]) {s[2]--;if (s[2]) return S3K_OK;}
        int far=(uint16_t)(w16(p,X)-w16(o,X)+0x10u)>=0x20u;(void)far;               /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,8,8,far?10:12);                                              /* TONGARA-EXTRAS: 68000 time: loc_3F70C: move.w, sub.w, addi.w, cmpi.w, bhs.w */
        if (!far) cpu_time(12,12,8,8,(uint16_t)(w16(p,Y)-w16(o,Y)-0x25u)>=0x18u?10:12);/* TONGARA-EXTRAS: 68000 time: move.w, sub.w, subi.w, cmpi.w, bhs.w */
        if (far || (uint16_t)(w16(p,Y)-w16(o,Y)-0x25u)>=0x18u) cpu_time(16);        /* TONGARA-EXTRAS: 68000 time: locret_3F7AC: rts */
        if ((uint16_t)(w16(p,X)-w16(o,X)+0x10u)>=0x20u) return S3K_OK;
        if ((uint16_t)(w16(p,Y)-w16(o,Y)-0x25u)>=0x18u) return S3K_OK;
        cpu_time(12,p[OBJCTRL]?10:8);                                               /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!p[OBJCTRL]) cpu_time(16,p[ROUTINE]>=4u?10:8);                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if (!p[OBJCTRL] && p[ROUTINE]<4u) cpu_time(12,debug_mode(m)?10:8);          /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!(p[OBJCTRL] || p[ROUTINE]>=4u || debug_mode(m))) cpu_time(12,!w16(p,YVEL)?10:8);/* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (!(p[OBJCTRL] || p[ROUTINE]>=4u || debug_mode(m)) && w16(p,YVEL)) cpu_time((w16(p,YVEL)&0x8000u)?10:8);/* TONGARA-EXTRAS: 68000 time: bmi.s */
        if (p[OBJCTRL] || p[ROUTINE]>=4u || debug_mode(m) || !w16(p,YVEL) || (w16(p,YVEL)&0x8000u)) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: locret_3F7AC: rts */
        if (p[OBJCTRL] || p[ROUTINE]>=4u || debug_mode(m)) return S3K_OK;
        if (!w16(p,YVEL) || (w16(p,YVEL)&0x8000u)) return S3K_OK;
        cpu_time(16,16,16,20,20,20,16,16,16,20,12,12,16,20,20,4,20);                /* TONGARA-EXTRAS: 68000 time: clr.w to jsr Play_SFX */
        p16(p,XVEL,0);p16(p,YVEL,0);p16(p,GVEL,0);p16(p,X,w16(o,X));p16(p,Y,(uint16_t)(w16(o,Y)+0x25u));
        p[ANIM]=0;p[SPINDASH]=0;p[OBJCTRL]=3;p[RENDER]&=0xfdu;s[0]=1;p16(p,INTERACT,(uint16_t)a0);p16(o,PRIORITY,0x80);
        p16(p,XVEL,w16(o,XVEL));p16(p,YVEL,w16(o,YVEL));
        TRY(sfx(m,h,SFX_GRAB));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_3F6A6 */
        goto face;
    }
    {
        int hold=(p[RENDER]&0x80u)!=0;
        cpu_time(12,hold?12:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
        if (hold) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,p[ROUTINE]>=4u?10:12);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
            if (p[ROUTINE]<4u) cpu_time(12,debug_mode(m)?10:12);                    /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
            if (!(p[ROUTINE]>=4u || debug_mode(m))) { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,12,w16(o,0x34)!=w16(p,XVEL)?10:8);                      /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bne.s */
                if (w16(o,0x34)==w16(p,XVEL)) cpu_time(12,12,w16(o,0x36)!=w16(p,YVEL)?10:8); /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bne.s */
            } else cpu_time(16,16,12,16,16);                                        /* TONGARA-EXTRAS: 68000 time: loc_3F666: clr.w, clr.b, clr.b, move.b, rts */
        } /* TONGARA-EXTRAS: 68000 time */
        if (hold) {
            if (p[ROUTINE]>=4u || debug_mode(m)) {p16(p,INTERACT,0);p[OBJCTRL]=0;s[0]=0;s[2]=0x3c;return S3K_OK;}   /* loc_3F666 */
            hold=w16(o,0x34)==w16(p,XVEL) && w16(o,0x36)==w16(p,YVEL);
        }
        if (!hold) cpu_time(16,16,16,12,16,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_3F660: move.w, clr.w, clr.b, clr.b, move.b, rts */
        if (!hold) {p16(p,YVEL,(uint16_t)-0x100);p16(p,INTERACT,0);p[OBJCTRL]=0;s[0]=0;s[2]=0x3c;return S3K_OK;}   /* loc_3F660 */
        cpu_time(8,(d0&0x70u)?12:10);                                               /* TONGARA-EXTRAS: 68000 time: andi.b, beq.w */
        if (d0&0x70u) {
            cpu_time(16,16,12,16,8,(d0&0x0f00u)?12:10);                             /* TONGARA-EXTRAS: 68000 time: clr.w, clr.b, clr.b, move.b, andi.w, beq.w */
            if (d0&0x0f00u) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(10,(d0&0x0400u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_3F61C: btst, beq.s */
            if (d0&0x0400u) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(10,(d0&0x0800u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_3F628: btst, beq.s */
            if (d0&0x0800u) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(16,20,16,16,16,16,20,16);                                      /* TONGARA-EXTRAS: 68000 time: loc_3F634: move.w to rts */
            p16(p,INTERACT,0);p[OBJCTRL]=0;s[0]=0;s[2]=0x12;
            if (d0&0x0f00u) s[2]=0x3c;
            if (d0&0x0400u) p16(p,XVEL,(uint16_t)-0x200);
            if (d0&0x0800u) p16(p,XVEL,0x200);
            p16(p,YVEL,(uint16_t)-0x380);roll_jump_flags(p);return S3K_OK;
        }
        cpu_time(20,20,20,20,20);                                                   /* TONGARA-EXTRAS: 68000 time: loc_3F678: move.w, move.w, addi.w, move.w, move.w */
        cpu_movem_l(15,8);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: movea.l, jsr SonicKnux_DoLevelCollision */
        p16(p,X,w16(o,X));p16(p,Y,(uint16_t)(w16(o,Y)+0x25u));p16(p,XVEL,w16(o,XVEL));p16(p,YVEL,w16(o,YVEL));   /* loc_3F678 */
        TRY(s3k_sonic_knux_level_collision(m,a1,h->bus,h->user));
        cpu_movem_l(15,12);                                                         /* TONGARA-EXTRAS: 68000 time: movem.l */
    }
face:                                                                  /* loc_3F6A6 */
    cpu_time(20,12,8,(((uint8_t)(o[ANGLE]+0x40u))&0x80u)?8:10);                     /* TONGARA-EXTRAS: 68000 time: loc_3F6A6: bclr, move.b, addi.b, bpl.s */
    if (((uint8_t)(o[ANGLE]+0x40u))&0x80u) cpu_time(20);                            /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(12,8,20,16,4,12,14,22,4,12,12,20);                                     /* TONGARA-EXTRAS: 68000 time: loc_3F6BC: move.b to jsr Perform_Player_DPLC */
    p[STATUS]&=(uint8_t)~ST_FACING;
    if (((uint8_t)(o[ANGLE]+0x40u))&0x80u) p[STATUS]|=ST_FACING;      /* addi.b #$40 / bpl */
    p[RENDER]=(uint8_t)((p[RENDER]&0xfcu)|(p[STATUS]&1u));
    {uint8_t t;TRY(rom8(m,MB_ROM_RAWANI_3F6EE+(unsigned)(o[ANGLE]>>4),&t));p[FRAME]=t;}
    S3kResult e=dplc(m,a1);
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    return e;
}
/* sub_3F5AA */
static S3kResult parachute_players(S3kMemory *m,uint32_t a0,Host *h) {
    cpu_time(8,8,12,18);                                                            /* TONGARA-EXTRAS: 68000 time: sub_3F5AA: lea, lea, move.w, bsr.s sub_3F5C2 */
    TRY(parachute_player(m,a0,P2,a0+0x31u,ctrl2(m),h));
    cpu_time(8,8,12);                                                               /* TONGARA-EXTRAS: 68000 time: lea, subq.w, move.w */
    return parachute_player(m,a0,P1,a0+0x30u,ctrl1(m),h);
}
/* sub_3F7E2 */
static S3kResult parachute_physics(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint8_t held=*RAM(m,MB_RAM_CTRL_1_LOGICAL),d0=o[ANGLE];
    int left=o[0x30] && (held&4u) && d0!=0x80u,right=o[0x30] && !left && (held&8u) && d0;(void)left;(void)right; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,o[0x30]?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: sub_3F7E2: move.b, tst.b, beq.s */
    if (o[0x30]) cpu_time(16,(held&4u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (o[0x30] && (held&4u)) cpu_time(8,d0==0x80u?10:8);                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (left) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,(d0&0x80u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if (d0&0x80u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.b */
        cpu_time(4,10);                                                             /* TONGARA-EXTRAS: 68000 time: loc_3F800: addq.b, bra.s */
    } /* TONGARA-EXTRAS: 68000 time */
    if (o[0x30] && !left) cpu_time(16,(held&8u)?8:10);                              /* TONGARA-EXTRAS: 68000 time: loc_3F804: btst, beq.s */
    if (o[0x30] && !left && (held&8u)) cpu_time(4,d0?8:10);                         /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (right) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time((d0&0x80u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: bmi.s */
        if (!(d0&0x80u)) cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: neg.b */
        cpu_time(4,10);                                                             /* TONGARA-EXTRAS: 68000 time: loc_3F814: addq.b, bra.s */
    } /* TONGARA-EXTRAS: 68000 time */
    if (!left && !right) cpu_time(4,8,(d0&0x7fu)?8:10);                             /* TONGARA-EXTRAS: 68000 time: loc_3F818: move.b, andi.b, beq.s */
    if (!left && !right && (d0&0x7fu)) cpu_time(4);                                 /* TONGARA-EXTRAS: 68000 time: addq.b */
    cpu_time(12,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_3F822: move.b, move.b, jsr GetSineCosine */
    int adj=0;
    if (o[0x30]) {
        if ((held&4u) && d0!=0x80u) {if (d0&0x80u) d0=(uint8_t)-d0;d0=(uint8_t)(d0+2u);adj=1;}      /* left */
        else if (held&8u && d0) {if (!(d0&0x80u)) d0=(uint8_t)-d0;d0=(uint8_t)(d0+2u);adj=1;}       /* loc_3F804 right */
    }
    if (!adj && (d0&0x7fu)) d0=(uint8_t)(d0+2u);                       /* loc_3F818 */
    o[ANGLE]=d0;
    int16_t s,c;TRY(sincos(m,d0,&s,&c));
    cpu_muls((int16_t)w16(o,GVEL),8);                                               /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12,16,(int16_t)w16(o,YVEL)<0x80?10:8);                              /* TONGARA-EXTRAS: 68000 time: asr.l, move.w, cmpi.w, blt.s */
    if ((int16_t)w16(o,YVEL)<0x80) cpu_time(20);                                    /* TONGARA-EXTRAS: 68000 time: loc_3F84A: addi.w */
    if (!((int16_t)w16(o,YVEL)<0x80)) cpu_time(20,10);                              /* TONGARA-EXTRAS: 68000 time: subi.w, bra.s */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_3F850: rts */
    p16(o,XVEL,(uint16_t)(((int32_t)c*(int16_t)w16(o,GVEL))>>8));
    if ((int16_t)w16(o,YVEL)<0x80) p16(o,YVEL,(uint16_t)(w16(o,YVEL)+0x20u));
    else p16(o,YVEL,(uint16_t)(w16(o,YVEL)-0x20u));
    return S3K_OK;
}
/* sub_3F7AE: wall probes of the falling parachute (sub_FD32 then sub_FA1A) */
static S3kResult parachute_walls(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(28,16,o[LRBSOLID]==0xdu?10:8);                                         /* TONGARA-EXTRAS: 68000 time: sub_3F7AE: move.l, cmpi.b, beq.s */
    if (o[LRBSOLID]!=0xdu) cpu_time(28);                                            /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_3F7C2: moveq, jsr sub_FD32 */
    p32(RAM(m,MB_RAM_COLLISION_ADDR),0,l32(RAM(m,MB_RAM_PRIMARY_COLLISION_ADDR),0));
    if (o[LRBSOLID]!=0xdu) p32(RAM(m,MB_RAM_COLLISION_ADDR),0,l32(RAM(m,MB_RAM_SECONDARY_COLLISION_ADDR),0));
    int16_t d1,other;uint8_t angle;
    TRY(s3k_player_air_pair_distance(m,a0,64,0xd,&d1,&other,&angle));   /* sub_FD32 */
    cpu_time(4,d1<0?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (d1<0) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: sub.w */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3F7D2: jsr sub_FA1A */
    if (d1<0) p16(o,X,(uint16_t)(w16(o,X)-(uint16_t)d1));
    TRY(s3k_player_air_pair_distance(m,a0,192,0xd,&d1,&other,&angle));  /* sub_FA1A */
    cpu_time(4,d1<0?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (d1<0) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: add.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_3F7E0: rts */
    if (d1<0) p16(o,X,(uint16_t)(w16(o,X)+(uint16_t)d1));
    return S3K_OK;
}
static void parachute_offscreen_release(S3kMemory *m,uint8_t *o) {
    cpu_time(16,12,o[0x30]?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, beq.s */
    if (o[0x30]) cpu_time(16,16);                                                   /* TONGARA-EXTRAS: 68000 time: clr.w, clr.b */
    cpu_time(12,o[0x31]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[0x31]) cpu_time(16,16);                                                   /* TONGARA-EXTRAS: 68000 time: clr.w, clr.b */
    p16(o,X,0x7f00);
    if (o[0x30]) {p16(obj(m,P1),INTERACT,0);obj(m,P1)[OBJCTRL]=0;}
    if (o[0x31]) {p16(obj(m,P2),INTERACT,0);obj(m,P2)[OBJCTRL]=0;}
}
static S3kResult mushroom_parachute(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==MB_ROM_OBJ_MHZMUSHROOMPARACHUTE) {
        cpu_time(24,16,20,16,16,16,16,16,16,16,12,o[SUBTYPE]?8:10);                 /* TONGARA-EXTRAS: 68000 time: move.l to beq.s */
        if (o[SUBTYPE]) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3F4FA: move.l */
        p32(o,MAP,MB_ROM_MAP_MHZMUSHROOMPARACHUTE);p16(o,ART,ARTMHZ(0x86,2,1));o[RENDER]|=4u;p16(o,PRIORITY,0x280);o[WIDTH]=0x20;o[HEIGHT]=0x20;
        o[XRAD]=0x20;o[YRAD]=0x18;p16(o,GVEL,0x200);o[ANGLE]=0;if (o[SUBTYPE]) o[ANGLE]=0x80;
        p32(o,0,MB_ROM_LOC_3F500);code=MB_ROM_LOC_3F500;
    }
    if (code==MB_ROM_LOC_3F500) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3F500: bsr.w sub_3F5AA */
        TRY(parachute_players(m,a0,h));
        cpu_time(12,o[0x30]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (o[0x30]) cpu_time(20,16);                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3F516: jmp Sprite_OnScreen_Test */
        if (o[0x30]) {p32(o,0,MB_ROM_LOC_3F51C);p16(o,YVEL,0x300);}
        return onscreen(m,a0);
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_3F7E2 */
    TRY(parachute_physics(m,a0));                                      /* loc_3F51C / loc_3F572 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(m,a0);
    if (code==MB_ROM_LOC_3F51C) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_3F7AE */
        TRY(parachute_walls(m,a0));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.s sub_3F5AA */
        TRY(parachute_players(m,a0,h));
        cpu_time(20,20,12,w16(o,0x30)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, tst.w, bne.s */
        if (!w16(o,0x30)) cpu_time(20);                                             /* TONGARA-EXTRAS: 68000 time: move.l */
        p16(o,0x34,w16(o,XVEL));p16(o,0x36,w16(o,YVEL));
        if (!w16(o,0x30)) p32(o,0,MB_ROM_LOC_3F572);
    }
    cpu_time(12,(o[RENDER]&0x80u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_3F544: tst.b, bmi.s */
    if (!(o[RENDER]&0x80u)) parachute_offscreen_release(m,o);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3F56C: jmp Sprite_OnScreen_Test */
    return onscreen(m,a0);
}

/* ---- Obj_MHZMushroomCatapult (83944) --------------------------------------------------------------------------------- */
/* loc_3FA66 (also sub_3FA5A's tail): throw player a2 */
static S3kResult catapult_throw(S3kMemory *m,uint32_t a2,Host *h) {
    uint8_t *p=obj(m,a2);p[STATUS]|=ST_INAIR;p[STATUS]&=(uint8_t)~ST_ONOBJ;p[JUMPING]=0;p[SPINDASH]=0;p[ANIM]=0x10;p[ROUTINE]=2;
    cpu_time(20,20,16,16,16,16,4,12);                                               /* TONGARA-EXTRAS: 68000 time: loc_3FA66: bset to jmp Play_SFX */
    return sfx(m,h,SFX_MUSHROOM_BOUNCE);
}
/* sub_3F996 (a1 = the other arm) */
static S3kResult catapult_logic(S3kMemory *m,uint32_t a0,uint32_t a1,Host *h) {
    uint8_t *o=obj(m,a0),*q=obj(m,a1);uint16_t d2=w16(o,0x36);
    cpu_time(12,12,w16(o,0x32)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: sub_3F996: move.w, tst.w, bne.s */
    if (!w16(o,0x32)) {
        cpu_time(12,8,(o[STATUS]&0x18u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
        if (o[STATUS]&0x18u) cpu_time(4,12,w16(o,0x34)?8:10);                       /* TONGARA-EXTRAS: 68000 time: moveq, tst.w, beq.s */
        if ((o[STATUS]&0x18u) && w16(o,0x34)) cpu_time(16,16,10);                   /* TONGARA-EXTRAS: 68000 time: move.b, move.w, bra.s */
        if (o[STATUS]&0x18u) {
            d2=0;
            if (w16(o,0x34)) {o[0x32]=1;p16(o,0x36,0);goto have_d2;}
        }
        cpu_time(12,8,(q[STATUS]&0x18u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_3F9C0: move.b, andi.b, beq.s */
        if (q[STATUS]&0x18u) cpu_time(4,16,w16(o,0x34)==0x18u?10:8);                /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, beq.s */
        if ((q[STATUS]&0x18u) && w16(o,0x34)!=0x18u) cpu_time(16,16);               /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
        if (q[STATUS]&0x18u) {                                         /* loc_3F9C0 */
            d2=0x18;
            if (w16(o,0x34)!=0x18u) {o[0x33]=1;p16(o,0x36,0x18);}
        }
    }
have_d2:                                                               /* loc_3F9E0 */
    cpu_time(4,d2?10:8);                                                            /* TONGARA-EXTRAS: 68000 time: loc_3F9E0: tst.w, bne.s */
    if (d2) {
        cpu_time(16,w16(o,0x34)==0x18u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_3F9F0: cmpi.w, beq.s */
        if (w16(o,0x34)==0x18u) {                                      /* loc_3FA42 */
            cpu_time(12,o[0x33]?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_3FA42: tst.b, beq.s */
            if (!o[0x33]) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_3F9FC: rts */
            if (!o[0x33]) return S3K_OK;
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: clr.w */
            p16(o,0x32,0);
            for (int i=0;i<2;i++) {
                if (!i) cpu_time(8,4,18);                                           /* TONGARA-EXTRAS: 68000 time: lea, moveq, bsr.s sub_3FA5A */
                if (i) cpu_time(8,4);                                               /* TONGARA-EXTRAS: 68000 time: lea, moveq */
                cpu_time(12,(o[STATUS]&(1u<<(3+i)))?8:10);                          /* TONGARA-EXTRAS: 68000 time: sub_3FA5A: btst, beq.s */
                if (!(o[STATUS]&(1u<<(3+i)))) cpu_time(16);                         /* TONGARA-EXTRAS: 68000 time: locret_3F9FC: rts */
                if (!(o[STATUS]&(1u<<(3+i)))) continue;                /* sub_3FA5A */
                cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: move.w */
                p16(obj(m,i?P2:P1),YVEL,(uint16_t)-0xd00);TRY(catapult_throw(m,i?P2:P1,h));
            }
            return S3K_OK;
        }
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: addq.w, rts */
        p16(o,0x34,(uint16_t)(w16(o,0x34)+8u));return S3K_OK;
    }
    cpu_time(12,w16(o,0x34)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (w16(o,0x34)) cpu_time(16,10,16);                                            /* TONGARA-EXTRAS: 68000 time: subq.w, bra.s, rts */
    if (w16(o,0x34)) {p16(o,0x34,(uint16_t)(w16(o,0x34)-8u));return S3K_OK;}
    cpu_time(12,o[0x32]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_3F9FE: tst.b, beq.s */
    if (!o[0x32]) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: locret_3F9FC: rts */
    if (!o[0x32]) return S3K_OK;                                       /* loc_3F9FE */
    cpu_time(16,12,8,(q[STATUS]&0x18u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: clr.w, move.b, andi.b, bne.s */
    if (!(q[STATUS]&0x18u)) cpu_time(16,16);                                        /* TONGARA-EXTRAS: 68000 time: clr.w, rts */
    p16(o,0x32,0);
    if (!(q[STATUS]&0x18u)) {p16(o,0x3a,0);return S3K_OK;}
    for (int i=0;i<2;i++) {                                            /* loc_3F9FE.. sub_3FA26 */
        if (!i) cpu_time(8,4,18);                                                   /* TONGARA-EXTRAS: 68000 time: loc_3FA18: lea, moveq, bsr.s sub_3FA26 */
        if (i) cpu_time(8,4);                                                       /* TONGARA-EXTRAS: 68000 time: lea, moveq */
        cpu_time(12,(q[STATUS]&(1u<<(3+i)))?8:10);                                  /* TONGARA-EXTRAS: 68000 time: sub_3FA26: btst, beq.s */
        if (!(q[STATUS]&(1u<<(3+i)))) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: locret_3F9FC: rts */
        if (!(q[STATUS]&(1u<<(3+i)))) continue;
        cpu_time(8,16,w16(o,0x3a)>=0x900u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, bhs.s */
        if (w16(o,0x3a)<0x900u) cpu_time(8);                                        /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_3FA3C: move.w, bra.s */
        uint16_t d1=0xf180u;if (w16(o,0x3a)<0x900u) d1=0xf300u;
        p16(obj(m,i?P2:P1),YVEL,d1);TRY(catapult_throw(m,i?P2:P1,h));
    }
    return S3K_OK;
}
static S3kResult catapult(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==MB_ROM_OBJ_MHZMUSHROOMCATAPULT) {
        p32(o,MAP,MB_ROM_MAP_MHZMUSHROOMCATAPULT);p16(o,ART,ARTMHZ(0x86,2,0));o[RENDER]|=4u;p16(o,PRIORITY,0x280);o[WIDTH]=0x20;o[HEIGHT]=0xc;
        p16(o,0x30,w16(o,Y));
        cpu_time(24,16,20,16,16,16,20,20);                                          /* TONGARA-EXTRAS: 68000 time: move.l to jsr AllocateObjectAfterCurrent */
        uint32_t a1;int found;TRY(alloc_after(m,a0,&a1,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if (found) {
            uint8_t *c=obj(m,a1);
            cpu_time(20,20,20,20,20,20,12,o[SUBTYPE]?8:10);                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, move.w, addi.w, tst.b, beq.s */
            if (o[SUBTYPE]) cpu_time(20);                                           /* TONGARA-EXTRAS: 68000 time: subi.w */
            cpu_time(20,28,20,20,20,16,16,12,16,12,20);                             /* TONGARA-EXTRAS: 68000 time: loc_3F8CE: subi.w to jsr AllocateObjectAfterCurrent */
            p32(c,0,MB_ROM_LOC_3FA8E);p16(c,X,w16(o,X));p16(c,Y,w16(o,Y));p16(c,0x2e,w16(o,X));p16(c,0x30,w16(o,Y));
            p16(c,X,(uint16_t)(w16(c,X)+0x40u));if (o[SUBTYPE]) p16(c,X,(uint16_t)(w16(c,X)-0x80u));
            p16(c,Y,(uint16_t)(w16(c,Y)-0x18u));p32(c,MAP,l32(o,MAP));p16(c,ART,w16(o,ART));c[RENDER]|=4u;p16(c,PRIORITY,w16(o,PRIORITY));
            c[WIDTH]=0x20;c[HEIGHT]=0xc;p16(c,PARENT3,(uint16_t)a0);p16(c,0x34,0x18);p16(o,PARENT3,(uint16_t)a1);
            TRY(alloc_after(m,a0,&a1,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if (found) cpu_time(20,20,20,20,20,20,28,16,20,20,16,16,16,12);         /* TONGARA-EXTRAS: 68000 time: move.l to move.w */
            if (found) {
                c=obj(m,a1);
                p32(c,0,MB_ROM_LOC_3FAC2);p16(c,X,w16(o,X));p16(c,Y,w16(o,Y));p16(c,0x2e,w16(o,X));p16(c,0x30,w16(c,Y));
                p16(c,Y,(uint16_t)(w16(c,Y)-0x14u));p32(c,MAP,l32(o,MAP));p16(c,ART,ARTMHZ(0xd9,1,0));c[RENDER]|=4u;
                p16(c,PRIORITY,w16(o,PRIORITY));c[WIDTH]=0x10;c[HEIGHT]=8;c[FRAME]=1;p16(c,PARENT3,(uint16_t)a0);
            }
        }
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3F960: move.l */
        p32(o,0,MB_ROM_LOC_3F966);code=MB_ROM_LOC_3F966;               /* loc_3F960 */
    }
    if (code==MB_ROM_LOC_3F966) {
        uint32_t a1=ref(w16(o,PARENT3));
        cpu_time(12,18);                                                            /* TONGARA-EXTRAS: 68000 time: loc_3F966: movea.w, bsr.s sub_3F996 */
        TRY(catapult_logic(m,a0,a1,h));
        cpu_time(12,4,12,12,4,12,12,12,20);                                         /* TONGARA-EXTRAS: 68000 time: move.w to jsr SolidObjectTopSloped2 */
        p16(o,Y,(uint16_t)(w16(o,0x30)-w16(o,0x34)));
        TRY(s3k_solid_object_top_sloped2(m,a0,o[WIDTH],MB_ROM_BYTE_3FB50,w16(o,X),h->bus,h->user));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        return onscreen(m,a0);
    }
    uint32_t a1=ref(w16(o,PARENT3));uint8_t *q=obj(m,a1);
    if (code==MB_ROM_LOC_3FA8E) {
        cpu_time(12,12,8,12,12,4,12,12,12,20);                                      /* TONGARA-EXTRAS: 68000 time: loc_3FA8E: movea.w to jsr SolidObjectTopSloped2 */
        p16(o,Y,(uint16_t)(w16(q,0x34)-0x18u+w16(o,0x30)));
        TRY(s3k_solid_object_top_sloped2(m,a0,o[WIDTH],MB_ROM_BYTE_3FB50,w16(o,X),h->bus,h->user));
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jmp Sprite_OnScreen_Test2 */
        return s3k_sprite_onscreen_test2(m,a0,w16(o,0x2e));
    }
    uint16_t d0=(uint16_t)(w16(o,0x30)-w16(q,0x34)-0x14u);
    if (code==MB_ROM_LOC_3FAC2) {
        cpu_time(12,12,4,12,8,12,16,w16(q,0x34)!=0x18u?10:8);                       /* TONGARA-EXTRAS: 68000 time: loc_3FAC2: movea.w, move.w, neg.w, add.w, subi.w, move.w, cmpi.w, bne.s */
        p16(o,Y,d0);
        if (w16(q,0x34)==0x18u) {
            cpu_time(20,4,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, moveq, jsr Play_SFX */
            p32(o,0,MB_ROM_LOC_3FB0C);TRY(sfx(m,h,SFX_FLIPPER));
            cpu_time(16,16,12,w16(q,0x3a)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, tst.w, beq.s */
            if (w16(q,0x3a)) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.w */
            p16(q,0x36,0x18);p16(o,YVEL,(uint16_t)-0x800);
            if (w16(q,0x3a)) p16(o,YVEL,(uint16_t)-0xa00);
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3FB06: jmp Sprite_OnScreen_Test */
        return onscreen(m,a0);
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3FB0C: jsr MoveSprite */
    move_sprite(m,a0);                                                 /* loc_3FB0C */
    q=obj(m,ref(w16(o,PARENT3)));d0=(uint16_t)(w16(o,0x30)-w16(q,0x34)-0x14u);
    cpu_time(12,12,4,12,8,12,d0>w16(o,Y)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, neg.w, add.w, subi.w, cmp.w, bhi.s */
    if (!(d0>w16(o,Y))) cpu_time(12,20,16,16,20,16);                                /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.w, move.b, move.w, clr.w */
    if (!(d0>w16(o,Y))) {
        p16(o,Y,d0);p32(o,0,MB_ROM_LOC_3FAC2);p16(q,0x36,0);q[0x32]=1;p16(q,0x3a,w16(o,YVEL));p16(o,YVEL,0);
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3FB4A: jmp Sprite_OnScreen_Test */
    return onscreen(m,a0);
}

/* ---- Obj_Updraft (84457) --------------------------------------------------------------------------------------------- */
/* sub_3FBC4: *d2 carries over between the two players */
static S3kResult updraft_player(S3kMemory *m,uint32_t a0,uint32_t a1,uint16_t *d2,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(16,p[ROUTINE]>=4u?10:12);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    if (p[ROUTINE]>=4u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_3FC74: rts */
    if (p[ROUTINE]>=4u) return S3K_OK;
    int far=(uint16_t)(w16(p,X)-w16(o,X)+0x40u)>=0x80u;(void)far;                   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,8,8,far?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
    if (far) cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: locret_3FC74: rts */
    if ((uint16_t)(w16(p,X)-w16(o,X)+0x40u)>=0x80u) return S3K_OK;
    uint8_t osc=*RAM(m,MB_RAM_OSCILLATING_TABLE+0x16u);
    cpu_time(12,p[OBJCTRL]?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if (p[OBJCTRL]) {                                                  /* loc_3FC76 */
        uint32_t a3=ref(w16(p,INTERACT)),t;TRY(mem32(m,a3,&t));
        cpu_time(12,20,t==MB_ROM_LOC_3F51C?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_3FC76: movea.w, cmpi.l, beq.s */
        if (t!=MB_ROM_LOC_3F51C) cpu_time(20,t!=MB_ROM_LOC_3F572?10:8);             /* TONGARA-EXTRAS: 68000 time: cmpi.l, bne.s */
        if (t!=MB_ROM_LOC_3F51C && t!=MB_ROM_LOC_3F572) cpu_time(16);               /* TONGARA-EXTRAS: 68000 time: locret_3FC74: rts */
        if (t!=MB_ROM_LOC_3F51C && t!=MB_ROM_LOC_3F572) return S3K_OK;
        uint16_t d1=(uint16_t)(osc+w16(p,Y)+w16(o,0x36));
        cpu_time(4,12,12,12,12,d1<w16(o,Y)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_3FC8A: moveq, move.b, add.w, add.w, sub.w, bcs.s */
        if (d1<w16(o,Y)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: locret_3FC74: rts */
        int borrow=d1<w16(o,Y);d1=(uint16_t)(d1-w16(o,Y));if (borrow) return S3K_OK;
        cpu_time(12,d1>=w16(o,0x38)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
        if (d1>=w16(o,0x38)) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_3FC74: rts */
        if (d1>=w16(o,0x38)) return S3K_OK;
        borrow=d1<w16(o,0x36);d1=(uint16_t)(d1-w16(o,0x36));
        cpu_time(12,borrow?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: sub.w, bcs.s */
        if (!borrow) cpu_time(4,4);                                                 /* TONGARA-EXTRAS: 68000 time: not.w, add.w */
        cpu_time(12,4,18,16,4,*d2?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_3FCAE: add.w, neg.w, asr.w, add.w, tst.w, bne.s */
        if (*d2) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: locret_3FC74: rts */
        if (!*d2) cpu_time(4,16,16);                                                /* TONGARA-EXTRAS: 68000 time: moveq, add.w, rts */
        if (!borrow) {d1=(uint16_t)~d1;d1=(uint16_t)(d1+d1);}
        d1=(uint16_t)(d1+w16(o,0x36));d1=(uint16_t)-d1;d1=(uint16_t)((int16_t)d1>>6);
        p16(p,Y,(uint16_t)(w16(p,Y)+d1));
        if (*d2) return S3K_OK;
        *d2=1;if (is_ram_word((uint16_t)a3)) p16(obj(m,a3),Y,(uint16_t)(w16(obj(m,a3),Y)+d1));
        return S3K_OK;
    }
    uint16_t d1=(uint16_t)(osc+w16(p,Y)+0x40u);
    cpu_time(4,12,12,8,12,d1<w16(o,Y)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.b, add.w, addi.w, sub.w, bcs.s */
    if (d1<w16(o,Y)) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_3FC74: rts */
    int borrow=d1<w16(o,Y);d1=(uint16_t)(d1-w16(o,Y));if (borrow) return S3K_OK;
    cpu_time(8,d1>=0x50u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (d1>=0x50u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_3FC74: rts */
    if (d1>=0x50u) return S3K_OK;
    borrow=d1<0x40u;d1=(uint16_t)(d1-0x40u);
    cpu_time(8,borrow?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: subi.w, bcs.s */
    if (!borrow) cpu_time(4,4);                                                     /* TONGARA-EXTRAS: 68000 time: not.w, add.w */
    cpu_time(8,4,18,16,20,20,16,16,16,12,8,(*RAM(m,MB_RAM_V_INT_RUN_COUNT+3u)&0xfu)?10:8);/* TONGARA-EXTRAS: 68000 time: loc_3FC0E: addi.w to bne.s */
    if (!(*RAM(m,MB_RAM_V_INT_RUN_COUNT+3u)&0xfu)) cpu_time(4,20);                  /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if (!borrow) {d1=(uint16_t)~d1;d1=(uint16_t)(d1+d1);}
    d1=(uint16_t)(d1+0x40u);d1=(uint16_t)-d1;d1=(uint16_t)((int16_t)d1>>6);   /* loc_3FC0E */
    p16(p,Y,(uint16_t)(w16(p,Y)+d1));p[STATUS]|=ST_INAIR;p[STATUS]&=(uint8_t)~ST_ROLLJUMP;p16(p,YVEL,0);p[DJFLAG]=0;p[JUMPING]=0;
    if (!(*RAM(m,MB_RAM_V_INT_RUN_COUNT+3u)&0xfu)) TRY(sfx(m,h,SFX_WIND_QUIET));
    cpu_time(12,(o[SUBTYPE]&0x80u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_3FC4A: tst.b, bmi.s */
    if (o[SUBTYPE]&0x80u) cpu_time(16,16,16);                                       /* TONGARA-EXTRAS: 68000 time: loc_3FCC6: move.w, move.b, rts */
    if (o[SUBTYPE]&0x80u) {p16(p,GVEL,1);p[ANIM]=0xf;return S3K_OK;}   /* loc_3FCC6 */
    cpu_time(16,12,p[FLIPANG]?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, bne.s */
    if (!p[FLIPANG]) cpu_time(16,16,16,16);                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_3FC74: rts */
    p16(p,GVEL,1);
    if (p[FLIPANG]) return S3K_OK;
    p[FLIPANG]=1;p[ANIM]=0;p[FLIPSREM]=0x7f;p[FLIPSPEED]=8;return S3K_OK;
}
static S3kResult updraft(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==MB_ROM_OBJ_UPDRAFT) {
        cpu_time(12,8,12,12,8,12,20);                                               /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, lsl.w, move.w, addi.w, move.w, move.l */
        uint16_t d0=(uint16_t)((o[SUBTYPE]&0x7fu)<<3);p16(o,0x36,d0);p16(o,0x38,(uint16_t)(d0+0x10u));p32(o,0,MB_ROM_LOC_3FBAC);
    }
    uint16_t d2=0;
    cpu_time(4,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3FBAC: moveq, lea, bsr.w sub_3FBC4 */
    TRY(updraft_player(m,a0,P1,&d2,h));
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_3FBC4 */
    TRY(updraft_player(m,a0,P2,&d2,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,a0);
}

/* ---- Obj_MHZSwingVine (47004) ---------------------------------------------------------------------------------------- */
/* sub_22656 */
static void swing_vine_setup(uint8_t *c) {
    cpu_time(16,16,16,16,24,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: sub_22656: move.b to rts */
    c[RENDER]=4;c[WIDTH]=8;c[HEIGHT]=8;p16(c,PRIORITY,0x200);p32(c,MAP,MB_ROM_MAP_AIZMHZRIDEVINE);p16(c,ART,ARTMHZ(0x10e,0,0));
}
/* sub_22898: position the grab segment on the rotating vine a3 */
static S3kResult swing_vine_place(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0),*a1=obj(m,ref(w16(o,0x3c)));int16_t s,c;
    cpu_time(12,12,4,8,20);                                                         /* TONGARA-EXTRAS: 68000 time: sub_22898: movea.w, move.b, addq.b, andi.b, jsr GetSineCosine */
    TRY(sincos(m,(uint8_t)((a1[ANGLE]+4u)&0xf8u),&s,&c));
    cpu_time(4,8,8,14,14,12,12,12,12,16);                                           /* TONGARA-EXTRAS: 68000 time: neg.w to rts */
    uint16_t d0=(uint16_t)(-(uint16_t)s+8u),d1=(uint16_t)((uint16_t)c+8u);
    d0=(uint16_t)((int16_t)d0>>4);d1=(uint16_t)((int16_t)d1>>4);
    p16(o,X,(uint16_t)(d0+w16(a1,X)));p16(o,Y,(uint16_t)(d1+w16(a1,Y)));return S3K_OK;
}
/* loc_22A28: shared player tail */
static S3kResult swing_vine_frame(S3kMemory *m,uint32_t a1) {
    uint8_t *p=obj(m,a1);p[RENDER]=(uint8_t)((p[RENDER]&0xfcu)|(p[STATUS]&1u));
    cpu_time(12,8,20,16,4,12,12,20);                                                /* TONGARA-EXTRAS: 68000 time: loc_22A28: move.b to jsr Perform_Player_DPLC */
    S3kResult e=dplc(m,a1);
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    return e;
}
/* loc_2291A: a1 = player, sa = flag byte ($32/$33), d0 = controls */
static S3kResult swing_vine_player(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t sa,uint16_t d0,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1),*s=obj(m,sa);
    cpu_time(8,!s[0]?10:12);                                                        /* TONGARA-EXTRAS: 68000 time: loc_2291A: tst.b, beq.w */
    if (!s[0]) {                                                       /* loc_22AF8 */
        cpu_time(12,s[2]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_22AF8: tst.b, beq.s */
        if (s[2]) cpu_time(16,s[2]!=1u?10:12);                                      /* TONGARA-EXTRAS: 68000 time: subq.b, bne.w */
        if (s[2]>1u) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_22B9C: rts */
        if (s[2]) {s[2]--;if (s[2]) return S3K_OK;}
        int far=(uint16_t)(w16(p,X)-w16(o,X)+0x10u)>=0x20u;(void)far;               /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,8,8,far?10:12);                                              /* TONGARA-EXTRAS: 68000 time: loc_22B06: move.w, sub.w, addi.w, cmpi.w, bhs.w */
        if (far) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: locret_22B9C: rts */
        if ((uint16_t)(w16(p,X)-w16(o,X)+0x10u)>=0x20u) return S3K_OK;
        uint16_t d1=(uint16_t)(w16(p,Y)-w16(o,Y));
        cpu_time(12,12,8,d1>=0x28u?10:12);                                          /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmpi.w, bhs.w */
        if (d1>=0x28u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_22B9C: rts */
        if (d1>=0x28u) return S3K_OK;
        int16_t xv=(int16_t)w16(p,XVEL);
        cpu_time(12,8,xv>=0x400?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, bge.s */
        if (!(xv>=0x400)) cpu_time(8,d1>=0x18u?10:12);                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w */
        if (!(xv>=0x400) && d1>=0x18u) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: locret_22B9C: rts */
        if (!(xv>=0x400) && d1>=0x18u) return S3K_OK;
        cpu_time(12,p[OBJCTRL]?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_22B3C: tst.b, bne.s */
        if (!p[OBJCTRL]) cpu_time(16,p[ROUTINE]>=4u?10:8);                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if (!p[OBJCTRL] && p[ROUTINE]<4u) cpu_time(12,debug_mode(m)?10:8);          /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (p[OBJCTRL] || p[ROUTINE]>=4u || debug_mode(m)) cpu_time(16);            /* TONGARA-EXTRAS: 68000 time: locret_22B9C: rts */
        if (p[OBJCTRL] || p[ROUTINE]>=4u || debug_mode(m)) return S3K_OK;   /* loc_22B3C (second pass always leaves here) */
        cpu_time(16,16,16,20,20,20,16,16,16,20,12,8,xv<0x400?10:8);                 /* TONGARA-EXTRAS: 68000 time: clr.w to blt.s */
        if (xv<0x400) cpu_time(12,10,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_22B3C: tst.b, bne.s, locret_22B9C: rts */
        if (xv>=0x400) cpu_time(12,4,20);                                           /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
        p16(p,XVEL,0);p16(p,YVEL,0);p16(p,GVEL,0);p16(p,X,w16(o,X));p16(p,Y,(uint16_t)(w16(o,Y)+0x14u));
        p[ANIM]=0x14;p[SPINDASH]=0;p[OBJCTRL]=3;p[RENDER]&=0xfdu;s[0]=1;
        if (xv<0x400) return S3K_OK;                                   /* blt loc_22B3C: object_control now set -> rts */
        s[0]=0x81;S3kResult e=sfx(m,h,SFX_GRAB);
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_22B9C: rts */
        return e;
    }
    cpu_time(12,(p[RENDER]&0x80u)?12:10);                                           /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
    if (p[RENDER]&0x80u) cpu_time(16,p[ROUTINE]>=4u?10:12);                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    if ((p[RENDER]&0x80u) && p[ROUTINE]<4u) cpu_time(12,debug_mode(m)?10:12);       /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (!(p[RENDER]&0x80u) || p[ROUTINE]>=4u || debug_mode(m)) cpu_time(16,12,16,16);/* TONGARA-EXTRAS: 68000 time: loc_229E4: clr.b, clr.b, move.b, rts */
    if (!(p[RENDER]&0x80u) || p[ROUTINE]>=4u || debug_mode(m)) {       /* loc_229E4 */
        p[OBJCTRL]=0;s[0]=0;s[2]=0x3c;return S3K_OK;
    }
    cpu_time(8,(d0&0x70u)?12:10);                                                   /* TONGARA-EXTRAS: 68000 time: andi.b, beq.w */
    if (d0&0x70u) {
        cpu_time(16,12,16,w16(o,0x30)==1u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, cmpi.w, beq.s */
        p[OBJCTRL]=0;s[0]=0;
        if (w16(o,0x30)==1u) {                                         /* loc_229B6 */
            cpu_time(16,12,12,20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_229B6: move.b, movea.w, move.b, jsr GetSineCosine */
            s[2]=0x3c;uint8_t *a3=obj(m,ref(w16(o,0x3c)));int16_t sn,cs;TRY(sincos(m,a3[ANGLE],&sn,&cs));
            cpu_time(10,4,8,4,12,10,4,8,4,12,10);                                   /* TONGARA-EXTRAS: 68000 time: asl.w, move.w, asl.w, add.w, move.w, asl.w, move.w, asl.w, add.w, move.w, bra.s */
            uint16_t d2=(uint16_t)((uint16_t)cs<<2);uint16_t d1=(uint16_t)((uint16_t)cs<<2);d1=(uint16_t)(d1<<1);d1=(uint16_t)(d1+d2);
            p16(p,XVEL,d1);
            uint16_t e0=(uint16_t)((uint16_t)sn<<2);d2=e0;e0=(uint16_t)(e0<<1);e0=(uint16_t)(e0+d2);p16(p,YVEL,e0);
        } else {
            cpu_time(12,12,20,12,12,12,20,12,16,10,(d0&0x0400u)?8:10);              /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, asl.w, move.w, move.w, sub.w, asl.w, move.w, move.b, btst, beq.s */
            if (d0&0x0400u) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(10,(d0&0x0800u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_2297E: btst, beq.s */
            if (d0&0x0800u) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_2298A: addi.w */
            uint16_t d1=(uint16_t)((uint16_t)(w16(o,X)-w16(o,0x42))<<7);p16(p,XVEL,d1);
            d1=(uint16_t)((uint16_t)(w16(o,Y)-w16(o,0x44))<<7);p16(p,YVEL,d1);
            s[2]=0x3c;
            if (d0&0x0400u) p16(p,XVEL,(uint16_t)-0x200);
            if (d0&0x0800u) p16(p,XVEL,0x200);
            p16(p,YVEL,(uint16_t)(w16(p,YVEL)-0x380u));
        }
        cpu_time(20,16,16,16,16,20,16);                                             /* TONGARA-EXTRAS: 68000 time: loc_22990: bset to rts */
        p[STATUS]|=ST_INAIR;p[JUMPING]=1;p[YRAD]=0xe;p[XRAD]=7;p[ANIM]=2;p[STATUS]|=ST_ROLL;     /* loc_22990 */
        return S3K_OK;
    }
    uint8_t *a3=obj(m,ref(w16(o,0x3c)));                               /* loc_229F2 */
    cpu_time(12,w16(o,0x30)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_229F2: tst.w, bne.s */
    if (!w16(o,0x30)) {
        cpu_time(20,20,20,12,4,12,16,(p[STATUS]&ST_FACING)?8:10);                   /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addi.w, movea.w, moveq, move.b, btst, beq.s */
        if (p[STATUS]&ST_FACING) cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: neg.b */
        cpu_time(4,14,22);                                                          /* TONGARA-EXTRAS: 68000 time: loc_22A1E: addq.b, lsr.w, move.b */
        p16(p,X,w16(o,X));p16(p,Y,(uint16_t)(w16(o,Y)+0x14u));
        uint8_t d=a3[ANGLE];if (p[STATUS]&ST_FACING) d=(uint8_t)-d;
        d=(uint8_t)(d+8u);uint8_t t;TRY(rom8(m,MB_ROM_BYTE_22A4C+(unsigned)(d>>4),&t));p[FRAME]=t;
        return swing_vine_frame(m,a1);
    }
    cpu_time(12,4,12,16,(p[STATUS]&ST_FACING)?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_22A5C: movea.w, moveq, move.b, btst, beq.s */
    if (p[STATUS]&ST_FACING) cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: neg.b */
    cpu_time(8,16,4,22,16,8,14,14,4,4,16,(p[STATUS]&ST_FACING)?8:10);               /* TONGARA-EXTRAS: 68000 time: loc_22A70: addi.b to beq.s */
    if (p[STATUS]&ST_FACING) cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,12,4,8,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_22A9E: movea.w, move.b, addq.b, andi.b, jsr GetSineCosine */
    uint8_t d=a3[ANGLE];if (p[STATUS]&ST_FACING) d=(uint8_t)-d;         /* loc_22A5C */
    d=(uint8_t)(d+0x10u);unsigned idx=((unsigned)d>>5)*2u;
    uint8_t t,tx,ty;TRY(rom8(m,MB_ROM_BYTE_22AD8+idx,&t));p[FRAME]=t;p[ANIM]=0;
    TRY(rom8(m,MB_ROM_BYTE_22AD8+0x10u+idx,&tx));TRY(rom8(m,MB_ROM_BYTE_22AE9+idx,&ty));
    uint16_t d2=(uint16_t)(int16_t)(int8_t)tx,d3=(uint16_t)(int16_t)(int8_t)ty;
    if (p[STATUS]&ST_FACING) d2=(uint16_t)-d2;
    int16_t sn,cs;TRY(sincos(m,(uint8_t)((a3[ANGLE]+4u)&0xf8u),&sn,&cs));
    cpu_time(4,8,8,14,14,12,4,12,12,4,12,10);                                       /* TONGARA-EXTRAS: 68000 time: neg.w to bra.w */
    uint16_t d0b=(uint16_t)(-(uint16_t)sn+8u),d1=(uint16_t)((uint16_t)cs+8u);
    d0b=(uint16_t)((int16_t)d0b>>4);d1=(uint16_t)((int16_t)d1>>4);
    p16(p,X,(uint16_t)(d0b+w16(a3,X)+d2));p16(p,Y,(uint16_t)(d1+w16(a3,Y)+d3));
    return swing_vine_frame(m,a1);
}
static S3kResult swing_vine(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==MB_ROM_OBJ_MHZSWINGVINE) {                               /* Obj_MHZSwingVine */
        cpu_time(4,20,18);                                                          /* TONGARA-EXTRAS: 68000 time: movea.l, move.l, bsr.w sub_22656 */
        p32(o,0,MB_ROM_LOC_2267E);swing_vine_setup(o);o[FRAME]=0x23;
        cpu_time(16,12,12,4,4,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, moveq, addq.w, jsr AllocateObjectAfterCurrent */
        uint16_t d2=w16(o,X),d3=w16(o,Y);uint32_t a1;int found;int ok=1;uint32_t a2=0;
        TRY(alloc_after(m,a0,&a1,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if (found) cpu_time(12,20,12,10);                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.w, bra.s */
        if (!found) ok=0;
        else {
            p16(o,0x3e,(uint16_t)a1);p32(obj(m,a1),0,MB_ROM_LOC_2286C);p16(obj(m,a1),0x3c,(uint16_t)a0);
            for (int i=0;i<2 && ok;i++) {
                if (i) {
                    cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: loc_22608: jsr AllocateObjectAfterCurrent */
                    TRY(alloc_after(m,a0,&a1,&found));
                    cpu_time(found?12:10);                                          /* TONGARA-EXTRAS: 68000 time: bne.w */
                    if (found) cpu_time(12,12);                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
                    if (!found) {ok=0;break;}
                    p16(obj(m,a1),0x3c,(uint16_t)a2);p16(obj(m,a2),0x3e,(uint16_t)a1);
                }
                cpu_time(4,18);                                                     /* TONGARA-EXTRAS: 68000 time: loc_2261A: movea.l, bsr.s sub_22656 */
                a2=a1;uint8_t *c=obj(m,a1);swing_vine_setup(c);p16(c,X,d2);p16(c,Y,d3);d3=(uint16_t)(d3+0x10u);
                cpu_time(12,12,8,16,20,i<1?10:14);                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addi.w, addq.w, move.w, dbf */
                p16(o,0x36,(uint16_t)(w16(o,0x36)+1u));p16(c,0x36,w16(o,0x36));
            }
            if (ok) {
                cpu_time(20,16,20,20,12);                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.w, move.w, move.w */
                uint8_t *c=obj(m,a1);p32(c,0,MB_ROM_LOC_228CC);c[FRAME]=0x22;p16(c,0x42,w16(c,X));p16(c,0x44,w16(c,Y));p16(o,0x40,(uint16_t)a1);
            }
        }
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_22654: bra.s loc_2267E */
        code=MB_ROM_LOC_2267E;                                         /* loc_22654: bra loc_2267E */
    }
    if (code==MB_ROM_LOC_2286C) {                                      /* child display piece */
        cpu_time(12,20,12,4,12,12,12,20,20,12);                                     /* TONGARA-EXTRAS: 68000 time: loc_2286C: movea.w to jmp Draw_Sprite */
        uint8_t *a1=obj(m,ref(w16(o,0x3c)));p16(o,ANGLE,w16(a1,ANGLE));
        o[FRAME]=(uint8_t)((uint8_t)(o[ANGLE]+4u)>>3);
        p16(o,X,w16(a1,X));p16(o,Y,w16(a1,Y));return draw(m,a0);
    }
    if (code==MB_ROM_LOC_228CC) {                                      /* grab segment */
        uint16_t d4=w16(o,X),d5=w16(o,Y);
        cpu_time(12,12,18);                                                         /* TONGARA-EXTRAS: 68000 time: loc_228CC: move.w, move.w, bsr.w sub_22898 */
        TRY(swing_vine_place(m,a0));
        cpu_time(12,d4==w16(o,X)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmp.w, beq.s */
        if (d4!=w16(o,X)) cpu_time(12);                                             /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,d5==w16(o,Y)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_228E2: cmp.w, beq.s */
        if (d5!=w16(o,Y)) cpu_time(12);                                             /* TONGARA-EXTRAS: 68000 time: move.w */
        if (d4!=w16(o,X)) p16(o,0x42,d4);
        if (d5!=w16(o,Y)) p16(o,0x44,d5);
        cpu_time(8,8,12,18);                                                        /* TONGARA-EXTRAS: 68000 time: loc_228EC: lea, lea, move.w, bsr.s loc_2291A */
        TRY(swing_vine_player(m,a0,P1,a0+0x32u,ctrl1(m),h));
        cpu_time(8,8,12,18);                                                        /* TONGARA-EXTRAS: 68000 time: lea, addq.w, move.w, bsr.s loc_2291A */
        TRY(swing_vine_player(m,a0,P2,a0+0x33u,ctrl2(m),h));
        cpu_time(12,w16(o,0x32)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (w16(o,0x32)) cpu_time(12,w16(o,0x30)?10:8);                             /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!w16(o,0x32) || w16(o,0x30)==0) cpu_time(12);                           /* TONGARA-EXTRAS: 68000 time: loc_22912: jmp Draw_Sprite */
        if (w16(o,0x32) && w16(o,0x30)) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: locret_22918: rts */
        if (!w16(o,0x32) || w16(o,0x30)==0) return draw(m,a0);
        return S3K_OK;
    }
    uint8_t *a1=obj(m,ref(w16(o,0x40)));
    if (code==MB_ROM_LOC_2267E) {
        uint16_t v=w16(a1,0x32);
        cpu_time(12,12,v?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_2267E: movea.w, tst.w, beq.s */
        if (v) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time((v&0x8000u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: bmi.s */
            if (!(v&0x8000u)) cpu_time(12,(a1[0x33]&0x80u)?8:10);                   /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
            if ((v&0x8000u) || (a1[0x33]&0x80u)) cpu_time(20,12,16,16,16);          /* TONGARA-EXTRAS: 68000 time: loc_22690: move.l, movea.w, move.w, move.w, move.w */
        } /* TONGARA-EXTRAS: 68000 time */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_226AC: bra.w loc_22824 */
        if (v && ((v&0x8000u) || (a1[0x33]&0x80u))) {
            p32(o,0,MB_ROM_LOC_226B0);p16(a1,0x30,1);p16(o,ANGLE,0);p16(o,0x3a,0x800);
        }
    } else if (code==MB_ROM_LOC_226B0) {
        cpu_time(12,12,12,4,(o[ANGLE]&0x80u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: loc_226B0: movea.w, move.w, move.b, ext.w, bpl.s */
        if (o[ANGLE]&0x80u) cpu_time(4);                                            /* TONGARA-EXTRAS: 68000 time: neg.w */
        uint16_t d0=w16(o,0x3a);int16_t d1=(int16_t)(int8_t)o[ANGLE];if (d1<0) d1=(int16_t)-d1;
        d1=(int16_t)(d1+d1);d0=(uint16_t)(d0-(uint16_t)d1);p16(o,ANGLE,(uint16_t)(w16(o,ANGLE)-d0));
        cpu_time(4,4,16,12,8,8,(o[ANGLE]&0xf8u)==0x40u?8:10);                       /* TONGARA-EXTRAS: 68000 time: loc_226C2: add.w, sub.w, sub.w, move.b, andi.b, cmpi.b, bne.s */
        if ((o[ANGLE]&0xf8u)==0x40u) cpu_time(4,20);                                /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if ((o[ANGLE]&0xf8u)==0x40u) TRY(sfx(m,h,SFX_GROUND_SLIDE));
        cpu_time(16,12,(w16(o,ANGLE)&0x8000u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_226E0: move.w, tst.w, bpl.s */
        if (w16(o,ANGLE)&0x8000u) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,a1[0x32]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_226F2: tst.b, beq.s */
        if (a1[0x32]) cpu_time(16,20,20);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w */
        cpu_time(12,w16(a1,0x32)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_2270A: tst.w, bne.s */
        if (!w16(a1,0x32)) cpu_time(12,4,8,(uint8_t)(o[ANGLE]+8u)>=0x10u?10:8);     /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, bhs.s */
        if (!w16(a1,0x32) && (uint8_t)(o[ANGLE]+8u)<0x10u) cpu_time(20,16,16,16,16,12,16);/* TONGARA-EXTRAS: 68000 time: move.l to move.w */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_22744: bra.w loc_22824 */
        p16(o,PRIORITY,0x200);if (w16(o,ANGLE)&0x8000u) p16(o,PRIORITY,0x280);
        if (a1[0x32]) {
            *RAM(m,MB_RAM_SCROLL_FORCE_POSITIONS)=1;p16(RAM(m,MB_RAM_SCROLL_FORCED_X_POS),0,w16(o,X));p16(RAM(m,MB_RAM_SCROLL_FORCED_Y_POS),0,w16(o,Y));
        }
        if (!w16(a1,0x32)) {
            uint8_t d=(uint8_t)(o[ANGLE]+8u);
            if (d<0x10u) {
                p32(o,0,MB_ROM_LOC_22748);p16(o,0x42,0);p16(o,0x44,(uint16_t)-0x300);p16(o,0x38,0x1000);p16(o,0x2e,0);p16(a1,0x30,2);
            }
        }
    } else {                                                           /* loc_22748 */
        uint16_t d2=o[0x38],d0=w16(o,0x44),d1=0;int reset=0;
        cpu_time(4,12,12,8,12,w16(o,0x2e)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_22748: moveq, move.b, move.w, move.w, tst.w, bne.s */
        if (!w16(o,0x2e)) {
            d0=(uint16_t)(d0+d2);p16(o,0x44,d0);p16(o,0x42,(uint16_t)(w16(o,0x42)+d0));
            cpu_time(4,12,16,12,(int8_t)d1>(int8_t)o[0x42]?10:8);                   /* TONGARA-EXTRAS: 68000 time: add.w, move.w, add.w, cmp.b, bgt.s */
            if (!((int8_t)d1>(int8_t)o[0x42])) {
                cpu_time(14,16,16,16,w16(o,0x38)==0xc00u?10:8);                     /* TONGARA-EXTRAS: 68000 time: asr.w, sub.w, move.w, cmpi.w, beq.s */
                if (w16(o,0x38)!=0xc00u) cpu_time(20,10);                           /* TONGARA-EXTRAS: 68000 time: subi.w, bra.s */
                d0=(uint16_t)((int16_t)d0>>4);p16(o,0x44,(uint16_t)(w16(o,0x44)-d0));p16(o,0x2e,1);
                if (w16(o,0x38)==0xc00u) reset=1; else p16(o,0x38,(uint16_t)(w16(o,0x38)-0x40u));
            }
        } else {                                                       /* loc_227AC */
            d0=(uint16_t)(d0-d2);p16(o,0x44,d0);p16(o,0x42,(uint16_t)(w16(o,0x42)+d0));
            cpu_time(4,12,16,12,(int8_t)d1>(int8_t)o[0x42]?8:10);                   /* TONGARA-EXTRAS: 68000 time: loc_227AC: sub.w, move.w, add.w, cmp.b, ble.s */
            if ((int8_t)d1>(int8_t)o[0x42]) {
                cpu_time(14,16,16,16,w16(o,0x38)==0xc00u?10:8);                     /* TONGARA-EXTRAS: 68000 time: asr.w, sub.w, move.w, cmpi.w, beq.s */
                if (w16(o,0x38)!=0xc00u) cpu_time(20);                              /* TONGARA-EXTRAS: 68000 time: subi.w */
                d0=(uint16_t)((int16_t)d0>>4);p16(o,0x44,(uint16_t)(w16(o,0x44)-d0));p16(o,0x2e,0);
                if (w16(o,0x38)==0xc00u) reset=1; else p16(o,0x38,(uint16_t)(w16(o,0x38)-0x40u));
            }
        }
        if (reset) cpu_time(20,16,12,16,20,20,10);                                  /* TONGARA-EXTRAS: 68000 time: loc_22788: move.l, move.w, movea.w, move.w, move.w, move.w, bra.s */
        if (reset) {                                                   /* loc_22788 */
            p32(o,0,MB_ROM_LOC_2267E);p16(o,0x38,0);p16(a1,0x30,0);p16(a1,0x42,w16(a1,X));p16(a1,0x44,w16(a1,Y));
        }
        cpu_time(12,12,16,12,(w16(o,0x42)&0x8000u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: loc_227D6: move.w, move.w, move.w, tst.w, bpl.s */
        if (w16(o,0x42)&0x8000u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: move.w */
        d0=w16(o,0x42);p16(o,ANGLE,d0);p16(o,PRIORITY,0x200);if (w16(o,ANGLE)&0x8000u) p16(o,PRIORITY,0x280);   /* loc_227D6 */
        d0=(uint16_t)((int16_t)d0>>3);p16(o,0x3a,d0);
        uint8_t *c=obj(m,ref(w16(o,0x3e)));p16(c,0x3a,w16(o,0x3a));
        a1=obj(m,ref(w16(o,0x40)));
        uint16_t v=w16(a1,0x32);
        cpu_time(12,12,12,20,12,12,v?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_227F0: asr.w, move.w, movea.w, move.w, movea.w, tst.w, beq.s */
        if (v) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time((v&0x8000u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: bmi.s */
            if (!(v&0x8000u)) cpu_time(12,(a1[0x33]&0x80u)?8:10);                   /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
            if ((v&0x8000u) || (a1[0x33]&0x80u)) cpu_time(20,16,16);                /* TONGARA-EXTRAS: 68000 time: loc_22812: move.l, move.w, move.w */
        } /* TONGARA-EXTRAS: 68000 time */
        if (v && ((v&0x8000u) || (a1[0x33]&0x80u))) {
            p32(o,0,MB_ROM_LOC_226B0);p16(a1,0x30,1);p16(o,0x3a,0x800);
        }
    }
    cpu_time(12,8,12,8,out_of_range(m,o)?10:12);                                    /* TONGARA-EXTRAS: 68000 time: loc_22824: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if (out_of_range(m,o)) {                                           /* loc_2283E */
        int16_t d2=(int16_t)(w16(o,0x36)-1u);
        cpu_time(12,4,d2<0?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_2283E: move.w, subq.w, bcs.s */
        if (d2>=0) cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: movea.w */
        if (d2>=0) {
            uint32_t a2=ref(w16(o,0x3e));
            for (;d2>=0;d2--) {uint32_t c=a2;a2=ref(w16(obj(m,c),0x3e));
                cpu_time(4,12,20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_2284A: movea.l, movea.w, jsr Delete_Referenced_Sprite */
                TRY(s3k_delete_referenced_sprite(m,c));
                cpu_time(d2>0?10:14);                                               /* TONGARA-EXTRAS: 68000 time: dbf */
            }
        }
        cpu_time(12,w16(o,RESPAWN)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_2285A: move.w, beq.s */
        if (w16(o,RESPAWN)) cpu_time(4,16);                                         /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_22866: jmp Delete_Current_Sprite */
        clear_respawn(m,o);return del(m,a0);
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);                                                 /* loc_22824 */
}

/* ---- dispatcher: keyed by the ROM address in the object's code pointer ------------------------------------------------ */
S3kResult s3k_mhz_mb_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    Host h={bus,user};*handled=1;
    switch (code) {
    case MB_ROM_OBJ_MHZ_POLLEN_SPAWNER:return pollen_spawner(m,object);
    case MB_ROM_OBJ_MHZ_POLLEN:case MB_ROM_LOC_3DBE0:case MB_ROM_LOC_3DC18:return pollen(m,object,code);
    case MB_ROM_OBJ_MHZTWISTEDVINE:case MB_ROM_LOC_3DCBA:case MB_ROM_LOC_3DE6A:return twisted_vine(m,object,code,&h);
    case MB_ROM_OBJ_MHZMUSHROOMCAP:case MB_ROM_OBJ_MHZMUSHROOMCAP_MAIN:return mushroom_cap(m,object,code,&h);
    case MB_ROM_OBJ_MHZPULLEYLIFT:case MB_ROM_LOC_3E37E:return pulley_lift(m,object,code);
    case MB_ROM_LOC_3E472:return pulley_arm(m,object,&h);
    case MB_ROM_OBJ_MHZCURLEDVINE:case MB_ROM_LOC_3E8A2:case MB_ROM_LOC_3E9A6:return curled_vine(m,object,code,&h);
    case MB_ROM_OBJ_MHZSTICKYVINE:case MB_ROM_LOC_3EACA:case MB_ROM_LOC_3EB26:case MB_ROM_LOC_3EB50:case MB_ROM_LOC_3ED0A:
        return sticky_vine(m,object,code);
    case MB_ROM_OBJ_MHZSWINGBARHORIZONTAL:case MB_ROM_LOC_3ED46:return swing_bar_h(m,object,code,&h);
    case MB_ROM_OBJ_MHZSWINGBARVERTICAL:case MB_ROM_LOC_3F08C:return swing_bar_v(m,object,code,&h);
    case MB_ROM_OBJ_MHZMUSHROOMPLATFORM:case MB_ROM_LOC_3F39C:return mushroom_platform(m,object,code,&h);
    case MB_ROM_OBJ_MHZMUSHROOMPARACHUTE:case MB_ROM_LOC_3F500:case MB_ROM_LOC_3F51C:case MB_ROM_LOC_3F572:
        return mushroom_parachute(m,object,code,&h);
    case MB_ROM_OBJ_MHZMUSHROOMCATAPULT:case MB_ROM_LOC_3F966:case MB_ROM_LOC_3FA8E:case MB_ROM_LOC_3FAC2:case MB_ROM_LOC_3FB0C:
        return catapult(m,object,code,&h);
    case MB_ROM_OBJ_UPDRAFT:case MB_ROM_LOC_3FBAC:return updraft(m,object,code,&h);
    case MB_ROM_OBJ_MHZSWINGVINE:case MB_ROM_LOC_2267E:case MB_ROM_LOC_226B0:case MB_ROM_LOC_22748:case MB_ROM_LOC_2286C:case MB_ROM_LOC_228CC:
        return swing_vine(m,object,code,&h);
    }
    *handled=0;return S3K_OK;
}
