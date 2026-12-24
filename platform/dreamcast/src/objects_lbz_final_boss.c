/* Original shared LBZ final-boss damage, breakaway flags and defeat routing. */
#include "s3k_lbz.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
#if S3K_TONGARA_EXTRAS
/* TONGARA-EXTRAS: the line choosing the Big Arm route for this game: BIG ARMS: SONIC ROUTE for Sonic
 * (alone or with Tails following), BIG ARMS: TAILS ROUTE for Tails alone, none for Knuckles. */
static DcrsdkFeature route_line(const S3kMemory*m,int*any){
    uint16_t mode=s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE));uint8_t who=RAM(m,S3K_RAM_PLAYER_1)[56];
    *any=(mode<=1u && who==0) || (mode==2u && who==1);
    return mode==2u ? DCRSDK_FEATURE_BIG_ARM_ROUTE_T : DCRSDK_FEATURE_BIG_ARM_ROUTE;
}
#endif
int s3k_lbz_sonic_big_arm(const S3kMemory*m){
#if S3K_TONGARA_EXTRAS
    /* TONGARA-EXTRAS: the Big Arm route, for Sonic and for Tails alone, each with its own line. */
    if(!m || s3k_be16(RAM(m,S3K_RAM_ZONE_ACT))!=0x0601u)return 0;
    int any;DcrsdkFeature line=route_line(m,&any);
    return any && dcrsdk_feature(m,line);
#else
    return m && !m->vanilla_mode && s3k_be16(RAM(m,S3K_RAM_ZONE_ACT))==0x0601u
        && s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))<=1u && RAM(m,S3K_RAM_PLAYER_1)[56]==0;
#endif
}
#if S3K_TONGARA_EXTRAS
/* TONGARA-EXTRAS: BIG ARMS ROUTE's SONIC 3 version: Sonic 3's arrival, dark sky, fight, defeat and
 * brightening. Its S3&K version keeps S3&K's Big Arm (Knuckles' own) with Sonic 3's fade into its music. */
int s3k_lbz_sonic_big_arm_s3(const S3kMemory*m){
    int any;
    return s3k_lbz_sonic_big_arm(m) && dcrsdk_feature_value(m,route_line(m,&any))==DCRSDK_BIG_ARM_ROUTE_SONIC3;
}
/* TONGARA-EXTRAS: BIG ARMS: DARK SKY: whether this Big Arm fight turns the sky dark (and bright
 * again in the ending). DEFAULT as each version did: only a route in its SONIC 3 version. */
int s3k_lbz_big_arm_dark_sky(const S3kMemory*m){
    if(!m || s3k_be16(RAM(m,S3K_RAM_ZONE_ACT))!=0x0601u)return 0;
    int route=s3k_lbz_sonic_big_arm(m),tails=route && s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==2u;
    int knuckles=!route && RAM(m,S3K_RAM_PLAYER_1)[56]==2;
    switch(dcrsdk_feature_value(m,DCRSDK_FEATURE_BIG_ARMS_DARK_SKY)){
    case DCRSDK_DARK_SKY_OFF:return 0;
    case DCRSDK_DARK_SKY_SONIC:return route && !tails;
    case DCRSDK_DARK_SKY_TAILS:return tails;
    case DCRSDK_DARK_SKY_SONIC_TAILS:return route;
    case DCRSDK_DARK_SKY_KNUCKLES:return knuckles;
    case DCRSDK_DARK_SKY_ALL:return route || knuckles;
    default:return s3k_lbz_sonic_big_arm_s3(m);}
}
/* TONGARA-EXTRAS: whether this Big Arm fights as Sonic 3's (attack pattern, hurt box, reach, slam):
 * the route in its SONIC 3 version, or Knuckles with BIG ARMS: KNUCKLES TYPE on SONIC 3. */
