/* End-of-act sequence (sonic3k.asm labels kept in comments):
 *   Obj_EndSignControl and its states, Restore_PlayerControl(2), Change_Act2Sizes
 *   with the Make_LevelSizeObj gradual camera objects;
 *   Obj_EndSign (falling signpost) with Obj_SignpostStub / Obj_SignpostSparkle,
 *   EndSign_CheckPlayerHit / EndSign_CheckWall, Check_TailsEndPose and
 *   Set_PlayerEndingPose;
 *   Obj_LevelResults (tally) and its elements, LevResults_DisplayScore,
 *   LevResults_GetDecimalScore and LevelResults_MoveElement.
 * FixBugs=0: the corrupted d0 after the first EndSign hit is reproduced. */
#include "s3k_amy.h"
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_endsign.h"
#include "s3k_savescreen.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
/* Camera_stored_max_X_pos / Camera_stored_min_X_pos share their RAM with these names. */
#define STORED_MAX_X S3K_RAM_CARRY_HORIZONTAL_STEP
#define STORED_MIN_X S3K_RAM_CARRY_VERTICAL_STEP
enum { RENDER=4,ROUTINE=5,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,CHILDREN=0x16,SUB2_X=0x18,XVEL=0x18,YVEL=0x1a,
       GVEL=0x1c,YRAD=0x1e,XRAD=0x1f,ANIM=0x20,PREV_ANIM=0x21,FRAME=0x22,ANIM_FRAME=0x23,ANIM_TIMER=0x24,COLLISION=0x28,
       STATUS=0x2a,SUBTYPE=0x2c,AIR_LEFT=0x2c,TIMER=0x2e,OBJ_CONTROL=0x2e,ANIM_PTR=0x30,COUNT32=0x32,CALLBACK=0x34,FLAGS38=0x38,
       ORIGIN_X=0x3a,SPIN_DASH=0x3d,SAND3E=0x3e,DEST_X=0x46,PARENT3=0x46,PARENT2=0x48 };
typedef struct { S3kZ80Bus bus;void *user; } EndHost;

static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static void put_ram16(S3kMemory *m,uint32_t a,uint16_t v) {s3k_put16(RAM(m,a),v);}
static uint32_t sext16(uint16_t v) {return (uint32_t)s3k_signed16(v);}
/* Byte/word reads through the full 68000 map (ROM or RAM). */
static S3kResult rd8(S3kMemory *m,uint32_t a,uint8_t *v) {return s3k_read8(m,a,v);}
static S3kResult rd16(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t hi,lo;TRY(rd8(m,a,&hi));TRY(rd8(m,a+1u,&lo));*v=(uint16_t)(hi<<8|lo);return S3K_OK;
}
static S3kResult rd32(S3kMemory *m,uint32_t a,uint32_t *v) {
    uint16_t hi,lo;TRY(rd16(m,a,&hi));TRY(rd16(m,a+2u,&lo));*v=(uint32_t)hi<<16|lo;return S3K_OK;
}
static S3kResult sfx(S3kMemory *m,EndHost *h,uint8_t id) {return s3k_play_sfx(m,id,h->bus,h->user);}
static S3kResult music(S3kMemory *m,EndHost *h,uint8_t id) {return s3k_play_music(m,id,h->bus,h->user);}

/* $34 callbacks reached through Obj_Wait. */
static S3kResult control_do_sign(S3kMemory *m,uint32_t a0);
static S3kResult end_routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)user;(void)counter;
    switch (code) {
    case S3K_ROM_OBJ_ENDSIGNCONTROLDOSIGN:return control_do_sign(m,*address);
    case S3K_ROM_GO_DELETE_SPRITE:return s3k_go_delete_sprite(m,*address);
    }
    return S3K_UNMAPPED;
}
static S3kResult wait(S3kMemory *m,uint32_t a0,EndHost *h) {uint32_t a=a0;uint16_t c=0;return s3k_object_wait(m,&a,&c,end_routine,h);}
static S3kResult setup(S3kMemory *m,uint32_t a0,uint32_t table) {return s3k_set_up_obj_attributes(m,a0,&table,1);}
static S3kResult child1(S3kMemory *m,uint32_t a0,uint32_t table) {unsigned n;return s3k_create_child1_normal(m,a0,&table,&n);}
static S3kResult child6(S3kMemory *m,uint32_t a0,uint32_t table) {unsigned n;return s3k_create_child6_simple(m,a0,&table,&n);}
static S3kResult floor_dist(S3kMemory *m,uint32_t a0,int16_t *d1) {uint8_t angle;return s3k_object_floor_distance(m,a0,0,0,d1,&angle);}

