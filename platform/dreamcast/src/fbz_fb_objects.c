/* Flying Battery Zone objects, part 1 (sonic3k.asm 77621-80146):
 * Obj_FBZWireCage / Obj_FBZWireCageStationary, Obj_FBZFloatingPlatform, Obj_FBZChainLink, Obj_FBZMagneticSpikeBall,
 * Obj_FBZMagneticPlatform, Obj_FBZSnakePlatform (+Main/Wait/Move/StopRestart, FBZSnake_ChangeDir), Obj_FBZBentPipe,
 * Obj_FBZRotatingPlatform, Obj_FBZDEZPlayerLauncher, Obj_FBZDisappearingPlatform, Obj_FBZScrewDoor, Obj_FBZSpinningPole,
 * Obj_FBZPropeller, Obj_FBZPiston and Obj_FBZPlatformBlocks with every state routine they install in their code pointer.
 * Original labels are kept in comments. FixBugs=0 quirks are preserved: the wire cages let the second player inherit the
 * registers (d4/d5/d6) that Perform_Player_DPLC left behind after the first player's call. All lookup tables (and the
 * mappings/animation scripts used by the host) are read from the supplied ROM at run time. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_fbz_fb.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
enum { RENDER=4,ROUTINE=5,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,GVEL=0x1c,YRAD=0x1e,XRAD=0x1f,
       ANIM=0x20,PANIM=0x21,FRAME=0x22,ANIM_FRAME=0x23,ANIM_TIMER=0x24,ANGLE=0x26,FLIPANG=0x27,COLLISION=0x28,STATUS=0x2a,SUBTYPE=0x2c,
       FLIPTYPE=0x2d,OBJCTRL=0x2e,DJFLAG=0x2f,FLIPSREM=0x30,FLIPSPEED=0x31,CHARID=0x38,SPINDASH=0x3d,JUMPING=0x40,
       INTERACT=0x42,DEFYR=0x44,DEFXR=0x45,RESPAWN=0x48,CHILDSPR=0x16,SUB2X=0x18,SUB2FRAME=0x1d };
enum { ST_FACING=1,ST_INAIR=2,ST_ROLL=4,ST_ONOBJ=8,ST_ROLLJUMP=0x10 };
enum { SFX_GRAB=0x4a,SFX_CHAIN_TENSION=0x7c,SFX_DOOR_OPEN=0x8f,SFX_FLOOR_LAUNCHER=0xa2,SFX_MAGNETIC_SPIKE=0xd9 };
enum { PLAYER_ART_1=0x680,PLAYER_ART_2=0x6a0 };
/* make_art_tile(tile,palette,priority) */
#define ARTTILE(tile,pal,pri) ((uint16_t)(((unsigned)(pri)<<15)|((unsigned)(pal)<<13)|(unsigned)(tile)))
#define ART_FBZMISC 0x379u
#define ART_FBZOUTDOORS 0x2e5u
#define ART_DEZMISC2 0x2fcu
#define P1 FB_RAM_PLAYER_1
#define P2 FB_RAM_PLAYER_2
typedef struct { S3kZ80Bus bus;void *user; } Host;
static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static uint32_t l32(const uint8_t *o,unsigned off) {return s3k_be32(o+off);}
static void p32(uint8_t *o,unsigned off,uint32_t v) {s3k_put32(o+off,v);}
static uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static int16_t s16(uint16_t v) {return (int16_t)v;}
static uint16_t asr16(uint16_t v,unsigned n) {return (uint16_t)(s16(v)>>n);}
static uint16_t neg16(uint16_t v) {return (uint16_t)(0u-v);}
static uint32_t ref(uint16_t w) {return (uint32_t)(int32_t)(int16_t)w;}   /* movea.w: sign extension */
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
static S3kResult draw(S3kMemory *m,uint32_t a0) {return s3k_draw_sprite(m,a0);}
static S3kResult del(S3kMemory *m,uint32_t a) {return s3k_delete_sprite(m,a);}      /* Delete_Current_Sprite */
static void move_sprite2(S3kMemory *m,uint32_t a0) {s3k_move_sprite2((S3kObject *)(void *)obj(m,a0));}
static S3kResult alloc_after(S3kMemory *m,uint32_t a0,uint32_t *a1,int *found) {
    uint16_t counter;return s3k_allocate_object_after(m,a0,a1,&counter,found);
}
static S3kResult sincos(S3kMemory *m,uint8_t angle,int16_t *s,int16_t *c) {   /* GetSineCosine: d0 = sine, d1 = cosine */
    int32_t sv,cv;TRY(s3k_sine_cosine(&m->rom,angle,&sv,&cv));*s=(int16_t)sv;*c=(int16_t)cv;return S3K_OK;
}
/* muls.w a,b / swap : low word of the high word of the signed product */
static uint16_t muls_swap(int16_t a,int16_t b) {return (uint16_t)(uint32_t)(((int32_t)a*(int32_t)b)>>16);}
static uint16_t ctrl1(S3kMemory *m) {return ram16(m,FB_RAM_CTRL_1_LOGICAL);}
static uint16_t ctrl2(S3kMemory *m) {return ram16(m,FB_RAM_CTRL_2_LOGICAL);}
static int debug_mode(S3kMemory *m) {return ram16(m,FB_RAM_DEBUG_PLACEMENT_MODE)!=0;}
/* bclr/bset on (a2) after movea.w: low words address the (read-only) cartridge. */
static void ref_bclr(S3kMemory *m,uint16_t w,unsigned bit) {if (w&0x8000u) *RAM(m,w)&=(uint8_t)~(1u<<(bit&7u));}
static void ref_bset(S3kMemory *m,uint16_t w,unsigned bit) {if (w&0x8000u) *RAM(m,w)|=(uint8_t)(1u<<(bit&7u));}
static void clear_respawn(S3kMemory *m,const uint8_t *o) {ref_bclr(m,w16(o,RESPAWN),7);}   /* movea.w respawn_addr(a0),a2 / bclr #7,(a2) */
static int out_of_range(S3kMemory *m,uint16_t x) {                      /* (x & $FF80) - Camera_X_pos_coarse_back, > $280 */
    uint16_t d0=(uint16_t)((x&0xff80u)-ram16(m,FB_RAM_CAMERA_X_POS_COARSE_BACK));return d0>0x280u;
}
/* loc_1B666: d0 = x, then range test, Add_SpriteToCollisionResponseList + Draw_Sprite or delete */
static S3kResult touch_range(S3kMemory *m,uint32_t a0,uint16_t x) {
    int outside=out_of_range(m,x);                                                  /* TONGARA-EXTRAS: 68000 time: the range test, for the costs */
    cpu_time(8,12,8,outside?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_1B666: andi.w, sub.w, cmpi.w, bhi.w */
    if (outside) cpu_time(12,w16(obj(m,a0),RESPAWN)?8:10);                          /* TONGARA-EXTRAS: 68000 time: loc_1B680: move.w, beq.s */
    if (outside && w16(obj(m,a0),RESPAWN)) cpu_time(4,16);                          /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    if (outside) cpu_time(10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_1B68C: bra.w Delete_Current_Sprite */
    else cpu_time(20);                                                              /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    if (out_of_range(m,x)) {clear_respawn(m,obj(m,a0));return del(m,a0);}      /* loc_1B680 */
    TRY(s3k_add_sprite_to_collision_list(m,a0));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w Draw_Sprite */
    return draw(m,a0);
}
static S3kResult ride(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned bit,Host *h) {   /* RideObject_SetRide */
    return s3k_ride_object_set_ride(m,a0,a1,bit&7u,h->bus,h->user);
}
/* sub_33C34: take ownership of a player (sets Status_OnObj, clears InAir, standing bit d6) */
static S3kResult attach(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned bit,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(16,p[STATUS]&ST_ONOBJ?8:10);                                           /* TONGARA-EXTRAS: 68000 time: sub_33C34: btst, beq.s */
    if (p[STATUS]&ST_ONOBJ) cpu_time(12,16);                                        /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    if (p[STATUS]&ST_ONOBJ) {                                                  /* movea.w interact(a1),a3 / bclr d6,status(a3) */
        uint32_t a3=ref(w16(p,INTERACT))+STATUS;
        if ((a3&0xffffffu)>=0xff0000u) *RAM(m,a3)&=(uint8_t)~(1u<<(bit&7u));
    }
    p16(p,INTERACT,(uint16_t)a0);
    int in_air=(p[STATUS]&ST_INAIR)!=0;                                             /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(12,16,in_air?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_33C44: move.w, btst, beq.s */
    if (in_air) cpu_time(16,12,4,20);                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.l, movea.l, jsr Player_TouchFloor */
    if (p[STATUS]&ST_INAIR) {p16(p,XVEL,0);TRY(s3k_player_touch_floor(m,a1,h->bus,h->user));}
    if (in_air) cpu_time(12);                                                       /* TONGARA-EXTRAS: 68000 time: movea.l */
    cpu_time(20,20,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: loc_33C62: bset, bclr, bset, rts */
    p[STATUS]|=ST_ONOBJ;p[STATUS]&=(uint8_t)~ST_INAIR;o[STATUS]|=(uint8_t)(1u<<(bit&7u));return S3K_OK;
}
static S3kResult solid_full(S3kMemory *m,uint32_t a0,uint16_t d1,uint16_t d2,uint16_t d3,uint16_t d4,Host *h) {
    S3kSolidResult r;return s3k_solid_object_full(m,a0,d1,d2,d3,d4,0,h->bus,h->user,&r);
}
static S3kResult solid_full_offset(S3kMemory *m,uint32_t a0,uint16_t d1,uint16_t d2,uint16_t d3,uint16_t d4,Host *h) {
    S3kSolidResult r;return s3k_solid_object_full_offset(m,a0,d1,d2,d3,d4,h->bus,h->user,&r);
}
/* SolidObjectFull sized from the object: d1 = width_pixels+$B, d2 = height_pixels, d3 = height_pixels+1, d4 = previous x */
static S3kResult solid_box(S3kMemory *m,uint32_t a0,uint16_t d4,Host *h) {
    uint8_t *o=obj(m,a0);return solid_full(m,a0,(uint16_t)(o[WIDTH]+0xbu),o[HEIGHT],(uint16_t)(o[HEIGHT]+1u),d4,h);
}
static S3kResult solid_top(S3kMemory *m,uint32_t a0,uint16_t d1,uint16_t d3,uint16_t d4,Host *h) {
    return s3k_solid_object_top(m,a0,d1,d3,d4,h->bus,h->user);
}

/* ---- Perform_Player_DPLC with its register side effects --------------------------------------------------------------
 * Sonic_Load_PLC2 / Tails_Load_PLC2 / Knuckles_Load_PLC2 leave d4 (VRAM cursor), d5 (-1 after the dbf loop) and d6 (art
 * base) behind. The FBZ wire cages never save them (FixBugs=0), so the second player's pass sees these values.
 * Cached frames return untouched; Sonic/Tails load d4 only after the "no entries" test, Knuckles before it. */
S3kResult s3k_fbz_fb_player_dplc(S3kMemory *m,uint32_t a1,uint8_t frame,uint32_t *d4,uint32_t *d5,uint32_t *d6) {
    if (!m || !d4 || !d5 || !d6) return S3K_BAD_ARGUMENT;
    uint8_t chr=obj(m,a1)[CHARID];
    if (*RAM(m,chr==1u?S3K_RAM_PLAYER_PREV_FRAME_P2:S3K_RAM_PLAYER_PREV_FRAME)!=frame) {
        uint32_t table,art;uint16_t start;
        if (chr==0u) {
            table=*RAM(m,S3K_RAM_SUPER_FLAG)?S3K_ROM_SUPER_SONIC_PLC:S3K_ROM_SONIC_PLC;
            art=frame>=0xdau?S3K_ROM_SONIC_EXTRA_ART:S3K_ROM_SONIC_ART;start=(uint16_t)(PLAYER_ART_1*32u);
        } else if (chr==1u) {
            table=S3K_ROM_TAILS_PLC;art=frame>=0xd1u?S3K_ROM_TAILS_EXTRA_ART:S3K_ROM_TAILS_ART;start=(uint16_t)(PLAYER_ART_2*32u);
        } else {
            table=S3K_ROM_KNUCKLES_PLC;art=S3K_ROM_KNUCKLES_ART;start=(uint16_t)(PLAYER_ART_1*32u);
            *d4=(*d4&0xffff0000u)|start;
        }
        uint16_t offset,count;TRY(rom16(m,table+2u*frame,&offset));
        uint32_t list=table+(uint32_t)(int32_t)s16(offset);TRY(rom16(m,list,&count));list+=2u;
        uint16_t n=(uint16_t)(count-1u);
        *d5=(*d5&0xffff0000u)|n;
        if (!(n&0x8000u)) {
            uint16_t cursor=start;*d6=art;
            for (unsigned i=0;i<=n;i++) {
                uint16_t d1;TRY(rom16(m,list,&d1));list+=2u;
                uint16_t d3=(uint16_t)((((unsigned)d1>>8)&0xf0u)+0x10u);cursor=(uint16_t)(cursor+d3+d3);
            }
            *d4=(*d4&0xffff0000u)|cursor;*d5=(*d5&0xffff0000u)|0xffffu;
        }
    }
    return s3k_perform_player_dplc(m,a1,frame);
}
typedef struct { uint32_t d4,d5,d6; } Regs;
static S3kResult dplc(S3kMemory *m,uint32_t a1,uint8_t frame,Regs *r) {
    return s3k_fbz_fb_player_dplc(m,a1,frame,&r->d4,&r->d5,&r->d6);
}

/* ---- Obj_FBZWireCage (77621): vertical wire cage, y-range in $2C ---------------------------------------------------- */
/* loc_3A030: leave the cage (Status_OnObj cleared, in air, flip state reset) */
static void cage_a_release(uint8_t *o,uint8_t *p,unsigned bit) {
    p[STATUS]&=(uint8_t)~ST_ONOBJ;o[STATUS]&=(uint8_t)~(1u<<bit);p[FLIPSREM]=0;p[FLIPSPEED]=4;p[STATUS]|=ST_INAIR;p[FLIPTYPE]=0;
}
/* sub_39F7E: one player of the plain cage; (a2) = $F7B0/$F7B1 state bytes, d4/d5/d6 from the caller */
static S3kResult cage_a_player(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t a2,const Regs *r,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1),*s=RAM(m,a2);unsigned bit=r->d6&7u;
    uint16_t d4=(uint16_t)r->d4,d5=(uint16_t)r->d5,d0,d1,d2;
    cpu_time(12,o[STATUS]&(1u<<bit)?10:12);                                         /* TONGARA-EXTRAS: 68000 time: sub_39F7E: btst, bne.w */
    if (o[STATUS]&(1u<<bit)) {                                                 /* loc_3A01A */
        cpu_time(16,p[STATUS]&ST_INAIR?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_3A01A: btst, bne.s */
        if (!(p[STATUS]&ST_INAIR)) {
            d0=(uint16_t)(w16(p,X)-w16(o,X)+d4);
            cpu_time(12,12,4,4,d0<d5?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, cmp.w, blo.s */
            if (d0<d5) {                                                       /* loc_3A06E */
                cpu_time(16,p[STATUS]&ST_ONOBJ?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_3A06E: btst, beq.s */
                if (!(p[STATUS]&ST_ONOBJ)) cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: rts */
                if (!(p[STATUS]&ST_ONOBJ)) return S3K_OK;
                cpu_time(8,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, jsr GetSineCosine */
                int16_t sn,cs;TRY(sincos(m,s[0],&sn,&cs));
                cpu_muls(0x2800,4);                                                 /* TONGARA-EXTRAS: 68000 time: muls.w */
                cpu_time(4,12,4,4,12,8,4,12,8,12,12,12,w16(p,GVEL)?10:8);           /* TONGARA-EXTRAS: 68000 time: swap, move.w, add.w, moveq, move.b, subi.w, sub.w, move.w, move.b, move.b, addq.b, tst.w, bne.s */
                if (!w16(p,GVEL)) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: move.w */
                cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_3A0AE: rts */
                d1=muls_swap(cs,0x2800);d2=(uint16_t)(w16(o,Y)+d1);
                d1=(uint16_t)((unsigned)p[YRAD]-0x13u);d2=(uint16_t)(d2-d1);p16(p,Y,d2);
                p[FLIPANG]=s[0];s[0]=(uint8_t)(s[0]+4u);
                if (w16(p,GVEL)==0) p16(p,GVEL,1);
                return S3K_OK;                                                 /* locret_3A0AE */
            }
        } else {                                                               /* loc_3A054 */
            d0=(uint8_t)(s[0]+0x20u);
            cpu_time(8,8,8,d0>=0x40u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_3A054: move.b, addi.b, cmpi.b, bhs.s */
            if (d0>=0x40u) cpu_time(16,10);                                         /* TONGARA-EXTRAS: 68000 time: loc_3A066: move.w, bra.s */
            if (d0<0x40u) cpu_time(16,10);                                          /* TONGARA-EXTRAS: 68000 time: asr, bra.s */
            if (d0>=0x40u) p16(p,YVEL,0);                                      /* loc_3A066 */
            else p16(p,YVEL,asr16(w16(p,YVEL),1));
        }
        cpu_time(20,16,16,16,20,16,16);                                             /* TONGARA-EXTRAS: 68000 time: loc_3A030: bclr, bclr, move.b, move.b, bset, move.b, rts */
        cage_a_release(o,p,bit);return S3K_OK;                                 /* loc_3A030 */
    }
    d0=(uint16_t)(w16(p,X)-w16(o,X)+d4);
    cpu_time(12,12,4,4,d0>=d5?10:12);                                               /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, cmp.w, bhs.w */
    if (d0>=d5) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_3A018: rts */
    if (d0>=d5) return S3K_OK;                                                 /* locret_3A018 */
    d0=(uint16_t)(w16(p,Y)-w16(o,Y)+0x50u);
    cpu_time(12,12,8,8,d0>=0x18u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
    if (d0<0x18u) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
    if (d0<0x18u) s[2]=0x28;
    cpu_time(12,s[2]?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_39FAE: tst.b, beq.s */
    if (s[2]) cpu_time(16,16);                                                      /* TONGARA-EXTRAS: 68000 time: subq.b, rts */
    if (s[2]) {s[2]--;return S3K_OK;}                                          /* loc_39FAE */
    d0=(uint16_t)(w16(o,Y)+0x3cu);                                             /* loc_39FBA */
    d2=w16(p,Y);d1=(uint16_t)((uint16_t)(int16_t)(int8_t)p[YRAD]+d2+4u);
    cpu_time(12,8,12,12,4,4,4,4,d0>d1?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_39FBA: move.w, addi.w, move.w, move.b, ext.w, add.w, addq.w, sub.w, bhi.s */
    if (d0>d1) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0>d1) return S3K_OK;                                                  /* sub.w d1,d0 / bhi */
    d0=(uint16_t)(d0-d1);
    cpu_time(8,d0<0xfff0u?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (d0<0xfff0u) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0<0xfff0u) return S3K_OK;                                             /* cmpi.w #-$10,d0 / blo */
    cpu_time(16,p[ROUTINE]>=6u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (p[ROUTINE]>=6u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
    if (p[ROUTINE]>=6u) return S3K_OK;
    cpu_time(12,debug_mode(m)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (debug_mode(m)) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    if (debug_mode(m)) return S3K_OK;
    cpu_time(4,4,12,20);                                                            /* TONGARA-EXTRAS: 68000 time: add.w, addq.w, move.w, jsr RideObject_SetRide */
    d2=(uint16_t)(d2+d0);d2=(uint16_t)(d2+3u);p16(p,Y,d2);
    TRY(ride(m,a0,a1,bit,h));
    cpu_time(16,16,12,16,12,w16(p,GVEL)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.b, move.b, tst.w, bne.s */
    if (!w16(p,GVEL)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_3A018: rts */
    p[FLIPTYPE]=0x80;p16(p,ANIM,1);s[0]=0;s[2]=0;
    if (w16(p,GVEL)==0) p16(p,GVEL,1);
    return S3K_OK;
}
static S3kResult cage_a(S3kMemory *m,uint32_t a0,Host *h) {                    /* loc_39F58 */
    uint8_t *o=obj(m,a0);Regs r;r.d4=w16(o,SUBTYPE);r.d5=(uint16_t)(r.d4+r.d4);r.d6=3;
    cpu_time(12,4,4,8,8,4,18);                                                      /* TONGARA-EXTRAS: 68000 time: loc_39F58: move.w, move.w, add.w, lea, lea, moveq, bsr.s sub_39F7E */
    TRY(cage_a_player(m,a0,P1,FB_RAM_UNKF7B0,&r,h));
    cpu_time(8,8,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, lea, addq.b, bsr.s sub_39F7E */
    r.d6=(r.d6&0xffffff00u)|(uint8_t)(r.d6+1u);                                /* addq.b #p2_standing_bit-p1_standing_bit,d6 */
    TRY(cage_a_player(m,a0,P2,FB_RAM_UNKF7B0+1u,&r,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,a0);
}
/* sub_3A0D6: one player of the horizontal-spinning cage. d4/d5/d6 are returned dirty when a DPLC load ran (FixBugs=0). */
static S3kResult cage_b_player(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t a2,Regs *r,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1),*s=RAM(m,a2);unsigned bit=r->d6&7u;
    uint16_t d4=(uint16_t)r->d4,d5=(uint16_t)r->d5,d0,d1;
    cpu_time(12,o[STATUS]&(1u<<bit)?10:12);                                         /* TONGARA-EXTRAS: 68000 time: sub_3A0D6: btst, bne.w */
    if (!(o[STATUS]&(1u<<bit))) {
        d0=(uint16_t)(w16(p,X)-w16(o,X)+0x80u);
        cpu_time(12,12,8,8,d0>=0x100u?10:12);                                       /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
        if (d0>=0x100u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_3A18C: rts */
        if (d0>=0x100u) return S3K_OK;
        d1=(uint16_t)(w16(p,Y)-w16(o,Y)+d4);
        cpu_time(12,12,4,4,d1>=d5?10:12);                                           /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, cmp.w, bhs.w */
        if (d1>=d5) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_3A18C: rts */
        if (d1>=d5) return S3K_OK;
        cpu_time(16,p[ROUTINE]>=6u?10:12);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
        if (p[ROUTINE]>=6u) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: locret_3A18C: rts */
        if (p[ROUTINE]>=6u) return S3K_OK;
        cpu_time(12,debug_mode(m)?10:12);                                           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
        if (debug_mode(m)) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_3A18C: rts */
        if (debug_mode(m)) return S3K_OK;
        cpu_time(12,p[OBJCTRL]&0x80u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
        if (p[OBJCTRL]&0x80u) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_3A18C: rts */
        if (p[OBJCTRL]&0x80u) return S3K_OK;
        cpu_time(8,d0<0x20u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (d0>=0x20u) cpu_time(8,d0<0xe0u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (d0>=0x20u && d0<0xe0u) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: locret_3A18C: rts */
        if (d0>=0x20u && d0<0xe0u) return S3K_OK;                              /* cmpi.w #$20,d0 / blo / cmpi.w #$E0,d0 / blo */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3A126: bsr.w sub_33C34 */
        TRY(attach(m,a0,a1,bit,h));                                            /* loc_3A126: bsr.w sub_33C34 */
        cpu_time(16,20,20,12,12,12,w16(p,X)<w16(o,X)?8:10);                         /* TONGARA-EXTRAS: 68000 time: move.b, bclr, bclr, move.b, move.w, sub.w, bcc.s */
        if (w16(p,X)<w16(o,X)) cpu_time(12);                                        /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(20,16,12,12,w16(p,Y)<w16(o,Y)?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_3A14E: move.w, neg.w, move.w, sub.w, bcc.s */
        if (w16(p,Y)<w16(o,Y)) cpu_time(16,16);                                     /* TONGARA-EXTRAS: 68000 time: move.b, neg.w */
        cpu_time(20,20,16,16,16,10);                                                /* TONGARA-EXTRAS: 68000 time: loc_3A16C: bset, bset, move.w, move.b, move.b, bra.s */
        p[ANGLE]=0xc0;p[RENDER]&=(uint8_t)~1u;p[STATUS]&=(uint8_t)~ST_FACING;s[0]=0;
        if (w16(p,X)<w16(o,X)) s[0]=0x80;                                      /* sub.w x_pos(a0),d0 / bcc */
        p16(p,GVEL,neg16(w16(p,YVEL)));                                        /* loc_3A14E */
        if (w16(p,Y)<w16(o,Y)) {p[ANGLE]=0x40;p16(p,GVEL,neg16(w16(p,GVEL)));}
        p[OBJCTRL]|=0x40;p[OBJCTRL]|=2;p16(p,ANIM,1);p[FLIPANG]=0;s[2]=0;      /* loc_3A16C */
    }
    d1=(uint16_t)(w16(p,Y)-w16(o,Y)+d4);                                       /* loc_3A18E */
    cpu_time(12,12,4,4,d1<d5?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_3A18E: move.w, sub.w, add.w, cmp.w, blo.s */
    if (d1>=d5) cpu_time(16,20,16,16,16,16,20,16);                                  /* TONGARA-EXTRAS: 68000 time: move.b, bclr, bclr, move.b, move.b, move.b, bset, rts */
    if (d1>=d5) {
        p[OBJCTRL]=0;p[STATUS]&=(uint8_t)~ST_ONOBJ;o[STATUS]&=(uint8_t)~(1u<<bit);p[FLIPANG]=1;p[FLIPSREM]=0;p[FLIPSPEED]=4;
        p[STATUS]|=ST_INAIR;return S3K_OK;
    }
    cpu_time(16,p[STATUS]&ST_ONOBJ?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_3A1C6: btst, beq.s */
    if (!(p[STATUS]&ST_ONOBJ)) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: locret_3A18C: rts */
    if (!(p[STATUS]&ST_ONOBJ)) return S3K_OK;                                  /* loc_3A1C6 */
    cpu_time(20,12,w16(p,YVEL)&0x8000u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: bclr, tst.w, bmi.s */
    if (!(w16(p,YVEL)&0x8000u)) cpu_time(20);                                       /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_3A1E0: move.b, jsr GetSineCosine */
    p[RENDER]&=(uint8_t)~2u;
    if (!(w16(p,YVEL)&0x8000u)) p[RENDER]|=2;
    int16_t sn,cs;TRY(sincos(m,s[0],&sn,&cs));                                 /* loc_3A1E0 */
    cpu_muls(0x6800,4);                                                             /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(4,12,4,4,12,8,4,12,4,8,12);                                            /* TONGARA-EXTRAS: 68000 time: swap, move.w, add.w, moveq, move.b, subi.w, sub.w, move.w, moveq, move.b, addq.b */
    cpu_divu(s[0],11,4);                                                            /* TONGARA-EXTRAS: 68000 time: divu.w */
    cpu_time(22,4,12,12);                                                           /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, jmp Perform_Player_DPLC */
    uint16_t d2=(uint16_t)(w16(o,X)+muls_swap(cs,0x6800));
    d1=(uint16_t)((unsigned)p[YRAD]-0x13u);d2=(uint16_t)(d2-d1);p16(p,X,d2);
    uint32_t q=s[0];s[0]=(uint8_t)(s[0]+4u);q/=11u;                            /* divu.w #$B,d2: quotient in the low word */
    uint8_t fr;TRY(rom8(m,FB_ROM_RAWANI_3A220+q,&fr));p[FRAME]=fr;
    return dplc(m,a1,p[FRAME],r);                                              /* jmp Perform_Player_DPLC */
}
static S3kResult cage_b(S3kMemory *m,uint32_t a0,Host *h) {                    /* loc_3A0B0 */
    uint8_t *o=obj(m,a0);Regs r;r.d4=w16(o,SUBTYPE);r.d5=(uint16_t)(r.d4+r.d4);r.d6=3;
    cpu_time(12,4,4,8,8,4,18);                                                      /* TONGARA-EXTRAS: 68000 time: loc_3A0B0: move.w, move.w, add.w, lea, lea, moveq, bsr.s sub_3A0D6 */
    TRY(cage_b_player(m,a0,P1,FB_RAM_UNKF7B0,&r,h));
    cpu_time(8,8,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, lea, addq.b, bsr.s sub_3A0D6 */
    r.d6=(r.d6&0xffffff00u)|(uint8_t)(r.d6+1u);                                /* FixBugs=0: d6 may be dirty after Perform_Player_DPLC */
    TRY(cage_b_player(m,a0,P2,FB_RAM_UNKF7B0+1u,&r,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,a0);
}
static S3kResult wire_cage(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==FB_ROM_OBJ_FBZWIRECAGE) {
        uint8_t d0=o[SUBTYPE];
        cpu_time(12,d0&0x80u?8:10,8,12,12,20);                                      /* TONGARA-EXTRAS: 68000 time: move.b, bpl.s, andi.w, lsl.w, move.w, move.l */
        if (d0&0x80u) cpu_time(10);                                                 /* TONGARA-EXTRAS: 68000 time: bra.w loc_3A0B0 */
        if (d0&0x80u) {                                                        /* bmi: loc_3A0B0 variant */
            p16(o,SUBTYPE,(uint16_t)(((unsigned)d0&0x7fu)<<3));p32(o,0,FB_ROM_LOC_3A0B0);return cage_b(m,a0,h);
        }
        p16(o,SUBTYPE,(uint16_t)(((unsigned)d0&0x7fu)<<3));p32(o,0,FB_ROM_LOC_39F58);   /* loc_39F48 */
        return cage_a(m,a0,h);
    }
    return code==FB_ROM_LOC_39F58?cage_a(m,a0,h):cage_b(m,a0,h);
}

/* ---- Obj_FBZWireCageStationary (77902): rolling cage with a half-pipe path --------------------------------------- */
/* Player state at (a2) = $30(a0) / $38(a0): long position accumulator, byte direction at 4, word y offset at 6. */
static S3kResult cage_s_player(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t a2,Regs *r,Host *h) {   /* sub_3A270 */
    uint8_t *o=obj(m,a0),*p=obj(m,a1),*s=RAM(m,a2);unsigned bit=r->d6&7u;
    uint16_t d0,d1,d2=0,d3=0;
    cpu_time(12,o[STATUS]&(1u<<bit)?10:12);                                         /* TONGARA-EXTRAS: 68000 time: sub_3A270: btst, bne.w */
    if (!(o[STATUS]&(1u<<bit))) {
        cpu_time(16,p[STATUS]&ST_INAIR?10:12);                                      /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
        if (p[STATUS]&ST_INAIR) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_3A312: rts */
        if (p[STATUS]&ST_INAIR) return S3K_OK;
        d0=(uint16_t)(w16(p,X)-w16(o,X));
        cpu_time(12,12,12,w16(p,XVEL)&0x8000u?10:8);                                /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, tst.w, bmi.s */
        if (!(w16(p,XVEL)&0x8000u)) {
            cpu_time(8,s16(d0)>-0xb0?10:12);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.w */
            if (s16(d0)>-0xb0) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: locret_3A312: rts */
            if (s16(d0)>-0xb0) return S3K_OK;                                  /* cmpi.w #-$B0,d0 / bgt */
            cpu_time(8,s16(d0)<-0xc0?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
            if (s16(d0)<-0xc0) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: locret_3A312: rts */
            if (s16(d0)<-0xc0) return S3K_OK;                                  /* cmpi.w #-$C0,d0 / blt */
            cpu_time(4,10);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, bra.s */
            d2=0;
        } else {                                                               /* loc_3A2A2 */
            cpu_time(8,s16(d0)<0xb0?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_3A2A2: cmpi.w, blt.s */
            if (s16(d0)<0xb0) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_3A312: rts */
            if (s16(d0)<0xb0) return S3K_OK;
            cpu_time(8,s16(d0)>0xc0?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.s */
            if (s16(d0)>0xc0) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_3A312: rts */
            if (s16(d0)>0xc0) return S3K_OK;
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: moveq */
            d2=1;
        }
        d1=(uint16_t)(w16(p,Y)-w16(o,Y)+0x10u);                                /* loc_3A2B0 */
        cpu_time(12,12,8,8,d1>=0x20u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_3A2B0: move.w, sub.w, addi.w, cmpi.w, bhs.s */
        if (d1>=0x20u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_3A312: rts */
        if (d1>=0x20u) return S3K_OK;
        cpu_time(12,w16(p,GVEL)&0x8000u?8:10);                                      /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
        if (w16(p,GVEL)&0x8000u) cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
        d0=w16(p,GVEL);if (d0&0x8000u) d0=neg16(d0);
        cpu_time(8,d0<0x400u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_3A2CA: cmpi.w, blo.s */
        if (d0<0x400u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_3A312: rts */
        if (d0<0x400u) return S3K_OK;
        cpu_time(12,p[OBJCTRL]?10:8);                                               /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (p[OBJCTRL]) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_3A312: rts */
        if (p[OBJCTRL]) return S3K_OK;
        cpu_time(4,12,o[SUBTYPE]?8:10);                                             /* TONGARA-EXTRAS: 68000 time: moveq, tst.b, beq.s */
        if (o[SUBTYPE]) cpu_time(16,o[STATUS]&1u?10:8);                             /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (o[SUBTYPE] && !(o[STATUS]&1u)) cpu_time(4,d2?10:8);                     /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (o[SUBTYPE] && !(o[STATUS]&1u) && !d2) cpu_time(10);                     /* TONGARA-EXTRAS: 68000 time: bra.s loc_3A2F0 */
        if (o[SUBTYPE] && (o[STATUS]&1u)) cpu_time(4,d2?8:10);                      /* TONGARA-EXTRAS: 68000 time: loc_3A2EC: tst.w, beq.s */
        if (o[SUBTYPE] && (!(o[STATUS]&1u))==(d2!=0)) cpu_time(16);                 /* TONGARA-EXTRAS: 68000 time: locret_3A312: rts */
        d3=0;
        if (o[SUBTYPE]) {
            if (!(o[STATUS]&1u)) {if (d2) return S3K_OK;}                     /* bne locret_3A312 */
            else if (!d2) return S3K_OK;                                       /* loc_3A2EC */
        }
        cpu_time(20,12,12,20,20);                                                   /* TONGARA-EXTRAS: 68000 time: loc_3A2F0: move.l, move.b, move.w, bset, jsr RideObject_SetRide */
        p32(s,0,0);s[4]=(uint8_t)d2;p16(s,6,d3);                               /* loc_3A2F0 */
        p[STATUS]|=ST_INAIR;TRY(ride(m,a0,a1,bit,h));p[OBJCTRL]=0x42;
        cpu_time(16,10);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, bra.s loc_3A314 */
    }
loc_3A314:
    cpu_time(12,w16(p,GVEL)&0x8000u?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_3A314: move.w, bpl.s */
    if (w16(p,GVEL)&0x8000u) cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
    d0=w16(p,GVEL);if (d0&0x8000u) d0=neg16(d0);
    cpu_time(8,d0<0x400u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_3A31C: cmpi.w, blo.s */
    if (d0>=0x400u) cpu_time(16,p[STATUS]&ST_INAIR?10:8);                           /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (d0<0x400u || (p[STATUS]&ST_INAIR)) cpu_time(16,20,20,20,20,16,16,20,16,16,16,16,16);/* TONGARA-EXTRAS: 68000 time: loc_3A36E: asr, bset, bclr, move.b, move.b, move.w, move.b, bclr, bclr, move.b, move.b, move.b, rts */
    if (d0<0x400u || (p[STATUS]&ST_INAIR)) {                                   /* loc_3A36E */
        p16(p,XVEL,asr16(w16(p,XVEL),1));p[STATUS]|=ST_INAIR;p[STATUS]&=(uint8_t)~ST_ROLL;p[YRAD]=p[DEFYR];p[XRAD]=p[DEFXR];
        p16(p,ANIM,1);p[OBJCTRL]=0;p[STATUS]&=(uint8_t)~ST_ONOBJ;o[STATUS]&=(uint8_t)~(1u<<bit);
        p[FLIPANG]=0xc0;p[FLIPSREM]=0;p[FLIPSPEED]=4;return S3K_OK;
    }
    cpu_time(12,l32(s,0)?10:12);                                                    /* TONGARA-EXTRAS: 68000 time: tst.l, bne.w */
    if (l32(s,0)) goto loc_3A480;
    d0=(uint16_t)(w16(p,X)-w16(o,X)+0xc0u);
    cpu_time(12,12,8,d0&0x8000u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, bmi.s */
    if (!(d0&0x8000u)) cpu_time(8,d0<0x180u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (d0&0x8000u || d0>=0x180u) cpu_time(20,20,20,16,16,20,16,16);                /* TONGARA-EXTRAS: 68000 time: loc_3A344: bclr, move.b, move.b, move.w, move.b, bclr, bclr, rts */
    if (d0&0x8000u || d0>=0x180u) {                                            /* loc_3A344 */
        p[STATUS]&=(uint8_t)~ST_ROLL;p[YRAD]=p[DEFYR];p[XRAD]=p[DEFXR];p16(p,ANIM,1);p[OBJCTRL]=0;
        p[STATUS]&=(uint8_t)~ST_ONOBJ;o[STATUS]&=(uint8_t)~(1u<<bit);return S3K_OK;
    }
    /* loc_3A3B4 */
    cpu_time(16,p[STATUS]&ST_ONOBJ?12:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_3A3B4: btst, beq.w */
    if (!(p[STATUS]&ST_ONOBJ)) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: locret_3A312: rts */
    if (!(p[STATUS]&ST_ONOBJ)) return S3K_OK;
    cpu_time(12,o[SUBTYPE]?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[SUBTYPE]) cpu_time(12,s[4]?10:8);                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (o[SUBTYPE] && !s[4]) cpu_time(8,d0<0xc0u?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (o[SUBTYPE] && !s[4] && d0>=0xc0u) cpu_time(12,w16(p,GVEL)&0x8000u?10:8);    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
    if (o[SUBTYPE] && !s[4] && d0>=0xc0u && !(w16(p,GVEL)&0x8000u)) cpu_time(8,8,16,20,20,10);/* TONGARA-EXTRAS: 68000 time: subi.w, move.w, move.w, bset, bset, bra.w loc_3A480 */
    if (o[SUBTYPE] && s[4]) cpu_time(8,d0>=0xc0u?10:8);                             /* TONGARA-EXTRAS: 68000 time: loc_3A3F2: cmpi.w, bhs.s */
    if (o[SUBTYPE] && s[4] && d0<0xc0u) cpu_time(12,w16(p,GVEL)&0x8000u?8:10);      /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (o[SUBTYPE] && s[4] && d0<0xc0u && (w16(p,GVEL)&0x8000u)) cpu_time(8,12,8,16,12,4,12,20,20,10);/* TONGARA-EXTRAS: 68000 time: subi.w, add.w, move.w, move.w, move.w, neg.w, move.w, bclr, bclr, bra.s loc_3A480 */
    if (o[SUBTYPE]) {
        if (!s[4]) {
            if (d0>=0xc0u && !(w16(p,GVEL)&0x8000u)) {
                d0=(uint16_t)(d0-0xc0u);p16(s,0,d0);p16(s,2,0);p[RENDER]|=1;p[RENDER]|=2;goto loc_3A480;
            }
        } else if (d0<0xc0u && (w16(p,GVEL)&0x8000u)) {                        /* loc_3A3F2 */
            d0=(uint16_t)(d0-0xc0u);d0=(uint16_t)(d0+w16(o,0x42));p16(s,0,d0);p16(s,2,0);
            p16(s,6,neg16(w16(o,0x40)));p[RENDER]&=(uint8_t)~1u;p[RENDER]&=(uint8_t)~2u;goto loc_3A480;
        }
    }
    {                                                                          /* loc_3A426 */
        cpu_time(16,8,14,22,4,12,12,4,4,12,8,4,12,4,12,12,12,20);                   /* TONGARA-EXTRAS: 68000 time: loc_3A426: lsr.w, andi.w, move.b, move.b, ext.w, move.w, add.w, add.w, moveq, move.b, subi.w, sub.w, move.w, moveq, move.b, move.b, move.l, jsr Perform_Player_DPLC */
        unsigned idx=(unsigned)((d0>>5)&0xfu);uint8_t b,fr;
        TRY(rom8(m,FB_ROM_BYTE_3A468+idx,&b));TRY(rom8(m,FB_ROM_RAWANI_3A474+idx,&fr));p[FRAME]=fr;
        d2=(uint16_t)(w16(o,Y)+w16(s,6)+(uint16_t)(int16_t)(int8_t)b);
        d1=(uint16_t)((unsigned)p[YRAD]-0x13u);d2=(uint16_t)(d2-d1);p16(p,Y,d2);
        p[ANIM]=0;TRY(dplc(m,a1,p[FRAME],r));
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
        return S3K_OK;
    }
loc_3A480:
    {
        uint32_t acc=l32(s,0)+(uint32_t)((int32_t)s16(w16(p,GVEL))<<8);p32(s,0,acc);
        cpu_time(12,4,24,20,acc&0x80000000u?8:10);                                  /* TONGARA-EXTRAS: 68000 time: loc_3A480: move.w, ext.l, lsl.l, add.l, bpl.s */
        if (acc&0x80000000u) cpu_time(20,16,12,4,12,20,20,10);                      /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.w, neg.w, move.w, bset, bclr, bra.w loc_3A314 */
        if (acc&0x80000000u) {                                                 /* bpl fails */
            p32(s,0,0);s[4]=0;p16(s,6,neg16(w16(o,0x40)));p[RENDER]|=1;p[RENDER]&=(uint8_t)~2u;goto loc_3A314;
        }
        d0=w16(s,0);                                                           /* loc_3A4B2 */
        cpu_time(8,12,d0>=w16(o,0x42)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_3A4B2: move.w, cmp.w, blo.s */
        if (d0>=w16(o,0x42)) cpu_time(20,16,20,20,20,10);                           /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.w, bclr, bclr, bra.w loc_3A314 */
        if (d0>=w16(o,0x42)) {
            p32(s,0,0);s[4]=1;p16(s,6,w16(o,0x40));p[RENDER]&=(uint8_t)~1u;p[RENDER]&=(uint8_t)~2u;goto loc_3A314;
        }
        cpu_time(12,8,8,20);                                                        /* TONGARA-EXTRAS: 68000 time: loc_3A4DC: move.w, move.w, lsr.w, jsr GetSineCosine */
        uint16_t oldx=w16(p,X);int16_t sn,cs;                                  /* loc_3A4DC */
        TRY(sincos(m,(uint8_t)(w16(s,0)>>1),&sn,&cs));
        cpu_muls(0x6800,4);                                                         /* TONGARA-EXTRAS: 68000 time: muls.w */
        cpu_time(4,12,12,4,22,12,12,8,10,12,12,12,4,22,12,4,8,8,8,12,w16(p,GVEL)&0x8000u?8:10);/* TONGARA-EXTRAS: 68000 time: swap, add.w, move.w, sub.w, asl.w, move.w, move.w, move.w, lsr.w, add.w, add.w, move.w, sub.w, asl.w, move.w, moveq, move.w, lsr.w, andi.w, tst.w, bpl.s */
        if (w16(p,GVEL)&0x8000u) cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: neg.b */
        d0=(uint16_t)(muls_swap(sn,0x6800)+w16(o,X));p16(p,X,d0);d0=(uint16_t)(d0-oldx);p16(p,XVEL,(uint16_t)(d0<<8));
        uint16_t oldy=w16(p,Y);
        d0=(uint16_t)((w16(s,0)>>2)+w16(s,6));d0=(uint16_t)(d0+w16(o,Y));p16(p,Y,d0);d0=(uint16_t)(d0-oldy);p16(p,YVEL,(uint16_t)(d0<<8));
        d0=(uint16_t)((w16(s,0)>>1)&0xffu);
        if (w16(p,GVEL)&0x8000u) d0=(uint16_t)((d0&0xff00u)|(uint8_t)(0u-d0));  /* neg.b d0 */
        cpu_divu(d0,11,4);                                                          /* TONGARA-EXTRAS: 68000 time: loc_3A52E: divu.w */
        cpu_time(22,4,12,12,12);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, move.b, jmp Perform_Player_DPLC */
        uint8_t fr;TRY(rom8(m,FB_ROM_RAWANI_3A548+(d0/11u),&fr));p[FRAME]=fr;   /* loc_3A52E */
        p[ANIM]=0;return dplc(m,a1,p[FRAME],r);
    }
}
static S3kResult cage_stationary(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==FB_ROM_OBJ_FBZWIRECAGESTATIONARY) cpu_time(4,12,22,12,10,12,20);      /* TONGARA-EXTRAS: 68000 time: moveq, move.b, lsl.w, move.w, lsl.w, move.w, move.l */
    if (code==FB_ROM_OBJ_FBZWIRECAGESTATIONARY) {
        uint16_t d0=(uint16_t)((unsigned)o[SUBTYPE]<<8);p16(o,0x40,d0);d0=(uint16_t)(d0<<2);p16(o,0x42,d0);p32(o,0,FB_ROM_LOC_3A252);
    }
    cpu_time(8,8,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_3A252: lea, lea, moveq, bsr.s sub_3A270 */
    Regs r;r.d4=r.d5=0;r.d6=3;                                                 /* loc_3A252 */
    TRY(cage_s_player(m,a0,P1,a0+0x30u,&r,h));
    cpu_time(8,8,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, lea, addq.b, bsr.s sub_3A270 */
    r.d6=(r.d6&0xffffff00u)|(uint8_t)(r.d6+1u);
    TRY(cage_s_player(m,a0,P2,a0+0x38u,&r,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,a0);
}

/* ---- Obj_FBZFloatingPlatform (78190) -------------------------------------------------------------------------------- */
/* The movement routine address lives in $40(a0) and is called with jsr (a1): loc_3A620 .. loc_3A6D0. */
static S3kResult floating_move(S3kMemory *m,uint32_t a0,uint32_t routine);
static S3kResult floating_sine(S3kMemory *m,uint32_t a0) {                     /* loc_3A620 */
    uint8_t *o=obj(m,a0);uint8_t d0=o[FLIPANG];o[FLIPANG]=(uint8_t)(d0+1u);
    cpu_time(12,16,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_3A620: move.b, addq.b, jsr GetSineCosine */
    int16_t sn,cs;TRY(sincos(m,d0,&sn,&cs));
    cpu_time(16,12,12,16);                                                          /* TONGARA-EXTRAS: 68000 time: asr.w, add.w, move.w, rts */
    p16(o,Y,(uint16_t)(asr16((uint16_t)sn,5)+w16(o,0x46)));return S3K_OK;
}
static S3kResult floating_oscillate(uint8_t *o,uint16_t d0) {     /* loc_3A650 */
    cpu_time(16,o[STATUS]&1u?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_3A650: btst, beq.s */
    if (o[STATUS]&1u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,12,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_3A65A: add.w, move.w, rts */
    if (o[STATUS]&1u) d0=neg16(d0);
    p16(o,Y,(uint16_t)(d0+w16(o,0x46)));return S3K_OK;
}
static S3kResult floating_move(S3kMemory *m,uint32_t a0,uint32_t routine) {
    uint8_t *o=obj(m,a0);uint16_t d0;
    switch (routine) {
    case FB_ROM_LOC_3A620:return floating_sine(m,a0);
    case FB_ROM_LOC_3A63A:                                                     /* Oscillating_table+$0A */
        cpu_time(4,12,8,10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_3A63A: moveq, move.b, subi.w, bra.s */
        d0=(uint16_t)((unsigned)*RAM(m,FB_RAM_OSCILLATING_TABLE+0x0au)-0x20u);return floating_oscillate(o,d0);
    case FB_ROM_LOC_3A646:                                                     /* Oscillating_table+$1E */
        cpu_time(4,12,8);                                                           /* TONGARA-EXTRAS: 68000 time: loc_3A646: moveq, move.b, subi.w */
        d0=(uint16_t)((unsigned)*RAM(m,FB_RAM_OSCILLATING_TABLE+0x1eu)-0x40u);return floating_oscillate(o,d0);
    case FB_ROM_LOC_3A664: {                                                   /* circular path */
        uint8_t a=*RAM(m,FB_RAM_LEVEL_FRAME_COUNTER+1u);
        cpu_time(12,16,o[STATUS]&1u?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_3A664: move.b, btst, beq.s */
        if (o[STATUS]&1u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.b */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_3A672: add.b, jsr GetSineCosine */
        if (o[STATUS]&1u) a=(uint8_t)(0u-a);
        a=(uint8_t)(a+o[ANGLE]);int16_t sn,cs;TRY(sincos(m,a,&sn,&cs));
        cpu_time(10,10,12,12,12,12,16);                                             /* TONGARA-EXTRAS: 68000 time: asr.w, asr.w, add.w, move.w, add.w, move.w, rts */
        p16(o,X,(uint16_t)(asr16((uint16_t)sn,2)+w16(o,0x44)));p16(o,Y,(uint16_t)(asr16((uint16_t)cs,2)+w16(o,0x46)));return S3K_OK;
    }
    case FB_ROM_LOC_3A692:                                                     /* wait for a rider */
        cpu_time(12,8,o[STATUS]&0x18u?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_3A692: move.b, andi.b, beq.s */
        if (o[STATUS]&0x18u) cpu_time(24);                                          /* TONGARA-EXTRAS: 68000 time: move.l */
        if (!(o[STATUS]&0x18u)) return floating_sine(m,a0);
        p32(o,0x40,FB_ROM_LOC_3A6A4);
        /* fall through */
    case FB_ROM_LOC_3A6A4:
        cpu_time(12,8,o[FLIPANG]&0x7fu?10:12);                                      /* TONGARA-EXTRAS: 68000 time: loc_3A6A4: move.b, andi.b, bne.w */
        if (!(o[FLIPANG]&0x7fu)) cpu_time(24,16,12,8,8,8,12);                       /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b, andi.w, lsl.w, addi.w, move.w */
        if (o[FLIPANG]&0x7fu) return floating_sine(m,a0);
        p32(o,0x40,FB_ROM_LOC_3A6D0);o[FLIPANG]=0;
        p16(o,0x36,(uint16_t)((((unsigned)o[SUBTYPE]&0xfu)<<1)+0x28u));
        /* fall through */
    case FB_ROM_LOC_3A6D0: {
        uint16_t d2=(uint16_t)(w16(o,0x36)-1u),d1;
        cpu_time(12,4,12,o[0x30]?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_3A6D0: move.w, subq.w, tst.b, bne.s */
        if (!o[0x30]) {
            d1=(uint16_t)(w16(o,0x34)+4u);p16(o,0x34,d1);p16(o,0x32,(uint16_t)(w16(o,0x32)+d1));
            cpu_time(12,4,12,16,12,(uint8_t)d2>o[0x32]?10:8);                       /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, move.w, add.w, cmp.b, bhi.s */
            if (!((uint8_t)d2>o[0x32])) cpu_time(16,10);                            /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
            if (!((uint8_t)d2>o[0x32])) o[0x30]=1;                              /* cmp.b $32(a0),d2 / bhi */
        } else {                                                               /* loc_3A6F8 */
            d1=(uint16_t)(w16(o,0x34)-4u);p16(o,0x34,d1);p16(o,0x32,(uint16_t)(w16(o,0x32)+d1));
            cpu_time(12,4,12,16,12,(uint8_t)d2>o[0x32]?8:10);                       /* TONGARA-EXTRAS: 68000 time: loc_3A6F8: move.w, subq.w, move.w, add.w, cmp.b, bls.s */
            if ((uint8_t)d2>o[0x32]) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: move.b */
            if ((uint8_t)d2>o[0x32]) o[0x30]=0;                                /* bls loc_3A712 */
        }
        d0=(uint16_t)(w16(o,0x32)>>6);                                         /* loc_3A712 */
        cpu_time(4,12,18,16,o[STATUS]&1u?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_3A712: moveq, move.w, lsr.w, btst, beq.s */
        if (o[STATUS]&1u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,12,12,w16(o,0x34)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_3A724: add.w, move.w, tst.w, bne.s */
        if (!w16(o,0x34)) cpu_time(20,24);                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_3A740: rts */
        if (o[STATUS]&1u) d0=neg16(d0);
        p16(o,Y,(uint16_t)(d0+w16(o,0x46)));
        if (w16(o,0x34)) return S3K_OK;
        p16(o,0x46,w16(o,Y));p32(o,0x40,FB_ROM_LOC_3A620);return S3K_OK;
    }
    default:return S3K_UNMAPPED;                                               /* jsr (a1) into data: not an FBZ routine */
    }
}
static S3kResult floating_platform(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==FB_ROM_OBJ_FBZFLOATINGPLATFORM) cpu_time(24,16,20,16,16,16,16,20,20,12,4,8,10,30,8,14,12,20);/* TONGARA-EXTRAS: 68000 time: move.l, move.w, ori.b, move.b, move.b, move.w, move.b, move.w, move.w, move.b, move.b, andi.w, lsr.w, move.l, andi.w, lsl.w, move.b, move.l */
    if (code==FB_ROM_OBJ_FBZFLOATINGPLATFORM) {
        p32(o,MAP,FB_ROM_MAP_FBZFLOATINGPLATFORM);p16(o,ART,ARTTILE(ART_FBZMISC+0xau,1,0));o[RENDER]|=4;o[WIDTH]=0x20;o[HEIGHT]=0x18;
        p16(o,PRIORITY,0x280);o[COLLISION]=0x8c;p16(o,0x44,w16(o,X));p16(o,0x46,w16(o,Y));
        uint16_t d0=o[SUBTYPE],d1=d0;d0=(uint16_t)((d0&0x70u)>>2);
        uint32_t fn;TRY(rom32(m,FB_ROM_OFF_3A56C+d0,&fn));p32(o,0x40,fn);       /* off_3A56C(pc,d0.w) */
        d1=(uint16_t)((d1&0xfu)<<4);o[ANGLE]=(uint8_t)d1;p32(o,0,FB_ROM_LOC_3A5DA);
    }
    uint16_t oldx=w16(o,X);                                                    /* loc_3A5DA */
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_3A5DA: move.w, movea.l, jsr */
    TRY(floating_move(m,a0,l32(o,0x40)));
    cpu_time(8,8,8,8,20);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, jsr SolidObjectFull_Offset */
    TRY(solid_full_offset(m,a0,0x2b,0xc,0xfff3,oldx,h));
    o[ANIM_TIMER]--;
    cpu_time(16,o[ANIM_TIMER]&0x80u?8:10);                                          /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if (o[ANIM_TIMER]&0x80u) cpu_time(16,16,16,(uint8_t)(o[FRAME]+1u)>=3u?8:10);    /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, blo.s */
    if ((o[ANIM_TIMER]&0x80u) && (uint8_t)(o[FRAME]+1u)>=3u) cpu_time(16);          /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: loc_3A616: move.w, jmp loc_1B666 */
    if (o[ANIM_TIMER]&0x80u) {
        o[ANIM_TIMER]=1;o[FRAME]++;if (o[FRAME]>=3u) o[FRAME]=0;
    }
    return touch_range(m,a0,w16(o,0x44));                                      /* loc_3A616: jmp loc_1B666 */
}

/* ---- Obj_FBZChainLink (78348): hanging chain (loc_3A84C) and the grab bar (loc_3AA5A) ------------------------------- */
/* Jump-off shared by both: sets velocities from the d-pad. d0 = control word, returns the d0 left behind. */
static void chain_jump_off(S3kMemory *m,uint8_t *p,uint8_t *s,uint16_t *d0) {
    (void)m;
    p[OBJCTRL]=0;s[0]=0;s[2]=0x12;*d0=(uint16_t)(*d0&0x0f00u);
    cpu_time(16,12,16,8,*d0?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, move.b, andi.w, beq.w */
    if (*d0) cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(10,*d0&0x400u?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (*d0&0x400u) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(10,*d0&0x800u?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (*d0&0x800u) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    if (*d0) s[2]=0x3c;
    if (*d0&0x400u) p16(p,XVEL,0xfe00);                                        /* loc_3A8F8 */
    if (*d0&0x800u) p16(p,XVEL,0x200);
    p16(p,YVEL,0xfc80);p[STATUS]|=ST_INAIR;p[JUMPING]=1;p[YRAD]=0xe;p[XRAD]=7;p[ANIM]=2;p[STATUS]|=ST_ROLL;
    p[STATUS]&=(uint8_t)~ST_ROLLJUMP;
}
static void chain_drop(uint8_t *p,uint8_t *s) {                                /* loc_3A954 / loc_3AB24 */
    cpu_time(16,12,16,20,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_3A954: clr.b, clr.b, move.b, bclr, move.w, rts */
    p[OBJCTRL]=0;s[0]=0;s[2]=0x3c;p[STATUS]&=(uint8_t)~ST_ONOBJ;p16(p,INTERACT,0);
}
/* sub_3A8B8: the vertical chain (player pointer a1, state a2 inside a0, d0 = held/pressed buttons) */
static S3kResult chain_a_player(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t a2,uint16_t d0,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1),*s=RAM(m,a2);uint16_t d1;
    cpu_time(8,s[0]?12:10);                                                         /* TONGARA-EXTRAS: 68000 time: sub_3A8B8: tst.b, beq.w */
    if (s[0]) {
        cpu_time(12,p[RENDER]&0x80u?12:10);                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
        if (p[RENDER]&0x80u) cpu_time(12,debug_mode(m)?10:12);                      /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
        if ((p[RENDER]&0x80u) && !debug_mode(m)) cpu_time(16,p[ROUTINE]>=4u?10:8);  /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if (!(p[RENDER]&0x80u) || debug_mode(m) || p[ROUTINE]>=4u) {chain_drop(p,s);return S3K_OK;}   /* loc_3A954 */
        cpu_time(8,d0&0x70u?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: andi.b, beq.w */
        if (!(d0&0x70u)) {                                                     /* loc_3A96E */
            cpu_time(10,d0&0x400u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_3A96E: btst, beq.s */
            if (d0&0x400u) cpu_time(20);                                            /* TONGARA-EXTRAS: 68000 time: bset */
            cpu_time(10,d0&0x800u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_3A97A: btst, beq.s */
            if (d0&0x800u) cpu_time(20);                                            /* TONGARA-EXTRAS: 68000 time: bclr */
            cpu_time(12,8,20,16,20,20,16);                                          /* TONGARA-EXTRAS: 68000 time: loc_3A986: move.b, andi.b, andi.b, or.b, move.w, addi.w, rts */
            if (d0&0x400u) p[STATUS]|=1;
            if (d0&0x800u) p[STATUS]&=(uint8_t)~ST_FACING;
            p[RENDER]=(uint8_t)((p[RENDER]&0xfeu)|(p[STATUS]&1u));
            p16(p,Y,(uint16_t)(w16(o,Y)+0x9cu));return S3K_OK;
        }
        chain_jump_off(m,p,s,&d0);
        cpu_time(16,20,16,16,16,16,20,20,16,20,16,16);                              /* TONGARA-EXTRAS: 68000 time: loc_3A910: move.w, bset, move.b, move.b, move.b, move.b, bset, bclr, move.b, bclr, move.w, rts */
        p[FLIPANG]=0;p[STATUS]&=(uint8_t)~ST_ONOBJ;p16(p,INTERACT,0);return S3K_OK;
    }
    cpu_time(12,s[2]?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_3A9A6: tst.b, beq.s */
    if (s[2]) cpu_time(16,s[2]!=1u?10:12);                                          /* TONGARA-EXTRAS: 68000 time: subq.b, bne.w */
    if (s[2]>1u) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: locret_3AA58: rts */
    if (s[2]) {s[2]--;if (s[2]) return S3K_OK;}                                /* loc_3A9A6 */
    d0=(uint16_t)(w16(p,X)-w16(o,X)+0x10u);                                    /* loc_3A9B4 */
    cpu_time(12,12,8,8,d0>=0x20u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: loc_3A9B4: move.w, sub.w, addi.w, cmpi.w, bhs.w */
    if (d0>=0x20u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_3AA58: rts */
    if (d0>=0x20u) return S3K_OK;
    d1=(uint16_t)(w16(p,Y)-w16(o,Y)-0x90u);
    cpu_time(12,12,8,8,d1>=0x18u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, subi.w, cmpi.w, bhs.w */
    if (d1>=0x18u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_3AA58: rts */
    if (d1>=0x18u) return S3K_OK;
    cpu_time(12,p[OBJCTRL]&0x80u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if (p[OBJCTRL]&0x80u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_3AA58: rts */
    if (p[OBJCTRL]&0x80u) return S3K_OK;
    cpu_time(16,p[ROUTINE]>=4u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (p[ROUTINE]>=4u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_3AA58: rts */
    if (p[ROUTINE]>=4u) return S3K_OK;
    cpu_time(12,debug_mode(m)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (debug_mode(m)) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_3AA58: rts */
    if (debug_mode(m)) return S3K_OK;
    cpu_time(16,p[STATUS]&ST_ONOBJ?8:10);                                           /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (p[STATUS]&ST_ONOBJ) {
        uint32_t a3=ref(w16(p,INTERACT)),v;TRY(mem32(m,a3,&v));
        cpu_time(12,20,v==FB_ROM_LOC_3AA5A?8:10);                                   /* TONGARA-EXTRAS: 68000 time: movea.w, cmpi.l, bne.s */
        if (v==FB_ROM_LOC_3AA5A) {                                             /* cmpi.l #loc_3AA5A,(a3) */
            a3=(uint32_t)(a3+(uint32_t)(int32_t)s16((uint16_t)(a2-a0)));
            cpu_time(4,4,8);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, adda.w */
            if ((a3&0xffffffu)>=0xff0000u) {
                uint8_t *q=RAM(m,a3);
                cpu_time(12,q[4]?10:8);                                             /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
                if (q[4]) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_3AA58: rts */
                else cpu_time(12,16);                                               /* TONGARA-EXTRAS: 68000 time: clr.b, move.b */
                if (q[4]) return S3K_OK;
                q[0]=0;q[2]=0x3c;
            } else {uint8_t b;TRY(rom8(m,a3&0xffffffu,&b));if (b) return S3K_OK;}   /* tst.b 4(a3) from the cartridge */
        }
    }
    cpu_time(12,20,16,16,16,20,20,20,16,16,12,4,20);                                /* TONGARA-EXTRAS: 68000 time: loc_3AA18: move.w, bset, clr.w, clr.w, clr.w, move.w, move.w, addi.w, move.b, move.b, move.b, moveq, jsr Play_SFX */
    p16(p,INTERACT,(uint16_t)a0);p[STATUS]|=ST_ONOBJ;p16(p,XVEL,0);p16(p,YVEL,0);p16(p,GVEL,0);      /* loc_3AA18 */
    p16(p,X,w16(o,X));p16(p,Y,(uint16_t)(w16(o,Y)+0x9cu));p[ANIM]=0x14;p[OBJCTRL]=1;s[0]=1;
    TRY(sfx(m,h,SFX_GRAB));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_3AA58: rts */
    return S3K_OK;
}
/* sub_3AC48: bit 6 of the subtype makes the chain end where the rider reaches the end of the bar */
static void chain_b_end(S3kMemory *m,uint32_t a0,uint8_t *p,uint8_t *s) {
    (void)m;uint8_t *o=obj(m,a0);
    cpu_time(16,o[SUBTYPE]&0x40u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: sub_3AC48: btst, beq.s */
    if (!(o[SUBTYPE]&0x40u)) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_3AC84: rts */
    if (!(o[SUBTYPE]&0x40u)) return;
    uint16_t d2=(uint16_t)(w16(o,0x3e)-0x10u),d1=(uint16_t)(w16(p,X)-w16(o,X)+d2);
    cpu_time(12,8,16,o[STATUS]&1u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, btst, beq.s */
    if (o[STATUS]&1u) cpu_time(12,12,4,d1?10:8);                                    /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, bne.s */
    else cpu_time(12,12,4,4,4,d1!=(uint16_t)(d2+d2)?10:8);                          /* TONGARA-EXTRAS: 68000 time: loc_3AC70: move.w, sub.w, add.w, add.w, cmp.w, bne.s */
    if ((o[STATUS]&1u)?d1!=0:d1!=(uint16_t)(d2+d2)) cpu_time(16);                   /* TONGARA-EXTRAS: 68000 time: locret_3AC84: rts */
    if ((o[STATUS]&1u)?d1==0:d1==(uint16_t)(d2+d2)) cpu_time(10);                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_3AB24 */
    if (o[STATUS]&1u) {if (d1) return;}
    else {d2=(uint16_t)(d2+d2);if (d1!=d2) return;}
    chain_drop(p,s);                                                           /* bra.w loc_3AB24 (its rts returns to the bsr) */
}
/* sub_3AA7E: the swinging bar (state at (a2), d0 = controls) */
static S3kResult chain_b_player(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t a2,uint16_t d0,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1),*s=RAM(m,a2);uint16_t d1,d2;
    cpu_time(8,s[0]?12:10);                                                         /* TONGARA-EXTRAS: 68000 time: sub_3AA7E: tst.b, beq.w */
    if (s[0]) {
        cpu_time(12,p[RENDER]&0x80u?12:10);                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
        if (p[RENDER]&0x80u) cpu_time(12,debug_mode(m)?10:12);                      /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
        if ((p[RENDER]&0x80u) && !debug_mode(m)) cpu_time(16,p[ROUTINE]>=4u?10:12); /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
        if (!(p[RENDER]&0x80u) || debug_mode(m) || p[ROUTINE]>=4u) {chain_drop(p,s);return S3K_OK;}   /* loc_3AB24 */
        cpu_time(8,d0&0x70u?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: andi.b, beq.w */
        d0=(uint16_t)((d0&0xff00u)|(d0&0x70u));                                /* andi.b #button_A|B|C mask,d0 */
        if (d0&0x70u) {
            chain_jump_off(m,p,s,&d0);p[FRAME]=0x96;p[FLIPANG]=0;p[STATUS]&=(uint8_t)~ST_ONOBJ;p16(p,INTERACT,0);
            cpu_time(16,20,16,16,16,16,16,20,20,16,20,16,10);                       /* TONGARA-EXTRAS: 68000 time: loc_3AAD8: move.w, bset, move.b, move.b, move.b, move.b, move.b, bset, bclr, move.b, bclr, move.w, bra.w loc_3AC26 */
            goto loc_3AC26;
        }
        cpu_time(12,s[4]?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_3AB3E: tst.b, bne.s */
        if (s[4]) goto loc_3ABBE;                                              /* loc_3AB3E */
loc_3AB44:
        d2=(uint16_t)(w16(o,0x3e)-0x10u);
        cpu_time(12,8,10,d0&0x400u?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_3AB44: move.w, subi.w, btst, beq.s */
        if (d0&0x400u) cpu_time(20,12,12,4,(uint16_t)(w16(p,X)-w16(o,X)+d2)?8:10);  /* TONGARA-EXTRAS: 68000 time: bset, move.w, sub.w, add.w, beq.s */
        if ((d0&0x400u) && (uint16_t)(w16(p,X)-w16(o,X)+d2)) cpu_time(16,16);       /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
        if (d0&0x400u) {
            p[STATUS]|=ST_FACING;d1=(uint16_t)(w16(p,X)-w16(o,X)+d2);
            if (d1) {s[4]=4;s[2]=1;}
        }
        cpu_time(10,d0&0x800u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_3AB70: btst, beq.s */
        if (d0&0x800u) cpu_time(20,12,12,4,4,4,(uint16_t)(w16(p,X)-w16(o,X)+d2)==(uint16_t)(d2+d2)?10:12);/* TONGARA-EXTRAS: 68000 time: bclr, move.w, sub.w, add.w, add.w, cmp.w, beq.w */
        if ((d0&0x800u) && (uint16_t)(w16(p,X)-w16(o,X)+d2)!=(uint16_t)(d2+d2)) cpu_time(16,16);/* TONGARA-EXTRAS: 68000 time: move.b, move.b */
        if (d0&0x800u) {                                                       /* loc_3AB70 */
            p[STATUS]&=(uint8_t)~ST_FACING;d1=(uint16_t)(w16(p,X)-w16(o,X)+d2);d2=(uint16_t)(d2+d2);
            if (d1!=d2) {s[4]=4;s[2]=0;}
        }
        cpu_time(12,8,20,16,20,20,12,s[4]?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_3AB9A: move.b, andi.b, andi.b, or.b, move.w, addi.w, tst.b, beq.s */
        p[RENDER]=(uint8_t)((p[RENDER]&0xfcu)|(p[STATUS]&1u));                 /* loc_3AB9A */
        p16(p,Y,(uint16_t)(w16(o,Y)+0x12u));
        if (!s[4]) goto loc_3AC26;
loc_3ABBE:
        s[6]--;
        cpu_time(16,s[6]&0x80u?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_3ABBE: subq.b, bpl.s */
        if (!(s[6]&0x80u)) goto loc_3AC26;
        s[6]=7;p[ANIM]=0;d1=s[4];
        cpu_time(16,16,4,12,8,d1!=2u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.b, moveq, move.b, cmpi.b, bne.s */
        if (d1==2u) cpu_time(4,20);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if (d1==2u) {TRY(sfx(m,h,SFX_GRAB));d0=0x4a;}                          /* moveq #sfx_Grab,d0 */
        d1=(uint16_t)(d1-1u);
        cpu_time(4,d1?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: loc_3ABE4: subq.w, bne.s */
        if (!d1) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b */
        if (!d1) p[ANIM]=0x14;                                                 /* loc_3ABE4 */
        d1=(uint16_t)((d1&0xff00u)|(uint8_t)(d1+s[8]));                        /* loc_3ABEE: add.b 8(a2),d1 */
        {
            uint8_t fr,dx;TRY(rom8(m,FB_ROM_RAWANI_3AC38+d1,&fr));p[FRAME]=fr;
            TRY(rom8(m,FB_ROM_BYTE_3AC40+d1,&dx));d1=(uint16_t)(int16_t)(int8_t)dx;
        }
        cpu_time(12,22,14,4,12,s[2]?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_3ABEE: add.b, move.b, move.b, ext.w, tst.b, beq.s */
        if (s[2]) cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: neg.w */
        if (s[2]) d1=neg16(d1);
        p16(p,X,(uint16_t)(w16(p,X)+d1));                                      /* loc_3AC06 */
        s[4]--;
        cpu_time(16,16,s[4]?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_3AC06: add.w, subq.b, bne.s */
        if (s[4]) goto loc_3AC26;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.s sub_3AC48 */
        chain_b_end(m,a0,p,s);
        s[6]=0;s[8]^=4;
        d0=(uint16_t)(d0&0x0c00u);
        cpu_time(16,20,8,d0?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, bchg, andi.w, bne.w */
        if (d0) goto loc_3AB44;
loc_3AC26:
        cpu_time(4,12,12,20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_3AC26: moveq, move.b, move.l, jsr Perform_Player_DPLC */
        TRY(s3k_perform_player_dplc(m,a1,p[FRAME]));
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
        return S3K_OK;
    }
    /* loc_3AC86 */
    cpu_time(12,s[2]?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_3AC86: tst.b, beq.s */
    if (s[2]) cpu_time(16,s[2]!=1u?10:12);                                          /* TONGARA-EXTRAS: 68000 time: subq.b, bne.w */
    if (s[2]>1u) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: locret_3AD88: rts */
    if (s[2]) {s[2]--;if (s[2]) return S3K_OK;}
    d2=w16(o,0x3e);d0=(uint16_t)(w16(p,X)-w16(o,X)+d2);d2=(uint16_t)(d2+d2);
    cpu_time(12,12,12,4,4,4,d0>=d2?10:12);                                          /* TONGARA-EXTRAS: 68000 time: loc_3AC94: move.w, move.w, sub.w, add.w, add.w, cmp.w, bhs.w */
    if (d0>=d2) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_3AD88: rts */
    if (d0>=d2) return S3K_OK;
    d1=(uint16_t)(w16(p,Y)-w16(o,Y));
    cpu_time(12,12,8,d1>=0x18u?10:12);                                              /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmpi.w, bhs.w */
    if (d1>=0x18u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_3AD88: rts */
    if (d1>=0x18u) return S3K_OK;
    cpu_time(12,p[OBJCTRL]&0x80u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.w */
    if (p[OBJCTRL]&0x80u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_3AD88: rts */
    if (p[OBJCTRL]&0x80u) return S3K_OK;
    cpu_time(16,p[ROUTINE]>=4u?10:12);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    if (p[ROUTINE]>=4u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_3AD88: rts */
    if (p[ROUTINE]>=4u) return S3K_OK;
    cpu_time(12,debug_mode(m)?10:12);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (debug_mode(m)) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_3AD88: rts */
    if (debug_mode(m)) return S3K_OK;
    cpu_time(16,p[STATUS]&ST_ONOBJ?8:10);                                           /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (p[STATUS]&ST_ONOBJ) {
        uint32_t v;TRY(mem32(m,ref(w16(p,INTERACT)),&v));
        cpu_time(12,20,v==FB_ROM_LOC_3A84C?10:12);                                  /* TONGARA-EXTRAS: 68000 time: movea.w, cmpi.l, beq.w */
        if (v==FB_ROM_LOC_3A84C) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_3AD88: rts */
        if (v==FB_ROM_LOC_3A84C) return S3K_OK;
    }
    d0=(uint16_t)(d0&0xffe0u);                                                 /* loc_3ACEA */
    cpu_time(8,16,o[SUBTYPE]&0x40u?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_3ACEA: andi.w, btst, beq.s */
    if (o[SUBTYPE]&0x40u) cpu_time(16,o[STATUS]&1u?8:10);                           /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if ((o[SUBTYPE]&0x40u) && (o[STATUS]&1u)) cpu_time(4,d0?12:10);                 /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
    if ((o[SUBTYPE]&0x40u) && (o[STATUS]&1u) && d0) cpu_time(10);                   /* TONGARA-EXTRAS: 68000 time: bra.s loc_3AD10 */
    if ((o[SUBTYPE]&0x40u) && !(o[STATUS]&1u)) cpu_time(8,4,d0==(uint16_t)(d2-0x20u)?10:12);/* TONGARA-EXTRAS: 68000 time: loc_3AD06: subi.w, cmp.w, beq.w */
    if ((o[SUBTYPE]&0x40u) && ((o[STATUS]&1u)?!d0:d0==(uint16_t)(d2-0x20u))) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: locret_3AD88: rts */
    if (o[SUBTYPE]&0x40u) {
        if (o[STATUS]&1u) {if (!d0) return S3K_OK;}
        else {d2=(uint16_t)(d2-0x20u);if (d0==d2) return S3K_OK;}
    }
    cpu_time(8,12,12,12,12,20,16,16,16,20,20,16,16,20,12,16,16,16,16,4,12,12,20);   /* TONGARA-EXTRAS: 68000 time: loc_3AD10: addi.w, sub.w, add.w, move.w, move.w, bset, clr.w, clr.w, clr.w, move.w, addi.w, move.b, move.b, andi.b, move.b, move.b, move.b, move.b, move.b, moveq, move.b, move.l, jsr Perform_Player_DPLC */
    d0=(uint16_t)(d0+0x10u);d0=(uint16_t)(d0-w16(o,0x3e));d0=(uint16_t)(d0+w16(o,X));p16(p,X,d0);    /* loc_3AD10 */
    p16(p,INTERACT,(uint16_t)a0);p[STATUS]|=ST_ONOBJ;p16(p,XVEL,0);p16(p,YVEL,0);p16(p,GVEL,0);
    p16(p,Y,(uint16_t)(w16(o,Y)+0x12u));p[ANIM]=0x14;p[OBJCTRL]=3;p[RENDER]&=0xfdu;
    s[0]=1;s[2]=0;s[4]=0;s[6]=0;p[FRAME]=0x91;
    TRY(s3k_perform_player_dplc(m,a1,0x91));
    cpu_time(12,4,20);                                                              /* TONGARA-EXTRAS: 68000 time: movea.l, moveq, jsr Play_SFX */
    TRY(sfx(m,h,SFX_GRAB));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_3AD88: rts */
    return S3K_OK;
}
static S3kResult chain_link(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);uint16_t d0,d2;
    if (code==FB_ROM_OBJ_FBZCHAINLINK) {
        cpu_time(12,o[SUBTYPE]&0x80u?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.b, bpl.s */
        if (o[SUBTYPE]&0x80u) cpu_time(8,14,12,20,10);                              /* TONGARA-EXTRAS: 68000 time: andi.w, lsl.w, move.w, move.l, bra.w loc_3AA5A */
        else cpu_time(16,16,16,16,20,24,16,12,8,12,12,16,12,10,20);                 /* TONGARA-EXTRAS: 68000 time: loc_3A7E6: move.b, move.b, move.w, move.b, move.w, move.l, move.w, move.b, andi.w, lsl.w, move.w, move.w, move.b, bpl.s, move.l */
        if (o[SUBTYPE]&0x80u) {                                                /* bmi: the grab bar variant */
            p16(o,0x3e,(uint16_t)(((unsigned)o[SUBTYPE]&0x3fu)<<4));p32(o,0,FB_ROM_LOC_3AA5A);code=FB_ROM_LOC_3AA5A;
        } else {                                                               /* loc_3A7E6 */
            o[RENDER]=4;o[WIDTH]=0x10;p16(o,PRIORITY,0x80);o[HEIGHT]=0x80;p16(o,0x46,w16(o,Y));
            p32(o,MAP,FB_ROM_MAP_FBZCHAINLINK);p16(o,ART,ARTTILE(ART_FBZMISC,2,0));
            d0=(uint16_t)(((unsigned)o[SUBTYPE]&0x7fu)<<3);p16(o,0x2e,d0);p16(o,0x3c,2);
            if (o[SUBTYPE]&0x80u) {                                            /* unreachable here: bmi was taken above */
                d0=w16(o,0x2e);p16(o,0x3a,d0);o[0x38]=1;p16(o,Y,(uint16_t)(w16(o,Y)+d0));d0=(uint16_t)((d0>>4)+1u);o[FRAME]=(uint8_t)d0;
            }
            p32(o,0,FB_ROM_LOC_3A84C);code=FB_ROM_LOC_3A84C;
        }
    }
    if (code==FB_ROM_LOC_3AA5A) {
        cpu_time(8,8,12,18);                                                        /* TONGARA-EXTRAS: 68000 time: loc_3AA5A: lea, lea, move.w, bsr.w sub_3AA7E */
        TRY(chain_b_player(m,a0,P1,a0+0x30u,ctrl1(m),h));
        cpu_time(8,8,12,18);                                                        /* TONGARA-EXTRAS: 68000 time: lea, addq.w, move.w, bsr.w sub_3AA7E */
        TRY(chain_b_player(m,a0,P2,a0+0x31u,ctrl2(m),h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
        return s3k_delete_sprite_if_not_in_range(m,a0);
    }
    /* loc_3A84C */
    {
        d2=w16(o,0x3a);
        /* loc_3A84C: $38 set inverts the sense of the grab flags; loc_3A860 grows, loc_3A870 shrinks */
        int grow=o[0x38]?(w16(o,0x30)==0):(w16(o,0x30)!=0);
        int act=1;
        cpu_time(12,o[0x38]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_3A84C: tst.b, beq.s */
        if (o[0x38]) cpu_time(12,w16(o,0x30)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (o[0x38] && !w16(o,0x30)) cpu_time(10);                                  /* TONGARA-EXTRAS: 68000 time: bra.s loc_3A860 */
        if (!o[0x38]) cpu_time(12,w16(o,0x30)?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_3A85A: tst.w, beq.s */
        if (grow) cpu_time(12,12,d2==w16(o,0x2e)?10:8);                             /* TONGARA-EXTRAS: 68000 time: loc_3A860: move.w, cmp.w, beq.s */
        if (grow && d2!=w16(o,0x2e)) cpu_time(12,10);                               /* TONGARA-EXTRAS: 68000 time: add.w, bra.s */
        if (!grow) cpu_time(12,d2?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_3A870: move.w, beq.s */
        if (!grow && d2) cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: sub.w */
        if (grow) {if (d2==w16(o,0x2e)) act=0;else d2=(uint16_t)(d2+w16(o,0x3c));}
        else {if (!d2) act=0;else d2=(uint16_t)(d2-w16(o,0x3c));}
        if (act) {                                                             /* loc_3A87A */
            p16(o,0x3a,d2);p16(o,Y,(uint16_t)(w16(o,0x46)+d2));d0=d2;
            cpu_time(12,12,4,12,4,d0?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_3A87A: move.w, move.w, add.w, move.w, move.w, beq.s */
            if (d0) cpu_time(14,4);                                                 /* TONGARA-EXTRAS: 68000 time: lsr.w, addq.w */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_3A890: move.b */
            if (d0) d0=(uint16_t)((d0>>4)+1u);
            o[FRAME]=(uint8_t)d0;                                              /* loc_3A890 */
        }
    }
    cpu_time(8,8,12,18);                                                            /* TONGARA-EXTRAS: 68000 time: loc_3A894: lea, lea, move.w, bsr.w sub_3A8B8 */
    TRY(chain_a_player(m,a0,P1,a0+0x30u,ctrl1(m),h));                          /* loc_3A894 */
    cpu_time(8,8,12,18);                                                            /* TONGARA-EXTRAS: 68000 time: lea, addq.w, move.w, bsr.w sub_3A8B8 */
    TRY(chain_a_player(m,a0,P2,a0+0x31u,ctrl2(m),h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a0);
}

/* ---- Obj_FBZMagneticSpikeBall (78838) ------------------------------------------------------------------------------- */
static S3kResult floor_dist(S3kMemory *m,uint32_t a0,int16_t *d1) {            /* ObjCheckFloorDist */
    uint8_t angle;return s3k_object_floor_distance(m,a0,0,0,d1,&angle);
}
static S3kResult ceiling_dist(S3kMemory *m,uint32_t a0,int16_t *d1) {          /* ObjCheckCeilingDist */
    uint8_t angle;return s3k_object_floor_distance(m,a0,0,1,d1,&angle);
}
static S3kResult spike_ball(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);int16_t d1;
    if (code==FB_ROM_OBJ_FBZMAGNETICSPIKEBALL) {
        cpu_time(24,16,20,16,12,o[SUBTYPE]?8:10);                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ori.b, move.w, tst.b, beq.s */
        if (o[SUBTYPE]) cpu_time(o[SUBTYPE]&0x80u?10:8);                            /* TONGARA-EXTRAS: 68000 time: bmi.s */
        if (o[SUBTYPE] && !(o[SUBTYPE]&0x80u)) cpu_time(16,16,16,20,12);            /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.l, jmp Sprite_CheckDeleteTouch3 */
        if (o[SUBTYPE]&0x80u) cpu_time(16,o[SUBTYPE]&1u?10:8);                      /* TONGARA-EXTRAS: 68000 time: loc_3B122: btst, bne.s */
        if ((o[SUBTYPE]&0x80u) && !(o[SUBTYPE]&1u)) cpu_time(20,16,16,20,10);       /* TONGARA-EXTRAS: 68000 time: ori.w, move.b, move.b, move.l, bra.w loc_3B1FC */
        if ((o[SUBTYPE]&0x80u) && (o[SUBTYPE]&1u)) cpu_time(16,16,16,16,16,20,10);  /* TONGARA-EXTRAS: 68000 time: loc_3B146: move.w, move.b, move.b, move.b, move.w, move.l, bra.w loc_3B238 */
        if (!o[SUBTYPE]) cpu_time(16,16,16,16,20);                                  /* TONGARA-EXTRAS: 68000 time: loc_3B16E: move.b, move.b, move.b, move.b, move.l */
        p32(o,MAP,FB_ROM_MAP_FBZMAGNETICSPIKEBALL);p16(o,ART,ARTTILE(ART_FBZMISC+0xcau,1,0));o[RENDER]|=4;p16(o,PRIORITY,0x280);
        if (o[SUBTYPE]==0) {                                                   /* loc_3B16E */
            o[WIDTH]=0x10;o[HEIGHT]=0x10;o[YRAD]=0xa;o[COLLISION]=0x9a;p32(o,0,FB_ROM_LOC_3B18C);code=FB_ROM_LOC_3B18C;
        } else if (!(o[SUBTYPE]&0x80u)) {
            o[WIDTH]=0x10;o[HEIGHT]=0x10;o[COLLISION]=0x9a;p32(o,0,FB_ROM_SPRITE_CHECKDELETETOUCH3);
            return s3k_sprite_check_delete_touch3(m,a0);
        } else if (!(o[SUBTYPE]&1u)) {                                         /* loc_3B122 */
            p16(o,ART,(uint16_t)(w16(o,ART)|0x8000u));o[WIDTH]=0x30;o[HEIGHT]=8;p32(o,0,FB_ROM_LOC_3B1FC);code=FB_ROM_LOC_3B1FC;
        } else {                                                               /* loc_3B146 */
            p16(o,ART,ARTTILE(ART_FBZMISC+0xc9u,1,1));o[WIDTH]=0x24;o[HEIGHT]=4;o[FRAME]=4;p16(o,PRIORITY,0x200);
            p32(o,0,FB_ROM_LOC_3B238);code=FB_ROM_LOC_3B238;
        }
    }
    switch (code) {
    case FB_ROM_LOC_3B18C:                                                     /* falling */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3B18C: jsr MoveSprite2 */
        move_sprite2(m,a0);p16(o,YVEL,(uint16_t)(w16(o,YVEL)+0x58u));
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: addi.w, jsr ObjCheckFloorDist */
        TRY(floor_dist(m,a0,&d1));
        cpu_time(4,d1<0?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if (d1<0) cpu_time(16,16,20);                                               /* TONGARA-EXTRAS: 68000 time: add.w, move.w, move.l */
        if (d1<0) {p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)d1));p16(o,YVEL,0);p32(o,0,FB_ROM_LOC_3B1B2);}
        /* fall through */
    case FB_ROM_LOC_3B1B2:                                                     /* resting on the floor, waiting for the magnet */
        cpu_time(12,*RAM(m,FB_RAM_UNKF7C1)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_3B1B2: tst.b, beq.s */
        if (*RAM(m,FB_RAM_UNKF7C1)) cpu_time(20);                                   /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3B1BE: jmp Sprite_CheckDeleteTouch3 */
        if (*RAM(m,FB_RAM_UNKF7C1)) p32(o,0,FB_ROM_LOC_3B1C4);
        return s3k_sprite_check_delete_touch3(m,a0);                           /* loc_3B1BE */
    case FB_ROM_LOC_3B1C4:                                                     /* pulled up */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3B1C4: jsr MoveSprite2 */
        move_sprite2(m,a0);p16(o,YVEL,(uint16_t)(w16(o,YVEL)-0x18u));
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: subi.w, jsr ObjCheckCeilingDist */
        TRY(ceiling_dist(m,a0,&d1));
        cpu_time(4,d1<0?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if (d1<0) cpu_time(16,16,20);                                               /* TONGARA-EXTRAS: 68000 time: sub.w, move.w, move.l */
        if (d1<0) {p16(o,Y,(uint16_t)(w16(o,Y)-(uint16_t)d1));p16(o,YVEL,0);p32(o,0,FB_ROM_LOC_3B1EA);}
        /* fall through */
    case FB_ROM_LOC_3B1EA:
        cpu_time(12,*RAM(m,FB_RAM_UNKF7C1)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_3B1EA: tst.b, bne.s */
        if (!*RAM(m,FB_RAM_UNKF7C1)) cpu_time(20);                                  /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3B1F6: jmp Sprite_CheckDeleteTouch3 */
        if (!*RAM(m,FB_RAM_UNKF7C1)) p32(o,0,FB_ROM_LOC_3B18C);
        return s3k_sprite_check_delete_touch3(m,a0);                           /* loc_3B1F6 */
    case FB_ROM_LOC_3B1FC:                                                     /* magnet rail (animated) */
        cpu_time(12,*RAM(m,FB_RAM_UNKF7C1)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_3B1FC: tst.b, beq.s */
        if (!*RAM(m,FB_RAM_UNKF7C1)) cpu_time(12);                                  /* TONGARA-EXTRAS: 68000 time: loc_3B232: jmp Delete_Sprite_If_Not_In_Range */
        if (!*RAM(m,FB_RAM_UNKF7C1)) return s3k_delete_sprite_if_not_in_range(m,a0);   /* loc_3B232 */
        cpu_time(16,16,(uint8_t)(o[FRAME]+1u)>=5u?8:10);                            /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, blo.s */
        if ((uint8_t)(o[FRAME]+1u)>=5u) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(12,8,*RAM(m,FB_RAM_LEVEL_FRAME_COUNTER+1u)&0xfu?10:8);             /* TONGARA-EXTRAS: 68000 time: loc_3B214: move.b, andi.b, bne.s */
        if (!(*RAM(m,FB_RAM_LEVEL_FRAME_COUNTER+1u)&0xfu)) cpu_time(12,o[RENDER]&0x80u?8:10);/* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if (!(*RAM(m,FB_RAM_LEVEL_FRAME_COUNTER+1u)&0xfu) && (o[RENDER]&0x80u)) cpu_time(4,20);/* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        o[FRAME]++;if (o[FRAME]>=5u) o[FRAME]=1;
        if (!(*RAM(m,FB_RAM_LEVEL_FRAME_COUNTER+1u)&0xfu) && (o[RENDER]&0x80u)) TRY(sfx(m,h,SFX_MAGNETIC_SPIKE));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3B22C: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,a0);                                 /* loc_3B22C */
    case FB_ROM_LOC_3B238:                                                     /* magnet rail, second type */
        cpu_time(12,*RAM(m,FB_RAM_UNKF7C1)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_3B238: tst.b, beq.s */
        if (!*RAM(m,FB_RAM_UNKF7C1)) cpu_time(12);                                  /* TONGARA-EXTRAS: 68000 time: loc_3B256: jmp Delete_Sprite_If_Not_In_Range */
        if (!*RAM(m,FB_RAM_UNKF7C1)) return s3k_delete_sprite_if_not_in_range(m,a0);   /* loc_3B256 */
        cpu_time(16,16,(uint8_t)(o[FRAME]+1u)>=7u?8:10);                            /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, blo.s */
        if ((uint8_t)(o[FRAME]+1u)>=7u) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3B250: jmp Sprite_OnScreen_Test */
        o[FRAME]++;if (o[FRAME]>=7u) o[FRAME]=5;
        return s3k_sprite_onscreen_test(m,a0);
    default:return S3K_UNMAPPED;
    }
}

/* ---- Obj_FBZMagneticPlatform (78962) -------------------------------------------------------------------------------- */
/* sub_3B488: build the chain child sprites (child at $3C(a0)) */
static void magnet_chain(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint16_t cw=w16(o,0x3c);
    uint16_t d2=(uint16_t)(w16(o,Y)+0x18u),d0=(uint16_t)(w16(o,0x46)-w16(o,Y)),d6=(uint16_t)(d0+0x18u);
    d6=(uint16_t)(d6>>5);d6=(uint16_t)(d6+1u);
    cpu_time(12,8,12,8,12,12,4,8,16,4,8,d6>=8u?8:10);                               /* TONGARA-EXTRAS: 68000 time: sub_3B488: movea.w, lea, move.w, addi.w, move.w, sub.w, move.w, addi.w, lsr.w, addq.w, cmpi.w, blo.s */
    if (d6>=8u) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: moveq */
    if (d6>=8u) d6=8;
    cpu_time(12,4,d6<2u?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: loc_3B4B2: move.w, subq.w, bcs.s */
    for (unsigned i=0;d6>=2u && i+1u<(unsigned)d6;i++) cpu_time(8,12,8,8,i+2u<(unsigned)d6?10:14);/* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, addi.w, dbf */
    if (d6>=2u) cpu_time(4,8,8,((uint16_t)(d0-8u)&0x1fu)>=0x10u?10:8);              /* TONGARA-EXTRAS: 68000 time: subq.w, andi.w, cmpi.w, bhs.s */
    if (d6>=2u && ((uint16_t)(d0-8u)&0x1fu)<0x10u) cpu_time(16);                    /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_3B4DC: rts */
    if (!(cw&0x8000u)) return;                                                 /* child pointer into the cartridge: writes are ignored */
    uint8_t *c=RAM(m,cw);uint8_t *a2=c+0x20;
    p16(c,CHILDSPR,d6);
    if (d6<2u) return;                                                         /* subq.w #2,d6 / bcs */
    unsigned n=(unsigned)d6-2u+1u;                                             /* dbf d6 */
    uint8_t *last=a2;
    for (unsigned i=0;i<n;i++) {
        p16(a2,0,d2);p16(a2,2,2);last=a2+2;a2+=6;d2=(uint16_t)(d2+0x20u);
    }
    d0=(uint16_t)(d0-8u);d0=(uint16_t)(d0&0x1fu);
    if (d0>=0x10u) return;
    p16(last,0,1);                                                             /* move.w #1,-4(a2) */
}
static S3kResult magnetic_platform(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);int16_t d1;
    if (code==FB_ROM_OBJ_FBZMAGNETICPLATFORM) {
        cpu_time(24,16,20,16,16,16,16,20,16,4,12,14,8,12,20);                       /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ori.b, move.b, move.b, move.w, move.b, move.w, move.b, moveq, move.b, lsl.w, subi.w, move.w, jsr AllocateObjectAfterCurrent */
        p32(o,MAP,FB_ROM_MAP_FBZMAGNETICPLATFORM);p16(o,ART,ARTTILE(ART_FBZMISC+0xcau,1,0));o[RENDER]|=4;o[WIDTH]=0x18;o[HEIGHT]=0x10;
        p16(o,PRIORITY,0x280);o[YRAD]=0xf;p16(o,0x46,w16(o,Y));o[COLLISION]=0x8d;
        d1=(int16_t)((uint16_t)((unsigned)o[SUBTYPE]<<4)-0x20u);p16(o,0x2e,(uint16_t)d1);
        uint32_t a1;int found;TRY(alloc_after(m,a0,&a1,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if (found) {                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(20,28,20,20,16,16,16,20,20,20,4,20,12,12,8,8,12,4);            /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, move.b, move.b, move.b, move.w, move.w, move.w, subi.w, moveq, bset, move.w, move.w, addi.w, lea, move.w, subq.w */
            for (int i=0;i<8;i++) cpu_time(16,8,12,i<7?10:14);                      /* TONGARA-EXTRAS: 68000 time: loc_3B3A2: move.w, move.w, move.w, dbf */
            cpu_time(16,12);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3B3BA: move.l */
        if (found) {
            uint8_t *c=obj(m,a1);
            p32(c,0,FB_ROM_LOC_3B482);p32(c,MAP,l32(o,MAP));p16(c,ART,w16(o,ART));c[RENDER]=o[RENDER];c[WIDTH]=0x10;c[HEIGHT]=0x80;
            p16(c,PRIORITY,0x200);p16(c,X,w16(o,X));p16(c,Y,(uint16_t)(w16(o,Y)-0x70u));
            c[RENDER]|=0x40;p16(c,CHILDSPR,8);
            uint16_t y=(uint16_t)(w16(o,Y)+0xcu);uint8_t *a2=c+SUB2X;
            for (int i=0;i<8;i++) {p16(a2,0,w16(o,X));p16(a2,2,y);p16(a2,4,1);a2+=6;}
            p16(c,0x1c,3);p16(o,0x3c,(uint16_t)a1);
        }
        p32(o,0,FB_ROM_LOC_3B3C0);code=FB_ROM_LOC_3B3C0;                       /* loc_3B3BA */
    }
    switch (code) {
    case FB_ROM_LOC_3B482:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3B482: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,a0);               /* the chain child */
    case FB_ROM_LOC_3B3C0:                                                     /* falling */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3B3C0: jsr MoveSprite2 */
        move_sprite2(m,a0);p16(o,YVEL,(uint16_t)(w16(o,YVEL)+0x58u));
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: addi.w, jsr ObjCheckFloorDist */
        TRY(floor_dist(m,a0,&d1));
        cpu_time(4,d1<0?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if (d1<0) cpu_time(16,16,16,20);                                            /* TONGARA-EXTRAS: 68000 time: add.w, move.w, move.b, move.l */
        if (d1<0) {p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)d1));p16(o,YVEL,0);o[YRAD]=0x10;p32(o,0,FB_ROM_LOC_3B3EC);}
        /* fall through */
    case FB_ROM_LOC_3B3EC:
        cpu_time(12,*RAM(m,FB_RAM_UNKF7C1)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_3B3EC: tst.b, beq.s */
        if (*RAM(m,FB_RAM_UNKF7C1)) cpu_time(20);                                   /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3B3F8: bra.s loc_3B462 */
        if (*RAM(m,FB_RAM_UNKF7C1)) p32(o,0,FB_ROM_LOC_3B3FA);                 /* loc_3B3F8: bra.s loc_3B462 */
        break;
    case FB_ROM_LOC_3B3FA: {                                                   /* rising on the chain */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3B3FA: jsr MoveSprite2 */
        move_sprite2(m,a0);p16(o,YVEL,(uint16_t)(w16(o,YVEL)-0x18u));
        uint16_t d0=(uint16_t)(w16(o,0x46)-w16(o,Y));
        cpu_time(20,12,12,12,d0>=w16(o,0x2e)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: subi.w, move.w, sub.w, cmp.w, blo.s */
        if (d0>=w16(o,0x2e)) {
            cpu_time(12,12,12,16,20,4,20);                                          /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, move.w, move.w, move.l, moveq, jsr Play_SFX */
            p16(o,Y,(uint16_t)(w16(o,0x46)-w16(o,0x2e)));p16(o,YVEL,0);p32(o,0,FB_ROM_LOC_3B450);
            TRY(sfx(m,h,SFX_CHAIN_TENSION));
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.s loc_3B450 */
        } else {                                                               /* loc_3B436 */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_3B436: jsr ObjCheckCeilingDist */
            TRY(ceiling_dist(m,a0,&d1));
            cpu_time(4,d1<0?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
            if (d1<0) cpu_time(16,16,20);                                           /* TONGARA-EXTRAS: 68000 time: sub.w, move.w, move.l */
            if (d1<0) {p16(o,Y,(uint16_t)(w16(o,Y)-(uint16_t)d1));p16(o,YVEL,0);p32(o,0,FB_ROM_LOC_3B450);}
        }
    }   /* fall through */
    case FB_ROM_LOC_3B450:
        cpu_time(12,*RAM(m,FB_RAM_UNKF7C1)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_3B450: tst.b, bne.s */
        if (!*RAM(m,FB_RAM_UNKF7C1)) cpu_time(16,20);                               /* TONGARA-EXTRAS: 68000 time: move.b, move.l */
        if (!*RAM(m,FB_RAM_UNKF7C1)) {o[YRAD]=0xf;p32(o,0,FB_ROM_LOC_3B3C0);}
        break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3B462: bsr.w sub_3B488 */
    magnet_chain(m,a0);                                                        /* loc_3B462 */
    cpu_time(8,8,8,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, jsr SolidObjectFull_Offset */
    TRY(solid_full_offset(m,a0,0x23,8,0xfff7,w16(o,X),h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch3 */
    return s3k_sprite_check_delete_touch3(m,a0);
}

/* ---- Obj_FBZSnakePlatform (79117) ----------------------------------------------------------------------------------- */
/* FBZSnake_ChangeDir: a2 = path pointer ($30, a ROM address) */
static S3kResult snake_change_dir(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    for (;;) {
        uint32_t a2=l32(o,0x30);uint16_t d4,d5;
        TRY(rom16(m,a2,&d4));a2+=2u;p16(o,X,d4);TRY(rom16(m,a2,&d5));a2+=2u;p16(o,Y,d5);p32(o,0x30,a2);
        TRY(rom16(m,a2,&d4));a2+=2u;
        cpu_time(16,8,12,8,12,16,8,d4&0x8000u?10:8);                                /* TONGARA-EXTRAS: 68000 time: FBZSnake_ChangeDir: movea.l, move.w, move.w, move.w, move.w, move.l, move.w, bmi.s */
        if (!(d4&0x8000u)) {
            uint16_t d0=0x140;TRY(rom16(m,a2,&d5));
            cpu_time(8,8,12,d4==w16(o,X)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, cmp.w, beq.s */
            if (d4!=w16(o,X)) cpu_time(d4>=w16(o,X)?10:8);                          /* TONGARA-EXTRAS: 68000 time: bcc.s */
            if (d4<w16(o,X)) cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
            if (d4!=w16(o,X)) cpu_time(12,16,16);                                   /* TONGARA-EXTRAS: 68000 time: loc_3B674: move.w, move.w, rts */
            if (d4==w16(o,X)) cpu_time(12,d5==w16(o,Y)?10:8);                       /* TONGARA-EXTRAS: 68000 time: loc_3B680: cmp.w, beq.s */
            if (d4==w16(o,X) && d5==w16(o,Y)) cpu_time(12,12,16);                   /* TONGARA-EXTRAS: 68000 time: loc_3B696: move.w, move.w, rts */
            if (d4==w16(o,X) && d5!=w16(o,Y)) cpu_time(d5>=w16(o,Y)?10:8);          /* TONGARA-EXTRAS: 68000 time: bcc.s */
            if (d4==w16(o,X) && d5<w16(o,Y)) cpu_time(4);                           /* TONGARA-EXTRAS: 68000 time: neg.w */
            if (d4==w16(o,X) && d5!=w16(o,Y)) cpu_time(16,12,16);                   /* TONGARA-EXTRAS: 68000 time: loc_3B68A: move.w, move.w, rts */
            if (d4==w16(o,X)) {                                                /* loc_3B680 */
                if (d5==w16(o,Y)) {p16(o,XVEL,d0);p16(o,YVEL,d0);return S3K_OK;}   /* loc_3B696 */
                if (d5<w16(o,Y)) d0=neg16(d0);
                p16(o,XVEL,0);p16(o,YVEL,d0);return S3K_OK;                    /* loc_3B68A */
            }
            if (d4<w16(o,X)) d0=neg16(d0);
            p16(o,XVEL,d0);p16(o,YVEL,0);return S3K_OK;                        /* loc_3B674 */
        }
        {                                                                      /* loc_3B6A0 */
            uint16_t d0;TRY(rom16(m,a2,&d0));
            cpu_time(8,d0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_3B6A0: move.w, beq.s */
            if (d0) cpu_time(12,20);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.l */
            cpu_time(12,8,4,4,12,18,8,16,10);                                       /* TONGARA-EXTRAS: 68000 time: loc_3B6AE: move.b, andi.w, add.w, add.w, lea, movea.l, addq.w, move.l, bra.w FBZSnake_ChangeDir */
            if (d0) {p16(o,0x38,d0);p32(o,0,FB_ROM_OBJ_FBZSNAKEPLATFORMSTOPRESTART);}
            uint32_t base;TRY(rom32(m,FB_ROM_FBZSNAKEPLATFORM_DATA+(((unsigned)o[SUBTYPE]&0xfu)<<2),&base));   /* loc_3B6AE */
            p32(o,0x30,base+4u);
        }
    }
}
static S3kResult snake_draw(S3kMemory *m,uint32_t a0) {                        /* loc_3B60E */
    uint8_t *o=obj(m,a0);
    uint16_t d0=(uint16_t)((w16(o,0x34)&0xff80u)-ram16(m,FB_RAM_CAMERA_X_POS_COARSE_BACK));
    cpu_time(12,8,12,12,d0>w16(o,0x36)?10:12);                                      /* TONGARA-EXTRAS: 68000 time: loc_3B60E: move.w, andi.w, sub.w, cmp.w, bhi.w */
    if (!(d0>w16(o,0x36))) cpu_time(12);                                            /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    else cpu_time(12,w16(o,RESPAWN)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_3B628: move.w, beq.s */
    if (d0>w16(o,0x36) && w16(o,RESPAWN)) cpu_time(4,16);                           /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    if (d0>w16(o,0x36)) cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: loc_3B634: jmp Delete_Current_Sprite */
    if (d0>w16(o,0x36)) {clear_respawn(m,o);return del(m,a0);}                 /* loc_3B628 */
    return draw(m,a0);
}
static S3kResult snake_platform(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==FB_ROM_OBJ_FBZSNAKEPLATFORM) {
        uint16_t d2=0x19;
        cpu_time(4,4);                                                              /* TONGARA-EXTRAS: 68000 time: moveq, moveq */
        for (int d1=2;d1>=0;d1--) {
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_3B538: jsr AllocateObjectAfterCurrent */
            uint32_t a1;int found;TRY(alloc_after(m,a0,&a1,&found));
            cpu_time(found?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: bne.w */
            if (found) cpu_time(20,12,8,20);                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.b, addi.b, move.b */
            cpu_time(d1?10:14);                                                     /* TONGARA-EXTRAS: 68000 time: loc_3B556: dbf */
            if (found) {
                uint8_t *c=obj(m,a1);p32(c,0,FB_ROM_OBJ_FBZSNAKEPLATFORMMAIN);c[ANIM_TIMER]=(uint8_t)d2;
                d2=(uint16_t)((d2&0xff00u)|(uint8_t)(d2+0x18u));c[SUBTYPE]=o[SUBTYPE];
            }
        }
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.l */
        o[ANIM_TIMER]=1;p32(o,0,FB_ROM_OBJ_FBZSNAKEPLATFORMMAIN);code=FB_ROM_OBJ_FBZSNAKEPLATFORMMAIN;
    }
    if (code==FB_ROM_OBJ_FBZSNAKEPLATFORMMAIN) {
        cpu_time(24,16,20,16,16,16,20,12,8,4,4,12,18,8,8,12,4,8,8,12,16,18);        /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ori.b, move.b, move.b, move.w, bset, move.b, andi.w, add.w, add.w, lea, movea.l, move.w, move.w, move.w, sub.w, andi.w, addi.w, move.w, move.l, bsr.w FBZSnake_ChangeDir */
        p32(o,MAP,FB_ROM_MAP_FBZSNAKEPLATFORM);p16(o,ART,ARTTILE(ART_FBZMISC+0xf2u,1,0));o[RENDER]|=4;o[WIDTH]=0xc;o[HEIGHT]=0xc;
        p16(o,PRIORITY,0x280);o[STATUS]|=0x80;
        uint32_t a2;TRY(rom32(m,FB_ROM_FBZSNAKEPLATFORM_DATA+(((unsigned)o[SUBTYPE]&0xfu)<<2),&a2));
        uint16_t d1,d0;TRY(rom16(m,a2,&d1));TRY(rom16(m,a2+2u,&d0));a2+=4u;
        p16(o,0x34,d0);d0=(uint16_t)(d0-d1);d0=(uint16_t)(d0&0xff80u);d0=(uint16_t)(d0+0x300u);p16(o,0x36,d0);p32(o,0x30,a2);
        TRY(snake_change_dir(m,a0));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        p32(o,0,FB_ROM_OBJ_FBZSNAKEPLATFORMWAIT);code=FB_ROM_OBJ_FBZSNAKEPLATFORMWAIT;
    }
    uint16_t d4;
    if (code==FB_ROM_OBJ_FBZSNAKEPLATFORMWAIT) {
        o[ANIM_TIMER]--;
        cpu_time(16,o[ANIM_TIMER]?10:8);                                            /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
        if (!o[ANIM_TIMER]) cpu_time(20);                                           /* TONGARA-EXTRAS: 68000 time: move.l */
        if (o[ANIM_TIMER]) return snake_draw(m,a0);                            /* bne.s loc_3B60E */
        p32(o,0,FB_ROM_OBJ_FBZSNAKEPLATFORMMOVE);code=FB_ROM_OBJ_FBZSNAKEPLATFORMMOVE;
    }
    if (code==FB_ROM_OBJ_FBZSNAKEPLATFORMSTOPRESTART) {
        d4=w16(o,X);p16(o,0x38,(uint16_t)(w16(o,0x38)-1u));
        cpu_time(12,16,w16(o,0x38)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, bne.s */
        if (!w16(o,0x38)) cpu_time(20,10);                                          /* TONGARA-EXTRAS: 68000 time: move.l, bra.s Obj_FBZSnakePlatformMove */
        if (w16(o,0x38)) goto loc_3B5FC;
        p32(o,0,FB_ROM_OBJ_FBZSNAKEPLATFORMMOVE);
    } else if (code!=FB_ROM_OBJ_FBZSNAKEPLATFORMMOVE) return S3K_UNMAPPED;
    {                                                                          /* Obj_FBZSnakePlatformMove */
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jsr MoveSprite2 */
        d4=w16(o,X);move_sprite2(m,a0);
        uint32_t a2=l32(o,0x30);uint16_t d0;TRY(rom16(m,a2,&d0));a2+=2u;
        cpu_time(16,8,12,d0!=w16(o,X)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, cmp.w, bne.s */
        if (d0==w16(o,X)) {
            TRY(rom16(m,a2,&d0));a2+=2u;
            cpu_time(8,12,d0!=w16(o,Y)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bne.s */
            if (d0==w16(o,Y)) cpu_time(18);                                         /* TONGARA-EXTRAS: 68000 time: bsr.w FBZSnake_ChangeDir */
            if (d0==w16(o,Y)) TRY(snake_change_dir(m,a0));
        }
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: loc_3B5FA: move.w */
    }
loc_3B5FC:
    cpu_time(8,8,8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_3B5FC: move.w, move.w, move.w, jsr SolidObjectFull */
    TRY(solid_full(m,a0,0x17,0xc,0xd,d4,h));
    return snake_draw(m,a0);
}

/* ---- Obj_FBZBentPipe (79283) ---------------------------------------------------------------------------------------- */
static S3kResult bent_pipe(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==FB_ROM_OBJ_FBZBENTPIPE) {
        cpu_time(24,16,20,16,12,12,8,4,22,22,20);                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ori.b, move.w, move.b, move.b, andi.w, add.w, move.b, move.b, move.l */
        p32(o,MAP,FB_ROM_MAP_FBZBENTPIPE);p16(o,ART,ARTTILE(ART_FBZMISC+0xf2u,1,0));o[RENDER]|=4;p16(o,PRIORITY,0x200);
        uint8_t d0=o[SUBTYPE];o[FRAME]=d0;unsigned i=((unsigned)d0&3u)<<1;uint8_t wv,hv;
        TRY(rom8(m,FB_ROM_BYTE_3B6D8+i,&wv));TRY(rom8(m,FB_ROM_BYTE_3B6D8+i+1u,&hv));o[WIDTH]=wv;o[HEIGHT]=hv;
        p32(o,0,FB_ROM_LOC_3B718);
    }
    cpu_time(4,12,8,4,12,4,4,12,20);                                                /* TONGARA-EXTRAS: 68000 time: loc_3B718: moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull */
    TRY(solid_box(m,a0,w16(o,X),h));                                           /* loc_3B718 */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a0);
}

/* ---- Obj_FBZRotatingPlatform (79312) -------------------------------------------------------------------------------- */
/* loc_3B802: set up one platform object a1 (a0's slot or a child) with the next table byte and flag bit */
static S3kResult rotating_setup(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t *a2,uint8_t *d2) {
    uint8_t *o=obj(m,a0),*c=obj(m,a1);uint8_t rv;
    p32(c,0,FB_ROM_LOC_3B86A);p32(c,MAP,FB_ROM_MAP_FBZROTATINGPLATFORM);p16(c,ART,ARTTILE(ART_FBZMISC+0xf2u,1,0));c[RENDER]|=4;
    c[WIDTH]=0xc;c[HEIGHT]=0xc;p16(c,PRIORITY,0x280);c[STATUS]=o[STATUS];c[STATUS]|=0x80;
    p16(c,0x44,w16(o,X));p16(c,0x46,w16(o,Y));
    TRY(rom8(m,*a2,&rv));(*a2)++;c[0x30]=rv;
    unsigned carry=*d2&1u;*d2=(uint8_t)(*d2>>1);                               /* lsr.b #1,d2 */
    cpu_time(20,24,16,20,16,16,16,20,20,20,20,16,8,carry?8:10);                     /* TONGARA-EXTRAS: 68000 time: loc_3B802: move.l, move.l, move.w, ori.b, move.b, move.b, move.w, move.b, bset, move.w, move.w, move.b, lsr.b, bcc.s */
    if (carry) cpu_time(20,16,16,16);                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, move.b */
    if (carry) {
        p32(c,0,FB_ROM_LOC_3B8C2);p16(c,ART,ARTTILE(ART_FBZMISC+0xcau,1,0));c[FRAME]=1;c[COLLISION]=0x86;
    }
    return S3K_OK;
}
/* loc_3B86A (flag != 0: loc_3B8C2 = same motion but y written through $14 and the collision-touch range test) */
static S3kResult rotating_run(S3kMemory *m,uint32_t a0,int touch,Host *h) {
    uint8_t *o=obj(m,a0);uint16_t oldx=w16(o,X);int16_t sn,cs;
    cpu_time(16,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_3B86A: move.w, move.b, jsr GetSineCosine */
    TRY(sincos(m,o[ANGLE],&sn,&cs));
    int16_t d2=(int16_t)w16(o,0x30);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_muls(d2,0);                                                                 /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_muls(d2,0);                                                                 /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(4,4,12,12,12,12,8,8,8,8,20);                                           /* TONGARA-EXTRAS: 68000 time: swap, swap, add.w, add.w, move.w, move.w, move.w, move.w, move.w, move.w, jsr SolidObjectFull */
    uint16_t d1=muls_swap(cs,d2),d0=muls_swap(sn,d2);
    d1=(uint16_t)(d1+w16(o,0x44));d0=(uint16_t)(d0+w16(o,0x46));p16(o,X,d1);p16(o,Y,d0);
    TRY(solid_full(m,a0,0x17,0xc,0xd,oldx,h));
    cpu_time(4,16,o[STATUS]&1u?8:10);                                               /* TONGARA-EXTRAS: 68000 time: moveq, btst, beq.s */
    if (o[STATUS]&1u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16,12,12);                                                             /* TONGARA-EXTRAS: 68000 time: add.b, move.w, jmp Sprite_OnScreen_Test2 */
    d1=(o[STATUS]&1u)?0xffffu:1u;o[ANGLE]=(uint8_t)(o[ANGLE]+d1);
    if (touch) return touch_range(m,a0,w16(o,0x44));
    return s3k_sprite_onscreen_test2(m,a0,w16(o,0x44));
}
static S3kResult rotating_platform(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==FB_ROM_OBJ_FBZROTATINGPLATFORM) {
        cpu_time(12,8,12,12,4,8,8,4,10);                                            /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, lsl.w, lea, moveq, move.b, move.b, movea.l, bra.w loc_3B802 */
        uint32_t a2=FB_ROM_BYTE_3B780+(((unsigned)o[SUBTYPE]&0xfu)<<3);uint8_t cnt,d2;
        TRY(rom8(m,a2,&cnt));a2++;TRY(rom8(m,a2,&d2));a2++;
        uint16_t d1=cnt;uint32_t a1=a0;
        TRY(rotating_setup(m,a0,a1,&a2,&d2));                                  /* loc_3B802 with a1 = a0 */
        for (;;) {                                                             /* loc_3B866: dbf d1,loc_3B7F8 */
            cpu_time(d1?10:14);                                                     /* TONGARA-EXTRAS: 68000 time: loc_3B866: dbf */
            if (d1==0) break;
            d1--;
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
            int found;TRY(alloc_after(m,a0,&a1,&found));
            cpu_time(found?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: bne.w */
            if (!found) continue;
            TRY(rotating_setup(m,a0,a1,&a2,&d2));
        }
        code=FB_ROM_LOC_3B86A;                                                 /* falls into loc_3B86A whatever a0's pointer is */
    }
    switch (code) {
    case FB_ROM_LOC_3B86A:return rotating_run(m,a0,0,h);
    case FB_ROM_LOC_3B8C2:return rotating_run(m,a0,1,h);
    default:return S3K_UNMAPPED;
    }
}

/* ---- Obj_FBZDEZPlayerLauncher (79430) ------------------------------------------------------------------------------- */
/* sub_3B9D8: carry a rider along the launcher; d6 = standing bit */
static S3kResult launcher_player(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned bit,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(12,o[STATUS]&(1u<<(bit&7u))?8:10);                                     /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (!(o[STATUS]&(1u<<(bit&7u)))) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(o[STATUS]&(1u<<(bit&7u)))) return S3K_OK;
    cpu_time(4,8,20,16,o[STATUS]&1u?8:10);                                          /* TONGARA-EXTRAS: 68000 time: moveq, move.w, bclr, btst, beq.s */
    if (o[STATUS]&1u) cpu_time(20,4,4);                                             /* TONGARA-EXTRAS: 68000 time: bset, neg.w, neg.w */
    cpu_time(12,12,12,o[0x32]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: add.w, move.w, tst.b, beq.s */
    if (o[0x32]) cpu_time(16,20,16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.w, rts */
    uint16_t d0=4,d1=0x100;p[STATUS]&=(uint8_t)~ST_FACING;
    if (o[STATUS]&1u) {p[STATUS]|=ST_FACING;d0=neg16(d0);d1=neg16(d1);}
    d0=(uint16_t)(d0+w16(o,X));p16(p,X,d0);
    if (o[0x32]) {p[ANIM]=0;p[STATUS]|=ST_INAIR;p16(p,YVEL,0);return S3K_OK;}
    cpu_time(12,12,12,12,o[0x30]?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, tst.b, bne.s */
    if (o[0x30]) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
    d0=w16(o,XVEL);p16(p,XVEL,d0);p16(p,GVEL,d0);                              /* loc_3BA1E */
    if (o[0x30]) return S3K_OK;
    cpu_time(12,16,16,4,20);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, moveq, jsr Play_SFX */
    p16(o,XVEL,d1);o[0x30]=0xc;o[0x31]=4;
    S3kResult e=sfx(m,h,SFX_FLOOR_LAUNCHER);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}
static S3kResult player_launcher(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);uint16_t d4;
    if (code==FB_ROM_OBJ_FBZDEZPLAYERLAUNCHER) {
        cpu_time(24,16,16,*RAM(m,FB_RAM_CURRENT_ZONE)==0xbu?8:10);                  /* TONGARA-EXTRAS: 68000 time: move.l, move.w, cmpi.b, bne.s */
        if (*RAM(m,FB_RAM_CURRENT_ZONE)==0xbu) cpu_time(16,16);                     /* TONGARA-EXTRAS: 68000 time: move.w, move.b */
        cpu_time(20,16,16,16,20,20);                                                /* TONGARA-EXTRAS: 68000 time: ori.b, move.b, move.b, move.w, move.w, move.l */
        p32(o,MAP,FB_ROM_MAP_FBZDEZPLAYERLAUNCHER);p16(o,ART,ARTTILE(ART_FBZMISC+0x3cu,1,0));
        if (*RAM(m,FB_RAM_CURRENT_ZONE)==0xbu) {p16(o,ART,ARTTILE(ART_DEZMISC2,1,0));o[FRAME]=1;}
        o[RENDER]|=4;o[WIDTH]=0x10;o[HEIGHT]=0x10;p16(o,PRIORITY,0x280);p16(o,0x44,w16(o,X));p32(o,0,FB_ROM_LOC_3B97A);code=FB_ROM_LOC_3B97A;
    }
    if (code==FB_ROM_LOC_3B97A) {
        cpu_time(12,o[0x30]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (o[0x30]) {
            o[0x30]--;
            cpu_time(16,o[0x30]?10:8);                                              /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
            if (!o[0x30]) cpu_time(16,20,16);                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.b */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
            if (!o[0x30]) {p16(o,XVEL,0);p32(o,0,FB_ROM_LOC_3BA4A);o[0x32]=1;}
            move_sprite2(m,a0);                                                /* loc_3B998 */
            cpu_time(12,o[0x31]?8:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
            if (o[0x31]) cpu_time(16,16);                                           /* TONGARA-EXTRAS: 68000 time: subq.b, asl */
            if (o[0x31]) {o[0x31]--;p16(o,XVEL,(uint16_t)(w16(o,XVEL)<<1));}   /* asl x_vel(a0) */
        }
        cpu_time(8,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, moveq, bsr.s sub_3B9D8 */
        TRY(launcher_player(m,a0,P1,3,h));                                     /* loc_3B9AC */
        cpu_time(8,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, moveq, bsr.s sub_3B9D8 */
        TRY(launcher_player(m,a0,P2,4,h));
        cpu_time(8,8,12,20);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, jsr SolidObjectTop */
        TRY(solid_top(m,a0,0x10,3,w16(o,X),h));
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jmp Sprite_OnScreen_Test2 */
        return s3k_sprite_onscreen_test2(m,a0,w16(o,0x44));
    }
    if (code!=FB_ROM_LOC_3BA4A) return S3K_UNMAPPED;
    d4=w16(o,X);                                                               /* loc_3BA4A */
    {
        uint16_t d1=1,d0=(uint16_t)(w16(o,X)-w16(o,0x44));
        cpu_time(16,4,12,12,d0?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.w, moveq, move.w, sub.w, bne.s */
        if (!d0) cpu_time(20,16,10);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.b, bra.s */
        else cpu_time(w16(o,X)<w16(o,0x44)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: bcs.s */
        if (d0 && w16(o,X)>=w16(o,0x44)) cpu_time(4);                               /* TONGARA-EXTRAS: 68000 time: neg.w */
        if (d0) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: add.w */
        if (d0==0) {p32(o,0,FB_ROM_LOC_3B97A);o[0x32]=0;}
        else {if (w16(o,X)>=w16(o,0x44)) d1=neg16(d1);p16(o,X,(uint16_t)(w16(o,X)+d1));}   /* bcs keeps +1, otherwise neg.w */
    }
    cpu_time(8,8,8,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, jsr SolidObjectTop */
    TRY(solid_top(m,a0,0x10,3,d4,h));                                          /* loc_3BA70 */
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jmp Sprite_OnScreen_Test2 */
    return s3k_sprite_onscreen_test2(m,a0,w16(o,0x44));
}

/* ---- Obj_FBZDisappearingPlatform (79556) ---------------------------------------------------------------------------- */
static void disappearing_release(uint8_t *o,uint8_t *p,unsigned bit) {         /* sub_3BB86 */
    cpu_time(8,4,18);                                                               /* TONGARA-EXTRAS: 68000 time: lea, moveq, bsr.s sub_3BB86 */
    cpu_time(16,o[STATUS]&(1u<<bit)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: sub_3BB86: bclr, beq.s */
    if (o[STATUS]&(1u<<bit)) cpu_time(20,20);                                       /* TONGARA-EXTRAS: 68000 time: bclr, bset */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_3BB98: rts */
    if (!(o[STATUS]&(1u<<bit))) return;
    o[STATUS]&=(uint8_t)~(1u<<bit);p[STATUS]&=(uint8_t)~ST_ONOBJ;p[STATUS]|=ST_INAIR;
}
static S3kResult disappearing_platform(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==FB_ROM_OBJ_FBZDISAPPEARINGPLATFORM) {
        cpu_time(24,16,20,16,16,16,16,12,4,8,8,14,12,4,14,8,14);                    /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ori.b, move.b, move.b, move.w, move.b, move.b, move.b, andi.w, lsr.w, move.w, move.w, addq.w, lsr.w, andi.w, lsr.w */
        p32(o,MAP,FB_ROM_MAP_FBZDISAPPEARINGPLATFORM);p16(o,ART,ARTTILE(ART_FBZMISC+0x41u,1,0));o[RENDER]|=4;o[WIDTH]=0x10;o[HEIGHT]=0x10;
        p16(o,PRIORITY,0x280);o[FRAME]=2;
        uint16_t d0=o[SUBTYPE],d1=d0;d0=(uint16_t)((d0&0xcu)>>1);
        TRY(rom16(m,FB_ROM_WORD_3BAAA+d0,&d0));p16(o,0x32,d0);
        d0=(uint16_t)(d0+1u);d0=(uint16_t)(d0>>4);d1=(uint16_t)((d1&0xf0u)>>4);
        cpu_mulu(d1,0);                                                             /* TONGARA-EXTRAS: 68000 time: mulu.w */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.l */
        p16(o,0x30,(uint16_t)((uint32_t)d0*d1));p32(o,0,FB_ROM_LOC_3BB08);code=FB_ROM_LOC_3BB08;
    }
    if (code==FB_ROM_LOC_3BB08) {
        uint16_t d0=(uint16_t)(ram16(m,FB_RAM_LEVEL_FRAME_COUNTER)+w16(o,0x30));d0=(uint16_t)(d0&w16(o,0x32));
        cpu_time(12,12,12,d0?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_3BB08: move.w, add.w, and.w, beq.s */
        if (d0) cpu_time(12);                                                       /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
        else cpu_time(12,8,12,16,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_3BB1C: move.b, andi.b, move.b, move.b, move.l */
        if (d0) return s3k_delete_sprite_if_not_in_range(m,a0);
        o[ANIM]=(uint8_t)(o[SUBTYPE]&3u);o[PANIM]=4;p32(o,0,FB_ROM_LOC_3BB34);code=FB_ROM_LOC_3BB34;   /* loc_3BB1C */
    }
    if (code!=FB_ROM_LOC_3BB34) return S3K_UNMAPPED;
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_3BB34: lea, jsr Animate_SpriteIrregularDelay */
    TRY(s3k_animate_sprite(&m->rom,(S3kObject *)(void *)o,FB_ROM_ANI_FBZDISAPPEARINGPLATFORM,1));   /* Animate_SpriteIrregularDelay */
    cpu_time(12,o[FRAME]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[FRAME]) {
        disappearing_release(o,obj(m,P1),3);disappearing_release(o,obj(m,P2),4);
        cpu_time(12,o[ROUTINE]?8:10);                                               /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (o[ROUTINE]) cpu_time(16,16,20,10);                                      /* TONGARA-EXTRAS: 68000 time: clr.b, move.b, move.l, bra.s */
        if (o[ROUTINE]) {o[ROUTINE]=0;o[FRAME]=2;p32(o,0,FB_ROM_LOC_3BB08);}
    } else {
        cpu_time(8,8,12,20);                                                        /* TONGARA-EXTRAS: 68000 time: loc_3BB6E: move.w, move.w, move.w, jsr SolidObjectTop */
        TRY(solid_top(m,a0,0x1b,0x11,w16(o,X),h));                             /* loc_3BB6E */
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3BB80: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a0);                                     /* loc_3BB80 */
}

/* ---- Obj_FBZScrewDoor (79646) --------------------------------------------------------------------------------------- */
static S3kResult screw_animate(S3kMemory *m,uint8_t *o) {
    return s3k_animate_sprite(&m->rom,(S3kObject *)(void *)o,FB_ROM_ANI_FBZSCREWDOOR,0);
}
static S3kResult screw_door(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==FB_ROM_OBJ_FBZSCREWDOOR) {
        uint16_t d0=(uint16_t)(((unsigned)o[SUBTYPE]>>4)&7u);o[ANIM]=(uint8_t)d0;d0&=6u;uint8_t wv,hv;
        TRY(rom8(m,FB_ROM_BYTE_3BBE8+d0,&wv));TRY(rom8(m,FB_ROM_BYTE_3BBE8+d0+1u,&hv));o[WIDTH]=wv;o[HEIGHT]=hv;
        p32(o,MAP,FB_ROM_MAP_FBZSCREWDOOR);p16(o,ART,ARTTILE(ART_FBZMISC+0x59u,1,0));o[RENDER]|=4;p16(o,PRIORITY,0x280);
        p16(o,0x44,w16(o,X));p16(o,0x46,w16(o,Y));
        cpu_time(12,14,8,12,8,22,22,24,16,20,16,20,20,12,20);                       /* TONGARA-EXTRAS: 68000 time: move.b, lsr.w, andi.w, move.b, andi.w, move.b, move.b, move.l, move.w, ori.b, move.w, move.w, move.w, lea, jsr Animate_Sprite */
        TRY(screw_animate(m,o));
        cpu_time(12,o[SUBTYPE]&0x80u?8:10);                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if (!(o[SUBTYPE]&0x80u)) cpu_time(20);                                      /* TONGARA-EXTRAS: 68000 time: loc_3BC6C: move.l */
        if (o[SUBTYPE]&0x80u) {
            uint16_t r=w16(o,RESPAWN);uint8_t flag=0;
            if (r) {if (r&0x8000u) flag=*RAM(m,r);else TRY(rom8(m,ref(r)&0xffffffu,&flag));}   /* movea.w d0,a2 / btst #0,(a2) */
            cpu_time(12,r?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
            if (r) cpu_time(4,12,flag&1u?8:10);                                     /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
            if (r && (flag&1u)) cpu_time(20,20,10);                                 /* TONGARA-EXTRAS: 68000 time: addi.w, move.l, bra.w loc_3BCF2 */
            else cpu_time(20,10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_3BC62: move.l, bra.w loc_3BD1A */
            if (r && (flag&1u)) {
                p16(o,Y,(uint16_t)(w16(o,Y)+0x40u));p32(o,0,FB_ROM_LOC_3BCF2);code=FB_ROM_LOC_3BCF2;
            } else {p32(o,0,FB_ROM_LOC_3BD1A);code=FB_ROM_LOC_3BD1A;}          /* loc_3BC62 */
        } else {p32(o,0,FB_ROM_LOC_3BC72);code=FB_ROM_LOC_3BC72;}              /* loc_3BC6C */
    }
    if (code==FB_ROM_LOC_3BD1A) {
        uint8_t *p=obj(m,P1);
        uint16_t d0=(uint16_t)(w16(p,Y)-w16(o,Y)-0x20u);
        cpu_time(8,12,12,8,8,d0>=0x40u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_3BD1A: lea, move.w, sub.w, addi.w, cmpi.w, bhs.s */
        if (d0<0x40u) {
            d0=(uint16_t)(w16(p,X)-w16(o,X));
            cpu_time(12,12,16,o[STATUS]&1u?8:10);                                   /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, btst, beq.s */
            if (o[STATUS]&1u) cpu_time(4);                                          /* TONGARA-EXTRAS: 68000 time: neg.w */
            if (o[STATUS]&1u) d0=neg16(d0);
            cpu_time(8,s16(d0)<0x40?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_3BD42: cmpi.w, blt.s */
            if (s16(d0)>=0x40) {
                cpu_time(12,w16(o,RESPAWN)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
                if (w16(o,RESPAWN)) cpu_time(4,16);                                 /* TONGARA-EXTRAS: 68000 time: movea.w, bset */
                cpu_time(20,10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_3BD54: move.l, bra.w loc_3BC92 */
                uint16_t r=w16(o,RESPAWN);if (r) ref_bset(m,r,0);
                p32(o,0,FB_ROM_LOC_3BC92);code=FB_ROM_LOC_3BC92;
            }
        }
        if (code!=FB_ROM_LOC_3BC92) code=FB_ROM_LOC_3BCF2;                     /* blt / bhs to loc_3BCF2 */
    }
    if (code==FB_ROM_LOC_3BC72) {
        unsigned d0=(unsigned)o[SUBTYPE]&0xfu;
        cpu_time(12,8,8,14,*RAM(m,FB_RAM_LEVEL_TRIGGER_ARRAY+d0)?8:10);             /* TONGARA-EXTRAS: 68000 time: loc_3BC72: move.b, andi.w, lea, tst.b, beq.s */
        if (*RAM(m,FB_RAM_LEVEL_TRIGGER_ARRAY+d0)) cpu_time(20,4,20);               /* TONGARA-EXTRAS: 68000 time: move.l, moveq, jsr Play_SFX */
        if (*RAM(m,FB_RAM_LEVEL_TRIGGER_ARRAY+d0)) {
            p32(o,0,FB_ROM_LOC_3BC92);TRY(sfx(m,h,SFX_DOOR_OPEN));code=FB_ROM_LOC_3BC92;
        } else code=FB_ROM_LOC_3BCF2;
    }
    if (code==FB_ROM_LOC_3BC92) {
        o[0x2e]++;
        cpu_time(16,16,o[0x2e]!=0x80u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_3BC92: addq.b, cmpi.b, bne.s */
        if (o[0x2e]==0x80u) cpu_time(20);                                           /* TONGARA-EXTRAS: 68000 time: move.l */
        if (o[0x2e]==0x80u) p32(o,0,FB_ROM_LOC_3BCF2);
        uint16_t d0=o[0x2e];                                                   /* loc_3BCA4 */
        cpu_time(4,12,16,o[SUBTYPE]&0x10u?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_3BCA4: moveq, move.b, btst, beq.s */
        if (o[SUBTYPE]&0x10u) cpu_time(4);                                          /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16,o[SUBTYPE]&0x20u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_3BCB4: btst, bne.s */
        if (!(o[SUBTYPE]&0x20u)) cpu_time(16,o[SUBTYPE]&0x40u?10:8);                /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (!(o[SUBTYPE]&0x60u)) cpu_time(8,12,12,12,20);                           /* TONGARA-EXTRAS: 68000 time: asr.w, add.w, move.w, lea, jsr Animate_Sprite */
        if (o[SUBTYPE]&0x20u) cpu_time(8);                                          /* TONGARA-EXTRAS: 68000 time: loc_3BCDC: asr.w */
        if (o[SUBTYPE]&0x60u) cpu_time(12,12,12,20);                                /* TONGARA-EXTRAS: 68000 time: loc_3BCDE: add.w, move.w, lea, jsr Animate_Sprite */
        if (o[SUBTYPE]&0x10u) d0=neg16(d0);
        if (o[SUBTYPE]&0x20u) {d0=asr16(d0,1);p16(o,X,(uint16_t)(d0+w16(o,0x44)));TRY(screw_animate(m,o));}   /* loc_3BCDC */
        else if (o[SUBTYPE]&0x40u) {p16(o,X,(uint16_t)(d0+w16(o,0x44)));TRY(screw_animate(m,o));}            /* loc_3BCDE */
        else {d0=asr16(d0,1);p16(o,Y,(uint16_t)(d0+w16(o,0x46)));TRY(screw_animate(m,o));}
        if (!(o[SUBTYPE]&0x60u)) cpu_time(10);                                      /* TONGARA-EXTRAS: 68000 time: bra.s loc_3BCF2 */
        code=FB_ROM_LOC_3BCF2;
    }
    if (code!=FB_ROM_LOC_3BCF2) return S3K_UNMAPPED;
    cpu_time(4,12,8,4,12,4,4,12,20);                                                /* TONGARA-EXTRAS: 68000 time: loc_3BCF2: moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull */
    TRY(solid_box(m,a0,w16(o,X),h));                                           /* loc_3BCF2 */
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jmp Sprite_OnScreen_Test2 */
    return s3k_sprite_onscreen_test2(m,a0,w16(o,0x44));
}

/* ---- Obj_FBZSpinningPole (79772) ------------------------------------------------------------------------------------ */
/* sub_3C010: pose and x offset from the rotation counter at 4(a2) */
static void pole_pose(S3kMemory *m,uint32_t a0,uint32_t a1,const uint8_t *s,int *failed) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);uint8_t d0=s[4],fr,dx;*failed=0;
    cpu_time(20,4,12,d0&0x80u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: sub_3C010: andi.w, moveq, move.b, bmi.s */
    if (!(d0&0x80u)) cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: ori.w */
    cpu_time(14,14,12,14,4,16,p[RENDER]&1u?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_3C024: lsr.b, move.b, move.b, move.b, ext.w, btst, beq.s */
    if (p[RENDER]&1u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,12,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_3C03E: add.w, move.w, rts */
    p16(p,ART,(uint16_t)(w16(p,ART)&0x7fffu));
    if (!(d0&0x80u)) p16(p,ART,(uint16_t)(w16(p,ART)|0x8000u));
    d0=(uint8_t)(d0>>4);                                                       /* lsr.b #4,d0 */
    if (rom8(m,FB_ROM_RAWANI_3C048+d0,&fr)!=S3K_OK || rom8(m,FB_ROM_BYTE_3C058+d0,&dx)!=S3K_OK) {*failed=1;return;}
    p[FRAME]=fr;uint16_t d1=(uint16_t)(int16_t)(int8_t)dx;
    if (p[RENDER]&1u) d1=neg16(d1);
    p16(p,X,(uint16_t)(d1+w16(o,X)));
}
/* sub_3BFA0: one player (a2 = state at $30/$31(a0), d1 = control word) */
static S3kResult pole_player(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t a2,uint16_t d1,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1),*s=RAM(m,a2);uint16_t d0;int failed;(void)h;
    cpu_time(8,s[0]?12:10);                                                         /* TONGARA-EXTRAS: 68000 time: sub_3BFA0: tst.b, beq.w */
    if (s[0]) {
        cpu_time(12,debug_mode(m)?10:12);                                           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
        if (!debug_mode(m)) cpu_time(16,p[ROUTINE]>=4u?10:12);                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
        if (!debug_mode(m) && p[ROUTINE]<4u) cpu_time(12,p[OBJCTRL]&0x80u?10:12);   /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.w */
        if (debug_mode(m) || p[ROUTINE]>=4u || (p[OBJCTRL]&0x80u)) goto loc_3C096;
        cpu_time(10,d1&0x100u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (d1&0x100u) cpu_time(12,12,12,s16((uint16_t)(w16(o,Y)-w16(o,0x36)))>=s16(w16(p,Y))?10:8);/* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmp.w, bge.s */
        if (d1&0x100u) {                                                       /* button_up */
            d0=(uint16_t)(w16(o,Y)-w16(o,0x36));
            if (!(s16(d0)>=s16(w16(p,Y)))) cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: subq.w */
            if (!(s16(d0)>=s16(w16(p,Y)))) p16(p,Y,(uint16_t)(w16(p,Y)-1u));
        }
        cpu_time(10,d1&0x200u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_3BFD8: btst, beq.s */
        if (d1&0x200u) cpu_time(12,12,s16(w16(o,Y))<=s16(w16(p,Y))?10:8);           /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, ble.s */
        if (d1&0x200u) {                                                       /* button_down */
            d0=w16(o,Y);
            if (!(s16(d0)<=s16(w16(p,Y)))) cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: addq.w */
            if (!(s16(d0)<=s16(w16(p,Y)))) p16(p,Y,(uint16_t)(w16(p,Y)+1u));
        }
        cpu_time(4,8,d1&0x70u?10:12);                                               /* TONGARA-EXTRAS: 68000 time: loc_3BFEC: move.w, andi.w, bne.w */
        if ((d1&0x70u)==0) {                                                   /* loc_3BFEC */
            cpu_time(20,18);                                                        /* TONGARA-EXTRAS: 68000 time: addi.b, bsr.s sub_3C010 */
            s[4]=(uint8_t)(s[4]+8u);pole_pose(m,a0,a1,s,&failed);if (failed) return S3K_UNMAPPED;
            cpu_time(4,12,12,20);                                                   /* TONGARA-EXTRAS: 68000 time: loc_3BFFE: moveq, move.b, move.l, jsr Perform_Player_DPLC */
            TRY(s3k_perform_player_dplc(m,a1,p[FRAME]));                       /* loc_3BFFE */
            cpu_time(12,16);                                                        /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
            return S3K_OK;
        }
        cpu_time(16,10,d1&0x400u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_3C068: move.w, btst, beq.s */
        if (d1&0x400u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16,16,16,16,20);                                                   /* TONGARA-EXTRAS: 68000 time: loc_3C078: move.w, move.b, move.b, move.b, bset */
        p16(p,XVEL,0x1000);                                                    /* loc_3C068 */
        if (d1&0x400u) p16(p,XVEL,neg16(w16(p,XVEL)));
        p16(p,YVEL,0xff00);p[YRAD]=0xe;p[XRAD]=7;p[ANIM]=2;p[STATUS]|=ST_ROLL;
loc_3C096:
        cpu_time(12,16,20,20,20,16,20,16,16,16,16);                                 /* TONGARA-EXTRAS: 68000 time: loc_3C096: clr.b, move.b, andi.b, andi.w, bset, move.b, bclr, move.b, move.b, move.b, rts */
        s[0]=0;s[2]=0x1e;p[OBJCTRL]&=0xfcu;p16(p,ART,(uint16_t)(w16(p,ART)&0x7fffu));p[STATUS]|=ST_INAIR;p[JUMPING]=1;
        p[STATUS]&=(uint8_t)~ST_ROLLJUMP;p[FLIPANG]=0;p[SPINDASH]=0;p[DJFLAG]=0;return S3K_OK;
    }
    cpu_time(12,s[2]?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_3C0D0: tst.b, beq.s */
    if (s[2]) cpu_time(16,16);                                                      /* TONGARA-EXTRAS: 68000 time: subq.b, rts */
    if (s[2]) {s[2]--;return S3K_OK;}                                          /* loc_3C0D0 */
    d0=(uint16_t)(w16(p,X)-w16(o,X)+0xcu);
    cpu_time(12,12,8,8,d0>=0x18u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: loc_3C0DC: move.w, sub.w, addi.w, cmpi.w, bhs.w */
    if (d0>=0x18u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_3C19A: rts */
    if (d0>=0x18u) return S3K_OK;
    d0=(uint16_t)(w16(o,Y)-w16(p,Y)+0x10u);
    cpu_time(12,12,12,8,12,d0>=w16(o,0x36)?10:12);                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, sub.w, addi.w, cmp.w, bhs.w */
    if (d0>=w16(o,0x36)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: locret_3C19A: rts */
    if (d0>=w16(o,0x36)) return S3K_OK;
    cpu_time(12,debug_mode(m)?10:12);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (debug_mode(m)) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_3C19A: rts */
    if (debug_mode(m)) return S3K_OK;
    cpu_time(16,p[ROUTINE]>=4u?10:12);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    if (p[ROUTINE]>=4u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_3C19A: rts */
    if (p[ROUTINE]>=4u) return S3K_OK;
    cpu_time(12,p[OBJCTRL]?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if (p[OBJCTRL]) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_3C19A: rts */
    if (p[OBJCTRL]) return S3K_OK;
    cpu_time(16,16,16,20,12,20,20,20,p[STATUS]&ST_ROLL?8:10);                       /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, clr.w, andi.b, move.b, move.b, move.b, bclr, beq.s */
    if (p[STATUS]&ST_ROLL) cpu_time(12,4,16);                                       /* TONGARA-EXTRAS: 68000 time: sub.b, ext.w, add.w */
    p16(p,XVEL,0);p16(p,YVEL,0);p16(p,GVEL,0);p[RENDER]&=0xfcu;
    uint8_t oldr=p[YRAD];p[YRAD]=p[DEFYR];p[XRAD]=p[DEFXR];
    if (p[STATUS]&ST_ROLL) {                                                   /* bclr #Status_Roll,status(a1) / beq */
        p[STATUS]&=(uint8_t)~ST_ROLL;p16(p,Y,(uint16_t)(w16(p,Y)+(uint16_t)(int16_t)(int8_t)(uint8_t)(oldr-p[DEFYR])));
    }
    p16(p,X,w16(o,X));d0=w16(o,Y);                                             /* loc_3C156 */
    cpu_time(20,12,12,d0>=w16(p,Y)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_3C156: move.w, move.w, cmp.w, bhs.s */
    if (d0<w16(p,Y)) cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(20,20,16,16,20,16,12,18);                                              /* TONGARA-EXTRAS: 68000 time: loc_3C16A: bset, bclr, move.b, move.b, andi.b, move.b, move.b, bsr.w sub_3C010 */
    if (d0<w16(p,Y)) p16(p,Y,d0);
    p[STATUS]|=ST_INAIR;p[STATUS]&=(uint8_t)~ST_FACING;p[ANIM]=0;p[OBJCTRL]=3;p[RENDER]&=0xfdu;   /* loc_3C16A */
    s[4]=0xe0;s[0]=1;
    pole_pose(m,a0,a1,s,&failed);if (failed) return S3K_UNMAPPED;
    cpu_time(10,4,12,12,20);                                                        /* TONGARA-EXTRAS: 68000 time: bra.w loc_3BFFE, moveq, move.b, move.l, jsr Perform_Player_DPLC */
    TRY(s3k_perform_player_dplc(m,a1,p[FRAME]));
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    return S3K_OK;
}
static S3kResult spinning_pole(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==FB_ROM_OBJ_FBZSPINNINGPOLE) cpu_time(4,12,12,12,20);                  /* TONGARA-EXTRAS: 68000 time: moveq, move.b, lsl.w, move.w, move.l */
    if (code==FB_ROM_OBJ_FBZSPINNINGPOLE) {p16(o,0x36,(uint16_t)((unsigned)o[SUBTYPE]<<3));p32(o,0,FB_ROM_LOC_3BF68);}
    cpu_time(8,8,12,18);                                                            /* TONGARA-EXTRAS: 68000 time: loc_3BF68: lea, lea, move.w, bsr.s sub_3BFA0 */
    TRY(pole_player(m,a0,P1,a0+0x30u,ctrl1(m),h));                             /* loc_3BF68 */
    cpu_time(8,8,12,18);                                                            /* TONGARA-EXTRAS: 68000 time: addq.w, lea, move.w, bsr.s sub_3BFA0 */
    TRY(pole_player(m,a0,P2,a0+0x31u,ctrl2(m),h));
    cpu_time(12,o[0x30]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[0x30]) cpu_time(16,20,20);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3BF9A: jmp Delete_Sprite_If_Not_In_Range */
    if (o[0x30]) {
        *RAM(m,FB_RAM_SCROLL_FORCE_POSITIONS)=1;p16(RAM(m,FB_RAM_SCROLL_FORCED_X_POS),0,w16(o,X));
        p16(RAM(m,FB_RAM_SCROLL_FORCED_Y_POS),0,w16(obj(m,P1),Y));
    }
    return s3k_delete_sprite_if_not_in_range(m,a0);                            /* loc_3BF9A */
}

/* ---- Obj_FBZPropeller (79967) --------------------------------------------------------------------------------------- */
static S3kResult propeller(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint8_t *o=obj(m,a0);
    if (code==FB_ROM_OBJ_FBZPROPELLER) {
        cpu_time(24,16,20,16,16,16,20,16,8,16,16,12,20);                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ori.b, move.b, move.b, move.w, bset, move.w, lea, move.w, move.w, move.w, move.l */
        p32(o,MAP,FB_ROM_MAP_FBZPROPELLER);p16(o,ART,ARTTILE(ART_FBZOUTDOORS,1,0));o[RENDER]|=4;o[WIDTH]=0x68;o[HEIGHT]=8;
        p16(o,PRIORITY,0x280);o[RENDER]|=0x40;p16(o,CHILDSPR,1);
        p16(o,SUB2X,w16(o,X));p16(o,SUB2X+2,w16(o,Y));p16(o,SUB2X+4,0);p32(o,0,FB_ROM_LOC_3C1EE);
    }
    cpu_time(8,12,16,4,8,22,12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_3C1EE: lea, addq.b, andi.b, moveq, move.b, move.b, jmp Sprite_CheckDeleteTouch3 */
    o[SUB2FRAME]=(uint8_t)((o[SUB2FRAME]+1u)&3u);                              /* loc_3C1EE */
    uint8_t cs;TRY(rom8(m,FB_ROM_COLLISIONSIZES_FBZPROPELLER+o[SUB2FRAME],&cs));o[COLLISION]=cs;
    return s3k_sprite_check_delete_touch3(m,a0);
}

/* ---- Obj_FBZPiston (79998) ------------------------------------------------------------------------------------------ */
static S3kResult piston(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==FB_ROM_OBJ_FBZPISTON) {
        cpu_time(24,16,20,16,16,16,20,4,12,12,12,8,8,12,20);                        /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ori.b, move.b, move.b, move.w, move.w, moveq, move.b, lsl.w, move.w, andi.w, addi.w, move.w, move.l */
        p32(o,MAP,FB_ROM_MAP_FBZPISTON);p16(o,ART,ARTTILE(ART_FBZOUTDOORS+0x36u,1,0));o[RENDER]|=4;o[WIDTH]=0x20;o[HEIGHT]=0x20;
        p16(o,PRIORITY,0x280);p16(o,0x44,w16(o,X));
        uint16_t d0=(uint16_t)((unsigned)o[SUBTYPE]<<3);p16(o,0x34,d0);d0=(uint16_t)(d0&0xff80u);d0=(uint16_t)(d0+0x200u);p16(o,0x36,d0);
        p32(o,0,FB_ROM_LOC_3C2A6);
    }
    uint16_t oldx=w16(o,X);                                                    /* loc_3C2A6 */
    cpu_time(16,12,o[0x30]?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_3C2A6: move.w, tst.b, beq.s */
    if (o[0x30]) {
        p16(o,0x32,(uint16_t)(w16(o,0x32)-2u));
        cpu_time(16,w16(o,0x32)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
        if (!w16(o,0x32)) cpu_time(16,10);                                          /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
        if (!w16(o,0x32)) o[0x30]=0;
    } else {                                                                   /* loc_3C2BE */
        p16(o,0x32,(uint16_t)(w16(o,0x32)+2u));
        cpu_time(16,12,12,w16(o,0x34)!=w16(o,0x32)?10:8);                           /* TONGARA-EXTRAS: 68000 time: loc_3C2BE: addq.w, move.w, cmp.w, bne.s */
        if (w16(o,0x34)==w16(o,0x32)) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: move.b */
        if (w16(o,0x34)==w16(o,0x32)) o[0x30]=1;
    }
    cpu_time(12,4,12,12,4,12,8,4,12,4,4,8,20);                                      /* TONGARA-EXTRAS: 68000 time: loc_3C2D2: move.w, neg.w, add.w, move.w, moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull */
    p16(o,X,(uint16_t)(neg16(w16(o,0x32))+w16(o,0x44)));                       /* loc_3C2D2 */
    TRY(solid_box(m,a0,oldx,h));
    uint16_t d0=(uint16_t)((w16(o,0x44)&0xff80u)-ram16(m,FB_RAM_CAMERA_X_POS_COARSE_BACK));
    cpu_time(12,8,12,12,d0>w16(o,0x36)?10:12);                                      /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmp.w, bhi.w */
    if (!(d0>w16(o,0x36))) cpu_time(12);                                            /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    else cpu_time(12,w16(o,RESPAWN)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_3C316: move.w, beq.s */
    if (d0>w16(o,0x36) && w16(o,RESPAWN)) cpu_time(4,16);                           /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    if (d0>w16(o,0x36)) cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: loc_3C322: jmp Delete_Current_Sprite */
    if (d0>w16(o,0x36)) {clear_respawn(m,o);return del(m,a0);}                 /* loc_3C316 */
    return draw(m,a0);
}

/* ---- Obj_FBZPlatformBlocks (80074) ---------------------------------------------------------------------------------- */
static S3kResult platform_blocks(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==FB_ROM_OBJ_FBZPLATFORMBLOCKS) {
        cpu_time(12,14,8,12,4,22,22,24,16,20,16,20,12,8,14,12,o[SUBTYPE]&0xfu?10:8);/* TONGARA-EXTRAS: 68000 time: move.b, lsr.w, andi.w, move.b, add.w, move.b, move.b, move.l, move.w, ori.b, move.w, move.w, move.b, andi.w, lsl.w, move.w, bne.s */
        if (o[SUBTYPE]&0xfu) cpu_time(20);                                          /* TONGARA-EXTRAS: 68000 time: loc_3C3A2: move.l */
        else cpu_time(20,10);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, bra.w loc_3C3EE */
        uint16_t d0=(uint16_t)(((unsigned)o[SUBTYPE]>>4)&7u);o[FRAME]=(uint8_t)d0;d0=(uint16_t)(d0+d0);uint8_t wv,hv;
        TRY(rom8(m,FB_ROM_BYTE_3C344+d0,&wv));TRY(rom8(m,FB_ROM_BYTE_3C344+d0+1u,&hv));o[WIDTH]=wv;o[HEIGHT]=hv;
        p32(o,MAP,FB_ROM_MAP_FBZPLATFORMBLOCKS);p16(o,ART,ARTTILE(ART_FBZMISC+0x94u,2,0));o[RENDER]|=4;p16(o,PRIORITY,0x280);
        p16(o,0x44,w16(o,X));d0=(uint16_t)(((unsigned)o[SUBTYPE]&0xfu)<<4);p16(o,0x30,d0);
        if (!d0) {p32(o,0,FB_ROM_LOC_3C3EE);code=FB_ROM_LOC_3C3EE;}
        else {p32(o,0,FB_ROM_LOC_3C3A8);code=FB_ROM_LOC_3C3A8;}
    }
    if (code==FB_ROM_LOC_3C3A8) {
        uint16_t py=w16(obj(m,P1),Y),oy=w16(o,Y),d0=(uint16_t)(py-oy);
        cpu_time(12,12,py<oy?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_3C3A8: move.w, sub.w, bcs.s */
        if (py<oy) cpu_time(8,s16(d0)>=-0x28?10:8);                                 /* TONGARA-EXTRAS: 68000 time: loc_3C3C8: cmpi.w, bge.s */
        if (py<oy && s16(d0)<-0x28) cpu_time(12,w16(o,0x32)?8:10);                  /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (py<oy && s16(d0)<-0x28 && w16(o,0x32)) cpu_time(16);                    /* TONGARA-EXTRAS: 68000 time: subq.w */
        if (py>=oy) cpu_time(8,s16(d0)<0x20?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
        if (py>=oy && s16(d0)>=0x20) cpu_time(12,12,w16(o,0x30)==w16(o,0x32)?10:8); /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, beq.s */
        if (py>=oy && s16(d0)>=0x20 && w16(o,0x30)!=w16(o,0x32)) cpu_time(16,10);   /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
        if (py<oy) {                                                           /* bcs.s loc_3C3C8 */
            if (!(s16(d0)>=-0x28) && w16(o,0x32)) p16(o,0x32,(uint16_t)(w16(o,0x32)-8u));
        } else if (!(s16(d0)<0x20)) {
            if (w16(o,0x30)!=w16(o,0x32)) p16(o,0x32,(uint16_t)(w16(o,0x32)+8u));
        }
        d0=w16(o,0x32);                                                        /* loc_3C3D8 */
        cpu_time(12,16,o[STATUS]&1u?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_3C3D8: move.w, btst, beq.s */
        if (o[STATUS]&1u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: loc_3C3E6: add.w, move.w */
        if (o[STATUS]&1u) d0=neg16(d0);
        p16(o,X,(uint16_t)(d0+w16(o,0x44)));code=FB_ROM_LOC_3C3EE;
    }
    if (code!=FB_ROM_LOC_3C3EE) return S3K_UNMAPPED;
    cpu_time(4,12,8,4,12,4,4,12,20);                                                /* TONGARA-EXTRAS: 68000 time: loc_3C3EE: moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull */
    TRY(solid_box(m,a0,w16(o,X),h));                                           /* loc_3C3EE */
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jmp Sprite_OnScreen_Test2 */
    return s3k_sprite_onscreen_test2(m,a0,w16(o,0x44));
}

/* ---- dispatcher ----------------------------------------------------------------------------------------------------- */
S3kResult s3k_fbz_fb_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    Host h={bus,user};*handled=1;
    switch (code) {
    case FB_ROM_OBJ_FBZWIRECAGE:case FB_ROM_LOC_39F58:case FB_ROM_LOC_3A0B0:return wire_cage(m,object,code,&h);
    case FB_ROM_OBJ_FBZWIRECAGESTATIONARY:case FB_ROM_LOC_3A252:return cage_stationary(m,object,code,&h);
    case FB_ROM_OBJ_FBZFLOATINGPLATFORM:case FB_ROM_LOC_3A5DA:return floating_platform(m,object,code,&h);
    case FB_ROM_OBJ_FBZCHAINLINK:case FB_ROM_LOC_3A84C:case FB_ROM_LOC_3AA5A:return chain_link(m,object,code,&h);
    case FB_ROM_OBJ_FBZMAGNETICSPIKEBALL:case FB_ROM_LOC_3B18C:case FB_ROM_LOC_3B1B2:case FB_ROM_LOC_3B1C4:case FB_ROM_LOC_3B1EA:
    case FB_ROM_LOC_3B1FC:case FB_ROM_LOC_3B238:return spike_ball(m,object,code,&h);
    case FB_ROM_OBJ_FBZMAGNETICPLATFORM:case FB_ROM_LOC_3B3C0:case FB_ROM_LOC_3B3EC:case FB_ROM_LOC_3B3FA:case FB_ROM_LOC_3B450:
    case FB_ROM_LOC_3B482:return magnetic_platform(m,object,code,&h);
    case FB_ROM_OBJ_FBZSNAKEPLATFORM:case FB_ROM_OBJ_FBZSNAKEPLATFORMMAIN:case FB_ROM_OBJ_FBZSNAKEPLATFORMWAIT:
    case FB_ROM_OBJ_FBZSNAKEPLATFORMMOVE:case FB_ROM_OBJ_FBZSNAKEPLATFORMSTOPRESTART:return snake_platform(m,object,code,&h);
    case FB_ROM_OBJ_FBZBENTPIPE:case FB_ROM_LOC_3B718:return bent_pipe(m,object,code,&h);
    case FB_ROM_OBJ_FBZROTATINGPLATFORM:case FB_ROM_LOC_3B86A:case FB_ROM_LOC_3B8C2:return rotating_platform(m,object,code,&h);
    case FB_ROM_OBJ_FBZDEZPLAYERLAUNCHER:case FB_ROM_LOC_3B97A:case FB_ROM_LOC_3BA4A:return player_launcher(m,object,code,&h);
    case FB_ROM_OBJ_FBZDISAPPEARINGPLATFORM:case FB_ROM_LOC_3BB08:case FB_ROM_LOC_3BB34:return disappearing_platform(m,object,code,&h);
    case FB_ROM_OBJ_FBZSCREWDOOR:case FB_ROM_LOC_3BC72:case FB_ROM_LOC_3BC92:case FB_ROM_LOC_3BCF2:case FB_ROM_LOC_3BD1A:
        return screw_door(m,object,code,&h);
    case FB_ROM_OBJ_FBZSPINNINGPOLE:case FB_ROM_LOC_3BF68:return spinning_pole(m,object,code,&h);
    case FB_ROM_OBJ_FBZPROPELLER:case FB_ROM_LOC_3C1EE:return propeller(m,object,code);
    case FB_ROM_OBJ_FBZPISTON:case FB_ROM_LOC_3C2A6:return piston(m,object,code,&h);
    case FB_ROM_OBJ_FBZPLATFORMBLOCKS:case FB_ROM_LOC_3C3A8:case FB_ROM_LOC_3C3EE:return platform_blocks(m,object,code,&h);
    case FB_ROM_SPRITE_CHECKDELETETOUCH3:return s3k_sprite_check_delete_touch3(m,object);
    default:break;
    }
    *handled=0;return S3K_OK;
}