int s3k_lbz_big_arm_fight_s3(const S3kMemory*m){
    if(s3k_lbz_sonic_big_arm(m))return s3k_lbz_sonic_big_arm_s3(m);
    return m && RAM(m,S3K_RAM_PLAYER_1)[56]==2 && dcrsdk_feature_value(m,DCRSDK_FEATURE_KNUCKLES_BIG_ARM)==DCRSDK_KNUCKLES_BIG_ARM_SONIC3;
}
#endif
static S3kResult child(S3kMemory*m,uint32_t object,uint32_t table,uint32_t*returned){uint32_t last;uint16_t counter;int found;
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: the port finding a1; the 68000 makes no such call */
    S3kResult e=s3k_allocate_object_after(m,object,&last,&counter,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: counted again */
    TRY(e);
    unsigned made;TRY(s3k_create_child1_normal(m,object,&table,&made));if(returned)*returned=last;return S3K_OK;}
S3kResult s3k_lbz_final_boss_damage(S3kMemory*m,uint32_t object,S3kZ80Bus bus,void*user){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t*o=RAM(m,object);
    cpu_time(12,o[40]?10:12);                                                       /* TONGARA-EXTRAS: 68000 time: sub_734FA: tst.b, bne.w */
    if(o[40]) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if(o[40])return S3K_OK;
    cpu_time(12,o[41]?12:10);                                                       /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
    if(!o[41]) cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: loc_735B6: jsr BossDefeated */
    if(!o[41]){TRY(s3k_boss_defeated(m,object,0,bus,user));
        cpu_time(16,20,20,16,12,16,12,20);                                          /* TONGARA-EXTRAS: 68000 time: move.b, bset, bset, clr.b, move.w, bset, lea, jsr CreateChild1_Normal */
        o[34]=5;o[42]|=192u;o[40]=0;o[56]|=(uint8_t)(1u<<(s3k_be16(o+60)&7u));uint32_t explosion;TRY(child(m,object,0x83fee,&explosion));
        cpu_time(16,16,RAM(m,S3K_RAM_PLAYER_1)[56]==2?10:8,20,16);                  /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.b, beq.s, move.l, rts */
        RAM(m,explosion)[44]=4;s3k_put32(o,(RAM(m,S3K_RAM_PLAYER_1)[56]==2 || s3k_lbz_sonic_big_arm(m))?0x73054:0x72b18);return S3K_OK;}
    cpu_time(12,o[32]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(!o[32]) cpu_time(20,16,16,20,4,20);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, bset, moveq, jsr Play_SFX */
    if(!o[32]){o[58]=o[5];o[5]=6;o[32]=32;o[42]|=64u;TRY(s3k_play_sfx(m,0x6e,bus,user));uint16_t doubled=(uint16_t)(s3k_be16(o+26)*2u);int v=s3k_signed16(doubled);
        cpu_time(12,8,8,v<-2048?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.w, asl.w, cmpi.w, blt.s */
        if(v>=-2048){                                                               /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,v>2048?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.s */
            if(v<=2048) cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,o[41]==5?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if(o[41]!=5) cpu_time(16,o[41]!=1?10:8);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if(o[41]==1) cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: bset */
        if(o[41]==5 || o[41]==1) cpu_time(12,16,16,16,16,20,8,20);                  /* TONGARA-EXTRAS: 68000 time: move.w, bset, addq.w, move.b, move.b, bset, lea, jsr CreateChild1_Normal */
        if(v>=-2048 && v<=2048)s3k_put16(o+26,doubled);
        if(o[41]==5 || o[41]==1){if(o[41]==1)o[56]|=8u;uint16_t index=s3k_be16(o+60);o[56]|=(uint8_t)(1u<<(index&7u));s3k_put16(o+60,(uint16_t)(index+1u));o[5]=8;o[64]=15;o[42]|=32u;TRY(child(m,object,0x737f8,NULL));}}
    int odd=o[32]&1u;
    cpu_time(4,16,odd?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: loc_73584: moveq, btst, bne.s */
    if(!odd) cpu_time(8);                                                           /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(18,8,12,12,8,12,8,12,16);                                              /* TONGARA-EXTRAS: 68000 time: bsr.w sub_73604: lea, lea, jmp CopyWordData_2: movea.w, move.w, movea.w, move.w, rts */
    cpu_time(16,o[32]!=1?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if(o[32]==1) cpu_time(20,16,20,20);                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.b, bclr */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    s3k_put16(RAM(m,0xfffffc28u),odd?0x26:0xeee);s3k_put16(RAM(m,0xfffffc3cu),odd?0x20:0xeee);o[32]--;if(!o[32]){o[5]=o[58];s3k_put16(RAM(m,0xfffffc22u),0xeee);o[40]=o[37];o[42]&=(uint8_t)~64u;}return S3K_OK;
}

static S3kResult callback(void*user,S3kMemory*m,uint32_t code,uint32_t*object,uint16_t*counter){(void)user;(void)counter;if(code!=0x72a5au)return S3K_UNMAPPED;uint8_t*o=RAM(m,*object);
    cpu_time(16,16,8,12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_72A5A: move.b, move.w, lea, jmp PalLoad_Line1 */
    o[5]=4;s3k_put16(o+26,0xff00);uint32_t palette=0x73886;return s3k_pal_load_line1(m,&palette);}
S3kResult s3k_lbz_final_boss1_call(S3kMemory*m,uint32_t code,uint32_t object,S3kZ80Bus bus,void*user,int*handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x729bau || code==0x72a5au;if(!*handled)return S3K_OK;if(code==0x72a5au)return callback(NULL,m,code,&object,NULL);uint8_t*o=RAM(m,object);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_LBZFinalBoss1: moveq, move.b, move.w, jsr */
    switch(o[5]){
    case 0:{
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_729DE: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x736cc;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(16,16,24,16,RAM(m,S3K_RAM_PLAYER_1)[56]==2?10:8);                  /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.l, cmpi.b, beq.s */
        if(RAM(m,S3K_RAM_PLAYER_1)[56]!=2) cpu_time(16,16,4,20);                    /* TONGARA-EXTRAS: 68000 time: move.w, st, moveq, jsr Load_PLC */
        o[41]=9;*RAM(m,S3K_RAM_BOSS_FLAG)=1;s3k_put32(o+52,0x72a5a);if(RAM(m,S3K_RAM_PLAYER_1)[56]!=2){s3k_put16(o+46,127);*RAM(m,0xfffffe1eu)=255;TRY(s3k_load_plc(m,0x71,0));if(s3k_lbz_sonic_big_arm(m))TRY(s3k_load_plc_raw(m,0x73038));
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
            uint32_t song;uint16_t n;int found;TRY(s3k_allocate_object(m,&song,&n,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found) cpu_time(20,16);                                              /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
            if(found){s3k_put32(RAM(m,song),0x85b30);RAM(m,song)[44]=25;}}
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        TRY(child(m,object,0x6817c,NULL));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        TRY(child(m,object,0x737f0,NULL));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        TRY(child(m,object,0x73766,NULL));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild3_NormalRepeated */
        uint32_t last;int failed;TRY(s3k_create_child3_normal_repeated(m,object,0x737e8,&last,&failed));break;}
    case 2:{
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_72A54: jmp Obj_Wait */
        uint16_t n=0;TRY(s3k_object_wait(m,&object,&n,callback,NULL));break;}
    case 4:{uint16_t y=s3k_be16(o+20),camera=s3k_be16(RAM(m,S3K_RAM_CAMERA_Y));int up=(s3k_be16(o+26)&0x8000u)!=0;int boundary=up?y<=(uint16_t)(camera-0xb0u):y>=(uint16_t)(camera+0x118u);
        cpu_time(12,12,12,up?10:8,8,4,up?(boundary?10:8):(boundary?10:8));          /* TONGARA-EXTRAS: 68000 time: loc_72A70: move.w, move.w, tst.w, bmi.s, addi.w or subi.w, cmp.w, bhs.s or bls.s */
        if(!boundary) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
        if(!boundary){s3k_move_sprite2((S3kObject*)(void*)o);break;}
        cpu_time(16,o[41]<=2?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_72A9A: cmpi.b, bls.s */
        if(o[41]>2){                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,(o[56]&8u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if(!(o[56]&8u)) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(o[41]>2 && !(o[56]&8u))break;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_72AAA: jsr Random_Number */
        uint32_t seed=s3k_be32(RAM(m,0xfffff636u));uint32_t value=s3k_random_number(&seed);s3k_put32(RAM(m,0xfffff636u),seed);int side=(value>>16)&1u;
        cpu_time(4,4,20,10,side?8:10);                                              /* TONGARA-EXTRAS: 68000 time: swap, moveq, bclr, btst, beq.s */
        if(side) cpu_time(4,20);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, bset */
        cpu_time(14,12,4,12,8,12,up?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, add.w, move.w, move.w, tst.w, bmi.s */
        if(!up) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        o[4]=(uint8_t)((o[4]&~1u)|(side?1u:0u));s3k_put16(o+16,(uint16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_X))+(side?0x30u:0x110u)));s3k_put16(o+26,up?0x100:0xff00);break;}
    case 6:
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_72AEC: rts */
        break;
    case 8:
        cpu_time(16,((uint8_t)(o[64]-1u)&128u)?10:8);                               /* TONGARA-EXTRAS: 68000 time: loc_72AEE: subq.b, bmi.s */
        if(!((uint8_t)(o[64]-1u)&128u)) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.b, rts */
        o[64]--;if(o[64]&128u){o[5]=10;o[64]=4;}break;
    case 10:
        cpu_time(16,16,((uint8_t)(o[64]-1u)&128u)?10:8);                            /* TONGARA-EXTRAS: 68000 time: loc_72B04: addq.w, subq.b, bmi.s */
        if((uint8_t)(o[64]-1u)&128u) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+8u));o[64]--;if(o[64]&128u)o[5]=6;break;
    default:return S3K_UNMAPPED;}
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_734FA */
    TRY(s3k_lbz_final_boss_damage(m,object,bus,user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,object);
}
