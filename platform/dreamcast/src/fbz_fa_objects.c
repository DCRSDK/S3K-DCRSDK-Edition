/* Flying Battery Zone scene and capsule objects (tag "fa"), sonic3k.asm 109263 (Obj_FBZOutdoorBGMotion), 109866-110090
   (Obj_FBZEndBossEventControl, Obj_FBZBossPillar, Obj_FBZCloud), 182325 (Obj_FBZExitHall), 187123-187450
   (Obj_FBZEggPrison, Obj_FBZSpringPlunger and the prison's button/animal/ring/debris children), plus
   Gradual_SwingOffset ($465D6) and AfterBoss_FBZ ($83CB2, a bare rts).  Dispatcher keyed by the ROM address of the
   object's code pointer; the egg capsule button (loc_8672A/loc_86754), Obj_Bouncing_Ring, Obj_FlickerMove,
   Sprite_OnScreen_Test and the Blaster/Technosqueek children (loc_89650/loc_89A5A) stay with their own owners. */
#include "s3k_fbz_fa.h"
#include "dcrsdk_extras.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
#define MAKE_ART_TILE(a,p,pr) ((uint16_t)((((pr)&1u)<<15)|(((p)&3u)<<13)|((a)&0x7ffu)))
enum {O_RENDER=4,O_ROUTINE=5,O_HEIGHT=6,O_WIDTH=7,O_PRIORITY=8,O_ART=0x0a,O_MAP=0x0c,O_X=0x10,O_Y=0x14,O_XVEL=0x18,
      O_YVEL=0x1a,O_YRAD=0x1e,O_XRAD=0x1f,O_FRAME=0x22,O_STATUS=0x2a,O_SUBTYPE=0x2c,O_W2E=0x2e,O_W30=0x30,O_F38=0x38,
      O_W3E=0x3e,O_PARENT3=0x46,O_RESPAWN=0x48,O_CHILDSPR=0x16,O_SUB2_X=0x18,O_SUB2_Y=0x1a,O_CONTROL=0x2e,
      O_JUMPING=0x40,O_SPINDASH=0x3d,O_ANIM=0x20,O_COLL=0x28};