/* ---- Restore_PlayerControl / Restore_PlayerControl2 ------------------------ */
static void restore_player_control(S3kMemory *m,uint32_t a1) {
    uint8_t *p=obj(m,a1);
    if (a1==S3K_RAM_PLAYER_1) cpu_time(8);                                          /* TONGARA-EXTRAS: 68000 time: Restore_PlayerControl: lea (every call for Player_1 enters here) */
    cpu_time(16,20,16,16,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: Restore_PlayerControl2: clr.b, bclr, move.w, clr.b, clr.b, rts */
    p[OBJ_CONTROL]=0;p[STATUS]&=(uint8_t)~2u;p[ANIM]=5;p[PREV_ANIM]=5;p[ANIM_FRAME]=0;p[ANIM_TIMER]=0;
}

/* ---- Change_Act2Sizes / Make_LevelSizeObj --------------------------------- */
static S3kResult change_act2_sizes(S3kMemory *m,uint32_t a0) {
    uint16_t d0=*RAM(m,S3K_RAM_CURRENT_ZONE);
    cpu_time(4,12,8,d0==8u?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: Change_Act2Sizes: moveq, move.b, cmpi.b, beq.w */
    if (d0==8u) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_8405E: rts */
    if (d0==8u) return S3K_OK;                                          /* SOZ1 has its own transition */
    d0=(uint16_t)(d0<<4);
    uint32_t a1=S3K_ROM_LEVELSIZES+8u+d0;uint16_t v;
    TRY(rd16(m,a1,&v));put_ram16(m,STORED_MIN_X,v);
    TRY(rd16(m,a1+2u,&v));put_ram16(m,STORED_MAX_X,v);
    TRY(rd16(m,a1+4u,&v));put_ram16(m,S3K_RAM_CAMERA_STORED_MIN_Y_POS,v);
    TRY(rd16(m,a1+6u,&v));put_ram16(m,S3K_RAM_CAMERA_STORED_MAX_Y_POS,v);put_ram16(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS,v);
    cpu_time(14,12,12,16,16,16,8,12,12,8,(uint8_t)d0==0x10u?10:12);                 /* TONGARA-EXTRAS: 68000 time: lsl.w, lea, lea, move.w, move.w, move.w, move.w, move.w, move.w, cmpi.b, beq.w */
    if ((uint8_t)d0==0x10u) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: locret_8405E: rts */
    else cpu_time(8,10);                                                            /* TONGARA-EXTRAS: 68000 time: Make_LevelSizeObj: lea, jmp CreateChild1_Normal */
    if ((uint8_t)d0==0x10u) return S3K_OK;                              /* cmpi.b #$10,d0: HCZ waits for its event */
    return child1(m,a0,S3K_ROM_CHILD1_ACT2LEVELSIZE);                    /* Make_LevelSizeObj */
}
/* Obj_IncLevEndXGradual / Obj_DecLevStartYGradual / Obj_IncLevEndYGradual */
static S3kResult level_size_object(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint8_t *o=obj(m,a0);uint32_t step=code==S3K_ROM_OBJ_INCLEVENDYGRADUAL?0x8000u:0x4000u;
    uint32_t d1=s3k_be32(o+ANIM_PTR)+step;s3k_put32(o+ANIM_PTR,d1);uint16_t delta=(uint16_t)(d1>>16);
    cpu_time(12,16,16,16,4,4,12);                                                   /* TONGARA-EXTRAS: 68000 time: Obj_IncLevEndXGradual: move.w, move.l, addi.l, move.l, swap, add.w, cmp.w */
    if (code==S3K_ROM_OBJ_INCLEVENDXGRADUAL) {
        uint16_t d0=(uint16_t)(ram16(m,S3K_RAM_CAMERA_MAX_X)+delta);
        cpu_time(d0<ram16(m,STORED_MAX_X)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: bhs.s */
        if (d0<ram16(m,STORED_MAX_X)) cpu_time(12,16);                              /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        if (d0<ram16(m,STORED_MAX_X)) {put_ram16(m,S3K_RAM_CAMERA_MAX_X,d0);return S3K_OK;}
        put_ram16(m,S3K_RAM_CAMERA_MAX_X,ram16(m,STORED_MAX_X));          /* loc_84A6A */
    } else if (code==S3K_ROM_OBJ_DECLEVSTARTXGRADUAL) {
        uint16_t d0=(uint16_t)(ram16(m,S3K_RAM_CAMERA_MIN_X)-delta);
        cpu_time((int16_t)d0>(int16_t)ram16(m,STORED_MIN_X)?8:10);                  /* TONGARA-EXTRAS: 68000 time: ble.s */
        if ((int16_t)d0>(int16_t)ram16(m,STORED_MIN_X)) cpu_time(12,16);            /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        if ((int16_t)d0>(int16_t)ram16(m,STORED_MIN_X)) {put_ram16(m,S3K_RAM_CAMERA_MIN_X,d0);return S3K_OK;}
        put_ram16(m,S3K_RAM_CAMERA_MIN_X,ram16(m,STORED_MIN_X)); /* loc_84A98 */
    } else if (code==S3K_ROM_OBJ_DECLEVSTARTYGRADUAL) {
        uint16_t d0=(uint16_t)(ram16(m,S3K_RAM_CAMERA_MIN_Y)-delta);
        cpu_time((int16_t)d0>(int16_t)ram16(m,S3K_RAM_CAMERA_STORED_MIN_Y_POS)?8:10);/* TONGARA-EXTRAS: 68000 time: ble.s */
        if ((int16_t)d0>(int16_t)ram16(m,S3K_RAM_CAMERA_STORED_MIN_Y_POS)) cpu_time(12,16);/* TONGARA-EXTRAS: 68000 time: move.w, rts */
        if ((int16_t)d0>(int16_t)ram16(m,S3K_RAM_CAMERA_STORED_MIN_Y_POS)) {put_ram16(m,S3K_RAM_CAMERA_MIN_Y,d0);return S3K_OK;}
        put_ram16(m,S3K_RAM_CAMERA_MIN_Y,ram16(m,S3K_RAM_CAMERA_STORED_MIN_Y_POS));   /* loc_84AC6 */
    } else {
        uint16_t d0=(uint16_t)(ram16(m,S3K_RAM_CAMERA_MAX_Y)+delta);
        cpu_time((int16_t)d0<=(int16_t)ram16(m,S3K_RAM_CAMERA_STORED_MAX_Y_POS)?8:10);/* TONGARA-EXTRAS: 68000 time: bgt.s */
        if ((int16_t)d0<=(int16_t)ram16(m,S3K_RAM_CAMERA_STORED_MAX_Y_POS)) cpu_time(12,16);/* TONGARA-EXTRAS: 68000 time: move.w, rts */
        if ((int16_t)d0<=(int16_t)ram16(m,S3K_RAM_CAMERA_STORED_MAX_Y_POS)) {put_ram16(m,S3K_RAM_CAMERA_MAX_Y,d0);return S3K_OK;}
        put_ram16(m,S3K_RAM_CAMERA_MAX_Y,ram16(m,S3K_RAM_CAMERA_STORED_MAX_Y_POS));   /* loc_84AF4 */
    }
    cpu_time(20,12);                                                                /* TONGARA-EXTRAS: 68000 time: loc_84A6A: move.w, jmp Delete_Current_Sprite */
    return s3k_delete_sprite(m,a0);
}

/* ---- Obj_EndSignControl ----------------------------------------------------- */
static S3kResult control_start(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);s3k_put32(o,S3K_ROM_OBJ_ENDSIGNCONTROLWAIT);
    *RAM(m,S3K_RAM_UNKFAA8)=0xff;                                         /* end of level is in effect */
    o[FLAGS38]|=0x10u;p16(o,TIMER,2u*60u-1u);s3k_put32(o+CALLBACK,S3K_ROM_OBJ_ENDSIGNCONTROLDOSIGN);
    return S3K_OK;
}
/* Obj_EndSignControlDoSign */
static S3kResult control_do_sign(S3kMemory *m,uint32_t a0) {
    cpu_time(20,16,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_EndSignControlDoSign: move.l, clr.b, lea, jsr CreateChild6_Simple */
    s3k_put32(obj(m,a0),S3K_ROM_OBJ_ENDSIGNCONTROLAWAITSTART);*RAM(m,S3K_RAM_BOSS_FLAG)=0;
    TRY(child6(m,a0,S3K_ROM_CHILD6_ENDSIGN));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Load_PLC_Raw */
    TRY(s3k_load_plc_raw(m,S3K_ROM_PLC_ENDSIGNSTUFF));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp AfterBoss_Cleanup */
    return s3k_after_boss_cleanup(m);
}
static S3kResult control(S3kMemory *m,uint32_t a0,uint32_t code,EndHost *h) {
    switch (code) {
    case S3K_ROM_OBJ_ENDSIGNCONTROL:
        cpu_time(20,16,20,16,24,16);                                                /* TONGARA-EXTRAS: 68000 time: Obj_EndSignControl: move.l, st, bset, move.w, move.l, rts */
        return control_start(m,a0);
    case S3K_ROM_OBJ_ENDSIGNCONTROLWAIT:
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: Obj_EndSignControlWait: jmp Obj_Wait */
        return wait(m,a0,h);
    case S3K_ROM_OBJ_ENDSIGNCONTROLDOSIGN:return control_do_sign(m,a0);
    case S3K_ROM_OBJ_ENDSIGNCONTROLAWAITSTART:
        cpu_time(12,*RAM(m,S3K_RAM_UNKFAA8)?10:12);                                 /* TONGARA-EXTRAS: 68000 time: Obj_EndSignControlAwaitStart: tst.b, bne.w */
        if (*RAM(m,S3K_RAM_UNKFAA8)) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: locret_8405E: rts */
        if (*RAM(m,S3K_RAM_UNKFAA8)) return S3K_OK;                       /* locret_8405E */
        cpu_time(20,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, jsr Restore_PlayerControl */
        s3k_put32(obj(m,a0),S3K_ROM_OBJ_ENDSIGNCONTROLDOSTART);
        restore_player_control(m,S3K_RAM_PLAYER_1);
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp Restore_PlayerControl2 */
        restore_player_control(m,S3K_RAM_PLAYER_2);return S3K_OK;
    case S3K_ROM_OBJ_ENDSIGNCONTROLDOSTART:
        cpu_time(12,*RAM(m,S3K_RAM_END_OF_LEVEL)?12:10);                            /* TONGARA-EXTRAS: 68000 time: Obj_EndSignControlDoStart: tst.b, beq.w */
        if (!*RAM(m,S3K_RAM_END_OF_LEVEL)) cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: locret_8405E: rts */
        if (!*RAM(m,S3K_RAM_END_OF_LEVEL)) return S3K_OK;                 /* wait for the title card */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Change_Act2Sizes */
        TRY(change_act2_sizes(m,a0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        return s3k_delete_sprite(m,a0);
    }
    return S3K_UNMAPPED;
}

/* ---- Set_PlayerEndingPose / Check_TailsEndPose ---------------------------- */
static void set_player_ending_pose(S3kMemory *m,uint32_t a0,uint32_t a1) {
    uint8_t *p=obj(m,a1),*o=obj(m,a0);
    cpu_time(16,16,16,16,16,16,20,20,20,16);                                        /* TONGARA-EXTRAS: 68000 time: Set_PlayerEndingPose: move.b, move.b, clr.b, clr.w, clr.w, clr.w, bclr, bclr, bclr, rts */
    p[OBJ_CONTROL]=0x81;p[ANIM]=0x13;p[SPIN_DASH]=0;p16(p,XVEL,0);p16(p,YVEL,0);p16(p,GVEL,0);
    o[STATUS]&=(uint8_t)~0x60u;                                           /* bclr #5/#6,status(a0): the signpost, not a1 */
    p[STATUS]&=(uint8_t)~0x20u;                                           /* Status_Push */
}
static S3kResult check_tails_end_pose(S3kMemory *m,uint32_t a0) {
    cpu_time(12,*RAM(m,S3K_RAM_UNKFAA8)?12:10);                                     /* TONGARA-EXTRAS: 68000 time: Check_TailsEndPose: tst.b, beq.w */
    if (!*RAM(m,S3K_RAM_UNKFAA8)) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: locret_8661C: rts */
    if (!*RAM(m,S3K_RAM_UNKFAA8)) return S3K_OK;
    cpu_time(16,*RAM(m,S3K_RAM_CURRENT_ZONE)!=3u?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)==3u) cpu_time(8,18);                           /* TONGARA-EXTRAS: 68000 time: lea, bsr.w Set_PlayerEndingPose */
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)==3u) set_player_ending_pose(m,a0,S3K_RAM_PLAYER_1);
    uint8_t *o=obj(m,a0),*p=obj(m,S3K_RAM_PLAYER_2);                      /* loc_8694A */
    int stop=(o[FLAGS38]&0x80u) || (p[STATUS]&0x80u) || (p[STATUS]&2u) || p[ROUTINE]>=6u;
    cpu_time(16,(o[FLAGS38]&0x80u)?10:12);                                          /* TONGARA-EXTRAS: 68000 time: loc_8694A: btst, bne.w */
    if (!(o[FLAGS38]&0x80u)) cpu_time(8,16,(p[STATUS]&0x80u)?10:12);                /* TONGARA-EXTRAS: 68000 time: lea, btst, bne.w */
    int gone=(o[FLAGS38]&0x80u) || (p[STATUS]&0x80u);                               /* TONGARA-EXTRAS: 68000 time: for the costs */
    if (!gone) cpu_time(16,(p[STATUS]&2u)?10:12);                                   /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (!gone && !(p[STATUS]&2u)) cpu_time(16,p[ROUTINE]>=6u?10:12);                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    if (stop) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: locret_8661C: rts */
    else cpu_time(20,16,10);                                                        /* TONGARA-EXTRAS: 68000 time: bset, clr.b, jmp Set_PlayerEndingPose */
    if (stop) return S3K_OK;
    o[FLAGS38]|=0x80u;*RAM(m,S3K_RAM_CTRL_2_LOCKED)=0;
    set_player_ending_pose(m,a0,S3K_RAM_PLAYER_2);return S3K_OK;
}

/* ---- Obj_EndSign helpers ---------------------------------------------------- */
/* Check_PlayerInRange (EndSign_Range): d0 = Tails word << 16 | Sonic word. */
S3kResult s3k_check_player_in_range(S3kMemory *m,uint32_t a0,uint32_t range,uint32_t *d0) {
    uint8_t *o=obj(m,a0);uint16_t r[4];
    for (unsigned i=0;i<4u;i++) TRY(rd16(m,range+2u*i,&r[i]));
    uint16_t d3=(uint16_t)(w16(o,X)+r[0]),d5=(uint16_t)(d3+r[1]),d4=(uint16_t)(w16(o,0x14)+r[2]),d6=(uint16_t)(d4+r[3]);
    uint32_t result=0;const uint32_t players[2]={S3K_RAM_PLAYER_2,S3K_RAM_PLAYER_1};
    cpu_time(4,8,12,12,12,12,8,4,8,8,4,8,18);                                       /* TONGARA-EXTRAS: 68000 time: Check_PlayerInRange: moveq to bsr.w sub_8592C */
    for (unsigned i=0;i<2u;i++) {
        if (i) cpu_time(4,8,12,12);                                                 /* TONGARA-EXTRAS: 68000 time: swap, lea, move.w, move.w */
        if (i) result=(result<<16|result>>16)&0xffffffffu;                /* swap d0 */
        uint8_t *p=obj(m,players[i]);uint16_t d1=w16(p,X),d2=w16(p,0x14);
        int left=d1<d3,right=!left && d1>=d5,above=!left && !right && d2<d4,below=!left && !right && !above && d2>=d6; /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(4,left?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: sub_8592C: cmp.w, blo.s */
        if (!left) cpu_time(4,right?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
        if (!left && !right) cpu_time(4,above?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
        if (!left && !right && !above) cpu_time(4,below?10:8);                      /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
        if (!left && !right && !above && !below) cpu_time(4);                       /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (d1>=d3 && d1<d5 && d2>=d4 && d2<d6) result=(result&0xffff0000u)|(players[i]&0xffffu);   /* sub_8592C */
    }
    *d0=result;return S3K_OK;
}
/* sub_83A70: one player's hit. a1 is the movea.w-extended word, so a corrupted
 * d0 can point into ROM. d0 is updated with what the source leaves there. */
static S3kResult end_sign_hit(S3kMemory *m,uint32_t a0,uint32_t *d0,EndHost *h) {
    uint32_t a1=sext16((uint16_t)*d0);uint8_t anim;uint16_t yvel,x1;
    TRY(rd8(m,a1+ANIM,&anim));
    cpu_time(4,16,anim!=2u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: sub_83A70: movea.w, cmpi.b, bne.s */
    if (anim!=2u) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: locret_83ABC: rts */
    if (anim!=2u) return S3K_OK;                                          /* only while jumping */
    TRY(rd16(m,a1+YVEL,&yvel));
    cpu_time(12,(yvel&0x8000u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (!(yvel&0x8000u)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: locret_83ABC: rts */
    if (!(yvel&0x8000u)) return S3K_OK;                                   /* and moving upwards */
    uint8_t *o=obj(m,a0);o[ANIM]=0x20;
    TRY(rd16(m,a1+X,&x1));uint16_t dx=(uint16_t)(w16(o,X)-x1);
    cpu_time(16,12,12,dx?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.w, sub.w, bne.s */
    if (!dx) cpu_time(4);                                                           /* TONGARA-EXTRAS: 68000 time: moveq */
    if (!dx) dx=8;                                                        /* loc_83A92 */
    p16(o,XVEL,(uint16_t)(dx<<4));p16(o,YVEL,(uint16_t)-0x200);
    cpu_time(14,12,16,4,20);                                                        /* TONGARA-EXTRAS: 68000 time: loc_83A92: lsl.w, move.w, move.w, moveq, jsr Play_SFX */
    TRY(sfx(m,h,(uint8_t)S3K_ROM_SFX_SIGNPOST));
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
    TRY(child6(m,a0,S3K_ROM_CHILD6_ENDSIGNSCORE));
    cpu_time(4,4,12);                                                               /* TONGARA-EXTRAS: 68000 time: moveq, movea.l, jmp HUD_AddToScore */
    TRY(s3k_hud_add_to_score(m,10,h->bus,h->user));                       /* 100 points */
    /* HUD_AddToScore leaves the score in d0 (move.l (a3),d0); the 1-up path only
     * replaces its low word with mus_ExtraLife, so the high word is the score's. */
    uint32_t score=s3k_be32(RAM(m,S3K_RAM_SCORE));
    *d0=score;
    return S3K_OK;
}
/* EndSign_CheckPlayerHit */
static S3kResult end_sign_check_player_hit(S3kMemory *m,uint32_t a0,EndHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: EndSign_CheckPlayerHit: tst.b, bne.s */
    if (o[ANIM]) cpu_time(16,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_83AB8: subq.b, rts */
    if (o[ANIM]) {o[ANIM]=(uint8_t)(o[ANIM]-1u);return S3K_OK;}         /* loc_83AB8 */
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Check_PlayerInRange */
    uint32_t d0;TRY(s3k_check_player_in_range(m,a0,S3K_ROM_ENDSIGN_RANGE,&d0));
    cpu_time(4,d0?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: tst.l, beq.s */
    if (!d0) cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: locret_83ABC: rts */
    if (!d0) return S3K_OK;
    cpu_time(4,(d0&0xffffu)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (d0&0xffffu) cpu_time(18);                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_83A70 */
    if (d0&0xffffu) TRY(end_sign_hit(m,a0,&d0,h));                       /* Sonic; d0 corrupted afterwards (FixBugs=0) */
    d0=(d0<<16|d0>>16)&0xffffffffu;                                       /* loc_83A6A */
    cpu_time(4,4,(d0&0xffffu)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_83A6A: swap, tst.w, beq.s */
    if (!(d0&0xffffu)) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_83ABC: rts */
    if (!(d0&0xffffu)) return S3K_OK;
    return end_sign_hit(m,a0,&d0,h);
}
/* EndSign_CheckWall */
static S3kResult end_sign_check_wall(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint16_t d0=ram16(m,S3K_RAM_CAMERA_X);int16_t d1;uint8_t angle;int bounce;
    uint16_t reach=dcrsdk_locked_view_reach(m);       /* TONGARA-EXTRAS: WIDESCREEN, as far as the players may go */
    cpu_time(12,12,(w16(o,XVEL)&0x8000u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: EndSign_CheckWall: move.w, tst.w, bmi.s */
    if (!(w16(o,XVEL)&0x8000u)) {
        d0=(uint16_t)(d0+0x128u+reach);
        bounce=d0<w16(o,X);
        int walled=!bounce;                                                         /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(8,12,bounce?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: addi.w, cmp.w, blo.s */
        if (walled) cpu_time(4,20);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr ObjCheckRightWallDist */
        if (!bounce) {TRY(s3k_object_wall_distance(m,a0,0x20,0,0,&d1,&angle));bounce=d1<0;}
        if (walled) cpu_time(4,bounce?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (walled && !bounce) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: rts */
    } else {
        d0=(uint16_t)(d0+0x18u-reach);                                    /* loc_83AE8 */
        bounce=d0>w16(o,X);
        int walled=!bounce;                                                         /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(8,12,bounce?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_83AE8: addi.w, cmp.w, bhi.s */
        if (walled) cpu_time(4,20);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr ObjCheckLeftWallDist */
        if (!bounce) {TRY(s3k_object_wall_distance(m,a0,(uint16_t)-0x20,1,0,&d1,&angle));bounce=d1<0;}
        if (walled) cpu_time(4,bounce?8:10);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if (walled && !bounce) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: locret_83B02: rts */
    }
    if (bounce) cpu_time(16,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_83AFE: neg.w, rts */
    if (bounce) p16(o,XVEL,(uint16_t)-w16(o,XVEL));                       /* loc_83AFE */
    return S3K_OK;
}

/* ---- Obj_EndSign routines --------------------------------------------------- */
static S3kResult end_sign_init(S3kMemory *m,uint32_t a0,int *allocated,EndHost *h) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: Obj_EndSignInit: lea, jsr SetUp_ObjAttributesSlotted */
    uint32_t table=S3K_ROM_OBJSLOT_ENDSIGNS;TRY(s3k_set_up_obj_attributes_slotted(m,a0,&table,allocated));
    if (!*allocated) return S3K_OK;                                       /* addq.w #8,sp */
    uint8_t *o=obj(m,a0);
    cpu_time(16,(obj(m,S3K_RAM_PLAYER_1)[ART]&0x80u)?8:10);                         /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (obj(m,S3K_RAM_PLAYER_1)[ART]&0x80u) cpu_time(20);                           /* TONGARA-EXTRAS: 68000 time: bset */
    if (obj(m,S3K_RAM_PLAYER_1)[ART]&0x80u) o[ART]|=0x80u;               /* same priority as Sonic */
    cpu_time(12,16,16,24,16,ram16(m,S3K_RAM_PLAYER_MODE)==3u?8:10);                 /* TONGARA-EXTRAS: 68000 time: loc_837EE: move.w, move.b, move.b, move.l, cmpi.w, bne.s */
    if (ram16(m,S3K_RAM_PLAYER_MODE)==3u) cpu_time(24);                             /* TONGARA-EXTRAS: 68000 time: move.l */
    put_ram16(m,S3K_RAM_SIGNPOST_ADDR,(uint16_t)a0);                      /* loc_837EE */
    o[XRAD]=0x18;o[YRAD]=0x1e;
    s3k_put32(o+ANIM_PTR,ram16(m,S3K_RAM_PLAYER_MODE)==3u?S3K_ROM_ANIRAW_ENDSIGNS2:S3K_ROM_ANIRAW_ENDSIGNS1);
    cpu_time(12,8,12,4,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_83816: move.w, subi.w, move.w, moveq, jsr Play_SFX */
    p16(o,0x14,(uint16_t)(ram16(m,S3K_RAM_CAMERA_Y)-0x20u));             /* loc_83816: top of screen */
    TRY(sfx(m,h,(uint8_t)S3K_ROM_SFX_SIGNPOST));
    cpu_time(8,10);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
    return child1(m,a0,S3K_ROM_CHILD1_ENDSIGNSTUB);
}
static S3kResult end_sign_fall(S3kMemory *m,uint32_t a0,EndHost *h) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    vints=*RAM(m,S3K_RAM_VINT_COUNT+3u);                                            /* TONGARA-EXTRAS: 68000 time: the move.b's read */
    cpu_time(12,8,(vints&3u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_EndSignFall: move.b, andi.b, bne.s */
    if (!(vints&3u)) cpu_time(8,18);                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (!(vints&3u)) TRY(child6(m,a0,S3K_ROM_CHILD6_ENDSIGNSPARKLE));               /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (!(*RAM(m,S3K_RAM_VINT_COUNT+3u)&3u)) TRY(child6(m,a0,S3K_ROM_CHILD6_ENDSIGNSPARKLE));
#endif
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_83844: bsr.w EndSign_CheckPlayerHit */
    TRY(end_sign_check_player_hit(m,a0,h));                               /* loc_83844 */
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: addi.w, jsr MoveSprite2 */
    uint8_t *o=obj(m,a0);p16(o,YVEL,(uint16_t)(w16(o,YVEL)+0x0cu));
    s3k_move_sprite2((S3kObject *)(void *)o);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w EndSign_CheckWall */
    TRY(end_sign_check_wall(m,a0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
    {uint32_t a=a0;uint16_t c=0;TRY(s3k_animate_raw(m,&a,&c,end_routine,h));}
    uint16_t limit=(uint16_t)(ram16(m,S3K_RAM_CAMERA_Y)+0x50u);
    cpu_time(12,8,12,limit>w16(o,0x14)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bhi.s */
    if (limit>w16(o,0x14)) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_838BC: rts */
    if (limit>w16(o,0x14)) return S3K_OK;                                 /* too far up the screen */
    cpu_time(12,(w16(o,YVEL)&0x8000u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
    if (w16(o,YVEL)&0x8000u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_838BC: rts */
    if (w16(o,YVEL)&0x8000u) return S3K_OK;                               /* still rising */
    int landed=0;
    cpu_time(16,*RAM(m,S3K_RAM_CURRENT_ZONE)==8u?8:10);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)==8u) {                               /* Sandopolis 1 sand */
        uint16_t d0=w16(o,X)<0x4210u?0:2;
        cpu_time(4,16,d0?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, blo.s */
        if (d0) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(12,w16(o,SAND3E)!=d0?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_83884: cmp.w, beq.s */
        if (w16(o,SAND3E)!=d0) cpu_time(12,22);                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
        if (w16(o,SAND3E)!=d0) {                                          /* loc_83884 */
            p16(o,SAND3E,d0);uint16_t pr;TRY(rd16(m,S3K_ROM_WORD_838BE+d0,&pr));p16(o,PRIORITY,pr);
        }
        cpu_time(16,w16(o,0x14)>=0x9f2u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_83894: cmpi.w, bhs.s */
        if (w16(o,0x14)>=0x9f2u) landed=1;                                /* loc_83894 */
    }
    if (!landed) {                                                        /* loc_8389C */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8389C: jsr ObjCheckFloorDist */
        int16_t d1;TRY(floor_dist(m,a0,&d1));
        cpu_time(4,d1>=0?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if (d1>=0) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_838BC: rts */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: add.w */
        if (d1>=0) return S3K_OK;
        p16(o,0x14,(uint16_t)(w16(o,0x14)+(uint16_t)d1));
    }
    cpu_time(16,20,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: loc_838AA: move.b, bset, move.w, rts */
    o[ROUTINE]=4;o[FLAGS38]|=1u;p16(o,TIMER,0x40);return S3K_OK;          /* loc_838AA */
}
static S3kResult end_sign_landed(S3kMemory *m,uint32_t a0,EndHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(16,(o[FLAGS38]&1u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: Obj_EndSignLanded: btst, beq.s */
    if (!(o[FLAGS38]&1u)) cpu_time(16,16,16,16);                                    /* TONGARA-EXTRAS: 68000 time: loc_838FA: move.b, move.b, move.w, rts */
    if (!(o[FLAGS38]&1u)) {                                               /* loc_838FA: hidden monitor bounce */
        o[ROUTINE]=2;o[ANIM]=0x20;p16(o,YVEL,(uint16_t)-0x200);return S3K_OK;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
    {uint32_t a=a0;uint16_t c=0;TRY(s3k_animate_raw(m,&a,&c,end_routine,h));}
    uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
    if (!(t&0x8000u)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(t&0x8000u)) return S3K_OK;
    cpu_time(16,16,16,16,4,12,22,16,16);                                            /* TONGARA-EXTRAS: 68000 time: loc_838D6: move.b, st, clr.w, clr.w, moveq, move.b, move.b, st, rts */
    o[ROUTINE]=6;*RAM(m,S3K_RAM_UNKFABE)=0xff;p16(o,XVEL,0);p16(o,YVEL,0);   /* loc_838D6 */
    TRY(rd8(m,S3K_ROM_FRAMEARRAY_ENDSIGN+*RAM(m,S3K_RAM_PLAYER_MODE+1u),&o[FRAME]));
    *RAM(m,S3K_RAM_CTRL_2_LOCKED)=0xff;return S3K_OK;
}
static S3kResult end_sign_results(S3kMemory *m,uint32_t a0) {
    cpu_time(8,16,(obj(m,S3K_RAM_PLAYER_1)[STATUS]&2u)?10:8);                       /* TONGARA-EXTRAS: 68000 time: Obj_EndSignResults: lea, btst, bne.s */
    if (obj(m,S3K_RAM_PLAYER_1)[STATUS]&2u) cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: rts */
    if (obj(m,S3K_RAM_PLAYER_1)[STATUS]&2u) return S3K_OK;                /* wait for the player to land */
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, jsr Set_PlayerEndingPose */
    obj(m,a0)[ROUTINE]=8;set_player_ending_pose(m,a0,S3K_RAM_PLAYER_1);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    uint32_t a1;uint16_t counter;int found;TRY(s3k_allocate_object(m,&a1,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (found) cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (found) s3k_put32(obj(m,a1),S3K_ROM_OBJ_LEVELRESULTS);
    return S3K_OK;
}
static S3kResult end_sign_after(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);int clear=1;
    cpu_time(16,*RAM(m,S3K_RAM_CURRENT_ZONE)!=0x0bu?10:8);                          /* TONGARA-EXTRAS: 68000 time: Obj_EndSignAfter: cmpi.b, bne.s */
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)==0x0bu) {                            /* Death Egg: keep falling without floor */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        int16_t d1;TRY(floor_dist(m,a0,&d1));
        cpu_time(4,!d1?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (d1) cpu_time(d1<0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: bmi.s */
        if (d1>0) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        if (d1<=0) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_83956: add.w */
        if (d1>0) {
            s3k_move_sprite((S3kObject *)(void *)o);clear=0;
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.w */
        }
        else p16(o,0x14,(uint16_t)(w16(o,0x14)+(uint16_t)d1));          /* loc_83956 */
    }
    if (clear) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_8395A: clr.w */
    if (clear) p16(o,YVEL,0);                                             /* loc_8395A */
    uint16_t d0=(uint16_t)((w16(o,X)&0xff80u)-ram16(m,S3K_RAM_CAMERA_X_COARSE_BACK));   /* loc_8395E */
    cpu_time(12,8,12,8,d0>0x280u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_8395E: move.w, andi.w, sub.w, cmpi.w, bhi.s */
    if (d0<=0x280u) {
        d0=(uint16_t)(w16(o,0x14)-ram16(m,S3K_RAM_CAMERA_Y)+0x80u);
        cpu_time(12,12,8,8,d0>0x200u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhi.s */
        if (d0<=0x200u) cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: jmp Check_TailsEndPose */
        if (d0<=0x200u) return check_tails_end_pose(m,a0);
    }
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_83988: lea, jsr Load_PLC_Raw */
    TRY(s3k_load_plc_raw(m,S3K_ROM_PLC_SPIKES_SPRINGS));                  /* loc_83988 */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Remove_From_TrackingSlot */
    TRY(s3k_remove_from_tracking_slot(m,a0));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
    return s3k_go_delete_sprite(m,a0);
}
static S3kResult end_sign(S3kMemory *m,uint32_t a0,EndHost *h) {
    if (obj(m,a0)[ROUTINE]<=8u && !(obj(m,a0)[ROUTINE]&1u)) cpu_time(4,12,14,22);   /* TONGARA-EXTRAS: 68000 time: Obj_EndSign: moveq, move.b, move.w, jsr */
    switch (obj(m,a0)[ROUTINE]) {
    case 0: {int allocated;TRY(end_sign_init(m,a0,&allocated,h));if (!allocated) return S3K_OK;break;}
    case 2:TRY(end_sign_fall(m,a0,h));break;
    case 4:TRY(end_sign_landed(m,a0,h));break;
    case 6:TRY(end_sign_results(m,a0));break;
    case 8:TRY(end_sign_after(m,a0));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
    uint32_t table=dcrsdk_amy_signpost_dplc(m,a0,S3K_ROM_PLCPTR_ENDSIGNS);TRY(s3k_perform_dplc(m,a0,&table));   /* AMY: her face */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}

/* ---- Obj_SignpostSparkle / Obj_SignpostStub -------------------------------- */
static S3kResult sparkle(S3kMemory *m,uint32_t a0,uint32_t code,EndHost *h) {
    uint8_t *o=obj(m,a0);
    if (code==S3K_ROM_OBJ_SIGNPOSTSPARKLE) {
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: Obj_SignpostSparkle: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_ROM_OBJDAT_SIGNPOSTSPARKLE));
        cpu_time(16,(obj(m,S3K_RAM_PLAYER_1)[ART]&0x80u)?8:10);                     /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (obj(m,S3K_RAM_PLAYER_1)[ART]&0x80u) cpu_time(20);                       /* TONGARA-EXTRAS: 68000 time: bset */
        if (obj(m,S3K_RAM_PLAYER_1)[ART]&0x80u) o[ART]|=0x80u;
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_839B8: move.l, jsr Random_Number */
        s3k_put32(o,S3K_ROM_OBJ_SIGNPOSTSPARKLEMAIN);                     /* loc_839B8 */
        uint32_t seed=s3k_be32(RAM(m,S3K_RAM_RNG_SEED));uint32_t d0=s3k_random_number(&seed);s3k_put32(RAM(m,S3K_RAM_RNG_SEED),seed);
        p16(o,0x14,(uint16_t)(w16(o,0x14)+(uint16_t)((d0&0x1fu)-0x10u)));
        p16(o,ORIGIN_X,w16(o,X));p16(o,XVEL,0x1000);p16(o,TIMER,0x20);s3k_put32(o+CALLBACK,S3K_ROM_GO_DELETE_SPRITE);
        cpu_time(8,8,16,20,16,16,24);                                               /* TONGARA-EXTRAS: 68000 time: andi.w, subi.w, add.w, move.w, move.w, move.w, move.l */
    }
    uint16_t d0=0x400;                                                    /* Obj_SignpostSparkleMain */
    cpu_time(8,12,12,w16(o,X)<w16(o,ORIGIN_X)?10:8);                                /* TONGARA-EXTRAS: 68000 time: Obj_SignpostSparkleMain: move.w, move.w, cmp.w, blo.s */
    if (w16(o,X)>=w16(o,ORIGIN_X)) cpu_time(4);                                     /* TONGARA-EXTRAS: 68000 time: neg.w */
    if (w16(o,X)>=w16(o,ORIGIN_X)) d0=(uint16_t)-0x400;
    uint16_t v=(uint16_t)(w16(o,XVEL)+d0);p16(o,XVEL,v);                  /* loc_839FA: rotation around the sign */
    cpu_time(8,16,(v&0x8000u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_839FA: move.w, add.w, bpl.s */
    if (v&0x8000u) cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_83A08: move.w, jsr MoveSprite2 */
    p16(o,PRIORITY,(v&0x8000u)?0x380:0x280);
    s3k_move_sprite2((S3kObject *)(void *)o);
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSST */
    {uint32_t a=a0;uint16_t c=0;TRY(s3k_animate_raw_no_sst(m,&a,S3K_ROM_ANIRAW_SIGNPOSTSPARKLE,&c,end_routine,h));}
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
    TRY(wait(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
static S3kResult stub(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint8_t *o=obj(m,a0);
    if (code==S3K_ROM_OBJ_SIGNPOSTSTUB) {
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: Obj_SignpostStub: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_ROM_OBJDAT_SIGNPOSTSTUB));
        cpu_time(20,16,(obj(m,S3K_RAM_PLAYER_1)[ART]&0x80u)?8:10);                  /* TONGARA-EXTRAS: 68000 time: move.l, btst, beq.s */
        if (obj(m,S3K_RAM_PLAYER_1)[ART]&0x80u) cpu_time(20);                       /* TONGARA-EXTRAS: 68000 time: bset */
        s3k_put32(o,S3K_ROM_OBJ_SIGNPOSTSTUBMAIN);
        if (obj(m,S3K_RAM_PLAYER_1)[ART]&0x80u) o[ART]|=0x80u;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: Obj_SignpostStubMain: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));                                /* Obj_SignpostStubMain */
    uint32_t a1=sext16(w16(o,PARENT3));uint8_t *p=obj(m,a1);              /* Child_GetPriority */
    cpu_time(20,12,20,16,(p[ART]&0x80u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: jsr Child_GetPriority: movea.w, bclr, btst, beq.s */
    if (p[ART]&0x80u) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(20,16,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_85A72: move.w, rts, jmp Child_Draw_Sprite */
    o[ART]&=0x7fu;
    if (p[ART]&0x80u) o[ART]|=0x80u;
    p16(o,PRIORITY,w16(p,PRIORITY));
    return s3k_child_draw_sprite(m,a0);
}

/* ---- Obj_LevelResults ------------------------------------------------------- */
static S3kResult results_init(S3kMemory *m,uint32_t a0,EndHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_2DAE6: moveq, jsr Play_Music */
    TRY(music(m,h,(uint8_t)S3K_SOUND_CMD_FADE_OUT));
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,S3K_ROM_ARTKOSM_RESULTSGENERAL,0x520u*32u));
    uint32_t a1=S3K_ROM_TITLE_CARD_NUM2_ART;uint16_t d0=0xffff;
    int lrz=ram16(m,S3K_RAM_ZONE_ACT)==0x1600u,act2=*RAM(m,S3K_RAM_APPARENT_ACT)!=0; /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(12,4,16,lrz?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: lea, moveq, cmpi.w, beq.s */
    if (!lrz) cpu_time(12,act2?10:8);                                               /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!lrz && !act2) cpu_time(12,4);                                              /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    if (ram16(m,S3K_RAM_ZONE_ACT)!=0x1600u && !*RAM(m,S3K_RAM_APPARENT_ACT)) {a1=S3K_ROM_TITLE_CARD_NUM1_ART;d0=0;}
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: loc_2DB1C: move.w, move.w, jsr Queue_Kos_Module */
    p16(o,SUBTYPE,d0);                                                    /* loc_2DB1C */
    TRY(s3k_queue_kos_module(m,a1,0x568u*32u));
    a1=S3K_ROM_ARTKOSM_RESULTSSONIC;uint16_t mode=ram16(m,S3K_RAM_PLAYER_MODE);
    cpu_time(12,16,mode<=1u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: lea, cmpi.w, bls.s */
    if (mode>1u) cpu_time(12,16,mode==3u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: lea, cmpi.w, beq.s */
    int tails=(*RAM(m,S3K_RAM_GRAPHICS_FLAGS)&0x80u)!=0;                            /* TONGARA-EXTRAS: 68000 time: for the costs */
    if (mode>1u && mode!=3u) cpu_time(12,12,tails?8:10);                            /* TONGARA-EXTRAS: 68000 time: lea, tst.b, bpl.s */
    if (mode>1u && mode!=3u && tails) cpu_time(12);                                 /* TONGARA-EXTRAS: 68000 time: lea */
    if (mode>1u) {
        a1=S3K_ROM_ARTKOSM_RESULTSKNUCKLES;
        if (mode!=3u) {a1=S3K_ROM_ARTKOSM_RESULTSMILES;if (*RAM(m,S3K_RAM_GRAPHICS_FLAGS)&0x80u) a1=S3K_ROM_ARTKOSM_RESULTSTAILS;}
    }
    cpu_time(8,12,w16(o,SUBTYPE)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_2DB58: move.w, tst.w, beq.s */
    if (w16(o,SUBTYPE)) cpu_time(8);                                                /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2DB66: jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,a1,w16(o,SUBTYPE)?0x5a0u*32u:0x578u*32u));   /* loc_2DB58 */
    *RAM(m,S3K_RAM_HUD_TIMER_UPDATE)=0;
    uint16_t t=(uint16_t)(*RAM(m,S3K_RAM_TIMER_MINUTE)*60u+*RAM(m,S3K_RAM_TIMER_SECOND));
    cpu_time(16,4,12);                                                              /* TONGARA-EXTRAS: 68000 time: clr.b, moveq, move.b */
    cpu_mulu(60,4);                                                                 /* TONGARA-EXTRAS: 68000 time: mulu.w */
    cpu_time(4,12,4,8,t!=9u+59u*10u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: moveq, move.b, add.w, cmpi.w, bne.s */
    if (t==9u+59u*10u) cpu_time(16,10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
    if (t==9u+59u*10u) put_ram16(m,S3K_RAM_TIME_BONUS_COUNTDOWN,10000);    /* 9:59 */
    else {
        cpu_divu(t,30,4);                                                           /* TONGARA-EXTRAS: 68000 time: loc_2DB90: divu.w */
        cpu_time(4,4,t/30u<7u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: moveq, cmp.w, blo.s */
        if (t/30u>=7u) cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(4,8,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_2DB9C: add.w, lea, move.w */
        uint16_t q=(uint16_t)(t/30u);if (q>=7u) q=7;                      /* loc_2DB90 */
        uint16_t bonus;TRY(rd16(m,S3K_ROM_TIMEBONUS+2u*q,&bonus));put_ram16(m,S3K_RAM_TIME_BONUS_COUNTDOWN,bonus);
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2DBA8: move.w */
    cpu_mulu(10,4);                                                                 /* TONGARA-EXTRAS: 68000 time: mulu.w */
    cpu_time(12,16,16,16,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, move.w, move.w, addq.b, rts */
    put_ram16(m,S3K_RAM_RING_BONUS_COUNTDOWN,(uint16_t)(ram16(m,S3K_RAM_RING_COUNT)*10u));   /* loc_2DBA8 */
    put_ram16(m,S3K_RAM_TOTAL_BONUS_COUNTUP,0);
    p16(o,TIMER,6u*60u);p16(o,ANIM_PTR,0x0c);o[ROUTINE]=(uint8_t)(o[ROUTINE]+2u);return S3K_OK;
}
static S3kResult results_create(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,*RAM(m,S3K_RAM_KOS_MODULES_LEFT)?10:8);                             /* TONGARA-EXTRAS: 68000 time: loc_2DBCA: tst.b, bne.s */
    if (*RAM(m,S3K_RAM_KOS_MODULES_LEFT)) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,S3K_RAM_KOS_MODULES_LEFT)) return S3K_OK;                 /* wait for the art */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
    uint32_t a1;uint16_t d0;int found;TRY(s3k_allocate_object_after(m,a0,&a1,&d0,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (!found) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
    if (!found) return S3K_OK;
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    uint32_t a2=S3K_ROM_OBJARRAY_LEVRESULTS;
    for (unsigned d1=0;d1<12u;d1++) {                                     /* loc_2DBDE */
        cpu_time(20,16,16,16,16,16,16,8,12,16,24,12,20);                            /* TONGARA-EXTRAS: 68000 time: loc_2DBDE: move.l to jsr CreateNewSprite4 */
        uint8_t *c=obj(m,a1);uint32_t code;uint16_t v;uint8_t b;
        TRY(rd32(m,a2,&code));s3k_put32(c,code);
        TRY(rd16(m,a2+4u,&v));p16(c,DEST_X,v);
        TRY(rd16(m,a2+6u,&v));p16(c,X,v);c[ROUTINE]=(v&0x8000u)?0:0xff;  /* spl */
        TRY(rd16(m,a2+8u,&v));p16(c,0x14,v);
        TRY(rd8(m,a2+10u,&b));c[FRAME]=b;
        TRY(rd8(m,a2+11u,&b));c[WIDTH]=b;
        TRY(rd16(m,a2+12u,&v));c[COLLISION]=(uint8_t)v;
        c[RENDER]=0x40;s3k_put32(c+MAP,S3K_ROM_MAP_RESULTS);p16(c,PARENT2,(uint16_t)a0);
        a2+=14u;
        TRY(s3k_create_new_sprite4(m,&a1,&d0,&found));
        cpu_time(!found?12:d1<11u?10:14);                                           /* TONGARA-EXTRAS: 68000 time: dbne */
        if (!found) break;                                                /* dbne */
    }
    o[ROUTINE]=(uint8_t)(o[ROUTINE]+2u);
    cpu_time(16,12,*RAM(m,S3K_RAM_APPARENT_ACT)?10:8);                              /* TONGARA-EXTRAS: 68000 time: addq.b, tst.b, bne.s */
    if (*RAM(m,S3K_RAM_APPARENT_ACT)) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,S3K_RAM_APPARENT_ACT)) return S3K_OK;                      /* act 2 */
    uint8_t zone=*RAM(m,S3K_RAM_APPARENT_ZONE_AND_ACT);
    cpu_time(12,!zone?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
    if (zone) cpu_time(8,zone==5u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (zone && zone!=5u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: st */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!zone || zone==5u) return S3K_OK;                                 /* AIZ / ICZ */
    *RAM(m,S3K_RAM_AIZ_FG_5)=0xff;return S3K_OK;                          /* st (Events_fg_5).w */
}
static S3kResult results_wait2(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,w16(o,TIMER)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_2DCCA: tst.w, beq.s */
    if (w16(o,TIMER)) cpu_time(16,16);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, rts */
    if (w16(o,TIMER)) {p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));return S3K_OK;}
    cpu_time(12,w16(o,ANIM_PTR)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_2DCD6: tst.w, beq.s */
    if (w16(o,ANIM_PTR)) cpu_time(16,16);                                           /* TONGARA-EXTRAS: 68000 time: addq.w, rts */
    if (w16(o,ANIM_PTR)) {p16(o,COUNT32,(uint16_t)(w16(o,COUNT32)+1u));return S3K_OK;}   /* loc_2DCD6 */
    uint8_t zone=*RAM(m,S3K_RAM_CURRENT_ZONE);                            /* loc_2DCE2 */
    cpu_time(12,8,zone==0x0au?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_2DCE2: move.b, cmpi.b, beq.s */
    if (zone!=0x0au) cpu_time(8,zone==0x16u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (zone!=0x0au && zone!=0x16u) cpu_time(12,*RAM(m,S3K_RAM_APPARENT_ACT)?8:10); /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    int last=zone==0x0au || zone==0x16u || *RAM(m,S3K_RAM_APPARENT_ACT);            /* TONGARA-EXTRAS: 68000 time: for the costs */
    if (last) cpu_time(16,16,12);                                                   /* TONGARA-EXTRAS: 68000 time: loc_2DCF8: clr.b, st, jmp Delete_Current_Sprite */
    else cpu_time(16,16,16,16,16,zone==8u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_2DD06: move.b, clr.b, clr.b, clr.b, cmpi.b, beq.s */
    if (!last && zone!=8u) cpu_time(16,zone==0x0bu?10:8);                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (!last && (zone==8u || zone==0x0bu)) cpu_time(12);                           /* TONGARA-EXTRAS: 68000 time: loc_2DD38: jmp Delete_Current_Sprite */
    if (!last && zone!=8u && zone!=0x0bu) cpu_time(20,16,16,16);                    /* TONGARA-EXTRAS: 68000 time: move.l, clr.b, st, rts */
    if (zone==0x0au || zone==0x16u || *RAM(m,S3K_RAM_APPARENT_ACT)) {
        *RAM(m,S3K_RAM_UNKFAA8)=0;*RAM(m,S3K_RAM_END_OF_LEVEL)=0xff;      /* loc_2DCF8 */
        return s3k_delete_sprite(m,a0);
    }
    *RAM(m,S3K_RAM_APPARENT_ACT)=1;*RAM(m,S3K_RAM_LAST_STAR_POST)=0;      /* loc_2DD06: act 1 -> act 2 */
    *RAM(m,S3K_RAM_SPECIAL_BONUS_ENTRY)=0;*RAM(m,S3K_RAM_UNKFAA8)=0;
    if (zone==8u || zone==0x0bu) return s3k_delete_sprite(m,a0);          /* loc_2DD38 */
    s3k_put32(o,S3K_ROM_TITLE_CARD_OBJECT);o[ROUTINE]=0;o[SAND3E]=0xff;return S3K_OK;
}
static S3kResult results_wait(S3kMemory *m,uint32_t a0,EndHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,w16(o,TIMER)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_2DC36: tst.w, beq.s */
    if (w16(o,TIMER)) {
        uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
        cpu_time(16,16,t!=289u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: subq.w, cmpi.w, bne.s */
        if (t!=289u) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if (t!=289u) return S3K_OK;
        cpu_time(16,16,4,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.b, moveq, jmp Play_Music */
        obj(m,S3K_RAM_PLAYER_1)[AIR_LEFT]=30;obj(m,S3K_RAM_PLAYER_2)[AIR_LEFT]=30;   /* reset air for Hydrocity */
        return music(m,h,(uint8_t)S3K_ROM_MUS_GOTTHROUGHACT);
    }
    uint16_t d0=0;                                                        /* loc_2DC5C */
    cpu_time(4,12,ram16(m,S3K_RAM_TIME_BONUS_COUNTDOWN)?8:10);                      /* TONGARA-EXTRAS: 68000 time: loc_2DC5C: moveq, tst.w, beq.s */
    if (ram16(m,S3K_RAM_TIME_BONUS_COUNTDOWN)) cpu_time(8,20);                      /* TONGARA-EXTRAS: 68000 time: addi.w, subi.w */
    cpu_time(12,ram16(m,S3K_RAM_RING_BONUS_COUNTDOWN)?8:10);                        /* TONGARA-EXTRAS: 68000 time: loc_2DC6E: tst.w, beq.s */
    if (ram16(m,S3K_RAM_RING_BONUS_COUNTDOWN)) cpu_time(8,20);                      /* TONGARA-EXTRAS: 68000 time: addi.w, subi.w */
    if (ram16(m,S3K_RAM_TIME_BONUS_COUNTDOWN)) {d0=(uint16_t)(d0+10u);put_ram16(m,S3K_RAM_TIME_BONUS_COUNTDOWN,(uint16_t)(ram16(m,S3K_RAM_TIME_BONUS_COUNTDOWN)-10u));}
    if (ram16(m,S3K_RAM_RING_BONUS_COUNTDOWN)) {d0=(uint16_t)(d0+10u);put_ram16(m,S3K_RAM_RING_BONUS_COUNTDOWN,(uint16_t)(ram16(m,S3K_RAM_RING_BONUS_COUNTDOWN)-10u));}
    put_ram16(m,S3K_RAM_TOTAL_BONUS_COUNTUP,(uint16_t)(ram16(m,S3K_RAM_TOTAL_BONUS_COUNTUP)+d0));   /* loc_2DC7E */
    cpu_time(16,4,d0?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_2DC7E: add.w, tst.w, beq.s */
    if (d0) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr HUD_AddToScore */
        TRY(s3k_hud_add_to_score(m,d0,h->bus,h->user));
        cpu_time(12,8,(ram16(m,S3K_RAM_LEVEL_FRAME_COUNTER)&3u)?10:8);              /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, bne.s */
        if (ram16(m,S3K_RAM_LEVEL_FRAME_COUNTER)&3u) cpu_time(16);                  /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(4,12);                                                        /* TONGARA-EXTRAS: 68000 time: moveq, jmp Play_SFX */
        if (ram16(m,S3K_RAM_LEVEL_FRAME_COUNTER)&3u) return S3K_OK;
        return sfx(m,h,(uint8_t)S3K_SOUND_SWITCH);                        /* countdown tick every four frames */
    }
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_2DCA0: moveq, jsr Play_SFX */
    TRY(sfx(m,h,(uint8_t)S3K_ROM_SFX_REGISTER));                          /* loc_2DCA0 */
    cpu_time(16,ram16(m,S3K_RAM_ZONE_ACT)==0x0a00u?10:8);                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
    if (ram16(m,S3K_RAM_ZONE_ACT)!=0x0a00u) cpu_time(12,w16(o,SUBTYPE)?8:10);       /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (ram16(m,S3K_RAM_ZONE_ACT)==0x0a00u || w16(o,SUBTYPE)) cpu_time(16,20);      /* TONGARA-EXTRAS: 68000 time: loc_2DCB6: st, jsr SaveGame */
    if (ram16(m,S3K_RAM_ZONE_ACT)==0x0a00u || w16(o,SUBTYPE)) {
        *RAM(m,S3K_RAM_SRAM_MASK_INTERRUPTS_FLAG)=0xff;                   /* loc_2DCB6 */
        TRY(s3k_save_game(m));
    }
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_2DCC0: move.w, addq.b */
    p16(o,TIMER,90);o[ROUTINE]=(uint8_t)(o[ROUTINE]+2u);                  /* loc_2DCC0 */
    return results_wait2(m,a0);
}
static S3kResult level_results(S3kMemory *m,uint32_t a0,EndHost *h) {
    if (obj(m,a0)[ROUTINE]<=6u && !(obj(m,a0)[ROUTINE]&1u)) cpu_time(4,12,14,14);   /* TONGARA-EXTRAS: 68000 time: Obj_LevelResults: moveq, move.b, move.w, jmp */
    switch (obj(m,a0)[ROUTINE]) {
    case 0:return results_init(m,a0,h);
    case 2:return results_create(m,a0);
    case 4:return results_wait(m,a0,h);
    case 6:return results_wait2(m,a0);
    }
    return S3K_UNMAPPED;
}
/* LevelResults_MoveElement: deleted=1 when the element left (addq.w #4,sp). */
static S3kResult move_element(S3kMemory *m,uint32_t a0,int *deleted) {
    uint8_t *o=obj(m,a0),*p=obj(m,sext16(w16(o,PARENT2)));uint16_t d0=w16(p,COUNT32);*deleted=0;
    cpu_time(18,12,12,d0?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: jsr LevelResults_MoveElement: movea.w, move.w, beq.s */
    if (d0) {
        cpu_time(12,(o[RENDER]&0x80u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
        if (!(o[RENDER]&0x80u)) cpu_time(16,8,12);                                  /* TONGARA-EXTRAS: 68000 time: subq.w, addq.w, jmp Delete_Current_Sprite */
        if (!(o[RENDER]&0x80u)) {                                         /* off screen: leave the queue */
            p16(p,ANIM_PTR,(uint16_t)(w16(p,ANIM_PTR)-1u));*deleted=1;return s3k_delete_sprite(m,a0);
        }
        cpu_time(12,(uint8_t)d0<o[COLLISION]?10:8);                                 /* TONGARA-EXTRAS: 68000 time: loc_2DE20: cmp.b, blo.s */
        if ((uint8_t)d0<o[COLLISION]) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: rts */
        if ((uint8_t)d0<o[COLLISION]) return S3K_OK;                      /* loc_2DE20 */
        cpu_time(8,12,o[ROUTINE]?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, beq.s */
        if (o[ROUTINE]) cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,10,12,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_2DE32: add.w, bra.s, move.w, rts */
        uint16_t dx=o[ROUTINE]?0x20:(uint16_t)-0x20;
        p16(o,X,(uint16_t)(dx+w16(o,X)));return S3K_OK;                   /* loc_2DE32 */
    }
    d0=w16(o,X);                                                          /* loc_2DE38: moving in */
    cpu_time(4,12,12,d0==w16(o,DEST_X)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_2DE38: moveq, move.w, cmp.w, beq.s */
    if (d0!=w16(o,DEST_X)) cpu_time((int16_t)d0<(int16_t)w16(o,DEST_X)?10:8);       /* TONGARA-EXTRAS: 68000 time: blt.s */
    if (d0!=w16(o,DEST_X) && (int16_t)d0>=(int16_t)w16(o,DEST_X)) cpu_time(4);      /* TONGARA-EXTRAS: 68000 time: neg.w */
    if (d0!=w16(o,DEST_X)) cpu_time(4);                                             /* TONGARA-EXTRAS: 68000 time: loc_2DE48: add.w */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_2DE4A: move.w, rts */
    if (d0!=w16(o,DEST_X)) d0=(uint16_t)(d0+((int16_t)d0<(int16_t)w16(o,DEST_X)?0x10u:(uint16_t)-0x10));
    p16(o,X,d0);return S3K_OK;
}
/* LevResults_GetDecimalScore: binary to BCD through the tribyte table before TimeBonus. */
static S3kResult decimal_score(S3kMemory *m,uint16_t d0,uint32_t *d1) {
    cpu_time(18,24,8,4);                                                            /* TONGARA-EXTRAS: 68000 time: jsr LevResults_GetDecimalScore: clr.l, lea, moveq */
    s3k_put32(RAM(m,S3K_RAM_UNKEF40_1),0);uint32_t a1=S3K_ROM_TIMEBONUS;
    for (unsigned d2=0;d2<16u;d2++) {
        unsigned carry=d0&1u;d0=(uint16_t)(d0>>1|d0<<15);                 /* ror.w #1,d0 */
        cpu_time(8,carry?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_2DE5A: ror.w, bcs.s */
        if (!carry) cpu_time(8,10);                                                 /* TONGARA-EXTRAS: 68000 time: subq.w, bra.s */
        else cpu_time(8,8,18,18,18);                                                /* TONGARA-EXTRAS: 68000 time: loc_2DE62: lea, addi.w, abcd, abcd, abcd */
        cpu_time(d2<15u?10:14);                                                     /* TONGARA-EXTRAS: 68000 time: loc_2DE70: dbf */
        if (!carry) {a1-=3u;continue;}
        unsigned x=0;uint32_t a2=S3K_RAM_UNKEF40_1+4u;                    /* loc_2DE62: addi.w #0 clears X */
        for (unsigned k=0;k<3u;k++) {                                     /* abcd -(a1),-(a2) */
            a1--;a2--;uint8_t s;TRY(rd8(m,a1,&s));uint8_t dst=*RAM(m,a2);
            unsigned lo=(s&15u)+(dst&15u)+x,hi=(unsigned)(s>>4)+(dst>>4);
            if (lo>9u) {lo-=10u;hi++;}
            x=hi>9u;if (x) hi-=10u;
            *RAM(m,a2)=(uint8_t)((hi<<4)|(lo&15u));
        }
    }
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, rts */
    *d1=s3k_be32(RAM(m,S3K_RAM_UNKEF40_1));return S3K_OK;
}
/* LevResults_DisplayScore */
static S3kResult display_score(S3kMemory *m,uint32_t a0,uint16_t value) {
    uint8_t *o=obj(m,a0);
    cpu_time(18,16);                                                                /* TONGARA-EXTRAS: 68000 time: bsr.s LevResults_DisplayScore: move.w */
    p16(o,CHILDREN,7);
    uint32_t d1;TRY(decimal_score(m,value,&d1));
    cpu_time(16,8,12,8,12,4,4);                                                     /* TONGARA-EXTRAS: 68000 time: rol.l, lea, move.w, subi.w, move.w, moveq, moveq */
    d1=d1<<4|d1>>28;
    uint16_t d2=(uint16_t)(w16(o,X)-0x38u),d3=w16(o,0x14);unsigned d4=0;uint8_t *c=o+SUB2_X;
    for (unsigned i=0;i<7u;i++) {                                         /* loc_2DDE6 */
        p16(c,0,d2);p16(c,2,d3);
        d1=d1<<4|d1>>28;unsigned digit=d1&15u;
        cpu_time(8,8,8,16,4,8,digit?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_2DDE6: move.w, move.w, addq.w, rol.l, move.w, andi.w, beq.s */
        if (digit) cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(4,8,4,i<6u?10:14);                                                 /* TONGARA-EXTRAS: 68000 time: loc_2DDF8: add.w, move.b, addq.w, dbf */
        if (digit) d4=1;
        c[5]=(uint8_t)(digit+d4);c+=6;d2=(uint16_t)(d2+8u);
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static S3kResult results_element(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint8_t *o=obj(m,a0);
    if (code==S3K_ROM_OBJ_LEVRESULTSCHARNAME) {
        uint16_t mode=ram16(m,S3K_RAM_PLAYER_MODE);
        cpu_time(16,mode==2u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_LevResultsCharName: cmpi.w, beq.s */
        if (mode!=2u) cpu_time(16,mode!=3u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if (mode==3u) cpu_time(16,4,16,16,16,10);                                   /* TONGARA-EXTRAS: 68000 time: addq.b, moveq, sub.w, sub.w, add.b, bra.s */
        if (mode==2u) cpu_time(16,12,(*RAM(m,S3K_RAM_GRAPHICS_FLAGS)&0x80u)?8:10);  /* TONGARA-EXTRAS: 68000 time: loc_2DD62: addq.b, tst.b, bpl.s */
        if (mode==2u && (*RAM(m,S3K_RAM_GRAPHICS_FLAGS)&0x80u)) cpu_time(16,4,16,16,16);/* TONGARA-EXTRAS: 68000 time: addq.b, moveq, add.w, add.w, sub.b */
        if (mode==2u) {                                                   /* loc_2DD62: Miles */
            o[FRAME]=(uint8_t)(o[FRAME]+1u);
            if (*RAM(m,S3K_RAM_GRAPHICS_FLAGS)&0x80u) {
                o[FRAME]=(uint8_t)(o[FRAME]+1u);                          /* Tails */
                p16(o,X,(uint16_t)(w16(o,X)+8u));p16(o,DEST_X,(uint16_t)(w16(o,DEST_X)+8u));o[WIDTH]=(uint8_t)(o[WIDTH]-8u);
            }
        } else if (mode==3u) {                                            /* Knuckles */
            o[FRAME]=(uint8_t)(o[FRAME]+3u);
            p16(o,X,(uint16_t)(w16(o,X)-0x30u));p16(o,DEST_X,(uint16_t)(w16(o,DEST_X)-0x30u));o[WIDTH]=(uint8_t)(o[WIDTH]+0x30u);
        }
        uint8_t *p=obj(m,sext16(w16(o,PARENT2)));                         /* loc_2DD7E */
        cpu_time(4,12,12,w16(p,SUBTYPE)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_2DD7E: moveq, movea.w, tst.w, beq.s */
        if (w16(p,SUBTYPE)) cpu_time(8);                                            /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_2DD8E: move.w, move.l */
        p16(o,ART,w16(p,SUBTYPE)?0x28:0);
        s3k_put32(o,S3K_ROM_OBJ_LEVRESULTSGENERAL);
        code=S3K_ROM_OBJ_LEVRESULTSGENERAL;
    }
    int deleted;TRY(move_element(m,a0,&deleted));
    if (deleted) return S3K_OK;
    if (code==S3K_ROM_OBJ_LEVELRESULTSTIMEBONUS || code==S3K_ROM_OBJ_LEVELRESULTSRINGBONUS) cpu_time(12,10);/* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
    if (code==S3K_ROM_OBJ_LEVELRESULTSTOTAL) cpu_time(12);                          /* TONGARA-EXTRAS: 68000 time: move.w */
    if (code!=S3K_ROM_OBJ_LEVRESULTSGENERAL) {
        uint16_t value=code==S3K_ROM_OBJ_LEVELRESULTSTIMEBONUS?ram16(m,S3K_RAM_TIME_BONUS_COUNTDOWN):
                       code==S3K_ROM_OBJ_LEVELRESULTSRINGBONUS?ram16(m,S3K_RAM_RING_BONUS_COUNTDOWN):ram16(m,S3K_RAM_TOTAL_BONUS_COUNTUP);
        TRY(display_score(m,a0,value));                                   /* loc_2DDBE */
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}

/* ---- Exports ---------------------------------------------------------------- */
S3kResult s3k_end_sign_control(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user) {
    (void)bus;(void)user;
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(20,16,20,16,24,16);                                                    /* TONGARA-EXTRAS: 68000 time: Obj_EndSignControl: move.l, st, bset, move.w, move.l, rts */
    return control_start(m,a0);
}
/* ---- Obj_HiddenMonitor: pops out of the ground when the signpost lands on it */
static S3kResult hidden_monitor(S3kMemory *m,uint32_t a0,uint32_t code,EndHost *h) {
    uint8_t *o=obj(m,a0);
    if (code==S3K_ROM_OBJ_HIDDENMONITOR) {
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: Obj_HiddenMonitor: lea, jsr SetUp_ObjAttributes */
        uint32_t t=S3K_ROM_OBJDAT_HIDDENMONITOR;TRY(s3k_set_up_obj_attributes(m,a0,&t,1));
        cpu_time(20,16,16,16,20,16);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b, move.b, move.b, rts */
        s3k_put32(o,S3K_ROM_OBJ_HIDDENMONITORMAIN);o[0x1e]=0x0f;o[0x1f]=0x0f;o[0x28]=0x46;
        o[0x20]=o[0x2c];return S3K_OK;                                    /* backup subtype in anim */
    }
    uint16_t d0=ram16(m,S3K_RAM_SIGNPOST_ADDR);                            /* Obj_HiddenMonitorMain */
    cpu_time(12,d0?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_HiddenMonitorMain: move.w, beq.s */
    if (!d0) cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    if (!d0) return s3k_delete_sprite_if_not_in_range(m,a0);
    uint32_t a1=0xffff0000u|d0;uint8_t *p=obj(m,a1);
    int sign=s3k_be32(p)==S3K_ROM_OBJ_ENDSIGN;                                      /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(4,20,sign?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: movea.w, cmpi.l, bne.s */
    if (sign) cpu_time(16,(p[0x38]&1u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (!sign || !(p[0x38]&1u)) cpu_time(12);                                       /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    if (s3k_be32(p)!=S3K_ROM_OBJ_ENDSIGN || !(p[0x38]&1u)) return s3k_delete_sprite_if_not_in_range(m,a0);
    uint16_t r[4];for (unsigned i=0;i<4u;i++) TRY(rd16(m,S3K_ROM_WORD_8379E+2u*i,&r[i]));
    uint16_t x=(uint16_t)(w16(o,0x10)+r[0]),px=w16(p,0x10);int in=0;
    cpu_time(8,12,12,8,4,px>=x?8:10);                                               /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, add.w, cmp.w, blo.s */
    if (px>=x) {
        x=(uint16_t)(x+r[1]);
        cpu_time(8,4,px<x?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bhs.s */
        if (px<x) {
            uint16_t y=(uint16_t)(w16(o,0x14)+r[2]),py=w16(p,0x14);
            cpu_time(12,12,8,4,py>=y?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, add.w, cmp.w, blo.s */
            if (py>=y) {y=(uint16_t)(y+r[3]);in=py<y;}
            if (py>=y) cpu_time(8,4,in?10:8);                                       /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, blo.s */
        }
    }
    if (!in) {                                                             /* loc_8374C */
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8374C: moveq, jsr Play_SFX */
        TRY(s3k_play_sfx(m,(uint8_t)S3K_ROM_SFX_GROUNDSLIDE,h->bus,h->user));
        cpu_time(20,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, jmp Delete_Sprite_If_Not_In_Range */
        s3k_put32(o,S3K_ROM_SPRITE_ONSCREEN_TEST);return s3k_delete_sprite_if_not_in_range(m,a0);
    }
    cpu_time(20,20,16,16,16,4,20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_83760: bclr, move.l, move.b, move.b, move.w, moveq, jsr Play_SFX */
    p[0x38]&=(uint8_t)~1u;                                                 /* loc_83760 */
    s3k_put32(o,S3K_ROM_MONITOR_OBJECT);o[5]=2;o[0x3c]=4;p16(o,0x1a,(uint16_t)-0x500);
    TRY(s3k_play_sfx(m,(uint8_t)S3K_SOUND_BUBBLE_ATTACK,h->bus,h->user));
    uint8_t old=o[4];o[4]&=(uint8_t)~1u;
    cpu_time(20,(old&1u)?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
    if (old&1u) cpu_time(20,16);                                                    /* TONGARA-EXTRAS: 68000 time: bset, clr.b */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_83798: jmp Sprite_OnScreen_Test */
    if (old&1u) {o[0x0a]|=0x80u;o[0x2a]=0;}
    return s3k_sprite_onscreen_test(m,a0);
}
S3kResult s3k_endsign_objects_call(S3kMemory *m,uint32_t code,uint32_t a0,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    EndHost h={bus,user};*handled=1;
    switch (code) {
    case S3K_ROM_OBJ_ENDSIGNCONTROL:case S3K_ROM_OBJ_ENDSIGNCONTROLWAIT:case S3K_ROM_OBJ_ENDSIGNCONTROLDOSIGN:
    case S3K_ROM_OBJ_ENDSIGNCONTROLAWAITSTART:case S3K_ROM_OBJ_ENDSIGNCONTROLDOSTART:return control(m,a0,code,&h);
    case S3K_ROM_OBJ_ENDSIGN:return end_sign(m,a0,&h);
    case S3K_ROM_OBJ_HIDDENMONITOR:case S3K_ROM_OBJ_HIDDENMONITORMAIN:return hidden_monitor(m,a0,code,&h);
    case S3K_ROM_OBJ_SIGNPOSTSPARKLE:case S3K_ROM_OBJ_SIGNPOSTSPARKLEMAIN:return sparkle(m,a0,code,&h);
    case S3K_ROM_OBJ_SIGNPOSTSTUB:case S3K_ROM_OBJ_SIGNPOSTSTUBMAIN:return stub(m,a0,code);
    case S3K_ROM_OBJ_LEVELRESULTS:return level_results(m,a0,&h);
    case S3K_ROM_OBJ_LEVRESULTSCHARNAME:case S3K_ROM_OBJ_LEVRESULTSGENERAL:case S3K_ROM_OBJ_LEVELRESULTSTIMEBONUS:
    case S3K_ROM_OBJ_LEVELRESULTSRINGBONUS:case S3K_ROM_OBJ_LEVELRESULTSTOTAL:return results_element(m,a0,code);
    case S3K_ROM_OBJ_INCLEVENDXGRADUAL:case S3K_ROM_OBJ_DECLEVSTARTXGRADUAL:case S3K_ROM_OBJ_DECLEVSTARTYGRADUAL:case S3K_ROM_OBJ_INCLEVENDYGRADUAL:
        return level_size_object(m,a0,code);
    }
    *handled=0;return S3K_OK;
}

void s3k_restore_player_control(S3kMemory *m,uint32_t player) {restore_player_control(m,player);}
