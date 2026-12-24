/* Launch Base Zone Act 2 first final boss: everything after the defeat (sonic3k.asm loc_72B18 .. loc_72FD8).
 * Sinking Robotnik ship, results hand-off (Obj_LevelResults + End_of_level_flag handshake), walk to the centre and
 * the Death Egg launch cutscene children, ending-sequence debris/smoke/capsule parts and the Mushroom Hill hand-off
 * (StartNewLevel $700). Each "move.l #loc_x,(a0)" state is its own case keyed by the ROM address of the code
 * pointer; original labels are in comments and FixBugs=0 quirks (loc_72C68 clearing anim(a0)) are preserved. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_lbz_ending.h"
#include "s3k_lbz_final2.h"
#include "s3k_endsign.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_lbz_escape.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
typedef struct{S3kZ80Bus bus;void*user;}Host;
enum{RENDER=4,ROUTINE=5,XPOS=16,YPOS=20,XVEL=24,YVEL=26,GVEL=28,FRAME=34,ANIMFRAME=35,ANIMTIMER=36,STATUS=42,SUBTYPE=44,
     TIMER=46,SCRIPT=48,CALLBACK=52,FLAGS38=56,BYTE39=57,WORD3A=58,BYTE3A=58,BYTE3B=59,
     P_ANIM=32,P_PREVANIM=33,P_OBJCTRL=46,P_SPINDASH=61,P_CHARACTER=56};
static uint16_t w(const uint8_t*o,unsigned a){return s3k_be16(o+a);}
static void put(uint8_t*o,unsigned a,uint16_t v){s3k_put16(o+a,v);}
static uint16_t rw(S3kMemory*m,uint32_t a){return s3k_be16(RAM(m,a));}
static void pw(S3kMemory*m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
static uint32_t rnd(S3kMemory*m){uint32_t seed=s3k_be32(RAM(m,LBZE_RAM_RNG_seed));uint32_t v=s3k_random_number(&seed);s3k_put32(RAM(m,LBZE_RAM_RNG_seed),seed);return v;}
static void move2(uint8_t*o){s3k_move_sprite2((S3kObject*)(void*)o);}
static S3kResult rom8(S3kMemory*m,uint32_t a,uint8_t*v){const uint8_t*p;TRY(s3k_rom_slice(&m->rom,a,1,&p));*v=p[0];return S3K_OK;}
static S3kResult rom16(S3kMemory*m,uint32_t a,uint16_t*v){const uint8_t*p;TRY(s3k_rom_slice(&m->rom,a,2,&p));*v=s3k_be16(p);return S3K_OK;}
static S3kResult setup(S3kMemory*m,uint32_t a,uint32_t table){return s3k_set_up_obj_attributes(m,a,&table,1);}
/* CreateChild1_Normal / CreateChild6_Simple; *a1 is the register left by the call, *ok the Z flag (all made) */
static S3kResult make(S3kMemory*m,uint32_t a0,uint32_t table,int six,uint32_t*a1,int*ok){
    uint32_t first;uint16_t n;int found;unsigned made;
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: the port finding a1; the 68000 makes no such call */
    S3kResult e=s3k_allocate_object_after(m,a0,&first,&n,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: counted again */
    TRY(e);
    TRY(six?s3k_create_child6_simple(m,a0,&table,&made):s3k_create_child1_normal(m,a0,&table,&made));
    if(a1)*a1=first;
    if(ok)*ok=made>0;
    return S3K_OK;}
static S3kResult callback(void*user,S3kMemory*m,uint32_t code,uint32_t*object,uint16_t*counter);
static S3kResult wait(S3kMemory*m,uint32_t*object,Host*h){uint16_t n=0;return s3k_object_wait(m,object,&n,callback,h);}
/* AllocateObject: *found is the Z flag (an empty slot was taken) */
static S3kResult allocate(S3kMemory*m,uint32_t*a1,int*found){uint16_t n;return s3k_allocate_object(m,a1,&n,found);}

/* Set_PlayerEndingPose (a1 = player; status bits 5/6 are cleared on a0, the boss, exactly as in the source) */
static void set_player_ending_pose(S3kMemory*m,uint8_t*o,uint32_t a1){
    uint8_t*p=RAM(m,a1);
    cpu_time(16,16,16,16,16,16,20,20,20,16);                                        /* TONGARA-EXTRAS: 68000 time: Set_PlayerEndingPose: move.b, move.b, clr.b, clr.w x3, bclr x3, rts */
    p[P_OBJCTRL]=0x81;p[P_ANIM]=0x13;p[P_SPINDASH]=0;put(p,XVEL,0);put(p,YVEL,0);put(p,GVEL,0);
    o[STATUS]&=(uint8_t)~0x20u;o[STATUS]&=(uint8_t)~0x40u;p[STATUS]&=(uint8_t)~0x20u;}
/* Player_Load_PLC2: loads the DPLC of the player in a1 if its object slot is in use */
static S3kResult player_load_plc2(S3kMemory*m,uint32_t a1){
    uint8_t*p=RAM(m,a1);
    cpu_time(12,4,12,s3k_be32(p)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: Player_Load_PLC2: move.l, movea.l, tst.l, beq.s */
    if(!s3k_be32(p))cpu_time(12,16);                                                /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    if(!s3k_be32(p))return S3K_OK;
    cpu_time(4,12,10,18,16);                                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.b, lsl.w, movea.l, jsr (a1) */
    S3kResult e=S3K_UNMAPPED;
    switch(p[P_CHARACTER]){
    case 0:e=s3k_sonic_load_plc(m,a1);break;
    case 1:e=s3k_tails_load_plc(m,a1);break;
    case 2:e=s3k_knuckles_load_plc_frame(m,p[FRAME]);break;}
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    return e;}
/* Animate_ExternalPlayerSprite (a1 = player, a2 = raw script); *ended is set when loc_84504 ran the object's $34 callback */
static S3kResult animate_external_player(S3kMemory*m,uint32_t*object,uint32_t a1,uint32_t a2,Host*h){
    uint8_t*p=RAM(m,a1);const uint8_t*s;TRY(s3k_rom_slice(&m->rom,a2,2,&s));
    uint8_t t=(uint8_t)(p[ANIMTIMER]-1u);p[ANIMTIMER]=t;
    cpu_time(16,(t&0x80u)?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: Animate_ExternalPlayerSprite: subq.b, bpl.s */
    if(!(t&0x80u))cpu_time(10);                                                     /* TONGARA-EXTRAS: 68000 time: jmp Player_Load_PLC2 */
    if(!(t&0x80u))return player_load_plc2(m,a1);                        /* loc_84500 */
    uint8_t delay,d1,flip;TRY(rom8(m,a2,&delay));p[ANIMTIMER]=delay;
    uint8_t d0=(uint8_t)(p[ANIMFRAME]+2u);p[ANIMFRAME]=d0;
    TRY(rom8(m,a2+1u+d0,&d1));
    cpu_time(16,4,12,4,12,14,d1?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, addq.b, move.b, move.b, beq.s */
    if(!d1){                                                           /* loc_84504 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Player_Load_PLC2 */
        TRY(player_load_plc2(m,a1));
        cpu_time(16,8);                                                             /* TONGARA-EXTRAS: 68000 time: movea.l, jmp (a1) */
        return callback(h,m,s3k_be32(RAM(m,*object)+CALLBACK),object,NULL);}
    p[FRAME]=d1;p[RENDER]&=(uint8_t)~1u;
    TRY(rom8(m,a2+2u+d0,&flip));
    cpu_time(12,20,14,flip?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, bclr, tst.b, beq.s */
    if(flip)cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Player_Load_PLC2 */
    if(flip)p[RENDER]|=1u;
    return player_load_plc2(m,a1);}
/* sub_83E84 (+ loc_83E90): spawn a boss explosion and offset it by a random amount capped by $3A/$3B */
static S3kResult sub_83E84(S3kMemory*m,uint32_t a0){
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: sub_83E84: lea, jsr CreateChild6_Simple */
    uint32_t a1;int ok;TRY(make(m,a0,LBZE_Child6_MakeBossExplosion1,1,&a1,&ok));
    cpu_time(ok?12:10);                                                             /* TONGARA-EXTRAS: 68000 time: bne.w */
    if(!ok)cpu_time(16);                                                            /* TONGARA-EXTRAS: 68000 time: rts */
    if(!ok)return S3K_OK;                                              /* bne.w locret_83EC0 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Random_Number */
    uint8_t*o=RAM(m,a0),*c=RAM(m,a1);uint32_t d0=rnd(m);
    cpu_time(4,12,4,4,4,4,4,16,4,4,12,4,4,4,4,4,16,16);                             /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, add.w, subq.w, and.w, sub.w, add.w, swap, and again for y, rts */

    uint16_t d1=o[BYTE3A],d2=(uint16_t)(d1*2u-1u),x=(uint16_t)(((uint16_t)d0&d2)-d1);
    put(c,XPOS,(uint16_t)(w(c,XPOS)+x));
    d0=(d0>>16)|(d0<<16);
    d1=o[BYTE3B];d2=(uint16_t)(d1*2u-1u);x=(uint16_t)(((uint16_t)d0&d2)-d1);
    put(c,YPOS,(uint16_t)(w(c,YPOS)+x));return S3K_OK;}
/* sub_72C8E */
static void sub_72C8E(S3kMemory*m,uint32_t a1){
    cpu_time(16,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: sub_72C8E: move.b, clr.b, clr.b, rts */
    uint8_t*p=RAM(m,a1);p[P_OBJCTRL]=0x83;p[ANIMTIMER]=0;p[ANIMFRAME]=0;}

static S3kResult callback(void*user,S3kMemory*m,uint32_t code,uint32_t*object,uint16_t*counter){
    (void)counter;uint8_t*o=RAM(m,*object);
    switch(code){
    case LBZE_Go_Delete_Sprite:return s3k_go_delete_sprite(m,*object);
    case LBZE_loc_72CBE:
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, rts */
        s3k_put32(o,LBZE_loc_72CC6);return S3K_OK;
    case LBZE_loc_72D78:                                               /* loc_72D78 */
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, move.w, move.l, rts */
        put(o,XVEL,0);put(o,YVEL,0xfe00);put(o,TIMER,0x57);s3k_put32(o+CALLBACK,LBZE_loc_72D92);return S3K_OK;
    case LBZE_loc_72D92:{                                              /* loc_72D92 */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        uint32_t a1;int ok;(void)user;TRY(make(m,*object,LBZE_Child6_CreateBossExplosion,0,&a1,&ok));
        cpu_time(ok?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(ok)cpu_time(16,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.b */
        cpu_time(12,o[SUBTYPE]?10:8);                                               /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(ok){uint8_t*c=RAM(m,a1);put(c,XPOS,0x4430);put(c,YPOS,0x678);c[SUBTYPE]=0xc;}
        if(!o[SUBTYPE]){
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
            int found;TRY(allocate(m,&a1,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found)cpu_time(20,12,8,12,12,8,12,16);                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, addi.w, move.w, move.w, subi.w, move.w, move.w */
            if(found){uint8_t*c=RAM(m,a1);s3k_put32(c,LBZE_loc_72DEA);
                put(c,XPOS,(uint16_t)(rw(m,LBZE_RAM_Camera_X_pos)+0xd0u));put(c,YPOS,(uint16_t)(rw(m,LBZE_RAM_Camera_Y_pos)-0x20u));put(c,WORD3A,5);}}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
        return s3k_go_delete_sprite(m,*object);}
    default:return S3K_UNMAPPED;}}

#if DCRSDK_LBZ_ESCAPE
static uint16_t launched_from[2];                                      /* TONGARA-EXTRAS: where the Death Egg's parts were made */
#endif
S3kResult s3k_lbz_ending_call(S3kMemory*m,uint32_t code,uint32_t object,S3kZ80Bus bus,void*user,int*handled){
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    Host host={bus,user};uint8_t*o=RAM(m,object);uint8_t*p1=RAM(m,LBZE_RAM_Player_1),*p2=RAM(m,LBZE_RAM_Player_2);*handled=1;
    switch(code){
    case LBZE_loc_72B18:{                                              /* the sinking Robotnik ship after the defeat */
        uint16_t d0=(uint16_t)(w(o,YPOS)+1u),d1=(uint16_t)(rw(m,LBZE_RAM_Camera_Y_pos)+0x140u);
        cpu_time(12,4,12,8,4,d0>=d1?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, move.w, addi.w, cmp.w, bhs.s */
        if(!(d0>=d1))cpu_time(12,12);                                               /* TONGARA-EXTRAS: 68000 time: move.w, jmp Draw_Sprite */
        if(d0>=d1)cpu_time(20,16,16,16);                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, st, rts */
        if(!(d0>=d1)){put(o,YPOS,d0);return s3k_draw_sprite(m,object);}
        /* loc_72B34 */
        s3k_put32(o,LBZE_loc_72B46);put(o,TIMER,0x3f);*RAM(m,LBZE_RAM_Ctrl_2_locked)=0xff;return S3K_OK;}
    case LBZE_loc_72B46:{
        uint16_t t=(uint16_t)(w(o,TIMER)-1u);put(o,TIMER,t);
        cpu_time(16,(t&0x8000u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if(t&0x8000u){                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,16,(p1[STATUS]&0x80u)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: lea, btst, bne.s */
            if(!(p1[STATUS]&0x80u))cpu_time(16,(p1[STATUS]&2u)?10:8);               /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
            if(!(p1[STATUS]&0x82u))cpu_time(16,p1[ROUTINE]>=6u?10:8);               /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!(t&0x8000u) || (p1[STATUS]&0x82u) || p1[ROUTINE]>=6u)cpu_time(16);      /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(t&0x8000u))return S3K_OK;                                 /* bpl.s locret_72B94 */
        if(p1[STATUS]&0x80u)return S3K_OK;
        if(p1[STATUS]&2u)return S3K_OK;                                /* Status_InAir */
        if(p1[ROUTINE]>=6u)return S3K_OK;
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, jsr Set_PlayerEndingPose */
#if DCRSDK_LBZ_ESCAPE
        if(dcrsdk_lbz_origins(m)){                                     /* TONGARA-EXTRAS: ORIGINS: the tally comes later, in the daylight */
            *RAM(m,LBZE_RAM_End_of_level_flag)=0;s3k_put32(o,LBZE_loc_72BBC);put(o,TIMER,0x1f);
            return s3k_load_plc_raw(m,LBZE_PLC_BossExplosion);}
#endif
        s3k_put32(o,LBZE_loc_72B96);set_player_ending_pose(m,o,LBZE_RAM_Player_1);
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: clr.b, jsr AllocateObject */
        *RAM(m,LBZE_RAM_End_of_level_flag)=0;
        uint32_t a1;int found;TRY(allocate(m,&a1,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        if(found)s3k_put32(RAM(m,a1),S3K_ROM_OBJ_LEVELRESULTS);        /* Obj_LevelResults: the score tally */
        TRY(allocate(m,&a1,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(found)s3k_put32(RAM(m,a1),LBZE_loc_72CFA);
        return S3K_OK;}
    case LBZE_loc_72B96:
        cpu_time(12,*RAM(m,LBZE_RAM_End_of_level_flag)?12:10);                      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
        if(!*RAM(m,LBZE_RAM_End_of_level_flag))cpu_time(16);                        /* TONGARA-EXTRAS: 68000 time: locret_72B02: rts */
        if(!*RAM(m,LBZE_RAM_End_of_level_flag))return S3K_OK;          /* the results object sets it when it is done */
#if S3K_TONGARA_EXTRAS && DCRSDK_SOUNDTRACK
        {int waiting;TRY(dcrsdk_all_clear_wait(m,bus,user,&waiting));  /* TONGARA-EXTRAS: BIG ARMS ALL CLEAR: the level's music */
         if(waiting)return S3K_OK;}                                    /* TONGARA-EXTRAS: comes back once the All Clear has ended */
#endif
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, jsr Restore_LevelMusic */
        s3k_put32(o,LBZE_loc_72BBC);TRY(s3k_restore_level_music(m,bus,user));put(o,TIMER,0x1f);
        cpu_time(16,12,12);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, lea, jmp Load_PLC_Raw */
        return s3k_load_plc_raw(m,LBZE_PLC_BossExplosion);
    case LBZE_loc_72BBC:{
        uint16_t t=(uint16_t)(w(o,TIMER)-1u);put(o,TIMER,t);
        cpu_time(16,(t&0x8000u)?12:10);                                             /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
        if(!(t&0x8000u))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_72B02: rts */
        if(!(t&0x8000u))return S3K_OK;
        cpu_time(20,20,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, bset, move.w, jsr Restore_PlayerControl */
        s3k_put32(o,LBZE_loc_72C0A);o[FLAGS38]|=0x20u;pw(m,LBZE_RAM_unkFAA4,(uint16_t)object);
        s3k_restore_player_control(m,LBZE_RAM_Player_1);
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Restore_PlayerControl2 */
        s3k_restore_player_control(m,LBZE_RAM_Player_2);                 /* Restore_PlayerControl, Restore_PlayerControl2 */
        cpu_time(16,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: st, clr.w, jsr AllocateObject */
        *RAM(m,LBZE_RAM_Ctrl_1_locked)=0xff;pw(m,LBZE_RAM_Ctrl_1_logical,0);
        uint32_t a1;int found;TRY(allocate(m,&a1,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(12,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jmp Queue_Kos_Module */
        if(found)s3k_put32(RAM(m,a1),LBZE_loc_863C0);                  /* holds Tails still */
        return s3k_queue_kos_module(m,LBZE_ArtKosM_LBZ2DeathEggSmall,(uint16_t)(LBZE_ArtTile_LBZ2DeathEggSmall*32u));}
    case LBZE_loc_72C0A:{                                              /* Sonic walks to the centre of the screen */
        cpu_time(8,16,(p1[STATUS]&2u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: lea, btst, bne.s */
        if(p1[STATUS]&2u)cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
        if(p1[STATUS]&2u)return S3K_OK;
        uint16_t a=(uint16_t)(rw(m,LBZE_RAM_Camera_X_pos)+0xa0u),x=w(p1,XPOS),d0=(uint16_t)(a-x);
        int carry=a<x;uint8_t d2=carry?0xffu:0;                        /* scs d2 */
        cpu_time(12,8,12,carry?6:4,(d0&0x8000u)?8:10);                              /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, sub.w, scs, bpl.s */
        if(d0&0x8000u)cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(d0&0x8000u)d0=(uint16_t)(0u-d0);                            /* bpl.s / neg.w */
        cpu_time(8,d0<4?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(d0<4)cpu_time(20,16,20,16,16,16,16,20,20,16,8,12);                       /* TONGARA-EXTRAS: 68000 time: move.l, clr.b, jsr Stop_Object, its clr.w x3 and rts, bclr, bclr, move.w, lea, jmp CreateChild6_Simple */
        if(d0>=4){                                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,4,d2?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: moveq, tst.b, beq.s */
            if(d2)cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: moveq */
            cpu_time(16,16);                                                        /* TONGARA-EXTRAS: 68000 time: bset, rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(d0<4){                                                      /* loc_72C3C */
            s3k_put32(o,LBZE_loc_72C68);*RAM(m,LBZE_RAM_unkFA88)=0;
            put(p1,XVEL,0);put(p1,YVEL,0);put(p1,GVEL,0);              /* Stop_Object */
            p1[RENDER]&=(uint8_t)~1u;p1[STATUS]&=(uint8_t)~1u;
            pw(m,LBZE_RAM_Ctrl_1_logical,0x0101);
            return make(m,object,LBZE_ChildObjDat_73806,1,NULL,NULL);}
        unsigned d1=d2?2u:3u;                                          /* button_left : button_right */
        *RAM(m,LBZE_RAM_Ctrl_1_logical)|=(uint8_t)(1u<<d1);return S3K_OK;}
    case LBZE_loc_72C68:
        cpu_time(16,(*RAM(m,LBZE_RAM_unkFA88)&1u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(!(*RAM(m,LBZE_RAM_unkFA88)&1u))cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(*RAM(m,LBZE_RAM_unkFA88)&1u))return S3K_OK;
        cpu_time(20,24,8,18);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.l, lea, bsr.w sub_72C8E */
#if DCRSDK_LBZ_ESCAPE
        if(dcrsdk_lbz_origins(m)){                                     /* TONGARA-EXTRAS: ORIGINS: the pose and the tally now, as loc_72B46 */
            set_player_ending_pose(m,o,LBZE_RAM_Player_1);*RAM(m,LBZE_RAM_End_of_level_flag)=0;
            uint32_t a1;int found;TRY(allocate(m,&a1,&found));
            if(found)s3k_put32(RAM(m,a1),S3K_ROM_OBJ_LEVELRESULTS);
            TRY(allocate(m,&a1,&found));
            if(found)s3k_put32(RAM(m,a1),LBZE_loc_72CFA);
            s3k_put32(o,DCRSDK_LBZ_TALLY);return S3K_OK;}
    look:;
#endif
        s3k_put32(o,LBZE_loc_72C9E);s3k_put32(o+CALLBACK,LBZE_loc_72CBE);
        sub_72C8E(m,LBZE_RAM_Player_1);
        cpu_time(8,16);                                                             /* TONGARA-EXTRAS: 68000 time: lea, clr.b, then sub_72C8E falls through */

        o[P_ANIM]=0;                                                   /* Bug kept: clr.b anim(a0), not anim(a1) */
#if DCRSDK_FIX_LBZ2_TAILS_TAILS
        /* TONGARA-EXTRAS: BUG FIXES: LBZ 2 TAILS' TAILS. The clr.b above was meant to hide Tails' tail
         * object; loc_72C9E does that for player 2 only, so Tails playing alone keeps it. */
        if(dcrsdk_feature(m,DCRSDK_FEATURE_FIX_LBZ2_TAILS_TAILS) && RAM(m,LBZE_RAM_Player_1)[P_CHARACTER]==1u)
            RAM(m,LBZE_RAM_Player_1)[P_ANIM]=0;
#endif
        sub_72C8E(m,LBZE_RAM_Player_2);return S3K_OK;
    case LBZE_loc_72C9E:
        cpu_time(8,8,20);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Animate_ExternalPlayerSprite */
        TRY(animate_external_player(m,&object,LBZE_RAM_Player_1,LBZE_byte_7386A,&host));
        cpu_time(8,16,8,12);                                                        /* TONGARA-EXTRAS: 68000 time: lea, clr.b, lea, jmp Animate_ExternalPlayerSprite */
        p2[P_ANIM]=0;
        return animate_external_player(m,&object,LBZE_RAM_Player_2,LBZE_byte_73874,&host);
    case LBZE_loc_72CBE:return callback(&host,m,code,&object,NULL);    /* only ever reached as a callback */
    case LBZE_loc_72CC6:
        cpu_time(16,(*RAM(m,LBZE_RAM_unkFA88)&2u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(*RAM(m,LBZE_RAM_unkFA88)&2u)cpu_time(20,16);                             /* TONGARA-EXTRAS: 68000 time: move.l, st */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(*RAM(m,LBZE_RAM_unkFA88)&2u))return S3K_OK;
        s3k_put32(o,LBZE_loc_72CDA);*RAM(m,LBZE_RAM_Events_fg_5)=0xff;return S3K_OK;
    case LBZE_loc_72CDA:{
        uint16_t d0=(uint16_t)(rw(m,LBZE_RAM_Camera_Y_pos)+0x120u);
        cpu_time(12,8,12,d0>w(p1,YPOS)?10:12);                                      /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bhi.w */
        if(d0>w(p1,YPOS))cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: locret_72B02: rts */
        if(d0>w(p1,YPOS))return S3K_OK;                                /* bhi.w locret_72B02 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jsr StartNewLevel */
#if DCRSDK_LBZ_ESCAPE
        if(dcrsdk_lbz_origins(m))dcrsdk_lbz_death_egg_next();          /* TONGARA-EXTRAS: ORIGINS: before Mushroom Hill loads */
#endif
        TRY(s3k_start_new_level(m,0x700));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        return s3k_delete_sprite(m,object);}                           /* Mushroom Hill Zone Act 1 */
    case LBZE_loc_72CFA:
        cpu_time(8,16,(p2[STATUS]&0x80u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: lea, btst, bne.s */
        if(!(p2[STATUS]&0x80u))cpu_time(16,(p2[STATUS]&2u)?10:8);                   /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if(!(p2[STATUS]&0x82u))cpu_time(16,p2[ROUTINE]<6u?10:8);                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
        if((p2[STATUS]&0x82u) || p2[ROUTINE]>=6u)cpu_time(16);                      /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(p2[STATUS]&0x82u) && p2[ROUTINE]<6u)cpu_time(20);                      /* TONGARA-EXTRAS: 68000 time: jsr Set_PlayerEndingPose */
        if(p2[STATUS]&0x80u)return S3K_OK;
        if(p2[STATUS]&2u)return S3K_OK;
        if(!(p2[ROUTINE]<6u))return S3K_OK;
        set_player_ending_pose(m,o,LBZE_RAM_Player_2);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        return s3k_delete_sprite(m,object);
    case LBZE_loc_72D24:                                               /* Death Egg launch cutscene: falling debris piece */
        cpu_time(20,16,16,16,8,12,o[SUBTYPE]?8:10);                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.w x3, move.w, tst.b, beq.s */
        if(o[SUBTYPE])cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,16,24);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.l */
        s3k_put32(o,LBZE_loc_72D5A);put(o,XPOS,0x4430);put(o,YPOS,0x728);put(o,WORD3A,0x1010);
        put(o,XVEL,o[SUBTYPE]?0xfe00u:0x200u);put(o,TIMER,0x41);s3k_put32(o+CALLBACK,LBZE_loc_72D78);
        /* fall through */
    case LBZE_loc_72D5A:{
        uint8_t t=(uint8_t)(o[BYTE39]-1u);o[BYTE39]=t;
        cpu_time(16,(t&0x80u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
        if(t&0x80u)cpu_time(16,20);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, jsr sub_83E84 */
        if(t&0x80u){o[BYTE39]=3;TRY(sub_83E84(m,object));}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return wait(m,&object,&host);}
    case LBZE_loc_72DEA:{
        uint16_t t=(uint16_t)(w(o,TIMER)-1u);put(o,TIMER,t);
        cpu_time(16,(t&0x8000u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if(!(t&0x8000u))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(t&0x8000u))return S3K_OK;
        o[BYTE39]++;
        cpu_time(16,16,o[BYTE39]==8?8:10);                                          /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, bne.s */
        if(o[BYTE39]==8)cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: st */
        cpu_time(16,o[BYTE39]>=0x18?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if(o[BYTE39]>=0x18)cpu_time(20,16);                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        if(o[BYTE39]==8)*RAM(m,LBZE_RAM_Events_fg_5)=0xff;
        if(o[BYTE39]>=0x18){
            s3k_put32(o,LBZE_loc_72E2E);put(o,TIMER,0x17f);
            goto loc_72E2E;}
        cpu_time(20,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, jsr AllocateObject */
        put(o,TIMER,w(o,WORD3A));put(o,WORD3A,(uint16_t)(w(o,WORD3A)+1u));
        uint32_t a1;int found;TRY(allocate(m,&a1,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(found)s3k_put32(RAM(m,a1),LBZE_loc_72E54);
        return S3K_OK;}
    case LBZE_loc_72E2E:
    loc_72E2E:{
        uint16_t t=(uint16_t)(w(o,TIMER)-1u);put(o,TIMER,t);
        cpu_time(16,(t&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
        if(!(t&0x8000u))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(t&0x8000u))return S3K_OK;
#if S3K_TONGARA_EXTRAS
        if(s3k_lbz_big_arm_dark_sky(m)){
            /* TONGARA-EXTRAS: BIG ARMS ROUTE with BIG ARMS: DARK SKY on (DEFAULT: its SONIC 3 version): Sonic 3's loc_5162E (s3.asm 99714), the same
             * moment, also brings the sky back from the dark the Big Arm's arrival left it in:
             * loc_517FE with subtype 4 runs PalSPtr_LBZFinalBoss2_FadeOut (objects_lbz_final2.c). */
            cpu_time(20,16,16,20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_5162E: bset, clr.b, clr.w, jsr AllocateObject */
            *RAM(m,LBZE_RAM_unkFA88)|=1u;o[BYTE39]=0;put(o,TIMER,0);
            uint32_t a1;int found;TRY(allocate(m,&a1,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found)cpu_time(20,16);                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
            if(found){s3k_put32(RAM(m,a1),LBZF2_S3_loc_517FE);RAM(m,a1)[SUBTYPE]=4;}
            cpu_time(8,18);                                                         /* TONGARA-EXTRAS: 68000 time: loc_51650: lea, jsr CreateChild1_Normal */
        }else{
            cpu_time(20,16,16,8,20);                                                /* TONGARA-EXTRAS: 68000 time: bset, clr.b, clr.w, lea, jsr CreateChild1_Normal */
            *RAM(m,LBZE_RAM_unkFA88)|=1u;o[BYTE39]=0;put(o,TIMER,0);   /* loc_72E36 */
        }
#else
        cpu_time(20,16,16,8,20);                                                    /* TONGARA-EXTRAS: 68000 time: bset, clr.b, clr.w, lea, jsr CreateChild1_Normal */
        *RAM(m,LBZE_RAM_unkFA88)|=1u;o[BYTE39]=0;put(o,TIMER,0);       /* loc_72E36 */
#endif
#if DCRSDK_LBZ_ESCAPE
        launched_from[0]=w(o,XPOS);launched_from[1]=w(o,YPOS);         /* TONGARA-EXTRAS */
#endif
        TRY(make(m,object,LBZE_ChildObjDat_7380C,0,NULL,NULL));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
        return s3k_go_delete_sprite(m,object);}
    case LBZE_loc_72E54:{                                              /* falling rubble */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,object,LBZE_ObjDat3_73736));s3k_put32(o,LBZE_MoveChkDel);
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, jsr Random_Number */
        uint32_t d0=rnd(m);
        cpu_time(8,22,4,8,12,8,4,12,12,8,12,16);                                    /* TONGARA-EXTRAS: 68000 time: andi.w, move.b, swap, andi.w, move.w, addi.w, add.w, move.w, move.w, subi.w, move.w, rts */
uint8_t f;TRY(rom8(m,LBZE_RawAni_72E96+(d0&7u),&f));o[FRAME]=f;
        d0=(d0>>16)|(d0<<16);
        put(o,XPOS,(uint16_t)(rw(m,LBZE_RAM_Camera_X_pos)+0x20u+(d0&0xffu)));
        put(o,YPOS,(uint16_t)(rw(m,LBZE_RAM_Camera_Y_pos)-0x20u));return S3K_OK;}
    case LBZE_loc_72E9E:{                                              /* Death Egg part rising in the cutscene */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,object,LBZE_ObjDat3_73742));s3k_put32(o,LBZE_loc_72EF8);
        cpu_time(20,4,12,o[SUBTYPE]?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, beq.s */
        if(o[SUBTYPE])cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(22,12,16,8,16,8,12);                                               /* TONGARA-EXTRAS: 68000 time: move.w, lea, move.b, move.b, or.b, lea, jmp PalLoad_Line1 */
        uint32_t d0=o[SUBTYPE];if(d0)s3k_put32(o,LBZE_loc_72F40);
        uint16_t v;TRY(rom16(m,LBZE_word_72EE8+d0,&v));put(o,YVEL,v);
        uint8_t f,fl;TRY(rom8(m,LBZE_byte_72EDA+d0,&f));TRY(rom8(m,LBZE_byte_72EDA+d0+1u,&fl));
        o[FRAME]=f;o[RENDER]|=fl;
#if DCRSDK_LBZ_ESCAPE
        if(dcrsdk_lbz_origins(m)){                                     /* TONGARA-EXTRAS: ORIGINS: all of it further right, and slower: the bars stay round the Death Egg */
            put(o,XPOS,(uint16_t)(w(o,XPOS)-launched_from[0]+rw(m,LBZE_RAM_Camera_X_pos)+0xfdu));
            put(o,YPOS,(uint16_t)(w(o,YPOS)-launched_from[1]+rw(m,LBZE_RAM_Camera_Y_pos)-6u));
            put(o,YVEL,(uint16_t)(0x18+((int)v-0x40)*11/8));}
#endif
        uint32_t pal=LBZE_Pal_LBZEnding;return s3k_pal_load_line1(m,&pal);}
    case LBZE_loc_72EF8:
        vints=*RAM(m,LBZE_RAM_V_int_run_count+3u);                                  /* TONGARA-EXTRAS: 68000 time: the move.b's read */
        cpu_time(12,8,(vints&0xfu)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        if(!(vints&0xfu)){                                                          /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        if(!(*RAM(m,LBZE_RAM_V_int_run_count+3u)&0xfu)){
#endif
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
            uint32_t a1;int ok;TRY(make(m,object,LBZE_ChildObjDat_73838,1,&a1,&ok));   /* result not tested, as in the source */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Random_Number */
            uint8_t*c=RAM(m,a1);uint32_t d0=rnd(m);
            cpu_time(8,8,16,4,8,8,16);                                              /* TONGARA-EXTRAS: 68000 time: andi.w, subi.w, add.w, swap, andi.w, subi.w, add.w */

            put(c,XPOS,(uint16_t)(w(c,XPOS)+(uint16_t)((d0&0x1fu)-0x10u)));
            d0=(d0>>16)|(d0<<16);
            put(c,YPOS,(uint16_t)(w(c,YPOS)+(uint16_t)((d0&0x1fu)-0x10u)));}
        cpu_time(12,8,12,(uint16_t)(rw(m,LBZE_RAM_Camera_Y_pos)+0x80u)>=w(o,YPOS)?10:8);/* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bhs.s */
        if(!((uint16_t)(rw(m,LBZE_RAM_Camera_Y_pos)+0x80u)>=w(o,YPOS)))cpu_time(20);/* TONGARA-EXTRAS: 68000 time: bset */
#if DCRSDK_LBZ_ESCAPE
        if(!dcrsdk_lbz_origins(m))                                     /* TONGARA-EXTRAS: (ORIGINS: Robotnik's going ends it) */
#endif
        if(!((uint16_t)(rw(m,LBZE_RAM_Camera_Y_pos)+0x80u)>=w(o,YPOS)))*RAM(m,LBZE_RAM_unkFA88)|=2u;
        /* fall through */
    case LBZE_loc_72F40:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);
    case LBZE_loc_72F4C:                                               /* smoke puff */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,object,LBZE_ObjDat3_7374E));s3k_put32(o,LBZE_loc_72F7A);put(o,YVEL,0xffc0);put(o,TIMER,0x7f);
        cpu_time(20,16,16,24,8,20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.l, lea, jsr CreateChild6_Simple */
        s3k_put32(o+CALLBACK,LBZE_Go_Delete_Sprite);
        TRY(make(m,object,LBZE_ChildObjDat_7383E,1,NULL,NULL));
        /* fall through */
    case LBZE_loc_72F7A:
        vints=*RAM(m,LBZE_RAM_V_int_run_count+3u);                                  /* TONGARA-EXTRAS: 68000 time: the move.b's read */
        cpu_time(12,8,(vints&3u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
        if(!(vints&3u))cpu_time(12,4,12,8,12,8,4,12);                               /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, move.b, andi.b, move.b, andi.b, or.b, move.b */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        if(!(vints&3u)){                                                            /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        if(!(*RAM(m,LBZE_RAM_V_int_run_count+3u)&3u)){
#endif
            uint8_t d0=(uint8_t)(o[BYTE39]+1u);o[BYTE39]=d0;d0&=3u;
            o[RENDER]=(uint8_t)((o[RENDER]&0xfcu)|d0);}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(o);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
        TRY(wait(m,&object,&host));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);
    case LBZE_loc_72FB2:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,object,LBZE_ObjDat3_7375A));
        cpu_time(20,24,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.l, move.w */
        s3k_put32(o,LBZE_loc_72FD8);s3k_put32(o+SCRIPT,LBZE_byte_73864);
        s3k_put32(o+CALLBACK,LBZE_Go_Delete_Sprite);put(o,YVEL,0x40);
        /* fall through */
    case LBZE_loc_72FD8:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
        uint16_t n=0;TRY(s3k_animate_raw(m,&object,&n,callback,&host));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(RAM(m,object));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);}
#if DCRSDK_LBZ_ESCAPE
    case DCRSDK_LBZ_ESCAPE_START:case DCRSDK_LBZ_ESCAPE_FLY:case DCRSDK_LBZ_ESCAPE_GONE:
        return dcrsdk_lbz_escape_object(m,object,handled);             /* TONGARA-EXTRAS */
    case DCRSDK_LBZ_TALLY:                                             /* TONGARA-EXTRAS: ORIGINS: the score tally's end, as loc_72B96 */
        if(!*RAM(m,LBZE_RAM_End_of_level_flag))return S3K_OK;
#if DCRSDK_SOUNDTRACK
        {int waiting;TRY(dcrsdk_all_clear_wait(m,bus,user,&waiting));if(waiting)return S3K_OK;}
#endif
        s3k_put32(o,DCRSDK_LBZ_TALLY_OVER);put(o,TIMER,0);return S3K_OK;
    case DCRSDK_LBZ_TALLY_OVER:{                                       /* the score goes off to the left; then Robotnik, and they turn to look */
        const uint16_t t=(uint16_t)(w(o,TIMER)+1u);put(o,TIMER,t);
        dcrsdk_lbz_hud_leave(m,t);
        if(t<40u)return S3K_OK;
        TRY(dcrsdk_lbz_escape_make(m));TRY(s3k_play_sfx(m,DCRSDK_LBZ_ESCAPE_SOUND,bus,user));
        goto look;}
#endif
    default:*handled=0;return S3K_OK;}}