#define SFX_SPRING 0xb1u
#define SFX_RINGLOSS 0xb9u
#define SFX_SPIKEBALLS 0xc9u
typedef struct {S3kZ80Bus bus;void *user;} Host;
static uint16_t gw(S3kMemory *m,uint32_t a){return s3k_be16(RAM(m,a));}
static void pw(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
static uint32_t gl(S3kMemory *m,uint32_t a){return s3k_be32(RAM(m,a));}
static void pl(S3kMemory *m,uint32_t a,uint32_t v){s3k_put32(RAM(m,a),v);}
static uint8_t gb(S3kMemory *m,uint32_t a){return *RAM(m,a);}
static void pb(S3kMemory *m,uint32_t a,uint8_t v){*RAM(m,a)=v;}
static uint32_t sx(uint16_t v){return (uint32_t)(int32_t)(int16_t)v;}              /* movea.w / adda.w sign extension */
static S3kResult rom_word(S3kMemory *m,uint32_t a,uint16_t *v){
    const uint8_t *p;TRY(s3k_rom_slice(&m->rom,a,2,&p));*v=s3k_be16(p);return S3K_OK;
}
static S3kResult rom_byte(S3kMemory *m,uint32_t a,uint8_t *v){
    const uint8_t *p;TRY(s3k_rom_slice(&m->rom,a,1,&p));*v=p[0];return S3K_OK;
}
static S3kResult rom_long(S3kMemory *m,uint32_t a,uint32_t *v){
    const uint8_t *p;TRY(s3k_rom_slice(&m->rom,a,4,&p));*v=s3k_be32(p);return S3K_OK;
}
/* SetUp_ObjAttributes (entry 1) / SetUp_ObjAttributes2 (2) / SetUp_ObjAttributes3 (3) with a1 = table. */
static S3kResult setup(S3kMemory *m,uint32_t o,uint32_t table,unsigned entry){return s3k_set_up_obj_attributes(m,o,&table,entry);}
static S3kResult child1(S3kMemory *m,uint32_t o,uint32_t table){unsigned n;return s3k_create_child1_normal(m,o,&table,&n);}
static S3kResult sfx(S3kMemory *m,Host *h,uint8_t id){return s3k_play_sfx(m,id,h->bus,h->user);}
static uint32_t parent3(S3kMemory *m,uint32_t o){return sx(gw(m,o+O_PARENT3));}   /* movea.w parent3(a0),a1 */
static S3kResult solid_full(S3kMemory *m,uint32_t o,uint16_t d1,uint16_t d2,uint16_t d3,uint16_t d4,Host *h){
    S3kSolidResult r;return s3k_solid_object_full(m,o,d1,d2,d3,d4,0,h->bus,h->user,&r);
}

/* Gradual_SwingOffset ($465D6): a0=object, d0/d1 long arguments; returns d0.w (offset at $32(a0)). */
static uint16_t gradual_swing_offset(S3kMemory *m,uint32_t o,uint32_t d0,uint32_t d1){
    uint32_t d2=gl(m,o+0x2eu);
    cpu_time(16,12,gb(m,o+0x36u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.l, tst.b, beq.s */
    if(gb(m,o+0x36u)){                                                              /* tst.b $36(a0); beq.s loc_465F6 not taken */
        d1=(uint32_t)(0u-d1);
        uint32_t sum=gl(m,o+0x32u)+d2;pl(m,o+0x32u,sum);                            /* add.l d2,$32(a0) */
        cpu_time(6,24,sum&0x80000000u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: neg.l, add.l, bmi.s */
        if(!(sum&0x80000000u)){                                                     /* bmi.s loc_4660E not taken */
            cpu_time(16,24,16,10,12,16);                                            /* TONGARA-EXTRAS: 68000 time: move.l, clr.l, clr.b, bra.s, move.w, rts */
            pl(m,o+0x2eu,d0);pl(m,o+0x32u,0);pb(m,o+0x36u,0);
            return gw(m,o+0x32u);                                                   /* bra.s loc_46612 */
        }
    }else{
        uint32_t sum=gl(m,o+0x32u)+d2;pl(m,o+0x32u,sum);                            /* loc_465F6 */
        cpu_time(24,sum&0x80000000u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: add.l, bmi.s */
        if(!(sum&0x80000000u)) cpu_time(sum?10:8);                                  /* TONGARA-EXTRAS: 68000 time: bne.s */
        if((sum&0x80000000u)||!sum){                                                /* bmi.s loc_465FE / bne.s loc_4660E not taken */
            cpu_time(6,16,24,16,10,12,16);                                          /* TONGARA-EXTRAS: 68000 time: neg.l, move.l, clr.l, st, bra.s, move.w, rts */
            d0=(uint32_t)(0u-d0);pl(m,o+0x2eu,d0);pl(m,o+0x32u,0);pb(m,o+0x36u,0xff);   /* loc_465FE */
            return gw(m,o+0x32u);
        }
    }
    cpu_time(24,12,16);                                                             /* TONGARA-EXTRAS: 68000 time: sub.l, move.w, rts */
    pl(m,o+0x2eu,gl(m,o+0x2eu)-d1);                                                 /* loc_4660E */
    return gw(m,o+0x32u);                                                           /* loc_46612 */
}

/* Obj_FBZOutdoorBGMotion */
static S3kResult outdoor_bg_motion(S3kMemory *m,uint32_t o){
    cpu_time(12,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.l, jsr Gradual_SwingOffset */
    pw(m,FA_Events_bg+8u,gradual_swing_offset(m,o,0x2800u,0x80u));
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    return S3K_OK;
}

/* Obj_FBZEndBossEventControl and its state chain.  Each stage falls into the next exactly like the source. */
enum {ST_INIT,ST_532E0,ST_532F0,ST_53322,ST_5333A,ST_53372,ST_533A4};
static S3kResult end_boss_event_control(S3kMemory *m,uint32_t o,Host *h,int stage){
    uint16_t d0,d1,d4;
    switch(stage){
    case ST_INIT:{
        cpu_time(20,16,20,16,8,16,gw(m,FA_Player_mode)==2u?8:10);                   /* TONGARA-EXTRAS: 68000 time: move.l, move.b, bset, move.w, move.w, cmpi.w, bne.s */
        if(gw(m,FA_Player_mode)==2u)cpu_time(4);                                    /* TONGARA-EXTRAS: 68000 time: addq.w */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        pl(m,o,FA_loc_532E0);pb(m,o+O_HEIGHT,0x11);pb(m,o+O_STATUS,(uint8_t)(gb(m,o+O_STATUS)|0x80u));   /* bset #7,status(a0) */
        pw(m,FA_Camera_max_X_pos,0x32b8);                                           /* X end */
        d0=0x3c;if(gw(m,FA_Player_mode)==2u)d0=(uint16_t)(d0+4u);                   /* Tails: slightly lower center */
        pw(m,FA_Camera_min_Y_pos,d0);                                               /* loc_532DC */
    }
    /* fall through */
    case ST_532E0:
        cpu_time(16,gw(m,FA_Player_1+FA_x_pos)<0x2e80u?10:12);                      /* TONGARA-EXTRAS: 68000 time: loc_532E0: cmpi.w, blo.w */
        if(gw(m,FA_Player_1+FA_x_pos)>=0x2e80u)cpu_time(20);                        /* TONGARA-EXTRAS: 68000 time: move.l */
        if(gw(m,FA_Player_1+FA_x_pos)<0x2e80u)goto loc_533A4;                       /* blo.w loc_533A4 */
        pl(m,o,FA_loc_532F0);
    /* fall through */
    case ST_532F0:
        pb(m,FA_Background_collision_flag,0xff);                                    /* st */
        pl(m,FA_unkEE9C,gl(m,FA_unkEE9C)+0xa000u);
        pl(m,FA_unkEE98,gl(m,FA_unkEE98)+0x7800u);
        cpu_time(16,32,32,16,gw(m,FA_unkEE9C)<0x5d0u?10:8);                         /* TONGARA-EXTRAS: 68000 time: loc_532F0: st, addi.l, addi.l, cmpi.w, blo.s */
        if(gw(m,FA_unkEE9C)>=0x5d0u)cpu_time(16,16,16,20);                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, clr.b, move.l */
        if(gw(m,FA_unkEE9C)<0x5d0u)goto loc_5333A;                                  /* blo.s */
        pw(m,FA_unkEE9C,0x5d0);pw(m,FA_unkEE98,0x45c);
        pb(m,FA_Background_collision_flag,0);
        pl(m,o,FA_loc_53322);
    /* fall through */
    case ST_53322:
        d0=gw(m,FA_Camera_min_Y_pos);
        cpu_time(12,12,d0!=gw(m,FA_Camera_Y_pos)?10:8);                             /* TONGARA-EXTRAS: 68000 time: loc_53322: move.w, cmp.w, bne.s */
        if(d0==gw(m,FA_Camera_Y_pos))cpu_time(12,12,20);                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.l */
        if(d0!=gw(m,FA_Camera_Y_pos))goto loc_5333A;                                /* bne.s */
        pw(m,FA_Camera_max_Y_pos,d0);pw(m,FA_Camera_target_max_Y_pos,d0);
        pl(m,o,FA_loc_5333A);
    /* fall through */
    case ST_5333A:
    loc_5333A:
        cpu_time(16,gw(m,FA_Player_1+FA_y_pos)>=0x280u?10:8);                       /* TONGARA-EXTRAS: 68000 time: loc_5333A: cmpi.w, bhs.s */
        if(gw(m,FA_Player_1+FA_y_pos)<0x280u)cpu_time(20);                          /* TONGARA-EXTRAS: 68000 time: move.w */
        if(gw(m,FA_Player_1+FA_y_pos)<0x280u)pw(m,FA_Camera_min_X_pos,gw(m,FA_Camera_X_pos));   /* bhs.s loc_53348 */
        d0=gw(m,FA_Camera_min_Y_pos);                                               /* loc_53348 */
        cpu_time(12,12,d0!=gw(m,FA_Camera_max_Y_pos)?10:8);                         /* TONGARA-EXTRAS: 68000 time: loc_53348: move.w, cmp.w, bne.s */
        if(d0!=gw(m,FA_Camera_max_Y_pos))goto loc_533A4;
        d0=gw(m,FA_Camera_max_X_pos);
        cpu_time(12,12,d0!=gw(m,FA_Camera_min_X_pos)?10:8);                         /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bne.s */
        if(d0!=gw(m,FA_Camera_min_X_pos))goto loc_533A4;
        cpu_time(16,16,16,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, move.l */
        pw(m,FA_Draw_delayed_position,0xf0);pw(m,FA_Draw_delayed_rowcount,0xf);
        pw(m,FA_Events_routine_fg,(uint16_t)(gw(m,FA_Events_routine_fg)+4u));
        pl(m,o,FA_loc_53372);
    /* fall through */
    case ST_53372:
        cpu_time(16,gw(m,FA_Events_routine_fg)!=0xcu?10:8);                         /* TONGARA-EXTRAS: 68000 time: loc_53372: cmpi.w, bne.s */
        if(gw(m,FA_Events_routine_fg)!=0xcu)goto loc_533A4;
        {
            uint32_t a1;uint16_t counter;int found;
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
            TRY(s3k_allocate_object(m,&a1,&counter,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found)cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: move.l */
            if(found)pl(m,a1,FA_Obj_FBZEndBoss);                                    /* bne.s loc_53388 not taken */
        }
        cpu_time(16,16,8,8,8,20,10);                                                /* TONGARA-EXTRAS: 68000 time: loc_53388: clr.w, st, move.w, move.w, move.w, move.l, bra.s */
        pw(m,FA_Screen_shake_flag,0);                                               /* loc_53388 */
        pb(m,FA_Events_bg+6u,0xff);
        d0=0x31c0;d4=0x31c0;d1=0x690;
        pl(m,o,FA_loc_533A4);
        goto loc_533B8;
    case ST_533A4:
    loc_533A4:
        cpu_time(12,8,12,8,12);                                                     /* TONGARA-EXTRAS: 68000 time: loc_533A4: move.w, move.w, add.w, move.w, sub.w */
        d4=gw(m,o+O_X);
        d0=(uint16_t)(0x31c0u+gw(m,FA_unkEE98));
        d1=(uint16_t)(0x690u-gw(m,FA_unkEE9C));
        goto loc_533B8;
    }
    return S3K_UNMAPPED;
loc_533B8:
    cpu_time(12,12,8,4,4,12);                                                       /* TONGARA-EXTRAS: 68000 time: loc_533B8: move.w, move.w, move.w, moveq, moveq, jmp SolidObjectTop */
    pw(m,o+O_X,d0);pw(m,o+O_Y,d1);
    return s3k_solid_object_top(m,o,0x4c0,0x11,d4,h->bus,h->user);                  /* d1=$4C0, d2=d3=$11, d4 = previous x */
}

/* FBZBossPillar_CheckPlayerPos: d0..d3 are the box, a1 the player; sets $30(a0) when inside. */
static void pillar_check_player(S3kMemory *m,uint32_t o,uint32_t a1,uint16_t d0,uint16_t d1,uint16_t d2,uint16_t d3){
    uint16_t d6=gw(m,a1+O_X);
    cpu_time(12,4,(int16_t)d6<(int16_t)d0?10:8);                                    /* TONGARA-EXTRAS: 68000 time: FBZBossPillar_CheckPlayerPos: move.w, cmp.w, blt.s */
    if((int16_t)d6<(int16_t)d0)cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if((int16_t)d6<(int16_t)d0)return;                                              /* blt.s */
    cpu_time(4,d6>=d1?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
    if(d6>=d1)cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if(d6>=d1)return;                                                               /* bhs.s */
    d6=gw(m,a1+O_Y);
    cpu_time(12,4,d6<d2?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.s */
    if(d6<d2)cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if(d6<d2)return;                                                                /* blo.s */
    cpu_time(4,d6>=d3?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
    if(d6>=d3)cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if(d6>=d3)return;                                                               /* bhs.s */
    cpu_time(12,gb(m,a1+O_CONTROL)&0x80u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if(gb(m,a1+O_CONTROL)&0x80u)cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: rts */
    if(gb(m,a1+O_CONTROL)&0x80u)return;                                             /* tst.b $2E(a1); bmi.s */
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: st, rts */
    pb(m,o+O_W30,0xff);                                                             /* st $30(a0) */
}
/* Obj_FBZBossPillar (init) falling into Obj_FBZBossPillarMain */
static S3kResult boss_pillar(S3kMemory *m,uint32_t o,Host *h,int init){
    if(init)cpu_time(20,16,16,16,16,16,24,16);                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b, move.b, move.w, move.w, move.l, move.w */
    if(init){
        pl(m,o,FA_Obj_FBZBossPillarMain);pb(m,o+O_RENDER,0x44);pb(m,o+O_HEIGHT,0xff);pb(m,o+O_WIDTH,0x20);
        pw(m,o+O_PRIORITY,0x300);pw(m,o+O_ART,MAKE_ART_TILE(FA_ArtTile_FBZBossPillar,2,1));
        pl(m,o+O_MAP,FA_Map_FBZ2Preboss);pw(m,o+O_CHILDSPR,2);
    }
    uint16_t d4=(uint16_t)(0x2de0u+gw(m,FA_unkEE98));                               /* Obj_FBZBossPillarMain */
    pw(m,o+O_X,d4);
    uint16_t d0=(uint16_t)(d4-0x200u),d1=d4;
    cpu_time(8,12,12,4,4,8,12,gw(m,o+O_W30)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: Obj_FBZBossPillarMain: move.w, add.w, move.w, move.w, move.w, subi.w, tst.w, beq.s */
    if(gw(m,o+O_W30))cpu_time(8);                                                   /* TONGARA-EXTRAS: 68000 time: addi.w */
    if(gw(m,o+O_W30))d1=(uint16_t)(d1+0x28u);                                       /* tst.w $30(a0); beq.s loc_5341E */
    uint16_t d5=(uint16_t)(0x580u-gw(m,FA_unkEE9C));                                /* loc_5341E */
    uint16_t d2=(uint16_t)(d5+0x80u),d3=(uint16_t)(d5+0x100u);
    pw(m,o+O_W30,0);
    cpu_time(8,12,4,4,8,8,16,8,18);                                                 /* TONGARA-EXTRAS: 68000 time: loc_5341E: move.w, sub.w, move.w, move.w, addi.w, addi.w, clr.w, lea, bsr.s FBZBossPillar_CheckPlayerPos */
    pillar_check_player(m,o,FA_Player_1,d0,d1,d2,d3);
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, bsr.s FBZBossPillar_CheckPlayerPos */
    pillar_check_player(m,o,FA_Player_2,d0,d1,d2,d3);
    cpu_time(12,gw(m,o+O_W30)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(!gw(m,o+O_W30))cpu_time(12,gw(m,o+O_W2E)?8:10);                              /* TONGARA-EXTRAS: 68000 time: loc_53456: tst.w, beq.s */
    if(gw(m,o+O_W30)){                                                              /* player in range: raise the pillar offset */
        cpu_time(16,gw(m,o+O_W2E)>=0x40u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(gw(m,o+O_W2E)<0x40u)cpu_time(16,10);                                     /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
        if(gw(m,o+O_W2E)<0x40u)pw(m,o+O_W2E,(uint16_t)(gw(m,o+O_W2E)+8u));         /* bhs.s loc_5346A */
    }else if(gw(m,o+O_W2E)){                                                        /* loc_53456 */
        uint16_t v=(uint16_t)(gw(m,o+O_W2E)-8u);pw(m,o+O_W2E,v);
        cpu_time(16,v?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
        if(!v)cpu_time(4,20);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if(!v)TRY(sfx(m,h,SFX_SPIKEBALLS));                                         /* hits the ground */
    }
    d5=(uint16_t)(d5-gw(m,o+O_W2E));                                                /* loc_5346A */
    pw(m,o+O_Y,d5);
    uint32_t a1=o+O_SUB2_X;
    d5=(uint16_t)(d5+0x80u);
    cpu_time(12,12,8,8,4);                                                          /* TONGARA-EXTRAS: 68000 time: loc_5346A: sub.w, move.w, lea, addi.w, moveq */
    for(unsigned i=0;i<2u;i++){                                                     /* moveq #1,d0 / dbf */
        cpu_time(8,12,8,8,i<1u?10:14);                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, subi.w, addq.w, dbf */
        pw(m,a1,d4);pw(m,a1+2u,d5);
        d5=(uint16_t)(d5-0x100u);a1+=6u;
    }
    cpu_time(4,8,8,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, move.w, move.w, jsr SolidObjectFull */
    TRY(solid_full(m,o,0x2b,0x100,0x100,d4,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,o);
}

/* Obj_FBZCloud: one-shot multisprite setup, then Draw_Sprite every frame */
static S3kResult cloud(S3kMemory *m,uint32_t o){
    cpu_time(20,16,16,16,16,16,24,12,4,4,4,4,8,8,16,16,8,12,12);                    /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b, move.b, move.w, move.w, move.l, move.w, add.w, move.w, add.w, add.w, lea, adda.w, move.w, move.w, move.w, move.b, jmp Draw_Sprite */
    pl(m,o,FA_Draw_Sprite);pb(m,o+O_RENDER,0x40);pb(m,o+O_HEIGHT,0xc);pb(m,o+O_WIDTH,0x2c);
    pw(m,o+O_PRIORITY,0x380);pw(m,o+O_ART,MAKE_ART_TILE(FA_ArtTile_FBZCloud,3,0));
    pl(m,o+O_MAP,FA_Map_FBZ2Preboss);
    uint16_t d0=gw(m,o+O_W2E);d0=(uint16_t)(d0+d0);uint16_t d1=d0;d0=(uint16_t)(d0+d0);d0=(uint16_t)(d0+d1);   /* index*6 */
    uint32_t a1=FA_FBZCloud_PositionFrameData+sx(d0);                               /* adda.w d0,a1 */
    uint16_t w;
    TRY(rom_word(m,a1,&w));pw(m,o+O_W2E,w);
    TRY(rom_word(m,a1+2u,&w));pw(m,o+O_W30,w);
    TRY(rom_word(m,a1+4u,&w));pb(m,o+O_FRAME,(uint8_t)w);
    return s3k_draw_sprite(m,o);
}

/* Obj_FBZExitHall */
static S3kResult exit_hall(S3kMemory *m,uint32_t o){
    cpu_time(20,4,12,18,24,10);                                                     /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, movea.l, move.l, jmp SetUp_ObjAttributes2 */
    pl(m,o,FA_Sprite_OnScreen_Test);
    uint32_t a1;TRY(rom_long(m,FA_off_86D12+(uint32_t)gb(m,o+O_SUBTYPE),&a1));      /* movea.l off_86D12(pc,d0.w),a1 */
    pl(m,o+O_MAP,FA_Map_FBZExitHall);
    return setup(m,o,a1,2);                                                         /* SetUp_ObjAttributes2 */
}

/* sub_86A64 */
static S3kResult prison_frame_from_subtype(S3kMemory *m,uint32_t o){
    cpu_time(4,12,8,22,16);                                                         /* TONGARA-EXTRAS: 68000 time: sub_86A64: moveq, move.b, lsr.w, move.b, rts */
    uint8_t v;TRY(rom_byte(m,FA_byte_86A74+(uint32_t)(gb(m,o+O_SUBTYPE)>>1),&v));pb(m,o+O_FRAME,v);return S3K_OK;
}
/* sub_8635E: launch the player in a1 with d0 as y velocity */
static S3kResult player_spring_launch(S3kMemory *m,uint32_t a1,uint16_t d0,Host *h){
    pw(m,a1+O_YVEL,d0);
    pb(m,a1+O_STATUS,(uint8_t)(gb(m,a1+O_STATUS)|0x02u));                           /* bset #Status_InAir */
    pb(m,a1+O_STATUS,(uint8_t)(gb(m,a1+O_STATUS)&~0x08u));                          /* bclr #Status_OnObj */
    pb(m,a1+O_JUMPING,0);pb(m,a1+O_SPINDASH,0);
    pb(m,a1+O_ANIM,0x10);pb(m,a1+O_ROUTINE,2);
    cpu_time(12,20,20,16,16,16,16,4,12);                                            /* TONGARA-EXTRAS: 68000 time: sub_8635E: move.w, bset, bclr, clr.b, clr.b, move.b, move.b, moveq, jmp Play_SFX */
    return sfx(m,h,SFX_SPRING);
}
/* sub_89D9C then Sprite_CheckDeleteTouch */
static S3kResult prison_solid_and_delete(S3kMemory *m,uint32_t o,Host *h){
    cpu_time(18,4,4,4,12,12);                                                       /* TONGARA-EXTRAS: 68000 time: loc_89C54: bsr.w sub_89D9C, moveq, moveq, moveq, move.w, jmp SolidObjectFull */
    TRY(solid_full(m,o,0x2b,0x18,0x18,gw(m,o+O_X),h));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
    return s3k_sprite_check_delete(m,o,0,1,0);
}
/* sub_89DAC: subtype dispatch for the opened prison */
static S3kResult prison_release(S3kMemory *m,uint32_t o,Host *h){
    cpu_time(4,12,4,14,14);                                                         /* TONGARA-EXTRAS: 68000 time: sub_89DAC: moveq, move.b, add.w, move.w, jmp */
    switch(gb(m,o+O_SUBTYPE)){
    case 0:
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: loc_89DC4: lea, jmp CreateChild1_Normal */
        return child1(m,o,FA_ChildObjDat_89ED0);                                 /* loc_89DC4 */
    case 1:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_89DCC: move.w, jsr Play_SFX */
        TRY(sfx(m,h,SFX_RINGLOSS));
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        return child1(m,o,FA_ChildObjDat_89EF0);      /* loc_89DCC */
    case 2:
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_89DDE: lea, jsr CreateChild1_Normal */
        TRY(child1(m,o,FA_ChildObjDat_89F16));
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        return child1(m,o,FA_ChildObjDat_89F24);   /* loc_89DDE */
    case 3:{                                                                        /* set_Hyudoro */
        cpu_time(16,12,16,16,20);                                                   /* TONGARA-EXTRAS: 68000 time: set_Hyudoro: move.b, lea, move.w, move.w, jsr Save_Level_Data */
        pb(m,FA_Last_star_post_hit,1);
        uint16_t w;TRY(rom_word(m,FA_SOZ2_Start,&w));pw(m,FA_Saved_X_pos,w);
        TRY(rom_word(m,FA_SOZ2_Start+2u,&w));pw(m,FA_Saved_Y_pos,w);
        TRY(s3k_save_level_data(m));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        return child1(m,o,FA_SOZ_capsule_Hyudoro_set_tbl);
    }
    }
    return S3K_UNMAPPED;                                                            /* subtype beyond off_89DBC */
}
/* Obj_FBZEggPrison */
static S3kResult egg_prison_init(S3kMemory *m,uint32_t o){
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(setup(m,o,FA_ObjDat_FBZEggPrison,1));
    pl(m,o,FA_loc_89C14);
    cpu_time(20,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: move.l, lea, jsr CreateChild1_Normal */
    TRY(child1(m,o,FA_ChildObjDat_89EA8));
    uint16_t d0=gw(m,o+O_RESPAWN);
    cpu_time(12,d0?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if(!d0)cpu_time(16);                                                            /* TONGARA-EXTRAS: 68000 time: rts */
    if(!d0)return S3K_OK;                                                           /* locret_89C12 */
    uint32_t a2=sx(d0);
    cpu_time(4,12,gb(m,a2)&1u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
    if(!(gb(m,a2)&1u))cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if(!(gb(m,a2)&1u))return S3K_OK;                                                /* btst #0,(a2) */
    cpu_time(20,16,20,16);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.b, bset, rts */
    pl(m,o,FA_loc_89C54);pb(m,o+O_FRAME,1);
    pb(m,o+O_F38,(uint8_t)(gb(m,o+O_F38)|0x20u));
    return S3K_OK;
}
/* loc_89C14 falling into loc_89C54 */
static S3kResult egg_prison_main(S3kMemory *m,uint32_t o,Host *h,int opened){
    if(!opened)cpu_time(16,gb(m,o+O_F38)&2u?8:10);                                  /* TONGARA-EXTRAS: 68000 time: loc_89C14: btst, beq.s */
    if(!opened){
        if(gb(m,o+O_F38)&2u){                                                       /* btst #1,$38(a0); beq.w loc_89C54 */
            pl(m,o,FA_loc_89C54);pb(m,o+O_FRAME,1);
            uint16_t d0=gw(m,o+O_RESPAWN);
            cpu_time(20,16,12,d0?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.w, beq.s */
            if(d0)cpu_time(4,16);                                                   /* TONGARA-EXTRAS: 68000 time: movea.w, bset */
            if(d0){uint32_t a2=sx(d0);pb(m,a2,(uint8_t)(gb(m,a2)|1u));}             /* bset #0,(a2) */
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: loc_89C34: bsr.w sub_89DAC */
            TRY(prison_release(m,o,h));                                             /* sub_89DAC */
            uint32_t a1;uint16_t counter;int found;
            cpu_uncounted(1);                                                       /* TONGARA-EXTRAS: 68000 time: the port finds the child slot first */
#if S3K_TONGARA_EXTRAS
            S3kResult e=s3k_allocate_object_after(m,o,&a1,&counter,&found);
            cpu_uncounted(0);                                                       /* TONGARA-EXTRAS: 68000 time: counted again */
            TRY(e);
#else
            TRY(s3k_allocate_object_after(m,o,&a1,&counter,&found));
#endif
            uint32_t table=FA_Child6_CreateBossExplosion;unsigned n;
            cpu_time(12,20);                                                        /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
            TRY(s3k_create_child6_simple(m,o,&table,&n));
            cpu_time(n?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(n)cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b */
            if(n)pb(m,a1+O_SUBTYPE,8);                                              /* bne.s loc_89C4C */
            cpu_time(8,18);                                                         /* TONGARA-EXTRAS: 68000 time: loc_89C4C: lea, jsr CreateChild1_Normal */
            TRY(child1(m,o,FA_ChildObjDat_89EB0));
        }
    }
    return prison_solid_and_delete(m,o,h);                                          /* loc_89C54 */
}
/* loc_89C5C: the capsule button child */
static S3kResult prison_button(S3kMemory *m,uint32_t o){
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_89C5C: lea, jsr SetUp_ObjAttributes3 */
    TRY(setup(m,o,FA_word_86B3E,3));
    pl(m,o,FA_loc_8672A);
    uint32_t a1=parent3(m,o);
    cpu_time(20,12,16,gb(m,a1+O_F38)&0x20u?8:10);                                   /* TONGARA-EXTRAS: 68000 time: move.l, movea.w, btst, beq.s */
    if(!(gb(m,a1+O_F38)&0x20u))cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if(!(gb(m,a1+O_F38)&0x20u))return S3K_OK;                                       /* btst #5,$38(a1); beq.s locret_89C84 */
    cpu_time(20,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.b, rts */
    pl(m,o,FA_loc_86754);pb(m,o+O_FRAME,0xc);
    return S3K_OK;
}
/* Obj_FBZSpringPlunger */
static S3kResult spring_plunger(S3kMemory *m,uint32_t o,Host *h){
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(setup(m,o,FA_ObjDat_FBZSpringPlunger,1));
    pb(m,o+O_FRAME,5);
    cpu_time(16,20,8,8,8,12,12);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, jsr sub_86A3E, move.w, move.w, move.w, move.w, jmp SolidObjectFull */
    TRY(solid_full(m,o,0x1b,4,6,gw(m,o+O_X),h));                                    /* sub_86A3E */
    uint8_t d0=(uint8_t)(gb(m,o+O_STATUS)&0x18u);                                   /* standing_mask */
    cpu_time(12,8,d0?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
    if(d0){
        pb(m,o+O_FRAME,6);
        cpu_time(16,10,d0&0x08u?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.b, btst, beq.s */
        if(d0&0x08u){                                                               /* p1_standing_bit */
            pb(m,o+O_FRAME,0xc);
            cpu_time(16,8,8,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, lea, move.w, jsr sub_8635E */
            TRY(player_spring_launch(m,FA_Player_1,0xf600,h));
            d0=(uint8_t)SFX_SPRING;                                                 /* sub_8635E leaves d0 = sfx_Spring ($B1) */
        }
        cpu_time(10,d0&0x10u?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_89CC4: btst, beq.s */
        if(d0&0x10u){                                                               /* btst #p2_standing_bit,d0 */
            pb(m,o+O_FRAME,0xc);
            cpu_time(16,8,8,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, lea, move.w, jsr sub_8635E */
            TRY(player_spring_launch(m,FA_Player_2,0xf600,h));
        }
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_89CDE: jmp Sprite_CheckDelete */
    return s3k_sprite_check_delete(m,o,0,0,0);                                      /* loc_89CDE */
}

/* sub_89DEE: animal/debris child setup from the prison subtype */
static S3kResult animal_setup(S3kMemory *m,uint32_t o){
    uint16_t d0=gb(m,o+O_SUBTYPE),d1=d0,d2;
    cpu_time(4,12,4,8,8,14,12,12,8,4,22,4,12,4,12,8,8,14,12,12,30,10,12,12,12,8,12);/* TONGARA-EXTRAS: 68000 time: sub_89DEE: moveq, move.b, move.w, andi.w, lea, move.w, move.w, move.w, andi.w, move.w, move.w, moveq, move.b, add.w, lea, adda.w, lsr.w, move.b, lsl.w, lea, move.l, lsl.w, move.w, movea.w, move.w, move.w, cmp.w */
    d0&=6u;
    TRY(rom_word(m,FA_word_89E6C+d0,&d2));pw(m,o+O_YVEL,d2);pw(m,o+O_W3E,d2);
    d0&=2u;d2=d0;
    TRY(rom_word(m,FA_word_89E74+d2,&d2));pw(m,o+O_ART,d2);
    uint8_t zone=gb(m,FA_Current_zone);
    uint8_t kind;TRY(rom_byte(m,FA_byte_2C7BA+2u*(uint32_t)zone+(uint32_t)(d0>>1),&kind));
    uint32_t map;TRY(rom_long(m,FA_word_2C7EA+4u+((uint32_t)kind<<3),&map));
    pl(m,o+O_MAP,map);
    pw(m,o+O_W2E,(uint16_t)(d1<<2));
    uint32_t a1=parent3(m,o);
    uint16_t xv=0x200;
    cpu_time(gw(m,o+O_X)<gw(m,a1+O_X)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: bhs.s */
    if(gw(m,o+O_X)<gw(m,a1+O_X))cpu_time(4);                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
    if(gw(m,o+O_X)<gw(m,a1+O_X))xv=(uint16_t)-0x200;                                /* bhs.s loc_89E54 not taken */
    pw(m,o+O_XVEL,xv);
    pb(m,o+O_RENDER,(uint8_t)(gb(m,o+O_RENDER)&~1u));
    cpu_time(12,20,12,xv&0x8000u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_89E54: move.w, bclr, tst.w, bpl.s */
    if(xv&0x8000u)cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: bset */
    if(xv&0x8000u)pb(m,o+O_RENDER,(uint8_t)(gb(m,o+O_RENDER)|1u));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* loc_89CE2 */
static S3kResult animal_init(S3kMemory *m,uint32_t o){
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_89CE2: lea, jsr SetUp_ObjAttributes3 */
    TRY(setup(m,o,FA_word_89E96,3));
    pl(m,o,FA_loc_89D02);pb(m,o+O_YRAD,8);
    cpu_time(20,16,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.b, bsr.w sub_89DEE */
    TRY(animal_setup(m,o));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,o);
}
/* loc_89D02 */
static S3kResult animal_wait(S3kMemory *m,uint32_t o){
    uint16_t v=(uint16_t)(gw(m,o+O_W2E)-1u);pw(m,o+O_W2E,v);
    cpu_time(16,v&0x8000u?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_89D02: subq.w, bpl.s */
    if(v&0x8000u)cpu_time(20,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_89D14: jmp Sprite_CheckDelete */
    if(v&0x8000u){pl(m,o,FA_loc_89D18);pw(m,o+O_PRIORITY,0x80);}                    /* bpl.s loc_89D14 not taken */
    return s3k_sprite_check_delete(m,o,0,0,0);
}
/* loc_89D18 */
static S3kResult animal_fall(S3kMemory *m,uint32_t o){
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    cpu_time(18,4,12,4,24,24,12,16,4,24,24,16);                                     /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity, moveq, move.w, ext.l, lsl.l, add.l, move.w, add.w, ext.l, lsl.l, add.l, rts */
    pl(m,o+O_X,gl(m,o+O_X)+(uint32_t)((int32_t)(int16_t)gw(m,o+O_XVEL)*256));       /* MoveSprite_LightGravity */
    int16_t old=(int16_t)gw(m,o+O_YVEL);pw(m,o+O_YVEL,(uint16_t)(old+0x20));
    pl(m,o+O_Y,gl(m,o+O_Y)+(uint32_t)((int32_t)old*256));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
    int16_t d1;uint8_t angle;TRY(s3k_object_floor_distance(m,o,0,0,&d1,&angle));    /* ObjCheckFloorDist */
    cpu_time(4,d1<0?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if(d1<0)cpu_time(16,20);                                                        /* TONGARA-EXTRAS: 68000 time: add.w, move.w */
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: loc_89D30: moveq */
    vints=gb(m,FA_V_int_run_count+3u);                                              /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,vints&8u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if(!(vints&8u))cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,10);                                                                /* TONGARA-EXTRAS: 68000 time: loc_89D3C: move.b, jmp Sprite_CheckDelete */
    if(d1<0){pw(m,o+O_Y,(uint16_t)(gw(m,o+O_Y)+(uint16_t)d1));pw(m,o+O_YVEL,gw(m,o+O_W3E));}   /* bpl.s loc_89D30 not taken */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    pb(m,o+O_FRAME,(vints&8u)?0:1);                           /* loc_89D30 */       /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    pb(m,o+O_FRAME,(gb(m,FA_V_int_run_count+3u)&8u)?0:1);                           /* loc_89D30 */
#endif
    return s3k_sprite_check_delete(m,o,0,0,0);
}
/* loc_89D44: bouncing ring */
static S3kResult prison_ring(S3kMemory *m,uint32_t o){
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_89D44: lea, jsr SetUp_ObjAttributes */
    TRY(setup(m,o,FA_ObjDat3_89E9C,1));
    cpu_time(20,16,16,16,16,4,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b, move.b, move.b, moveq, jsr Set_IndexedVelocity */
    pl(m,o,FA_Obj_Bouncing_Ring);pb(m,FA_Ring_spill_anim_counter,0xff);
    pb(m,o+O_YRAD,8);pb(m,o+O_XRAD,8);pb(m,o+O_RENDER,0x84);
    TRY(s3k_set_indexed_velocity(m,o,4));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,o);
}
/* loc_89D78: debris */
static S3kResult prison_debris(S3kMemory *m,uint32_t o){
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_89D78: lea, jsr SetUp_ObjAttributes3 */
    TRY(setup(m,o,FA_word_89E90,3));
    pl(m,o,FA_Obj_FlickerMove);
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, jsr sub_86A64 */
    TRY(prison_frame_from_subtype(m,o));                                            /* sub_86A64 */
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Set_IndexedVelocity */
    TRY(s3k_set_indexed_velocity(m,o,4));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,o);
}

S3kResult s3k_fbz_fa_call(S3kMemory *m,uint32_t code,uint32_t o,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    Host h={bus,user};
    *handled=1;
    switch(code){
    case FA_Obj_FBZOutdoorBGMotion:return outdoor_bg_motion(m,o);
    case FA_Obj_FBZEndBossEventControl:return end_boss_event_control(m,o,&h,ST_INIT);
    case FA_loc_532E0:return end_boss_event_control(m,o,&h,ST_532E0);
    case FA_loc_532F0:return end_boss_event_control(m,o,&h,ST_532F0);
    case FA_loc_53322:return end_boss_event_control(m,o,&h,ST_53322);
    case FA_loc_5333A:return end_boss_event_control(m,o,&h,ST_5333A);
    case FA_loc_53372:return end_boss_event_control(m,o,&h,ST_53372);
    case FA_loc_533A4:return end_boss_event_control(m,o,&h,ST_533A4);
    case FA_Obj_FBZBossPillar:return boss_pillar(m,o,&h,1);
    case FA_Obj_FBZBossPillarMain:return boss_pillar(m,o,&h,0);
    case FA_Obj_FBZCloud:return cloud(m,o);
    case FA_Draw_Sprite:return s3k_draw_sprite(m,o);
    case FA_Obj_FBZExitHall:return exit_hall(m,o);
    case FA_Obj_FBZEggPrison:return egg_prison_init(m,o);
    case FA_loc_89C14:return egg_prison_main(m,o,&h,0);
    case FA_loc_89C54:return egg_prison_main(m,o,&h,1);
    case FA_loc_89C5C:return prison_button(m,o);
    case FA_Obj_FBZSpringPlunger:return spring_plunger(m,o,&h);
    case FA_loc_89CE2:return animal_init(m,o);
    case FA_loc_89D02:return animal_wait(m,o);
    case FA_loc_89D18:return animal_fall(m,o);
    case FA_loc_89D44:return prison_ring(m,o);
    case FA_loc_89D78:return prison_debris(m,o);
    default:break;
    }
    *handled=0;
    return S3K_OK;
}

/* AfterBoss_FBZ ($83CB2): rts */
S3kResult s3k_fbz_fa_after_boss_fbz(S3kMemory *m){
    return m?S3K_OK:S3K_BAD_ARGUMENT;
}
