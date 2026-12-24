/* Launch Base Zone Act 2 final boss: Obj_LBZFinalBoss2 (sonic3k.asm loc_742A8 ... Pal_LBZFinalBoss2) with every
 * state routine, callback, child object, shared helper and the hand-off to Mushroom Hill. Original labels are kept
 * in comments; each "move.l #loc_x,(a0)" state is its own dispatch case keyed by the ROM address of the code
 * pointer. Tables/palette/art are read from the supplied ROM at runtime. FixBugs=0 quirks are preserved. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_lbz_final2.h"
#include "s3k_endsign.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
typedef struct{S3kZ80Bus bus;void*user;}Host;
enum{RENDER=4,ROUTINE=5,PRIORITY=8,ART=10,XPOS=16,YPOS=20,XVEL=24,YVEL=26,GVEL=28,YRADIUS=30,HITTIMER=32,FRAME=34,ANIMFRAME=35,
     ANIMTIMER=36,SAVEDCOLL=37,COLLFLAGS=40,COLLPROP=41,STATUS=42,STATUS2=43,SUBTYPE=44,TIMER=46,SCRIPT=48,CALLBACK=52,
     FLAGS38=56,BYTE39=57,WORD3A=58,BYTE3C=60,WORD3C=60,DX=66,DY=67,CHILD44=68,PARENT=70,
     P_ANIM=32,P_OBJCTRL=46,P_JUMPING=64,P_SPINDASH=61,P_INVULN=52,P_CHARACTER=56};
static uint16_t w(const uint8_t*o,unsigned a){return s3k_be16(o+a);}
static void put(uint8_t*o,unsigned a,uint16_t v){s3k_put16(o+a,v);}
static uint16_t rw(S3kMemory*m,uint32_t a){return s3k_be16(RAM(m,a));}
static void pw(S3kMemory*m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
static uint8_t*by_word(S3kMemory*m,const uint8_t*o,unsigned a){return RAM(m,(uint32_t)s3k_signed16(w(o,a)));}
static uint8_t*player(S3kMemory*m){return RAM(m,LBZF2_RAM_Player_1);}
static S3kResult rom16(S3kMemory*m,uint32_t a,uint16_t*v){const uint8_t*p;TRY(s3k_rom_slice(&m->rom,a,2,&p));*v=s3k_be16(p);return S3K_OK;}
static S3kResult setup(S3kMemory*m,uint32_t a,uint32_t table,unsigned variant){return s3k_set_up_obj_attributes(m,a,&table,variant);}
/* CreateChild1_Normal / CreateChild6_Simple; *a1 is the register left by the call and *ok is the Z flag (all made). */
static S3kResult make(S3kMemory*m,uint32_t a0,uint32_t table,int six,uint32_t*a1,int*ok){
    uint32_t first;uint16_t n;int found;unsigned made;
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: the port finding a1; the 68000 makes no such call */
#if S3K_TONGARA_EXTRAS
    S3kResult e=s3k_allocate_object_after(m,a0,&first,&n,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: counted again */
    TRY(e);
#else
    TRY(s3k_allocate_object_after(m,a0,&first,&n,&found));
#endif
    TRY(six?s3k_create_child6_simple(m,a0,&table,&made):s3k_create_child1_normal(m,a0,&table,&made));
    if(a1){*a1=first;}
    if(ok){*ok=made>0;}
    return S3K_OK;}
static S3kResult make1(S3kMemory*m,uint32_t a0,uint32_t table){return make(m,a0,table,0,NULL,NULL);}
static uint32_t rnd(S3kMemory*m){uint32_t seed=s3k_be32(RAM(m,LBZF2_RAM_RNG_seed));uint32_t v=s3k_random_number(&seed);s3k_put32(RAM(m,LBZF2_RAM_RNG_seed),seed);return v;}
static void move2(uint8_t*o){s3k_move_sprite2((S3kObject*)(void*)o);}
static void move1(uint8_t*o){s3k_move_sprite((S3kObject*)(void*)o);}
/* MoveSprite_LightGravity (d1=$20) */
static void light_gravity(uint8_t*o){
    cpu_time(4,12,4,24,24,12,16,4,24,24,16);                                        /* TONGARA-EXTRAS: 68000 time: MoveSprite_LightGravity: moveq, move.w, ext.l, lsl.l, add.l, move.w, add.w, ext.l, lsl.l, add.l, rts */
    s3k_put32(o+XPOS,s3k_be32(o+XPOS)+(uint32_t)((int32_t)(int16_t)w(o,XVEL)*256));
    int16_t v=(int16_t)w(o,YVEL);put(o,YVEL,(uint16_t)(v+0x20));
    s3k_put32(o+YPOS,s3k_be32(o+YPOS)+(uint32_t)((int32_t)v*256));}
static S3kResult player_load_plc(S3kMemory*m){      /* Player_Load_PLC (Player_1) */
    cpu_time(12,8,4,12,10,18,16);                                                   /* TONGARA-EXTRAS: 68000 time: Player_Load_PLC: move.l, lea, moveq, move.b, lsl.w, movea.l, jsr (a1) */
    switch(player(m)[P_CHARACTER]){
    case 0:return s3k_sonic_load_plc(m,LBZF2_RAM_Player_1);
    case 1:return s3k_tails_load_plc(m,LBZF2_RAM_Player_1);
    case 2:return s3k_knuckles_load_plc_frame(m,player(m)[FRAME]);}
    return S3K_UNMAPPED;}
static S3kResult callback(void*user,S3kMemory*m,uint32_t code,uint32_t*object,uint16_t*counter);
static S3kResult wait(S3kMemory*m,uint32_t*object,Host*h){uint16_t n=0;return s3k_object_wait(m,object,&n,callback,h);}

/* sub_74FA8: bounce off the screen edges (d1 = left margin, d2 = right margin) */
static void sub_74FA8(S3kMemory*m,uint8_t*o,uint16_t d1,uint16_t d2){
    uint16_t d0=rw(m,LBZF2_RAM_Camera_X_pos);
    cpu_time(12,12,(w(o,XVEL)&0x8000u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: sub_74FA8: move.w, tst.w, bmi.s */
    if(w(o,XVEL)&0x8000u)cpu_time(4,12,(uint16_t)(d0+d1)<w(o,XPOS)?10:8);           /* TONGARA-EXTRAS: 68000 time: loc_74FBE: add.w, cmp.w, blo.s */
    else cpu_time(4,12,(uint16_t)(d0+d2)<=w(o,XPOS)?10:8);                          /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bls.s */
    if(!(w(o,XVEL)&0x8000u) && !((uint16_t)(d0+d2)<=w(o,XPOS)))cpu_time(10,16);     /* TONGARA-EXTRAS: 68000 time: bra.w, locret_74FD0: rts */
    if((w(o,XVEL)&0x8000u) && (uint16_t)(d0+d1)<w(o,XPOS))cpu_time(16);             /* TONGARA-EXTRAS: 68000 time: locret_74FD0: rts */
    if(w(o,XVEL)&0x8000u){d0=(uint16_t)(d0+d1);if(d0<w(o,XPOS))return;}
    else{d0=(uint16_t)(d0+d2);if(!(d0<=w(o,XPOS)))return;}
    cpu_time(20,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_74FC6: bchg, neg.w, rts */
    o[RENDER]^=1u;put(o,XVEL,(uint16_t)(0u-w(o,XVEL)));}   /* loc_74FC6 */
/* loc_74F82 */
static void loc_74F82(S3kMemory*m,uint8_t*o){
    cpu_time(8,16,(o[RENDER]&1u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_74F82: move.w, btst, beq.s */
    if(o[RENDER]&1u)cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_74F90: move.w, jsr Random_Number */
    int16_t d0=-0x300;if(o[RENDER]&1u)d0=0x300;put(o,XVEL,(uint16_t)d0);put(o,TIMER,(uint16_t)(((uint16_t)rnd(m)&0x7fu)+0xc0u));
    cpu_time(8,8,12,16);                                                            /* TONGARA-EXTRAS: 68000 time: andi.w, addi.w, move.w, rts */
}
/* loc_74F24 */
static S3kResult loc_74F24(S3kMemory*m,uint8_t*o){
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_74F24: jsr Random_Number */
    uint16_t d0=(uint16_t)(rnd(m)&6u);put(o,WORD3A,d0);
    cpu_time(8,12,12,8,8,16,(o[RENDER]&1u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: andi.w, move.w, move.w, move.w, move.w, btst, beq.s */
    if(o[RENDER]&1u)cpu_time(8,4);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, neg.w */
    cpu_time(4,12,12,12,14,4,12,22,16,16);                                          /* TONGARA-EXTRAS: 68000 time: loc_74F4C: add.w, move.w, move.w, move.w, move.w, add.w, move.w, move.w, move.w, rts */
    uint16_t d1=rw(m,LBZF2_RAM_Camera_X_pos),d2=0x1a8,d3=0xfd00u,v;
    if(o[RENDER]&1u){d2=0xff98u;d3=(uint16_t)(0u-d3);}
    put(o,XPOS,(uint16_t)(d1+d2));put(o,XVEL,d3);
    d1=rw(m,LBZF2_RAM_Camera_Y_pos);TRY(rom16(m,0x74f72u+d0,&d2));put(o,YPOS,(uint16_t)(d1+d2));   /* word_74F72 */
    TRY(rom16(m,0x74f7au+d0,&v));put(o,YVEL,v);put(o,WORD3C,8);return S3K_OK;}                      /* word_74F7A */
/* sub_75084: boss flash palette copy */
static S3kResult sub_75084(S3kMemory*m,uint16_t d0){
    cpu_time(8,12,12);                                                              /* TONGARA-EXTRAS: 68000 time: sub_75084: lea, lea, jmp CopyWordData_6 */
    return s3k_copy_word_data(m,LBZF2_word_75092,LBZF2_word_7509E+d0,6);}
#if S3K_TONGARA_EXTRAS
/* TONGARA-EXTRAS: BIG ARMS ROUTE: the Big Arm beaten while it holds Sonic (partner Tails can land
 * the last hit then). Only freed, he would land on the beaten Big Arm and sink through the floor
 * with it, so he is thrown clear unhurt, as loc_7468C throws off an invincible player. */
static void route_let_go(S3kMemory*m,uint8_t*o){
    uint8_t*p=player(m);
    s3k_restore_player_control(m,LBZF2_RAM_Player_1);
    if(!o[48])return;
    o[48]=0;                                /* the hand lets go; grab_check grabs no more for a beaten Big Arm */
    put(p,XVEL,w(p,XPOS)<w(o,XPOS)?0xfc00:0x400);put(p,YVEL,0xfc00);p[STATUS]|=2u;p[STATUS]&=(uint8_t)~8u;
    p[P_JUMPING]=0;p[P_SPINDASH]=0;p[P_ANIM]=2;p[ROUTINE]=2;}
/* TONGARA-EXTRAS: BIG ARMS ROUTE: Sonic 3's defeat of the Big Arm, loc_51D52 (s3.asm 100342, in sub_51CDE).
 * S3&K's loc_75046 waits through Wait_FadeToLevelMusic (with a fade to the level music), makes the
 * explosion with CreateChild6_Simple and adds child ChildObjDat_75186. Sonic 3 waits $3F frames in
 * Wait_Draw (no music change), makes the explosion with CreateChild1_Normal, and has no such child.
 * Its jmp SaveGame is left out: the route goes on into S3&K's ending, which saves at Mushroom Hill. */
static S3kResult s3_loc_51D52(S3kMemory*m,uint32_t object,Host*h){
    uint8_t*o=RAM(m,object);uint32_t a1;int ok;
    cpu_time(20,24,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_51D52: move.l, move.l, jsr BossDefeated_StopTimer */
    s3k_put32(o,LBZF2_S3_Wait_Draw);s3k_put32(o+CALLBACK,LBZF2_loc_746D8);   /* Sonic 3's loc_510DE is S3&K's loc_746D8 */
    TRY(s3k_boss_defeated(m,object,1,h->bus,h->user));
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
    TRY(make(m,object,LBZF2_Child6_CreateBossExplosion,0,&a1,&ok));
    cpu_time(ok?8:10);                                                              /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(ok)cpu_time(16);                                                             /* TONGARA-EXTRAS: 68000 time: move.b */
    if(ok)RAM(m,a1)[SUBTYPE]=4;
    cpu_time(12,o[48]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: loc_51D78: tst.b, bne.s */
    if(!o[48])cpu_time(18);                                                         /* TONGARA-EXTRAS: 68000 time: jsr Restore_PlayerControl */
    /* The bug kept by both games frees Sonic only when he is not held. The route frees him here
     * anyway, as partner Tails can land the last hit while the Big Arm holds him. */
    route_let_go(m,o);
    return S3K_OK;}
#endif
/* sub_74FD2: hit flash, hit points and defeat (runs after every Obj_LBZFinalBoss2 routine) */
static S3kResult sub_74FD2(S3kMemory*m,uint32_t object,Host*h){
    uint8_t*o=RAM(m,object);
    cpu_time(16,o[ROUTINE]<8u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: sub_74FD2: cmpi.b, blo.s */
    if(o[ROUTINE]<8u)cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_75044: rts */
    if(o[ROUTINE]<8u)return S3K_OK;
    cpu_time(12,o[COLLFLAGS]?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(o[COLLFLAGS])cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_75044: rts */
    if(o[COLLFLAGS])return S3K_OK;
    cpu_time(12,o[COLLPROP]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
    if(!o[COLLPROP]){   /* loc_75046 */
#if S3K_TONGARA_EXTRAS
        if(s3k_lbz_sonic_big_arm_s3(m))return s3_loc_51D52(m,object,h);            /* TONGARA-EXTRAS: BIG ARMS ROUTE, SONIC 3: Sonic 3's defeat */
#endif
        uint32_t a1;int ok;
        cpu_time(20,24,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_75046: move.l, move.l, jsr BossDefeated_StopTimer */
        s3k_put32(o,LBZF2_Wait_FadeToLevelMusic);s3k_put32(o+CALLBACK,LBZF2_loc_746D8);
        TRY(s3k_boss_defeated(m,object,1,h->bus,h->user));
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
        TRY(make(m,object,LBZF2_Child6_CreateBossExplosion,1,&a1,&ok));
        cpu_time(ok?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(ok)cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(12,o[48]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_7506E: tst.b, bne.s */
        if(!o[48])cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: jsr Restore_PlayerControl */
        if(ok)RAM(m,a1)[SUBTYPE]=4;
        if(!o[48])s3k_restore_player_control(m,LBZF2_RAM_Player_1);   /* Bug kept: tst.b $30(a0)/bne frees the player only if not held */
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7507A: lea, jmp CreateChild1_Normal */
        TRY(make1(m,object,LBZF2_ChildObjDat_75186));
        if(s3k_lbz_sonic_big_arm(m)){   /* the route's S3&K version (Sonic 3's has gone to s3_loc_51D52) */
            /* Keep Sonic's original ending/music timing; do not start the Knuckles fade/capsule path.
             * Partner Tails can deliver the last hit while Sonic is held. Always release him here. */
#if S3K_TONGARA_EXTRAS
            route_let_go(m,o);                                                      /* TONGARA-EXTRAS: thrown clear if held */
#else
            s3k_restore_player_control(m,LBZF2_RAM_Player_1);
#endif
            return callback(h,m,LBZF2_loc_746D8,&object,NULL);
        }
        return S3K_OK;}
    cpu_time(12,o[HITTIMER]?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(!o[HITTIMER]){
        cpu_time(16,o[ROUTINE]==0xa?8:10);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if(o[ROUTINE]==0xa)cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_74FFA: move.b, moveq, jsr Play_SFX */
        if(o[ROUTINE]==0xa)put(o,WORD3A,8);
        o[HITTIMER]=0x3c;TRY(s3k_play_sfx(m,0x6e,h->bus,h->user));
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: movea.w, clr.b */
        RAM(m,(uint32_t)s3k_signed16(w(o,CHILD44)))[COLLFLAGS]=0;}
    o[STATUS]|=0x40u;                                              /* loc_75010 */
    cpu_time(20,4,16,(o[HITTIMER]&1u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_75010: bset, moveq, btst, bne.s */
    if(!(o[HITTIMER]&1u))cpu_time(8);                                               /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_75024: bsr.w sub_75084 */
    uint16_t d0=0;if(!(o[HITTIMER]&1u))d0=12;
    TRY(sub_75084(m,d0));
    o[HITTIMER]--;
    cpu_time(16,o[HITTIMER]?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if(o[HITTIMER])cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_75044: rts */
    else cpu_time(20,20,12,16,16);                                                  /* TONGARA-EXTRAS: 68000 time: bclr, move.b, movea.w, move.b, rts */
    if(o[HITTIMER])return S3K_OK;
    o[STATUS]&=(uint8_t)~0x40u;o[COLLFLAGS]=o[SAVEDCOLL];
    RAM(m,(uint32_t)s3k_signed16(w(o,CHILD44)))[COLLFLAGS]=0xad;return S3K_OK;}

/* loc_74360 */
static void loc_74360(uint8_t*o){
    cpu_time(16,16,24,16);                                                          /* TONGARA-EXTRAS: 68000 time: loc_74360: move.b, move.w, move.l, locret_74374: rts */
    o[ROUTINE]=8;put(o,TIMER,0x7f);s3k_put32(o+CALLBACK,LBZF2_loc_74376);}
/* loc_743AE */
static void loc_743AE(S3kMemory*m,uint8_t*o){
    cpu_time(16,16,16,24,20,10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_743AE: move.b, clr.b, clr.w, move.l, move.w, bra.w loc_74F82 */
    o[ROUTINE]=0xc;o[BYTE39]=0;put(o,YVEL,0);s3k_put32(o+CALLBACK,LBZF2_loc_74428);put(o,YPOS,rw(m,LBZF2_RAM_Camera_Y_pos));loc_74F82(m,o);}
#if S3K_TONGARA_EXTRAS
/* TONGARA-EXTRAS: BIG ARMS ROUTE, S3&K: frames left before the Big Arm's track starts, after
 * the music has faded out (0: none waiting), as Sonic 3's Obj_Song_Fade_Transition counts. */
static unsigned big_arm_music_wait;

static S3kResult big_arm_music(S3kMemory*m,Host*h){
    if(!big_arm_music_wait || --big_arm_music_wait)return S3K_OK;
    /* Sonic's restored final fight uses S3's final-boss track, not Beam Rocket's theme. */
    *RAM(m,S3K_RAM_CURRENT_MUSIC+1u)=0x30;
    return s3k_play_music(m,0x30,h->bus,h->user);
}
/* TONGARA-EXTRAS: BIG ARMS ROUTE, SONIC 3: Sonic 3's own start of the Big Arm, from s3.asm. S3&K's
 * loc_742A8 puts the Big Arm above the screen and lets it fall $59 frames later; Sonic 3's
 * Robotnik ship (loc_4FB0A, objects_lbz_knux.c) starts it below the screen, and it rises back up
 * the screen as his ship, one line a frame (loc_50D28). Once it is above the screen (loc_50D3C)
 * the music fades out and the Big Arm's track follows (Obj_Song_Fade_Transition), the sky goes
 * dark (loc_517FE, PalSPtr_LBZFinalBoss2_FadeIn), and the Big Arm falls $9F frames later. */
/* loc_50CEE (s3.asm 98854): as loc_742A8 without its position and timer */
static S3kResult s3_loc_50CEE(S3kMemory*m,uint32_t object){
    uint8_t*o=RAM(m,object);
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_50CEE: lea, jsr SetUp_ObjAttributes */
    TRY(setup(m,object,LBZF2_ObjDat_LBZFinalBoss2,1));o[COLLPROP]=8;o[FLAGS38]|=8u;*RAM(m,LBZF2_RAM_Disable_death_plane)=255;
    cpu_time(16,20,16,8,18);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, bset, st, lea, jsr PalLoad_Line1 */
    uint32_t palette=LBZF2_Pal_LBZFinalBoss2;TRY(s3k_pal_load_line1(m,&palette));
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,LBZF2_ArtKosM_LBZFinalBoss2,(uint16_t)(LBZF2_ArtTile_LBZFinalBoss2*32u)));
    cpu_time(12,10);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
    return make1(m,object,LBZF2_Child1_MakeRoboHead4);}
/* loc_50D28 (s3.asm 98868): rise to Camera_Y_pos-$40, then loc_50D3C */
static S3kResult s3_loc_50D28(S3kMemory*m,uint32_t object){
    uint8_t*o=RAM(m,object);
    put(o,YPOS,(uint16_t)(w(o,YPOS)-1u));uint16_t d0=(uint16_t)(rw(m,LBZF2_RAM_Camera_Y_pos)-0x40u);int there=d0>=w(o,YPOS);
    cpu_time(16,12,8,12,there?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_50D28: subq.w, move.w, subi.w, cmp.w, bcc.s */
    if(!there)cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if(!there)return S3K_OK;
    cpu_time(16,16,24,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_50D3C: move.b, move.w, move.l, jsr AllocateObject */
    o[ROUTINE]=4;put(o,TIMER,0x9f);s3k_put32(o+CALLBACK,LBZF2_loc_74314);           /* Sonic 3's loc_50D78 is S3&K's loc_74314 */
    uint32_t a1;uint16_t n;int found;TRY(s3k_allocate_object(m,&a1,&n,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found)cpu_time(20,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
    if(found){s3k_put32(RAM(m,a1),LBZF2_S3_Obj_Song_Fade_Transition);RAM(m,a1)[SUBTYPE]=LBZF2_S3_mus_FinalBoss;}
    if(!s3k_lbz_big_arm_dark_sky(m)){                                               /* BIG ARMS: DARK SKY says no: loc_50D64 left out */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_50D72: rts */
        return S3K_OK;}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_50D64: jsr AllocateObject */
    TRY(s3k_allocate_object(m,&a1,&n,&found));
    /* The palette object has to run after the Big Arm, as it did in Sonic 3, where the first free
     * slot lay after it ($B206 behind the Big Arm's $B172), so the sky's first step comes the frame
     * the fade starts. S3&K has other objects about and its first free slot can lie before the Big
     * Arm (it was $B172 before $B1BC), which put each step a frame late; then take the first free
     * slot after the Big Arm instead (AllocateObjectAfterCurrent's search, not counted). */
    if(found && (a1&65535u)<(object&65535u)){
        cpu_uncounted(1);                                                           /* TONGARA-EXTRAS: the port moving the slot; the 68000 makes no such call */
        S3kResult e=s3k_allocate_object_after(m,object,&a1,&n,&found);
        cpu_uncounted(0);                                                           /* TONGARA-EXTRAS: counted again */
        TRY(e);
    }
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found)cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l */
    if(found)s3k_put32(RAM(m,a1),LBZF2_S3_loc_517FE);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_50D72: rts */
    return S3K_OK;}
/* Obj_Song_Fade_Transition (s3.asm 104329): Sonic 3's waits 2*60 frames where S3&K's waits 90 */
static S3kResult s3_song_fade(S3kMemory*m,uint32_t object,int initialize,Host*h){
    uint8_t*o=RAM(m,object);
    if(initialize)cpu_time(16,4,20);                                                /* TONGARA-EXTRAS: 68000 time: Obj_Song_Fade_Transition: move.w, moveq, jsr Play_Music */
    if(initialize){put(o,TIMER,2*60);TRY(s3k_play_music(m,S3K_MUSIC_FADE_OUT,h->bus,h->user));}
    if(initialize)cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: move.l */
    if(initialize)s3k_put32(o,LBZF2_S3_loc_5406E);
    uint16_t t=(uint16_t)(w(o,TIMER)-1u);put(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_5406E: subq.w, bpl.w */
    if(!(t&0x8000u))cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_529CE: rts */
    if(!(t&0x8000u))return S3K_OK;
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, jsr Play_Music */
    /* Sonic 3 leaves Current_music alone here; the port's song table reads it, and S3&K's own
     * Obj_Song_Fade_Transition sets it, so the route sets it too. */
    *RAM(m,S3K_RAM_CURRENT_MUSIC+1u)=o[SUBTYPE];
    TRY(s3k_play_music(m,o[SUBTYPE],h->bus,h->user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    return s3k_delete_sprite(m,object);}
/* Run_PalRotationScript (s3.asm 104109): Sonic 3's, which has no Palette_rotation_disable test.
 * The scripts are Sonic 3's own, read from its half of the cartridge. */
static S3kResult s3_run_pal_rotation_script(S3kMemory*m,uint32_t object){
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: Run_PalRotationScript: lea */
    for(uint32_t a1=LBZF2_RAM_Palette_rotation_data;;a1+=8u){
        uint8_t*e=RAM(m,a1);uint16_t d0=s3k_be16(e);
        cpu_time(8,d0?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_53EEE: move.w, beq.s */
        if(!d0)cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: locret_53F32: rts */
        if(!d0)return S3K_OK;
        e[2]=(uint8_t)(e[2]-1u);
        cpu_time(16,(e[2]&0x80u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
        if(!(e[2]&0x80u))cpu_time(8,10);                                            /* TONGARA-EXTRAS: 68000 time: loc_53F22: addq.w, bra.s */
        if(!(e[2]&0x80u))continue;
        uint32_t a2=s3k_be32(e+4);uint16_t dest,d1;TRY(rom16(m,a2,&dest));uint32_t a3=(uint32_t)s3k_signed16(dest);
        uint32_t a4=a2+(uint32_t)s3k_signed16(d0);TRY(rom16(m,a4,&d1));
        cpu_time(16,8,12,8,(d1&0x8000u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: movea.l, movea.w, lea, move.w, bpl.s */
        if(d1&0x8000u){
            const uint8_t*p;TRY(s3k_rom_slice(&m->rom,a2+3u,1,&p));uint8_t d2=*p;int restart=1;
            cpu_time(18,12,d2?10:8);                                                /* TONGARA-EXTRAS: 68000 time: bsr.w sub_53F26, move.b, bne.s */
            if(d2){
                uint16_t command=(uint16_t)-d1;
                if(command!=8u && command!=0xcu)return S3K_UNMAPPED;
                cpu_time(4,14,10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_53F34: neg.w, jmp, bra.w */
                e[3]=(uint8_t)(e[3]+1u);
                if(command==8u){                                                    /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(16,12,d2>e[3]?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_53F42: addq.b, cmp.b, bhi.s */
                    if(!(d2>e[3]))cpu_time(12,8,16,8,16);                           /* TONGARA-EXTRAS: 68000 time: move.w, adda.w, move.l, movea.w, clr.w */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
                if(command==8u && !(d2>e[3])){uint16_t delta;TRY(rom16(m,a4+2u,&delta));a2+=(uint32_t)s3k_signed16(delta);
                    s3k_put32(e+4,a2);TRY(rom16(m,a2,&dest));a3=(uint32_t)s3k_signed16(dest);put(e,2,0);}
                if(command==0xcu)cpu_time(16,12,d2<=e[3]?10:8);                     /* TONGARA-EXTRAS: 68000 time: loc_53F64: addq.b, cmp.b, bls.s */
                if(command==0xcu)restart=d2>e[3];
            }
            if(restart)cpu_time(4,12,16);                                           /* TONGARA-EXTRAS: 68000 time: moveq, lea, rts */
            if(restart)a4=a2+4u;
            if(!restart){                                                           /* loc_53F76: the custom routine, here only ever Go_Delete_Sprite */
                if(s3k_be32(RAM(m,LBZF2_RAM_Palette_rotation_custom))!=LBZF2_S3_Go_Delete_Sprite)return S3K_UNMAPPED;
                cpu_time(16,12,16);                                                 /* TONGARA-EXTRAS: 68000 time: movea.l, move.l, jsr (a2) */
                TRY(s3k_go_delete_sprite(m,object));
                cpu_time(12,8,10,8,10);                                             /* TONGARA-EXTRAS: 68000 time: movea.l, addq.w, bra.s, loc_53F22: addq.w, bra.s */
                continue;}
        }
        const uint8_t*count;TRY(s3k_rom_slice(&m->rom,a2+2u,1,&count));
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_53F0A: moveq, move.b */
        for(unsigned i=0;i<=*count;i++){uint16_t c;TRY(rom16(m,a4,&c));a4+=2u;s3k_put16(RAM(m,a3),c);a3+=2u;
            cpu_time(12,i<*count?10:14);}                                           /* TONGARA-EXTRAS: 68000 time: loc_53F10: move.w, dbf */
        uint16_t delay;TRY(rom16(m,a4,&delay));a4+=2u;e[2]=(uint8_t)delay;put(e,0,(uint16_t)(a4-a2));
        cpu_time(8,12,4,8,8,8,10);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.l, sub.l, move.w, loc_53F22: addq.w, bra.s */
    }}
/* TONGARA-EXTRAS: BIG ARMS: DARK SKY on a fight that never had it (S3&K's Big Arm, for a route or
 * for Knuckles): Sonic 3's palette object (loc_517FE), subtype 0 to darken or 4 to brighten, in the
 * first free slot after the object making it, so it runs that frame as Sonic 3's did. The port's own
 * doing, so not counted; the object itself runs Sonic 3's code and time. */
static S3kResult dark_sky_object(S3kMemory*m,uint32_t object,uint8_t subtype){
    uint32_t a1;uint16_t n;int found;
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: the port adding the object; no 68000 code does */
    S3kResult e=s3k_allocate_object_after(m,object,&a1,&n,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: counted again */
    TRY(e);
    if(found){s3k_put32(RAM(m,a1),LBZF2_S3_loc_517FE);RAM(m,a1)[SUBTYPE]=subtype;}
    return S3K_OK;}
/* loc_517FE (s3.asm 99887): load palette script subtype/4 of off_51822 (0: the sky goes dark,
 * 4: it comes back), with Go_Delete_Sprite to end it; loc_5182A then runs it every frame */
static S3kResult s3_loc_517FE(S3kMemory*m,uint32_t object){
    uint8_t*o=RAM(m,object);
    cpu_time(20,4,12,18,8,20,20,12,24,16);                                          /* TONGARA-EXTRAS: 68000 time: loc_517FE: move.l, moveq, move.b, movea.l, lea, move.l, move.l, clr.w, move.l, rts */
    s3k_put32(o,LBZF2_S3_loc_5182A);
    uint16_t hi,lo,v[4];TRY(rom16(m,LBZF2_S3_off_51822+o[SUBTYPE],&hi));TRY(rom16(m,LBZF2_S3_off_51822+o[SUBTYPE]+2u,&lo));
    uint32_t a1=LBZF2_S3_HALF+((uint32_t)hi<<16|lo);
    for(unsigned i=0;i<4u;i++)TRY(rom16(m,a1+2u*i,&v[i]));
    uint8_t*a2=RAM(m,LBZF2_RAM_Palette_rotation_data);
    put(a2,0,v[0]);put(a2,2,v[1]);s3k_put32(a2+4,LBZF2_S3_HALF+((uint32_t)v[2]<<16|v[3]));put(a2,8,0);   /* the header's address in the lock-on game */
    s3k_put32(RAM(m,LBZF2_RAM_Palette_rotation_custom),LBZF2_S3_Go_Delete_Sprite);
    return S3K_OK;}
#endif
/* Obj_LBZFinalBoss2 routine table (LBZFinalBoss2_Index) */
static S3kResult boss_routine(S3kMemory*m,uint32_t*object,Host*h){
    uint8_t*o=RAM(m,*object);uint16_t d0,camc;
    switch(o[ROUTINE]){
    case 0x00:{ /* loc_742A8 */
#if S3K_TONGARA_EXTRAS
        /* TONGARA-EXTRAS: BIG ARMS ROUTE, SONIC 3: Sonic 3's loc_50CEE; the music changes later, at loc_50D3C */
        if(s3k_lbz_sonic_big_arm_s3(m))return s3_loc_50CEE(m,*object);
        if(s3k_lbz_sonic_big_arm(m)){
            /* TONGARA-EXTRAS: BIG ARMS ROUTE, S3&K: as Sonic 3 does once its Big Arm is in place
             * (loc_50D3C, Obj_Song_Fade_Transition): the music fades out (cmd_FadeOut), and the Big
             * Arm's track starts 2*60 frames later, instead of cutting straight to it. */
            big_arm_music_wait=2*60;
            TRY(s3k_play_music(m,0xe1,h->bus,h->user));
        }
#else
        if(s3k_lbz_sonic_big_arm(m)){
            /* Sonic's restored final fight uses S3's final-boss track, not Beam Rocket's theme. */
            *RAM(m,S3K_RAM_CURRENT_MUSIC+1u)=0x30;
            TRY(s3k_play_music(m,0x30,h->bus,h->user));
        }
#endif
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_742A8: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,*object,LBZF2_ObjDat_LBZFinalBoss2,1));o[COLLPROP]=8;o[FLAGS38]|=8u;*RAM(m,LBZF2_RAM_Disable_death_plane)=255;
        put(o,XPOS,(uint16_t)(rw(m,LBZF2_RAM_Camera_X_pos)+0xa0u));put(o,YPOS,(uint16_t)(rw(m,LBZF2_RAM_Camera_Y_pos)-0x50u));
        put(o,TIMER,0x59);s3k_put32(o+CALLBACK,LBZF2_loc_74314);
        cpu_time(16,20,16,12,8,12,12,8,12,16,24,8,20);                              /* TONGARA-EXTRAS: 68000 time: move.b, bset, st, move.w, addi.w, move.w, move.w, subi.w, move.w, move.w, move.l, lea, jsr PalLoad_Line1 */
        uint32_t palette=LBZF2_Pal_LBZFinalBoss2;TRY(s3k_pal_load_line1(m,&palette));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,LBZF2_ArtKosM_LBZFinalBoss2,(uint16_t)(LBZF2_ArtTile_LBZFinalBoss2*32u)));
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
#if S3K_TONGARA_EXTRAS
        if(s3k_lbz_big_arm_dark_sky(m))TRY(dark_sky_object(m,*object,0));   /* TONGARA-EXTRAS: BIG ARMS: DARK SKY on S3&K's Big Arm */
#endif
        return make1(m,*object,LBZF2_Child1_MakeRoboHead4);}
#if S3K_TONGARA_EXTRAS
    case 0x02:case 0x04:   /* loc_7430E: Obj_Wait; the route: Sonic 3's loc_50D28 and loc_50D74 */
        if(s3k_lbz_sonic_big_arm_s3(m) && o[ROUTINE]==2)return s3_loc_50D28(m,*object);   /* TONGARA-EXTRAS: BIG ARMS ROUTE, SONIC 3: Sonic 3's rise */
        if(s3k_lbz_sonic_big_arm_s3(m))cpu_time(10);                                  /* TONGARA-EXTRAS: 68000 time: loc_50D74: jmp Obj_Wait */
        else cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: loc_7430E: jmp Obj_Wait */
        return wait(m,object,h);
    case 0x08:case 0x0e:case 0x16:case 0x1a:case 0x1e:case 0x22:case 0x28:   /* loc_7430E etc: Obj_Wait */
#else
    case 0x02:case 0x04:case 0x08:case 0x0e:case 0x16:case 0x1a:case 0x1e:case 0x22:case 0x28:   /* loc_7430E etc: Obj_Wait */
#endif
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7430E: jmp Obj_Wait */
        return wait(m,object,h);
    case 0x06: /* loc_7432A */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7432A: jsr MoveSprite_LightGravity */
        light_gravity(o);d0=(uint16_t)(rw(m,LBZF2_RAM_Camera_Y_pos)+0x120u);
        cpu_time(12,8,12,d0<w(o,YPOS)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blo.s */
        if(!(d0<w(o,YPOS)))cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(20,16,16,20,8,20);                                            /* TONGARA-EXTRAS: 68000 time: loc_74340: bset, clr.w, move.b, bchg, lea, jsr CreateChild1_Normal */
        if(!(d0<w(o,YPOS)))return S3K_OK;
        o[ART]|=0x80u;put(o,YVEL,0);o[COLLFLAGS]=0xf;o[RENDER]^=1u;   /* loc_74340 */
        TRY(make1(m,*object,LBZF2_ChildObjDat_7513C));loc_74360(o);return S3K_OK;
    case 0x0a:{ /* loc_743CE */
        cpu_time(12,14,22);                                                         /* TONGARA-EXTRAS: 68000 time: loc_743CE: move.w, move.w, jsr */
        uint16_t off;TRY(rom16(m,LBZF2_off_743E6+(uint32_t)s3k_signed16(w(o,WORD3A)),&off));
        switch(LBZF2_off_743E6+(uint32_t)s3k_signed16(off)){
        case LBZF2_locret_743F4:
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_743F4: rts */
            break;
        case LBZF2_loc_743F0:
            cpu_time(16,16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_743F0: subq.w, rts */
            put(o,YVEL,(uint16_t)(w(o,YVEL)-4u));break;
        case LBZF2_loc_743F6:{uint16_t v=(uint16_t)(w(o,YVEL)+w(o,WORD3C));
            cpu_time(12,12,12,v?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_743F6: move.w, add.w, move.w, bne.s */
            if(!v)cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_7440A: rts */
            put(o,YVEL,v);if(!v)put(o,WORD3C,2);break;}
        case LBZF2_loc_7440C:
            cpu_time(16,16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_7440C: subq.w, rts */
            put(o,YPOS,(uint16_t)(w(o,YPOS)-4u));break;
        default:return S3K_UNMAPPED;}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return wait(m,object,h);}
    case 0x0c: /* loc_74412 */
        cpu_time(4,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: loc_74412: moveq, move.w, bsr.w sub_74FA8 */
        sub_74FA8(m,o,0x50,0xf0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return wait(m,object,h);
    case 0x10: /* loc_74456 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_74456: jsr MoveSprite_LightGravity */
        light_gravity(o);d0=(uint16_t)(rw(m,LBZF2_RAM_Camera_Y_pos_copy)+0xc0u);
        cpu_time(12,8,12,d0<w(o,YPOS)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blo.s */
        if(d0<w(o,YPOS))cpu_time(16,20,16);                                         /* TONGARA-EXTRAS: 68000 time: loc_7446C: move.b, bset, rts */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if(d0<w(o,YPOS)){o[ROUTINE]=0x12;o[FLAGS38]|=4u;}return S3K_OK;                      /* loc_7446C */
    case 0x12: /* loc_7447A */
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_7447A: addi.w, jsr MoveSprite2 */
        put(o,YVEL,(uint16_t)(w(o,YVEL)-0x80u));move2(o);
        cpu_time(12,(w(o,YVEL)&0x8000u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if(!(w(o,YVEL)&0x8000u))cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_7449A: rts */
        if(!(w(o,YVEL)&0x8000u))return S3K_OK;
        d0=(uint16_t)(rw(m,LBZF2_RAM_Camera_Y_pos_copy)+0xe0u);
        cpu_time(12,8,12,d0>=w(o,YPOS)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bhs.s */
        if(d0>=w(o,YPOS))cpu_time(16,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_7449C: move.b, rts */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: locret_7449A: rts */
        if(d0>=w(o,YPOS)){o[ROUTINE]=0x14;}
        return S3K_OK;                                       /* loc_7449C */
    case 0x14: /* loc_744A4 */
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_744A4: addi.w, jsr MoveSprite2 */
        put(o,YVEL,(uint16_t)(w(o,YVEL)+0x40u));move2(o);
        cpu_time(12,(w(o,YVEL)&0x8000u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(w(o,YVEL)&0x8000u)cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_744C4: rts */
        if(w(o,YVEL)&0x8000u)return S3K_OK;
        d0=(uint16_t)(rw(m,LBZF2_RAM_Camera_Y_pos_copy)+0xd0u);
        cpu_time(12,8,12,d0<=w(o,YPOS)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bls.s */
        if(d0<=w(o,YPOS))cpu_time(16,12,16,16,24,16);                               /* TONGARA-EXTRAS: 68000 time: loc_744C6: move.b, move.w, clr.w, move.w, move.l, rts */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: locret_744C4: rts */
        if(d0<=w(o,YPOS)){o[ROUTINE]=0x16;put(o,YPOS,d0);put(o,YVEL,0);put(o,TIMER,0x1f);s3k_put32(o+CALLBACK,LBZF2_loc_744EA);}   /* loc_744C6 */
        return S3K_OK;
    case 0x18: /* loc_744FC */
        cpu_time(4,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: loc_744FC: moveq, move.w, bsr.w sub_74FA8 */
        sub_74FA8(m,o,0x30,0x110);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return wait(m,object,h);
    case 0x1c: /* loc_74542 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_74542: jsr MoveSprite2 */
        move2(o);d0=(uint16_t)(rw(m,LBZF2_RAM_Camera_Y_pos)-0x60u);
        cpu_time(12,8,12,d0>=w(o,YPOS)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, cmp.w, bhs.s */
        if(d0>=w(o,YPOS))cpu_time(10);                                              /* TONGARA-EXTRAS: 68000 time: loc_74558: bra.w loc_74360 */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if(d0>=w(o,YPOS)){loc_74360(o);}
        return S3K_OK;                                         /* bra.w loc_74360 */
    case 0x20: /* loc_74576 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_74576: jsr MoveSprite2 */
        move2(o);d0=(uint16_t)(rw(m,LBZF2_RAM_Camera_Y_pos)-0x60u);
        cpu_time(12,8,12,d0>=w(o,YPOS)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, cmp.w, bhs.s */
        if(d0>=w(o,YPOS))cpu_time(16,16,24,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_7458C: move.b, move.w, move.l, rts */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if(d0>=w(o,YPOS)){o[ROUTINE]=0x22;put(o,TIMER,0x3f);s3k_put32(o+CALLBACK,LBZF2_loc_745A8);}   /* loc_7458C */
        return S3K_OK;
    case 0x24: /* loc_745E2 */
        camc=rw(m,LBZF2_RAM_Camera_Y_pos_copy);d0=(uint16_t)(camc+0x88u);
        cpu_time(12,8,12,d0>w(o,YPOS)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_745E2: move.w, addi.w, cmp.w, bls.s */
        if(d0>w(o,YPOS))cpu_time(16,16);                                            /* TONGARA-EXTRAS: 68000 time: addq.w, rts */
        if(d0>w(o,YPOS)){put(o,YPOS,(uint16_t)(w(o,YPOS)+8u));return S3K_OK;}
        cpu_time(16,20,16,16,4,20);                                                 /* TONGARA-EXTRAS: 68000 time: loc_745F6: move.b, bset, move.w, move.w, moveq, jsr Play_SFX */
        o[ROUTINE]=0x26;o[FLAGS38]|=2u;pw(m,LBZF2_RAM_Screen_shake_flag,0x14);put(o,TIMER,3);   /* loc_745F6 */
        TRY(s3k_play_sfx(m,0x61,h->bus,h->user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case 0x26: /* loc_74618 */
        put(o,YPOS,(uint16_t)(w(o,YPOS)+4u));put(o,TIMER,(uint16_t)(w(o,TIMER)-1u));
        cpu_time(16,16,(w(o,TIMER)&0x8000u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: loc_74618: addq.w, subq.w, bmi.s */
        if(w(o,TIMER)&0x8000u)cpu_time(16,16,24,16);                                /* TONGARA-EXTRAS: 68000 time: loc_74624: move.b, move.w, move.l, rts */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if(w(o,TIMER)&0x8000u){o[ROUTINE]=0x28;put(o,TIMER,7);s3k_put32(o+CALLBACK,LBZF2_loc_74640);}   /* loc_74624 */
        return S3K_OK;
    case 0x2a: /* loc_746C8 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_746C8: jsr MoveSprite */
        move1(o);put(o,TIMER,(uint16_t)(w(o,TIMER)-1u));
        cpu_time(16,(w(o,TIMER)&0x8000u)?10:12);                                    /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.w */
        if(!(w(o,TIMER)&0x8000u))cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if(w(o,TIMER)&0x8000u){loc_74360(o);}
        return S3K_OK;
    default:return S3K_UNMAPPED;}}

/* Obj_Wait / Wait_FadeToLevelMusic / animation callbacks reached through $34 */
static S3kResult callback(void*user,S3kMemory*m,uint32_t code,uint32_t*object,uint16_t*counter){
    (void)counter;Host*h=user;uint8_t*o=RAM(m,*object);
    switch(code){
    case LBZF2_loc_74314:
        cpu_time(16,16,8,12);                                                       /* TONGARA-EXTRAS: 68000 time: loc_74314: move.b, move.b, lea, jmp CreateChild1_Normal */
        o[ROUTINE]=6;o[FRAME]=8;return make1(m,*object,LBZF2_ChildObjDat_75122);
    case LBZF2_loc_74360:loc_74360(o);return S3K_OK;
    case LBZF2_loc_74376:{ /* the original reads $39 before incrementing it */
        o[RENDER]^=1u;uint8_t d0=o[BYTE39];o[BYTE39]++;uint8_t bit=4u;
#if S3K_TONGARA_EXTRAS
        /* TONGARA-EXTRAS: BIG ARMS ROUTE: Sonic 3's loc_50DD4 (s3.asm 98937) tests bit 1 of the
         * count, so its Big Arm alternates two of each attack where S3&K's (bit 2) does four. */
        if(s3k_lbz_big_arm_fight_s3(m))bit=2u;
#endif
        cpu_time(20,12,16,10,(d0&bit)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_74376: bchg, move.b, addq.b, btst, bne.s */
        if(!(d0&bit))cpu_time(16,20,20,16,24,10);                                   /* TONGARA-EXTRAS: 68000 time: move.b, bclr, bclr, move.w, move.l, bra.w loc_74F24 */
        if(!(d0&bit)){o[ROUTINE]=0xa;o[FLAGS38]&=(uint8_t)~8u;o[FLAGS38]&=(uint8_t)~4u;put(o,TIMER,0xaf);s3k_put32(o+CALLBACK,LBZF2_loc_74360);return loc_74F24(m,o);}
        loc_743AE(m,o);return S3K_OK;}                                                       /* loc_743AE */
    case LBZF2_loc_74428:
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_74428: move.b, clr.w, move.w, move.l, rts */
        o[ROUTINE]=0xe;put(o,XVEL,0);put(o,TIMER,0x1f);s3k_put32(o+CALLBACK,LBZF2_loc_74448);return S3K_OK;
    case LBZF2_loc_74448:
        cpu_time(16,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_74448: move.b, bset, rts */
        o[ROUTINE]=0x10;o[FLAGS38]|=8u;return S3K_OK;
    case LBZF2_loc_744EA:
        cpu_time(16,24,10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_744EA: move.b, move.l, bra.w loc_74F82 */
        o[ROUTINE]=0x18;s3k_put32(o+CALLBACK,LBZF2_loc_74512);loc_74F82(m,o);return S3K_OK;
    case LBZF2_loc_74512:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_74512: move.b, move.w, move.l, rts */
        o[ROUTINE]=0x1a;put(o,TIMER,0x1f);s3k_put32(o+CALLBACK,LBZF2_loc_7452E);return S3K_OK;   /* loc_74512 */
    case LBZF2_loc_7452E:
        cpu_time(16,16,20,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_7452E: move.b, move.w, bclr, rts */
        o[ROUTINE]=0x1c;put(o,YVEL,0xfc00);o[FLAGS38]&=(uint8_t)~8u;return S3K_OK;
    case LBZF2_loc_74562:
        cpu_time(16,16,20,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_74562: move.b, move.w, bchg, rts */
        o[ROUTINE]=0x20;put(o,YVEL,0xfc00);o[BYTE39]^=2u;return S3K_OK;   /* bchg #1,$39(a0) */
    case LBZF2_loc_745A8:{ /* loc_745A8 */
        o[ROUTINE]=0x24;RAM(m,(uint32_t)s3k_signed16(w(o,CHILD44)))[BYTE3C]=0;
        uint16_t d0=rw(m,LBZF2_RAM_Camera_X_pos),d1=d0,d2=0xe0;d0=(uint16_t)(d0+0xa0u);o[RENDER]&=(uint8_t)~1u;
        cpu_time(16,12,16,12,4,8,20,8,12,d0<w(o,XPOS)?10:8);                        /* TONGARA-EXTRAS: 68000 time: loc_745A8: move.b, movea.w, clr.b, move.w, move.w, addi.w, bclr, move.w, cmp.w, blo.s */
        if(!(d0<w(o,XPOS)))cpu_time(20,8);                                          /* TONGARA-EXTRAS: 68000 time: bset, move.w */
        cpu_time(4,12,16);                                                          /* TONGARA-EXTRAS: 68000 time: loc_745DA: add.w, move.w, rts */
        if(!(d0<w(o,XPOS))){o[RENDER]|=1u;d2=0x60;}
        put(o,XPOS,(uint16_t)(d1+d2));return S3K_OK;}
    case LBZF2_loc_74640:{ /* loc_74640: slam off the ground and hurt Player 1 (or spring an invincible one away) */
        o[ROUTINE]=0x2a;o[48]=0;put(o,YPOS,(uint16_t)(w(o,YPOS)-0x10u));o[FLAGS38]&=(uint8_t)~2u;
        cpu_time(16,16,20,20,8,16,(o[RENDER]&1u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: loc_74640: move.b, clr.b, subi.w, bclr, move.w, btst, beq.s */
        if(o[RENDER]&1u)cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: neg.w */
        uint16_t d0=0x400;if(o[RENDER]&1u)d0=(uint16_t)(0u-d0);
        put(o,XVEL,d0);put(o,YVEL,0xfa00);put(o,TIMER,0x3f);
        uint8_t*p=player(m);
#if S3K_TONGARA_EXTRAS
        /* TONGARA-EXTRAS: Sonic 3's loc_510AE (s3.asm 99218 on) has no test for an invincible player: it
         * always calls HurtCharacter, which hurts an invincible or Super player too; S3&K's loc_74640
         * throws such a player off unhurt (loc_7468C). BIG ARMS: SUPER SLAM picks which: DEFAULT
         * as the version being fought (Sonic 3's hurts, S3&K's throws off), S3&K always throws off,
         * SONIC 3 always hurts. Either way the slam's landing has already shaken the screen and played
         * sfx_BossHitFloor (s3.asm loc_51042, sonic3k.asm loc_745F6: the same in both games). A player
         * who is not invincible gets the slam of the version being fought. */
        int invincible=(p[STATUS2]&2u)!=0;
        int slam=dcrsdk_feature_value(m,DCRSDK_FEATURE_BIG_ARMS_SUPER_SLAM);   /* 0, DEFAULT, in the Original Edition */
        int s3_slam=slam==DCRSDK_SLAM_DEFAULT ? s3k_lbz_big_arm_fight_s3(m) : slam==DCRSDK_SLAM_SONIC3;
        if(invincible ? s3_slam : s3k_lbz_big_arm_fight_s3(m)){
            cpu_time(12,16,16,4,8,20);                                              /* TONGARA-EXTRAS: 68000 time: loc_510AE: move.w, move.w, move.w, movea.l, lea, jsr HurtCharacter */
            TRY(s3k_hurt_character(m,LBZF2_RAM_Player_1,*object,h->bus,h->user));
            cpu_time(4,16);                                                         /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
            return S3K_OK;}
#endif
        cpu_time(12,16,16,16,(p[STATUS2]&2u)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: loc_74664: move.w, move.w, move.w, btst, bne.s */
        if(!(p[STATUS2]&2u))cpu_time(4,8,20);                                       /* TONGARA-EXTRAS: 68000 time: movea.l, lea, jsr HurtCharacter */
        if(!(p[STATUS2]&2u)){TRY(s3k_hurt_character(m,LBZF2_RAM_Player_1,*object,h->bus,h->user));
            cpu_time(4,16);                                                         /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
            return S3K_OK;}
        cpu_time(8,16,4,12,16,20,20,16,16,16,16,4,12);                              /* TONGARA-EXTRAS: 68000 time: loc_7468C: lea, clr.b, neg.w, move.w, move.w, bset, bclr, clr.b, clr.b, move.b, move.b, moveq, jmp Play_SFX */
        p[P_OBJCTRL]=0;d0=(uint16_t)(0u-d0);put(p,XVEL,d0);put(p,YVEL,0xfc00);p[STATUS]|=2u;p[STATUS]&=(uint8_t)~8u;   /* loc_7468C */
        p[P_JUMPING]=0;p[P_SPINDASH]=0;p[P_ANIM]=2;p[ROUTINE]=2;return s3k_play_sfx(m,0xb1,h->bus,h->user);}
    case LBZF2_loc_74D90:{ /* loc_74D90: bounce, then settle into lava debris */
        uint16_t d0=w(o,YVEL);
        cpu_time(12,8,d0>=0x100?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_74D90: move.w, cmpi.w, blo.s */
        if(d0>=0x100)cpu_time(8,4,12,16);                                           /* TONGARA-EXTRAS: 68000 time: asr.w, neg.w, move.w, rts */
        if(d0>=0x100){d0=(uint16_t)(0u-(uint16_t)(s3k_signed16(d0)>>1));put(o,YVEL,d0);return S3K_OK;}
        cpu_time(20,16,12,20,12,20);                                                /* TONGARA-EXTRAS: 68000 time: loc_74DA4: move.l, move.b, movea.w, bset, lea, jsr CreateChild1_Normal */
        s3k_put32(o,LBZF2_loc_74DEA);o[BYTE39]=0x7f;by_word(m,o,PARENT)[FLAGS38]|=8u;   /* loc_74DA4 */
#if S3K_TONGARA_EXTRAS
        if(s3k_lbz_big_arm_dark_sky(m) && !s3k_lbz_sonic_big_arm(m))TRY(dark_sky_object(m,*object,4));   /* TONGARA-EXTRAS: BIG ARMS: DARK SKY: Knuckles' sky back */
#endif
        TRY(make1(m,*object,LBZF2_ChildObjDat_690D8));
        cpu_time(8,12,12,16,16,12,12);                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, move.w, lea, jmp CreateChild1_Normal */
        pw(m,LBZF2_RAM_Camera_stored_max_Y_pos,0x1000);pw(m,LBZF2_RAM_Camera_target_max_Y_pos,0x1000);
        pw(m,LBZF2_RAM_Camera_stored_max_X_pos,0x6000);pw(m,LBZF2_RAM_Camera_stored_min_Y_pos,0);
        return make1(m,*object,LBZF2_Child1_Act2LevelSize);}
    case LBZF2_loc_74E70:
        cpu_time(20,12);                                                            /* TONGARA-EXTRAS: 68000 time: loc_74E70: bset, jmp Go_Delete_Sprite */
        o[FLAGS38]|=0x20u;return s3k_go_delete_sprite(m,*object);
    case LBZF2_loc_746D8:  /* defeated: hand over to the ship escape */
        /* Sonic rejoins the existing results/Death Egg ending, including partner Tails. */
#if S3K_TONGARA_EXTRAS
        if(s3k_lbz_sonic_big_arm_s3(m))cpu_time(20,16,20,8,10);                       /* TONGARA-EXTRAS: 68000 time: Sonic 3's loc_510DE: move.l, move.b, bset, lea, jmp CreateChild1_Normal */
        else
#endif
        cpu_time(20,16,20,8,12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_746D8: move.l, move.b, bset, lea, jmp CreateChild1_Normal */
        s3k_put32(o,s3k_lbz_sonic_big_arm(m)?0x72b18u:LBZF2_loc_746F4);o[FRAME]=5;o[FLAGS38]|=0x10u;return make1(m,*object,LBZF2_ChildObjDat_7515E);
    case LBZF2_loc_748A0:
        cpu_time(20,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_748A0: move.l, move.w, rts */
        s3k_put32(o,LBZF2_loc_748AE);put(o,XVEL,0x400);return S3K_OK;
    default:return S3K_UNMAPPED;}}

/* ---- shared child helpers ------------------------------------------------------------------------------ */
/* Child_GetPriorityOnce: "move.l (sp),(a0)" stores the caller's continuation address. */
static void priority_once(S3kMemory*m,uint8_t*o,uint32_t continuation){uint8_t*p=by_word(m,o,PARENT);
    cpu_time(12,16,(p[ART]&0x80u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: Child_GetPriorityOnce: movea.w, btst, beq.s */
    if(p[ART]&0x80u)cpu_time(20,20);                                                /* TONGARA-EXTRAS: 68000 time: bset, move.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_85A8E: rts */
    if(p[ART]&0x80u){o[ART]|=0x80u;s3k_put32(o,continuation);}}
/* sub_74EBC: same idea, plus collision_flags=d0 */
static void sub_74EBC(S3kMemory*m,uint8_t*o,uint8_t d0){uint8_t*p=by_word(m,o,PARENT);
    cpu_time(12,16,(p[ART]&0x80u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: sub_74EBC: movea.w, btst, beq.s */
    if(p[ART]&0x80u)cpu_time(20,20,12);                                             /* TONGARA-EXTRAS: 68000 time: bset, move.l, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_74ED4: rts */
    if(p[ART]&0x80u){o[ART]|=0x80u;s3k_put32(o,LBZF2_RET_74BD8);o[COLLFLAGS]=d0;}}
static void change_flip_x_use_parent(S3kMemory*m,uint8_t*o){
    cpu_time(20,12,16,(by_word(m,o,PARENT)[RENDER]&1u)?8:10);                       /* TONGARA-EXTRAS: 68000 time: Change_FlipXUseParent: bclr, movea.w, btst, beq.s */
    if(by_word(m,o,PARENT)[RENDER]&1u)cpu_time(20);                                 /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    o[RENDER]&=(uint8_t)~1u;if(by_word(m,o,PARENT)[RENDER]&1u)o[RENDER]|=1u;}
/* MoveSprite_CircularLookup with a2 = quarter-circle byte table */
static S3kResult circular_lookup(S3kMemory*m,uint8_t*o,uint32_t table){
    const uint8_t*t;TRY(s3k_rom_slice(&m->rom,table,0x40,&t));
    unsigned d0=o[BYTE3C],d1=(d0>>5)&6u;d0&=0x3fu;
    uint8_t*p=by_word(m,o,PARENT);uint16_t d2=w(p,XPOS),d3=w(p,YPOS);
    int16_t d4=(int8_t)o[DX];if(o[RENDER]&1u)d4=(int16_t)-d4;d2=(uint16_t)(d2+(uint16_t)d4);
    d4=(int8_t)o[DY];d3=(uint16_t)(d3+(uint16_t)d4);
    unsigned a=t[d0],b=t[0x3fu-d0];int16_t d5,d6;                  /* (a2,d0.w) and (a3,d4.w) with d4=~d0 */
    cpu_time(4,12,4,8,16,8,12,8,12,12,12,4,16,(o[RENDER]&1u)?8:10);                 /* TONGARA-EXTRAS: 68000 time: MoveSprite_CircularLookup: moveq, move.b, move.w, andi.w, lsr.w, andi.w, movea.w, lea, move.w, move.w, move.b, ext.w, btst, beq.s */
    if(o[RENDER]&1u)cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(4,12,4,4,4,4,8,14,22);                                                 /* TONGARA-EXTRAS: 68000 time: loc_84DAA: add.w, move.b, ext.w, add.w, move.w, not.w, lea, move.w, jsr */
    if(d1==0)cpu_time(4,14,4,14,16);                                                /* TONGARA-EXTRAS: 68000 time: AtAngle_00_3F: moveq, move.b, moveq, move.b, rts */
    if(d1==2)cpu_time(4,14,4,14,4,16);                                              /* TONGARA-EXTRAS: 68000 time: AtAngle_40_7F: moveq, move.b, moveq, move.b, neg.w, rts */
    if(d1==4)cpu_time(4,14,4,4,14,4,16);                                            /* TONGARA-EXTRAS: 68000 time: AtAngle_80_BF: moveq, move.b, neg.w, moveq, move.b, neg.w, rts */
    if(d1==6)cpu_time(4,14,4,4,14,16);                                              /* TONGARA-EXTRAS: 68000 time: AtAngle_C0_FF: moveq, move.b, neg.w, moveq, move.b, rts */
    cpu_time(16,(o[RENDER]&1u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(o[RENDER]&1u)cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(4,4,12,12,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_84DCE: add.w, add.w, move.w, move.w, rts */
    switch(d1){
    case 0:d5=(int16_t)a;d6=(int16_t)b;break;                       /* AtAngle_00_3F */
    case 2:d5=(int16_t)b;d6=(int16_t)-(int16_t)a;break;             /* AtAngle_40_7F */
    case 4:d5=(int16_t)-(int16_t)a;d6=(int16_t)-(int16_t)b;break;   /* AtAngle_80_BF */
    default:d5=(int16_t)-(int16_t)b;d6=(int16_t)a;break;}           /* AtAngle_C0_FF */
    if(o[RENDER]&1u)d5=(int16_t)-d5;
    put(o,XPOS,(uint16_t)(d2+(uint16_t)d5));put(o,YPOS,(uint16_t)(d3+(uint16_t)d6));return S3K_OK;}
/* Child_DrawTouch_Sprite_FlickerMove (touch=1) / loc_849D8 */
static S3kResult child_draw_touch_flicker(S3kMemory*m,uint32_t object,uint16_t d0){
    uint8_t*o=RAM(m,object),*p=by_word(m,o,PARENT);
    cpu_time(12,16,(p[STATUS]&0x80u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: Child_DrawTouch_Sprite_FlickerMove: movea.w, btst, bne.s */
    if(p[STATUS]&0x80u)cpu_time(20,20,16,18);                                       /* TONGARA-EXTRAS: 68000 time: loc_849D8: bset, move.l, clr.b, bsr.w Set_IndexedVelocity */
    if(p[STATUS]&0x80u){o[STATUS]|=0x80u;s3k_put32(o,LBZF2_Obj_FlickerMove);o[COLLFLAGS]=0;TRY(s3k_set_indexed_velocity(m,object,d0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,object);}
/* loc_74D90's partner: ObjHitFloor_DoRoutine */
static S3kResult hit_floor_do_routine(S3kMemory*m,uint32_t*object,Host*h){
    uint8_t*o=RAM(m,*object);
    cpu_time(12,(w(o,YVEL)&0x8000u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: ObjHitFloor_DoRoutine: tst.w, bmi.s */
    if(w(o,YVEL)&0x8000u)cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: locret_848AA: rts */
    else cpu_time(20);                                                              /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
    if(w(o,YVEL)&0x8000u)return S3K_OK;
    int16_t d1;uint8_t angle;TRY(s3k_object_floor_distance(m,*object,0,0,&d1,&angle));
    cpu_time(4,d1<0?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
    if(d1>=0)cpu_time(d1==0?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: beq.s */
    if(d1>0)cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_848AA: rts */
    else cpu_time(16,16,8);                                                         /* TONGARA-EXTRAS: 68000 time: loc_848AC: add.w, movea.l, jmp (a1) */
    if(d1>0)return S3K_OK;
    put(o,YPOS,(uint16_t)(w(o,YPOS)+(uint16_t)d1));return callback(h,m,s3k_be32(o+CALLBACK),object,NULL);}

/* ---- children --------------------------------------------------------------------------------------------- */
/* loc_749D0: the two arms of the second boss (routine 0/2/4) */
static S3kResult arm_routine(S3kMemory*m,uint32_t object){
    uint8_t*o=RAM(m,object),*p=by_word(m,o,PARENT);
    switch(o[ROUTINE]){
    case 0: /* loc_749EC */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_749EC: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,object,LBZF2_ObjDat3_750CE,1));p=by_word(m,o,PARENT);put(p,CHILD44,(uint16_t)object);
        cpu_time(12,12,16,16,8,12);                                                 /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, move.b, move.b, lea, jmp CreateChild1_Normal */
        o[DX]=0x14;o[DY]=0xfa;return make1(m,object,LBZF2_ChildObjDat_75144);
    case 2: /* loc_74A14 */
        cpu_time(12,16,(p[ART]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_74A14: movea.w, btst, beq.s */
        if(p[ART]&0x80u)cpu_time(20,16,16);                                         /* TONGARA-EXTRAS: 68000 time: bset, move.b, move.b */
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: loc_74A32: lea, jmp MoveSprite_CircularLookup */
        if(p[ART]&0x80u){o[ART]|=0x80u;o[ROUTINE]=4;o[COLLFLAGS]=0xad;}
        return circular_lookup(m,o,LBZF2_LBZFinalBoss2_CircleLookup);
    case 4:{ /* loc_74A3E */
        cpu_time(12,16,(p[FLAGS38]&2u)?10:12);                                      /* TONGARA-EXTRAS: 68000 time: loc_74A3E: movea.w, btst, bne.w */
        if(p[FLAGS38]&2u)cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: locret_74374: rts */
        if(p[FLAGS38]&2u)return S3K_OK;
        cpu_time(16,(p[FLAGS38]&4u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if(!(p[FLAGS38]&4u)){
            uint8_t*pl=player(m);uint8_t d0=o[BYTE3C];int16_t d1=(int16_t)(w(o,YPOS)-w(pl,YPOS));int store=0;
            if(d1<-2){d0=(uint8_t)(d0+1u);if(!((int8_t)d0>0))store=1;}
            else if(!(d1<=2)){d0=(uint8_t)(d0-1u);if(!((int8_t)d0<-0x30))store=1;}
            cpu_time(8,12,12,12,8,d1<-2?10:8);                                      /* TONGARA-EXTRAS: 68000 time: lea, move.b, move.w, sub.w, cmpi.w, blt.s */
            if(d1<-2)cpu_time(4,8,store?8:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_74A7C: addq.b, cmpi.b, bgt.s */
            else cpu_time(8,d1<=2?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, ble.s */
            if(!(d1<-2) && !(d1<=2))cpu_time(4,8,store?8:10);                       /* TONGARA-EXTRAS: 68000 time: subq.b, cmpi.b, blt.s */
            if(!(d1<-2) && store)cpu_time(10);                                      /* TONGARA-EXTRAS: 68000 time: bra.w loc_74A84 */
            if(store)cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: loc_74A84: move.b */
            if(store)o[BYTE3C]=d0;}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_74A88: jsr Change_FlipXUseParent */
        change_flip_x_use_parent(m,o);
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jmp MoveSprite_CircularLookup */
        return circular_lookup(m,o,LBZF2_LBZFinalBoss2_CircleLookup);}   /* loc_74A88 */
    default:return S3K_UNMAPPED;}}
/* loc_74CCC: carry the grabbed player with the claw; loc_74CF8/loc_74D04 once released */
static S3kResult hold_player(S3kMemory*m,uint32_t object){
    uint8_t*o=RAM(m,object),*a1=by_word(m,o,CHILD44);
    cpu_time(12,12,a1[48]?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_74CCC: movea.w, tst.b, beq.s */
    if(a1[48]){
        cpu_time(16,(a1[STATUS]&0x80u)?10:12);                                      /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
        if(a1[STATUS]&0x80u)cpu_time(12);                                           /* TONGARA-EXTRAS: 68000 time: loc_74BFA: jmp Delete_Current_Sprite */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
        if(a1[STATUS]&0x80u)return s3k_delete_sprite(m,object);   /* loc_74BFA */
        TRY(s3k_refresh_child_position_adjusted(m,object));
        cpu_time(8,20,20,16);                                                       /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, rts */
        uint8_t*pl=player(m);put(pl,XPOS,w(o,XPOS));put(pl,YPOS,w(o,YPOS));return S3K_OK;}
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_74CF8: move.l, move.w */
    s3k_put32(o,LBZF2_loc_74D04);put(o,TIMER,0x40);                  /* loc_74CF8 */
    put(o,TIMER,(uint16_t)(w(o,TIMER)-1u));                          /* falls into loc_74D04 */
    cpu_time(16,(w(o,TIMER)&0x8000u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_74D04: subq.w, bmi.s */
    if(w(o,TIMER)&0x8000u)cpu_time(20,16);                                          /* TONGARA-EXTRAS: 68000 time: loc_74D0C: move.l, rts */
    else cpu_time(16);                                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if(w(o,TIMER)&0x8000u){s3k_put32(o,LBZF2_loc_74C34);}
    return S3K_OK;}
/* loc_74C34: grab the player (Check_PlayerInRange against word_74C84) */
static S3kResult grab_check(S3kMemory*m,uint32_t object,Host*h){
    (void)h;uint8_t*o=RAM(m,object);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_74C34: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,object));
    uint8_t*a1=by_word(m,o,CHILD44);
    cpu_time(12,16,(a1[STATUS]&0x80u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
    if(a1[STATUS]&0x80u)cpu_time(16,12);                                            /* TONGARA-EXTRAS: 68000 time: loc_74C7A: clr.b, jmp Delete_Current_Sprite */
    if(a1[STATUS]&0x80u){player(m)[P_OBJCTRL]=0;return s3k_delete_sprite(m,object);}   /* loc_74C7A */
    cpu_time(16,(a1[FLAGS38]&8u)?10:12);                                            /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if(a1[FLAGS38]&8u)cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: locret_74374: rts */
    if(a1[FLAGS38]&8u)return S3K_OK;
    cpu_time(16,(a1[STATUS]&0x40u)?10:12);                                          /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if(a1[STATUS]&0x40u)cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_74374: rts */
    if(a1[STATUS]&0x40u)return S3K_OK;
#if S3K_TONGARA_EXTRAS
    if(s3k_lbz_sonic_big_arm(m) && !a1[COLLPROP])return S3K_OK;   /* TONGARA-EXTRAS: BIG ARMS ROUTE: a beaten Big Arm grabs no more */
#endif
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Check_PlayerInRange */
    uint32_t range=LBZF2_word_74C84;
#if S3K_TONGARA_EXTRAS
    if(s3k_lbz_big_arm_fight_s3(m))range=LBZF2_S3_word_51468;   /* TONGARA-EXTRAS: Sonic 3's Big Arm: its reach (loc_5141A, word_51468) */
#endif
    uint32_t d0;TRY(s3k_check_player_in_range(m,object,range,&d0));
    cpu_time(4,(uint16_t)d0?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(!(uint16_t)d0)cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_74C78: rts */
    if(!(uint16_t)d0)return S3K_OK;
    uint8_t*t=RAM(m,(uint32_t)s3k_signed16((uint16_t)d0));
    cpu_time(4,12,t[P_INVULN]?10:8);                                                /* TONGARA-EXTRAS: 68000 time: movea.w, tst.b, bne.s */
    if(t[P_INVULN])cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_74C78: rts */
    if(t[P_INVULN])return S3K_OK;
    cpu_time(16,t[ROUTINE]<6u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    if(!(t[ROUTINE]<6u))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_74C78: rts */
    if(!(t[ROUTINE]<6u))return S3K_OK;
    cpu_time(20,12,16,16,16,24,8,16,16,4,12,12,12);                                 /* TONGARA-EXTRAS: 68000 time: loc_74C8C: move.l, movea.w, st, move.b, move.w, move.l, lea, move.b, move.b, moveq, move.w, move.w, move.w */
    s3k_put32(o,LBZF2_loc_74CCC);                                   /* loc_74C8C */
    a1[48]=0xff;a1[ROUTINE]=0x1e;put(a1,TIMER,0x40);s3k_put32(a1+CALLBACK,LBZF2_loc_74562);
    uint8_t*p=player(m);p[P_OBJCTRL]=0x81;p[P_ANIM]=2;put(p,XVEL,0);put(p,YVEL,0);put(p,GVEL,0);
    return hold_player(m,object);}   /* falls into loc_74CCC */

/* ---- dispatcher ------------------------------------------------------------------------------------------- */
S3kResult s3k_lbz_final2_call(S3kMemory*m,uint32_t code,uint32_t object,S3kZ80Bus bus,void*user,int*handled){
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    Host host={bus,user};uint8_t*o=RAM(m,object),*p=by_word(m,o,PARENT);*handled=1;
    switch(code){
    case LBZF2_Obj_LBZFinalBoss2:
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: Obj_LBZFinalBoss2: moveq, move.b, move.w, jsr */
#if S3K_TONGARA_EXTRAS
        TRY(big_arm_music(m,&host));                                                /* TONGARA-EXTRAS: BIG ARMS ROUTE, S3&K: the Big Arm's track after the fade */
#endif
        TRY(boss_routine(m,&object,&host));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_74FD2 */
        TRY(sub_74FD2(m,object,&host));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
        return s3k_draw_and_touch_sprite(m,object);
#if S3K_TONGARA_EXTRAS
    /* TONGARA-EXTRAS: BIG ARMS ROUTE: the Sonic 3 objects the route makes (loc_50D3C here,
     * and the sky's return in objects_lbz_ending.c) */
    case LBZF2_S3_Obj_Song_Fade_Transition:return s3_song_fade(m,object,1,&host);
    case LBZF2_S3_loc_5406E:return s3_song_fade(m,object,0,&host);
    case LBZF2_S3_loc_517FE:return s3_loc_517FE(m,object);
    case LBZF2_S3_loc_5182A:
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_5182A: jmp Run_PalRotationScript */
        return s3_run_pal_rotation_script(m,object);
    case LBZF2_S3_Wait_Draw:   /* the beaten Big Arm (s3_loc_51D52): Obj_Wait, then loc_510DE (S3&K's loc_746D8) */
        if(s3k_be32(o+CALLBACK)!=LBZF2_loc_746D8)break;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: Wait_Draw: jsr Obj_Wait */
        TRY(wait(m,&object,&host));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);
#endif
    case LBZF2_Obj_Wait:   /* only the boss-explosion spawner (loc_74E30) waits through the generic Obj_Wait */
        if(s3k_be32(o+CALLBACK)==LBZF2_loc_74E70){return wait(m,&object,&host);}
        break;
    case LBZF2_Wait_FadeToLevelMusic:
        if(s3k_be32(o+CALLBACK)==LBZF2_loc_746D8){return s3k_wait_fade_to_level_music(m,&object,callback,&host);}
        break;
    /* --- Obj_LBZFinalBoss2 after the defeat: Robotnik escapes in his ship, then Mushroom Hill */
    case LBZF2_loc_746F4:{
        uint16_t d0=(uint16_t)(w(o,YPOS)-1u);put(o,YPOS,d0);uint16_t d1=(uint16_t)(rw(m,LBZF2_RAM_Camera_Y_pos)-0x40u);
        cpu_time(12,4,12,12,8,4,d0<d1?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_746F4: move.w, subq.w, move.w, move.w, subi.w, cmp.w, blo.s */
        if(!(d0<d1))cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        else cpu_time(20,20,20,20,12,8,12,12);                                      /* TONGARA-EXTRAS: 68000 time: loc_74710: move.l, bclr, bset, bset, move.w, addi.w, move.w, jmp loc_694AA */
        if(!(d0<d1))return s3k_draw_sprite(m,object);
        s3k_put32(o,LBZF2_loc_7473A);o[RENDER]&=(uint8_t)~0x80u;o[FLAGS38]|=0x20u;o[RENDER]|=1u;   /* loc_74710 */
        put(o,XPOS,(uint16_t)(rw(m,LBZF2_RAM_Camera_X_pos)+0x40u));return s3k_boss_capsule_setup(m,object);}   /* jmp loc_694AA */
    case LBZF2_loc_7473A:
        cpu_time(12,*RAM(m,LBZF2_RAM_unkFAA8)?10:12);                               /* TONGARA-EXTRAS: 68000 time: loc_7473A: tst.b, bne.w */
        if(*RAM(m,LBZF2_RAM_unkFAA8))cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: locret_74374: rts */
        if(*RAM(m,LBZF2_RAM_unkFAA8))return S3K_OK;
        cpu_time(12,*RAM(m,LBZF2_RAM_unkFAA2)?12:10);                               /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
        if(!*RAM(m,LBZF2_RAM_unkFAA2))cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: locret_74374: rts */
        if(!*RAM(m,LBZF2_RAM_unkFAA2))return S3K_OK;
        cpu_time(20,18,8,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, jsr sub_7302E, lea, jmp Load_PLC_Raw */
        s3k_put32(o,LBZF2_loc_74768);TRY(s3k_load_plc_raw(m,LBZF2_PLC_LBZFinalBoss_Extra));   /* sub_7302E */
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: bclr, jsr Restore_PlayerControl */
        o[STATUS]&=(uint8_t)~0x80u;s3k_restore_player_control(m,LBZF2_RAM_Player_1);
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: clr.w, st */
        pw(m,LBZF2_RAM_Ctrl_1_logical,0);*RAM(m,LBZF2_RAM_Ctrl_1_locked)=0xff;
        /* fall through */
    case LBZF2_loc_74768:{
        uint8_t*pl=player(m);uint16_t d0=0x0808,d1=(uint16_t)(rw(m,LBZF2_RAM_Camera_X_pos)+0x50u),x=w(pl,XPOS);
        int borrow=d1<x;d1=(uint16_t)(d1-x);if(borrow){d0=0x0404;d1=(uint16_t)(0u-d1);}
        cpu_time(8,8,12,8,12,borrow?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_74768: lea, move.w, move.w, addi.w, sub.w, bcc.s */
        if(borrow)cpu_time(8,4);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, neg.w */
        cpu_time(12,8,d1>=8?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_74784: move.w, cmpi.w, bhs.w */
        if(d1>=8)cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: locret_74374: rts */
        pw(m,LBZF2_RAM_Ctrl_1_logical,d0);
        if(d1>=8)return S3K_OK;
        cpu_time(20,16,20,20,20,16,16,16,16);                                       /* TONGARA-EXTRAS: 68000 time: move.l, clr.w, bset, bset, jsr Stop_Object, clr.w, clr.w, clr.w, rts */
        s3k_put32(o,LBZF2_loc_747D6);pw(m,LBZF2_RAM_Ctrl_1_logical,0);pl[RENDER]|=1u;pl[STATUS]|=1u;
        put(pl,XVEL,0);put(pl,YVEL,0);put(pl,GVEL,0);                          /* Stop_Object */
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
        TRY(s3k_load_plc(m,0x71,0));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,LBZF2_ArtKosM_EggRoboHead,(uint16_t)(LBZF2_ArtTile_RobotnikShip*32u)));
        cpu_time(20,12,12);                                                         /* TONGARA-EXTRAS: 68000 time: bclr, lea, jmp CreateChild1_Normal */
        o[FLAGS38]&=(uint8_t)~0x20u;return make1(m,object,LBZF2_Child1_MakeRoboHead4);}
    case LBZF2_loc_747D6:{
        pw(m,LBZF2_RAM_Ctrl_1_logical,0x0101);uint16_t d0=(uint16_t)(w(o,YPOS)+1u),d1=(uint16_t)(rw(m,LBZF2_RAM_Camera_Y_pos)+0x40u);
        cpu_time(16,12,4,12,8,4,d0>=d1?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_747D6: move.w, move.w, addq.w, move.w, addi.w, cmp.w, bhs.s */
        if(!(d0>=d1))cpu_time(12,12);                                               /* TONGARA-EXTRAS: 68000 time: move.w, jmp Draw_Sprite */
        if(!(d0>=d1)){put(o,YPOS,d0);return s3k_draw_sprite(m,object);}
        cpu_time(20,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_747F8: move.l, move.w, jsr Swing_Setup1 */
        s3k_put32(o,LBZF2_loc_7481C);put(o,XVEL,0x200);TRY(s3k_swing_setup1(m,object));   /* loc_747F8 */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        TRY(make1(m,object,LBZF2_Child1_MakeRoboShipFlame));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);}
    case LBZF2_loc_7481C:{
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_7481C: move.w, jsr Swing_UpAndDown */
        pw(m,LBZF2_RAM_Ctrl_1_logical,0x0101);int turned;TRY(s3k_swing(m,object,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(o);
        uint16_t d0=w(o,XPOS);uint8_t*pl=player(m);
        cpu_time(12,8,20,20,12,d0>=w(pl,XPOS)?10:8);                                /* TONGARA-EXTRAS: 68000 time: move.w, lea, bclr, bclr, cmp.w, bhs.s */
        if(!(d0>=w(pl,XPOS)))cpu_time(20,20);                                       /* TONGARA-EXTRAS: 68000 time: bset, bset */
        pl[RENDER]&=(uint8_t)~1u;pl[STATUS]&=(uint8_t)~1u;
        if(!(d0>=w(pl,XPOS))){pl[RENDER]|=1u;pl[STATUS]|=1u;}
        uint16_t d1=(uint16_t)(rw(m,LBZF2_RAM_Camera_X_pos)+0xa0u);
        cpu_time(12,8,4,d0>=d1?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_74854: move.w, addi.w, cmp.w, bhs.s */
        if(!(d0>=d1))cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        if(!(d0>=d1))return s3k_draw_sprite(m,object);
        cpu_time(12,20,16,24,20,8,20);                                              /* TONGARA-EXTRAS: 68000 time: loc_74866: move.w, move.l, move.w, move.l, bclr, lea, jsr CreateChild1_Normal */
        put(o,XPOS,d0);s3k_put32(o,LBZF2_loc_74894);put(o,TIMER,0x1f);s3k_put32(o+CALLBACK,LBZF2_loc_748A0);   /* loc_74866 */
        o[FLAGS38]&=(uint8_t)~8u;TRY(make1(m,object,LBZF2_ChildObjDat_7517E));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);}
    case LBZF2_loc_74894:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_74894: jsr Obj_Wait */
        TRY(wait(m,&object,&host));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);
    case LBZF2_loc_748AE:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_748AE: jsr Swing_UpAndDown */
        int turned;TRY(s3k_swing(m,object,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(o);
        uint16_t d0=w(o,XPOS),d1=(uint16_t)(rw(m,LBZF2_RAM_Camera_X_pos)+0x1c0u);
        cpu_time(12,12,8,4,d0>=d1?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addi.w, cmp.w, bhs.s */
        if(!(d0>=d1))cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        else cpu_time(20,20,20,20,16,20,16);                                        /* TONGARA-EXTRAS: 68000 time: loc_748D0: move.l, bset, bset, bset, clr.b, bclr, rts */
        if(!(d0>=d1))return s3k_draw_sprite(m,object);
        s3k_put32(o,LBZF2_loc_748F4);o[STATUS]|=0x40u;o[FLAGS38]|=0x10u;o[FLAGS38]|=0x20u;   /* loc_748D0 */
        *RAM(m,LBZF2_RAM_Boss_flag)=0;o[RENDER]&=(uint8_t)~0x80u;return S3K_OK;}
    case LBZF2_loc_748F4:
        cpu_time(16,(o[FLAGS38]&8u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_748F4: btst, beq.s */
        if(o[FLAGS38]&8u)cpu_time(20,16);                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_74908: rts */
        if(!(o[FLAGS38]&8u))return S3K_OK;
        s3k_put32(o,LBZF2_loc_7490A);pw(m,LBZF2_RAM_Ctrl_1_logical,0x0808);return S3K_OK;
    case LBZF2_loc_7490A:{
        uint8_t*pl=player(m);
        cpu_time(16,w(pl,XPOS)<0x4510u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_7490A: cmpi.w, blo.s */
        if(w(pl,XPOS)<0x4510u)cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_74950: rts */
        if(w(pl,XPOS)<0x4510u)return S3K_OK;
        cpu_time(20,8,20,20,16,16,20);                                              /* TONGARA-EXTRAS: 68000 time: move.l, lea, move.w, move.w, move.b, move.b, jsr Player_Load_PLC */
        s3k_put32(o,LBZF2_loc_74952);put(o,XPOS,w(pl,XPOS));put(o,YPOS,w(pl,YPOS));
        pl[P_OBJCTRL]=0x83;pl[FRAME]=0x8c;TRY(player_load_plc(m));
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
        cpu_time(16,16,16,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: clr.b, move.b, move.w, move.w, locret_74950: rts */
        o[ANIMFRAME]=0;o[ANIMTIMER]=0xa;put(o,XVEL,0x200);put(o,YVEL,0xfc00);return S3K_OK;}
    case LBZF2_loc_74952:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_74952: jsr MoveSprite_LightGravity */
        light_gravity(o);uint8_t*pl=player(m);put(pl,XPOS,w(o,XPOS));put(pl,YPOS,w(o,YPOS));
        o[ANIMTIMER]--;
        cpu_time(8,20,20,16,(o[ANIMTIMER]&0x80u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, subq.b, bpl.s */
        if(o[ANIMTIMER]&0x80u){                                                     /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,16,4,16,((uint8_t)(o[ANIMFRAME]+1u)&1u)?10:8);              /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, moveq, btst, bne.s */
            if(!((uint8_t)(o[ANIMFRAME]+1u)&1u))cpu_time(4);                        /* TONGARA-EXTRAS: 68000 time: moveq */
            cpu_time(12,20);                                                        /* TONGARA-EXTRAS: 68000 time: loc_74984: move.b, jsr Player_Load_PLC */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(o[ANIMTIMER]&0x80u){o[ANIMTIMER]=0xa;o[ANIMFRAME]++;pl[FRAME]=(o[ANIMFRAME]&1u)?0x8c:0x8d;TRY(player_load_plc(m));
            cpu_time(12,16);                                                        /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
        }   /* bpl.s loc_7498E not taken */
        uint16_t d0=(uint16_t)(rw(m,LBZF2_RAM_unkFAB0)+0x200u);                                                          /* loc_7498E */
        cpu_time(12,8,12,d0>w(player(m),YPOS)?10:12);                               /* TONGARA-EXTRAS: 68000 time: loc_7498E: move.w, addi.w, cmp.w, bhi.w */
        if(d0>w(player(m),YPOS))cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_74374: rts */
        if(d0>w(player(m),YPOS))return S3K_OK;
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jsr StartNewLevel */
        TRY(s3k_start_new_level(m,0x700));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        return s3k_delete_sprite(m,object);}   /* Mushroom Hill Act 1 */
    /* --- children of the second boss */
    case LBZF2_loc_749AE:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_749AE: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,object,LBZF2_ObjDat3_750C2,1));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,LBZF2_loc_749BE);/* fall through */
    case LBZF2_loc_749BE:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_749BE: jsr Child_GetPriorityOnce */
        priority_once(m,o,LBZF2_RET_749C4);/* fall through */
    case LBZF2_RET_749C4:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,object));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
        return s3k_child_draw_sprite2(m,object);
    case LBZF2_loc_749D0:
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: loc_749D0: moveq, move.b, move.w, jsr */
        TRY(arm_routine(m,object));
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jmp Child_DrawTouch_Sprite_FlickerMove */
        return child_draw_touch_flicker(m,object,0xc);
    case LBZF2_loc_74A9A:{
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_74A9A: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,object,LBZF2_word_750E0,3));
        cpu_time(20,12,12,12,12,12,16,16);                                          /* TONGARA-EXTRAS: 68000 time: move.l, movea.w, movea.w, move.w, move.w, move.w, move.b, move.b */
        s3k_put32(o,LBZF2_loc_74ACA);
        uint8_t*a1=by_word(m,o,PARENT);uint16_t a1w=w(o,PARENT);put(o,PARENT,w(a1,PARENT));put(o,CHILD44,a1w);
        o[DX]=0x18;o[DY]=0xfa;}
        /* fall through */
    case LBZF2_loc_74ACA:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_74ACA: jsr Child_GetPriorityOnce */
        priority_once(m,o,LBZF2_RET_74AD0);/* fall through */
    case LBZF2_RET_74AD0:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Change_FlipXUseParent */
        change_flip_x_use_parent(m,o);
        cpu_time(12,12,8,12,12,20);                                                 /* TONGARA-EXTRAS: 68000 time: movea.w, move.b, addi.b, move.b, lea, jsr MoveSprite_CircularLookup */
        uint8_t*a1=by_word(m,o,CHILD44);o[BYTE3C]=(uint8_t)(a1[BYTE3C]+0x14u);
        TRY(circular_lookup(m,o,LBZF2_LBZ2FinalBoss2_CircleLookup2));
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jmp Child_DrawTouch_Sprite_FlickerMove */
        return child_draw_touch_flicker(m,object,0xc);}
    case LBZF2_loc_74AFA:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_74AFA: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,object,LBZF2_word_750DA,3));
        cpu_time(12,20,20,24,12,o[SUBTYPE]?8:10);                                   /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, move.l, move.l, tst.b, beq.s */
        if(o[SUBTYPE])cpu_time(16,16,24);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l */
        put(o,CHILD44,w(p,PARENT));s3k_put32(o,LBZF2_loc_74B36);s3k_put32(o+48,LBZF2_byte_75194);
        if(o[SUBTYPE]){o[FRAME]=8;put(o,PRIORITY,0x180);s3k_put32(o+48,LBZF2_byte_7519C);}
        /* fall through */
    case LBZF2_loc_74B36:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_74B36: jsr Child_GetPriorityOnce */
        priority_once(m,o,LBZF2_loc_74B3C);/* fall through */
    case LBZF2_loc_74B3C:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_74B3C: jsr Refresh_ChildPositionAdjusted */
        uint16_t n=0;TRY(s3k_refresh_child_position_adjusted(m,object));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
        TRY(s3k_animate_raw(m,&object,&n,callback,&host));o=RAM(m,object);
        uint8_t*a1=by_word(m,o,CHILD44);
        cpu_time(12,12,a1[48]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: movea.w, tst.b, beq.s */
        if(a1[48]){                                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(20,16,12,o[SUBTYPE]?8:10);                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.b, tst.b, beq.s */
            if(o[SUBTYPE])cpu_time(16,16);                                          /* TONGARA-EXTRAS: 68000 time: move.b, addq.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_74B6E: moveq, jmp Child_DrawTouch_Sprite_FlickerMove */
        if(a1[48]){s3k_put32(o,LBZF2_loc_74B76);o[FRAME]=7;if(o[SUBTYPE]){o[FRAME]=0xb;o[DX]=(uint8_t)(o[DX]+8u);}}
        return child_draw_touch_flicker(m,object,0xc);}
    case LBZF2_loc_74B76:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_74B76: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,object));uint8_t*a1=by_word(m,o,CHILD44);
        cpu_time(12,12,a1[48]?10:8);                                                /* TONGARA-EXTRAS: 68000 time: movea.w, tst.b, bne.s */
        if(!a1[48]){                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(20,12,o[SUBTYPE]?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.l, tst.b, beq.s */
            if(o[SUBTYPE])cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: subq.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_74B96: moveq, jmp Child_DrawTouch_Sprite_FlickerMove */
        if(!a1[48]){s3k_put32(o,LBZF2_loc_74B3C);if(o[SUBTYPE])o[DX]=(uint8_t)(o[DX]-8u);}
        return child_draw_touch_flicker(m,object,0xc);}
    case LBZF2_loc_74B9E:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_74B9E: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,object,LBZF2_ObjDat3_750E6,1));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,LBZF2_loc_74BAE);/* fall through */
    case LBZF2_loc_74BAE:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_74BAE: jsr Child_GetPriorityOnce */
        priority_once(m,o,LBZF2_RET_74BB4);/* fall through */
    case LBZF2_RET_74BB4:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,object));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
        return s3k_child_draw_sprite2(m,object);
    case LBZF2_loc_74BC0:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_74BC0: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,object,LBZF2_ObjDat3_750F2,1));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,LBZF2_loc_74BD0);/* fall through */
    case LBZF2_loc_74BD0:
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_74BD0: move.b, bsr.w sub_74EBC */
        sub_74EBC(m,o,0x9a);/* fall through */
    case LBZF2_RET_74BD8:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,object));
        cpu_time(12,16,(by_word(m,o,PARENT)[STATUS]&0x80u)?10:8);                   /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if(by_word(m,o,PARENT)[STATUS]&0x80u)cpu_time(12);                          /* TONGARA-EXTRAS: 68000 time: loc_74BFA: jmp Delete_Current_Sprite */
        if(by_word(m,o,PARENT)[STATUS]&0x80u)return s3k_delete_sprite(m,object);   /* loc_74BFA */
        vints=RAM(m,LBZF2_RAM_V_int_run_count+3u)[0];                               /* TONGARA-EXTRAS: 68000 time: the btst's read */
        cpu_time(16,(vints&1u)?10:12);                                              /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
        if(vints&1u)cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_74374: rts */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        if(vints&1u)return S3K_OK;                                                  /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        if(RAM(m,LBZF2_RAM_V_int_run_count+3u)[0]&1u)return S3K_OK;
#endif
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);
    case LBZF2_loc_74C00:
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_74C00: move.l, move.b */
        s3k_put32(o,LBZF2_loc_74C0C);o[COLLFLAGS]=0x9c;
#if S3K_TONGARA_EXTRAS
        if(s3k_lbz_big_arm_fight_s3(m))o[COLLFLAGS]=0x99;   /* TONGARA-EXTRAS: Sonic 3's Big Arm: loc_513E8 (s3.asm 99518), a smaller hurt box */
#endif
        /* fall through */
    case LBZF2_loc_74C0C:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_74C0C: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,object));
        cpu_time(12,16,(by_word(m,o,PARENT)[STATUS]&0x80u)?10:8);                   /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if(by_word(m,o,PARENT)[STATUS]&0x80u)cpu_time(12);                          /* TONGARA-EXTRAS: 68000 time: loc_74BFA: jmp Delete_Current_Sprite */
        if(by_word(m,o,PARENT)[STATUS]&0x80u)return s3k_delete_sprite(m,object);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Add_SpriteToCollisionResponseList */
        return s3k_add_sprite_to_collision_list(m,object);
    case LBZF2_loc_74C24:
        cpu_time(20,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_74C24: move.l, movea.w, move.w */
        s3k_put32(o,LBZF2_loc_74C34);put(o,CHILD44,w(p,PARENT));/* fall through */
    case LBZF2_loc_74C34:return grab_check(m,object,&host);
    case LBZF2_loc_74CCC:return hold_player(m,object);
    case LBZF2_loc_74D04:
        put(o,TIMER,(uint16_t)(w(o,TIMER)-1u));
        cpu_time(16,(w(o,TIMER)&0x8000u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_74D04: subq.w, bmi.s */
        if(w(o,TIMER)&0x8000u)cpu_time(20,16);                                      /* TONGARA-EXTRAS: 68000 time: loc_74D0C: move.l, rts */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if(w(o,TIMER)&0x8000u){s3k_put32(o,LBZF2_loc_74C34);}
        return S3K_OK;
    case LBZF2_loc_74D14:{
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_74D14: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,object,LBZF2_ObjDat3_750FE,1));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,object));
        cpu_time(20,4,12,8,8,12,4,20);                                              /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, lsr.w, addi.b, move.b, moveq, jsr Set_IndexedVelocity */
        s3k_put32(o,LBZF2_Obj_FlickerMove);o[FRAME]=(uint8_t)((o[SUBTYPE]>>1)+0xdu);
        TRY(s3k_set_indexed_velocity(m,object,0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);}
    case LBZF2_loc_74D48:
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: loc_74D48: moveq, move.b, move.w, jsr */
        switch(o[ROUTINE]){
        case 0:
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_74D62: lea, jsr SetUp_ObjAttributes */
            TRY(setup(m,object,LBZF2_ObjDat3_7510A,1));
            cpu_time(16,24,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.l, rts */
            o[YRADIUS]=0x10;s3k_put32(o+CALLBACK,LBZF2_loc_74D90);break;   /* loc_74D62 */
        case 2:
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_74D7C: jsr MoveSprite */
            move1(o);
            cpu_time(12,(w(o,YVEL)&0x8000u)?10:12);                                 /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w */
            if(w(o,YVEL)&0x8000u)cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_74374: rts */
            else cpu_time(12);                                                      /* TONGARA-EXTRAS: 68000 time: jmp ObjHitFloor_DoRoutine */
            if(!(w(o,YVEL)&0x8000u))TRY(hit_floor_do_routine(m,&object,&host));
            break;                        /* loc_74D7C */
        case 4:/* fall into the loc_74DEA body below via the routine table */
            o[RENDER]&=(uint8_t)~0x80u;
            if(!(RAM(m,LBZF2_RAM_V_int_run_count+3u)[0]&3u)){o[BYTE39]--;if(o[BYTE39]&0x80u)TRY(s3k_delete_sprite(m,object));else TRY(make(m,object,LBZF2_ChildObjDat_7518E,1,NULL,NULL));}
            break;
        default:return S3K_UNMAPPED;}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
        return s3k_draw_and_touch_sprite(m,object);
    case LBZF2_loc_74DEA:
        o[RENDER]&=(uint8_t)~0x80u;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_74DEA: bclr */
        vints=RAM(m,LBZF2_RAM_V_int_run_count+3u)[0];                               /* TONGARA-EXTRAS: 68000 time: the move.b's read */
        cpu_time(12,8,(vints&3u)?10:12);                                            /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.w */
        if(vints&3u)cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_74374: rts */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        if(vints&3u)return S3K_OK;                                                  /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        if(RAM(m,LBZF2_RAM_V_int_run_count+3u)[0]&3u)return S3K_OK;
#endif
        o[BYTE39]--;
        cpu_time(16,(o[BYTE39]&0x80u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: subq.b, bmi.s */
        if(o[BYTE39]&0x80u)cpu_time(12);                                            /* TONGARA-EXTRAS: 68000 time: loc_74E0C: jmp Delete_Current_Sprite */
        else cpu_time(8,12);                                                        /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild6_Simple */
        if(o[BYTE39]&0x80u)return s3k_delete_sprite(m,object);   /* loc_74E0C */
        return make(m,object,LBZF2_ChildObjDat_7518E,6,NULL,NULL);
    case LBZF2_loc_74E12:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_74E12: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,object,LBZF2_ObjDat3_75116,1));
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, rts */
        s3k_put32(o,LBZF2_loc_74E24);return S3K_OK;
    case LBZF2_loc_74E24:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_74E24: jsr Refresh_ChildPosition */
        TRY(s3k_refresh_child_position(m,object));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
        return s3k_child_draw_sprite2(m,object);
    case LBZF2_loc_74E30:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_74E30: jsr Random_Number */
        uint16_t d0=(uint16_t)(rnd(m)&0x3cu),x,y;TRY(rom16(m,LBZF2_word_74E7C+d0,&x));TRY(rom16(m,LBZF2_word_74E7C+d0+2u,&y));
        put(o,XPOS,x);put(o,YPOS,y);s3k_put32(o,LBZF2_Obj_Wait);put(o,TIMER,0x60);s3k_put32(o+CALLBACK,LBZF2_loc_74E70);
        cpu_time(8,12,16,16,20,16,24,12,20);                                        /* TONGARA-EXTRAS: 68000 time: andi.w, lea, move.w, move.w, move.l, move.w, move.l, lea, jsr CreateChild1_Normal */
        uint32_t a1;int ok;TRY(make(m,object,LBZF2_Child6_CreateBossExplosion,0,&a1,&ok));
        cpu_time(ok?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(ok)cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_74E6E: rts */
        if(ok)RAM(m,a1)[SUBTYPE]=4;
        return S3K_OK;}
    default:break;}
    *handled=0;return S3K_OK;
}
/* unused code after sub_74EBC: positions an object between a child and its parent (never referenced) */
S3kResult s3k_lbz_final2_unused_74ED6(S3kMemory*m,uint32_t object){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t*o=RAM(m,object),*a1=by_word(m,o,CHILD44),*a2=by_word(m,o,PARENT);
    int16_t d2=0x10;uint16_t d0=w(a1,XPOS),d1;if(a2[RENDER]&1u)d2=(int16_t)-d2;d0=(uint16_t)(d0+(uint16_t)d2);
    d1=w(a2,XPOS);d2=0xc;if(a2[RENDER]&1u)d2=(int16_t)-d2;d1=(uint16_t)(d1+(uint16_t)d2);
    d0=(uint16_t)(d0-d1);d0=(uint16_t)((int16_t)d0>>1);d1=(uint16_t)(d1+d0);put(o,XPOS,d1);
    d0=(uint16_t)(w(a1,YPOS)-4u);d1=(uint16_t)(w(a2,YPOS)-4u);d0=(uint16_t)(d0-d1);d0=(uint16_t)((int16_t)d0>>1);d1=(uint16_t)(d1+d0);put(o,YPOS,d1);
    return S3K_OK;}
