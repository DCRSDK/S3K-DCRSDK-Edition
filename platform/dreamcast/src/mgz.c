/* Marble Garden Act 1 events and the lock-on background deformation. */
#include "s3k_mgz.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define EV(off) (S3K_RAM_AIZ_BG_EVENTS+(off))
#define TRY(expr) do {S3kResult r=(expr);if (r!=S3K_OK) return r;} while (0)
static uint16_t get(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static void put(S3kMemory *m,uint32_t a,uint16_t v) {s3k_put16(RAM(m,a),v);}
static uint32_t asr32(uint32_t value,unsigned bits) {
    return (value>>bits)|((value&0x80000000u)?(UINT32_MAX<<(32u-bits)):0);
}
static S3kResult null_bus(void *user,int stopped) {(void)user;(void)stopped;return S3K_OK;}
/* Obj_SinkingMud / loc_32AAE / loc_32B8C, including the unfixed temporary mask.
 * A missing first-player mask is an explicit untranslated-context stop, never
 * a guessed standing-bit clear. Other paths derive their own temporary locally. */
S3kResult s3k_mgz_sinking_mud(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,uint16_t *temporary) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    if (code!=0x32a78u && code!=0x32aaeu && code!=0x32b8cu) return S3K_UNMAPPED;
    uint8_t *o=RAM(m,object);uint16_t scratch=temporary?*temporary:0;
    if (code==0x32a78u) cpu_time(12,12,12,20,16,16,20,20,12,get(m,S3K_RAM_COMPETITION)?10:12);/* TONGARA-EXTRAS: 68000 time: Obj_SinkingMud: move.b to tst.w, bne.w */
    if (code==0x32a78u && !get(m,S3K_RAM_COMPETITION)) cpu_time(20);                /* TONGARA-EXTRAS: 68000 time: move.l */
    if (code==0x32a78u) {o[7]=(uint8_t)(o[44]<<3);put(m,object+0x30u,get(m,object+20u));o[0x38]=o[0x3a]=48;o[42]|=128u;code=get(m,S3K_RAM_COMPETITION)?0x32b8c:0x32aae;s3k_put32(o,code);}
    int competition=code==0x32b8cu;
    cpu_time(12,get(m,S3K_RAM_DEBUG_PLACEMENT)?10:12);                              /* TONGARA-EXTRAS: 68000 time: loc_32AAE or loc_32B8C: tst.w, bne.w */
    if (get(m,S3K_RAM_DEBUG_PLACEMENT)) cpu_time(competition?16:12);                /* TONGARA-EXTRAS: 68000 time: rts or jmp Delete_Sprite_If_Not_In_Range */
    if (get(m,S3K_RAM_DEBUG_PLACEMENT)) {
        if (competition) return S3K_OK;
        TRY(s3k_delete_sprite_if_not_in_range(m,object));
        if (temporary && !s3k_be32(o)) *temporary=0;
        return S3K_OK;
    }
    if ((o[42]&8u) && !o[0x38] && !temporary) return S3K_UNMAPPED;
    for (unsigned i=0;i<2u;i++) {
        uint32_t player=i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1;uint8_t *p=RAM(m,player);unsigned depth=i?0x3a:0x38,bit=i?4:3;
        cpu_time(8,16,(o[42]&(1u<<bit))?10:8);                                      /* TONGARA-EXTRAS: 68000 time: lea, btst, bne.s */
        if (o[42]&(1u<<bit)) {
            cpu_time(12,o[depth]?8:10);                                             /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
            if (!o[depth]) {
                cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: move.b */
                if (!i) cpu_time(10);                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
                cpu_time(4,16,12,4,4,20);                                           /* TONGARA-EXTRAS: 68000 time: not.b, and.b, move.l, movea.l, movea.l, jsr Kill_Character */
                o[depth]=48;o[42]&=(uint8_t)~scratch;
                S3kResult result=s3k_kill_character(m,player,bus?bus:null_bus,user);
                cpu_time(12,16);                                                    /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
                if (temporary) *temporary=(uint16_t)((scratch&0xff00u)|((~scratch)&255u));
                return result;
            }
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: subq.b */
            o[depth]--;
        }else {
            cpu_time(16,o[depth]>=48u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
            if (o[depth]<48u) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: addq.b */
            cpu_time(16,(p[42]&8u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if (o[depth]<48u) o[depth]=(uint8_t)(o[depth]+2u);
            if (p[42]&8u) {
                uint32_t previous=(uint32_t)(int32_t)(int16_t)get(m,player+66u);uint8_t bytes[4];
                for (unsigned j=0;j<4u;j++) TRY(s3k_read8(m,previous+j,bytes+j));
                cpu_time(12,20,s3k_be32(bytes)==0x32aaeu?8:10);                     /* TONGARA-EXTRAS: 68000 time: movea.w, cmpi.l, bne.s */
                if (s3k_be32(bytes)==0x32aaeu) cpu_time(20,10);                     /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
                if (s3k_be32(bytes)==0x32aaeu) {uint8_t value;TRY(s3k_read8(m,previous+depth,&value));o[depth]=value;}
            }
        }
        cpu_time(4,12,4,12);                                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.b, moveq, move.b */
        if (competition) cpu_time(8);                                               /* TONGARA-EXTRAS: 68000 time: lsr.w */
        cpu_time(4,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: moveq, move.w, jsr SolidObjectTop_1P */
        uint16_t height=competition?(uint16_t)(o[depth]>>1):o[depth];
        TRY(s3k_solid_object_top_1p_legacy_result(m,object,player,o[7],height,get(m,object+16u),bit,bus?bus:null_bus,user,&scratch));
    }
    cpu_time(competition?16:12);                                                    /* TONGARA-EXTRAS: 68000 time: rts or jmp Delete_Sprite_If_Not_In_Range */
    if (temporary) *temporary=scratch;
    if (!competition) {
        TRY(s3k_delete_sprite_if_not_in_range(m,object));
        if (temporary && !s3k_be32(o)) *temporary=0;
    }
    return S3K_OK;
}
/* sub_88A32: debris placement consumes RNG only after successful allocation. */
S3kResult s3k_mgz_drill_debris_spawn(S3kMemory *m,uint32_t object) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint32_t first;uint16_t counter;int found;
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: the port finds the child slot first */
    S3kResult e=s3k_allocate_object_after(m,object,&first,&counter,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: counted again */
    TRY(e);
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
    uint32_t table=0x88b3a;unsigned made;TRY(s3k_create_child1_normal(m,object,&table,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (!made || !found) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (!made || !found) return S3K_OK;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Random_Number */
    uint32_t seed=s3k_be32(RAM(m,S3K_RAM_RNG_SEED)),value=s3k_random_number(&seed);s3k_put32(RAM(m,S3K_RAM_RNG_SEED),seed);
    cpu_time(8,12,8,4,12,12,8,12,16);                                               /* TONGARA-EXTRAS: 68000 time: andi.w, move.w, subi.w, add.w, move.w, move.w, subi.w, move.w, rts */
    put(m,first+16u,(uint16_t)(get(m,S3K_RAM_CAMERA_X)-64u+(value&0x1ffu)));put(m,first+20u,(uint16_t)(get(m,S3K_RAM_CAMERA_Y)-32u));return S3K_OK;
}
/* loc_88480: earlier drilling appearance, preserving its distinct hit profile. */
S3kResult s3k_mgz_tunnelbot_initialize(S3kMemory *m,uint32_t object) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_88480: lea, jsr SetUp_ObjAttributes */
    uint32_t data=0x88af6;TRY(s3k_set_up_obj_attributes(m,object,&data,1));uint8_t *o=RAM(m,object);
    cpu_time(16,16,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, jsr Swing_Setup1 */
    o[41]=0xfe;o[30]=40;TRY(s3k_swing_setup1(m,object));uint32_t children=0x88b2c;unsigned made;
    cpu_time(8,10);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
    return s3k_create_child1_normal(m,object,&children,&made);
}
/* loc_885A4: miniboss-only health, arena, art, music and entry callback. */
S3kResult s3k_mgz_miniboss_initialize(S3kMemory *m,uint32_t object) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    uint32_t data=0x88af6;TRY(s3k_set_up_obj_attributes(m,object,&data,1));uint8_t *o=RAM(m,object);
    cpu_time(16,16,16,16,16,24,20);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.w, move.w, move.l, jsr Swing_Setup1 */
    o[41]=6;o[30]=40;put(m,S3K_RAM_CAMERA_MAX_X,0x2e00);put(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS,0xe10);
    s3k_put16(o+0x3a,0x2e00);s3k_put32(o+0x34,0x88616);TRY(s3k_swing_setup1(m,object));
    cpu_time(20,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: bset, lea, jsr Load_PLC_Raw */
    o[0x38]|=2u;
    TRY(s3k_load_plc_raw(m,0x88b88));uint32_t song;uint16_t counter;int found;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    TRY(s3k_allocate_object(m,&song,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (found) cpu_time(20,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
    if (found) {s3k_put32(RAM(m,song),0x85b30);*RAM(m,song+0x2cu)=0x2e;}
    cpu_time(8,10);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
    uint32_t children=0x88b2c;unsigned made;return s3k_create_child1_normal(m,object,&children,&made);
}
/* sub_88A62: shared hit presentation; encounter initialization supplies its HP profile. */
S3kResult s3k_mgz_drill_damage(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    cpu_time(12,o[40]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (o[40]) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[40]) return S3K_OK;
    cpu_time(12,o[41]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[41]) {
        cpu_time(12,o[32]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!o[32]) cpu_time(16,4,20);                                              /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
        if (!o[32]) {o[32]=32;TRY(s3k_play_sfx(m,0x6e,bus?bus:null_bus,user));
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: bset */
            o[42]|=64u;}
        cpu_time(4,16,(o[32]&1u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: moveq, btst, bne.s */
        if (!(o[32]&1u)) cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: addq.w */
        cpu_time(8,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr CopyWordData_3 */
        uint32_t values=0x88aeau+((o[32]&1u)?0u:6u);TRY(s3k_copy_word_data(m,0x88ae4,values,3));
        o[32]=(uint8_t)(o[32]-1u);
        cpu_time(16,o[32]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
        if (!o[32]) cpu_time(20,20);                                                /* TONGARA-EXTRAS: 68000 time: bclr, move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (!o[32]) {o[42]&=191u;o[40]=o[0x25];}return S3K_OK;
    }
    cpu_time(20,16,24,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, clr.w, move.l, jsr AllocateObject */
    s3k_put32(o,0x85668);put(m,S3K_RAM_SCREEN_SHAKE_FLAG,0);s3k_put32(o+0x34,0x887ca);
    uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object(m,&child,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (found) cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: move.l */
    if (found) s3k_put32(RAM(m,child),0x887da);
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
    uint32_t table=0x83fee;unsigned made;TRY(s3k_create_child1_normal(m,object,&table,&made));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp BossDefeated_StopTimer */
    return s3k_boss_defeated(m,object,1,bus?bus:null_bus,user);
}
/* Obj_MGZTopLauncher: rider latch, sixteen-frame drop and launch at count four. */
S3kResult s3k_mgz_top_launcher(S3kMemory *m,uint32_t code,uint32_t object) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    if (code==S3K_MGZ_TOP_LAUNCHER_FINISH) cpu_time(12);                            /* TONGARA-EXTRAS: 68000 time: loc_35A74: jmp Sprite_OnScreen_Test */
    if (code==S3K_MGZ_TOP_LAUNCHER_FINISH) return s3k_sprite_onscreen_test(m,object);
    if (code==S3K_MGZ_TOP_LAUNCHER) {
        cpu_time(24,16,20,16,16,16,16,16,8,16,(o[42]&1u)?8:10);                     /* TONGARA-EXTRAS: 68000 time: Obj_MGZTopLauncher: move.l to move.w, move.w, btst, beq.s */
        if (o[42]&1u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_359CE: move.w, jsr AllocateObjectAfterCurrent */
        s3k_put32(o+12,0x35964);s3k_put16(o+10,0x43ff);o[4]|=4;s3k_put16(o+8,0x200);o[7]=12;o[6]=8;o[34]=2;s3k_put16(o+0x30,16);
        s3k_put16(o+24,(o[42]&1u)?0xf400:0xc00);uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,object,&child,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (found) cpu_time(20,16,12);                                              /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_359EA: move.l */
        if (found) {s3k_put32(RAM(m,child),S3K_MGZ_TOP_PLATFORM);*RAM(m,child+0x2cu)=1;s3k_put16(o+0x3e,(uint16_t)child);}
        s3k_put32(o,S3K_MGZ_TOP_LAUNCHER_WAIT);code=S3K_MGZ_TOP_LAUNCHER_WAIT;
    }
    uint32_t child=(uint32_t)s3k_signed16(s3k_be16(o+0x3e));
    if ((child&0xffffffu)<0xff0000u || (child&65535u)>65536u-74u) return S3K_UNMAPPED;
    uint8_t *c=RAM(m,child);
    if (code==S3K_MGZ_TOP_LAUNCHER_WAIT) {
        cpu_time(12,20,20,16,16,c[0x40]==4u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: loc_359F0: movea.w, move.w, move.w, addq.w, cmpi.b, beq.s */
        if (c[0x40]!=4u) cpu_time(16,c[0x42]!=4u?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (c[0x40]==4u || c[0x42]==4u) cpu_time(20);                               /* TONGARA-EXTRAS: 68000 time: loc_35A14: move.l */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_35A1A: jmp Sprite_OnScreen_Test */
        s3k_put16(c+16,s3k_be16(o+16));s3k_put16(c+20,s3k_be16(o+20));s3k_put16(c+0x24,(uint16_t)(s3k_be16(c+0x24)+4u));
        if (c[0x40]==4u || c[0x42]==4u) s3k_put32(o,S3K_MGZ_TOP_LAUNCHER_RELEASE);
    } else if (code==S3K_MGZ_TOP_LAUNCHER_RELEASE) {
        s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+1u));uint16_t count=(uint16_t)(s3k_be16(o+0x30)-1u);s3k_put16(o+0x30,count);
        cpu_time(12,16,16,count?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_35A20: movea.w, addq.w, subq.w, bne.s */
        if (!count) cpu_time(20,16);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        cpu_time(16,count==4u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_35A3A: cmpi.w, beq.s */
        if (count==4u) cpu_time(12,12,12,16,20,16);                                 /* TONGARA-EXTRAS: 68000 time: loc_35A56: move.w, move.w, move.w, move.b, bclr, move.b */
        else cpu_time(count<4u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: bcs.s */
        if (count>4u) cpu_time(20,20,16,10);                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, bra.s */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_35A74: jmp Sprite_OnScreen_Test */
        if (!count) {s3k_put32(o,S3K_MGZ_TOP_LAUNCHER_FINISH);s3k_put16(o+16,0x7f00);}
        if (count==4u) {uint16_t velocity=s3k_be16(o+24);s3k_put16(c+24,velocity);s3k_put16(c+28,velocity);c[0x34]=1;c[42]&=253u;c[0x2c]=0;}
        else if (count>4u) {s3k_put16(c+16,s3k_be16(o+16));s3k_put16(c+20,s3k_be16(o+20));s3k_put16(c+0x24,(uint16_t)(s3k_be16(c+0x24)+4u));}
    } else return S3K_UNMAPPED;
    return s3k_sprite_onscreen_test(m,object);
}
static void top_move_without_gravity(uint8_t *o) {
    S3kObject moving;for (unsigned i=0;i<74u;i++) moving.bytes[i]=o[i];
    s3k_move_sprite2(&moving);for (unsigned i=0;i<74u;i++) o[i]=moving.bytes[i];
}
/* Obj_MGZTopPlatform / loc_34C54: full riding, airborne and path orchestration. */
S3kResult s3k_mgz_top_platform(S3kMemory *m,uint32_t object,int initialize,S3kZ80Bus bus,void *user) {
    return s3k_mgz_top_platform_result(m,object,initialize,bus,user,NULL,NULL);
}
S3kResult s3k_mgz_top_platform_result(S3kMemory *m,uint32_t object,int initialize,S3kZ80Bus bus,void *user,uint16_t *temporary,int *known) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    if (known) *known=0;
    if (initialize) {
        s3k_put32(o+12,0x35964);s3k_put16(o+10,0x235f);o[4]|=4;s3k_put16(o+8,0x280);o[7]=24;o[6]=12;
        o[30]=31;o[31]=24;o[0x44]=31;o[0x45]=24;s3k_put16(o+0x30,s3k_be16(o+16));s3k_put16(o+0x32,s3k_be16(o+20));o[70]=12;o[71]=13;
        cpu_time(24,16,20,16,16,16,16,16,16,16,20,20,16,16,20);                     /* TONGARA-EXTRAS: 68000 time: Obj_MGZTopPlatform: move.l to move.l */
        s3k_put32(o,S3K_MGZ_TOP_PLATFORM_UPDATE);
    }
    cpu_time(8,8,12,4,18);                                                          /* TONGARA-EXTRAS: 68000 time: loc_34C54: lea, lea, move.w, moveq, bsr.w sub_34EEC */
    TRY(s3k_mgz_top_ride_player(m,object,0,get(m,S3K_LEVEL_CTRL_1_LOGICAL),bus,user));
    cpu_time(8,8,12,4,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, moveq, bsr.w sub_34EEC */
    TRY(s3k_mgz_top_ride_player(m,object,1,get(m,S3K_LEVEL_CTRL_2_LOGICAL),bus,user));
    cpu_time(12,o[0x2c]?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if (!o[0x2c]) cpu_time(16,(o[42]&2u)?12:10);                                    /* TONGARA-EXTRAS: 68000 time: btst, beq.w */
    if (!o[0x2c]) {
        if (o[42]&2u) {
            cpu_time(16,(int16_t)s3k_be16(o+26)>=0x200?10:8);                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
            if ((int16_t)s3k_be16(o+26)<0x200) cpu_time(20);                        /* TONGARA-EXTRAS: 68000 time: addi.w */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_34C98: jsr MoveSprite2 */
            uint16_t vy=s3k_be16(o+26);if ((int16_t)vy<0x200) s3k_put16(o+26,(uint16_t)(vy+8u));top_move_without_gravity(o);
            cpu_time(20,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: subi.w, move.l, jsr sub_3526A */
            s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)-19u));TRY(s3k_mgz_top_air_collision(m,object));s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+19u));
            cpu_time(12,20,12,o[45]?8:10);                                          /* TONGARA-EXTRAS: 68000 time: movea.l, addi.w, tst.b, beq.s */
            if (o[45]) cpu_time(16,16,20,10);                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bclr, bra.w */
            else cpu_time(16,(o[42]&2u)?10:12);                                     /* TONGARA-EXTRAS: 68000 time: loc_34CD0: btst, bne.w */
            if (o[45]) {s3k_put16(o+24,0);s3k_put16(o+26,0);o[42]&=253u;}
            else if (!(o[42]&2u)) {
                uint16_t vx=s3k_be16(o+24),speed=vx;if (speed&0x8000u) speed=(uint16_t)(0u-speed);
                cpu_time(12,(vx&0x8000u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
                if (vx&0x8000u) cpu_time(4);                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
                cpu_time(8,speed<64u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_34CE2: cmpi.w, blo.s */
                if (speed>=64u) cpu_time(8,8,speed<0x100u?10:8);                    /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blo.s */
                if (speed>=0x100u) cpu_time(8);                                     /* TONGARA-EXTRAS: 68000 time: move.w */
                if (speed>=64u) {                                                   /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(12,(vx&0x8000u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: loc_34CF6: tst.w, bpl.s */
                    if (vx&0x8000u) cpu_time(4);                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
                    cpu_time(12,12,16,10);                                          /* TONGARA-EXTRAS: 68000 time: loc_34CFE: move.w, move.w, move.b, bra.s */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
                if (speed>=64u) {uint16_t boost=speed<0x100u?0x800:0xc00;if (vx&0x8000u) boost=(uint16_t)(0u-boost);s3k_put16(o+24,boost);s3k_put16(o+28,boost);o[0x34]=1;}
            }
        } else if (o[0x35]) {
            cpu_time(12,8,18);                                                      /* TONGARA-EXTRAS: 68000 time: loc_34D0E: tst.b, beq.s, bsr.w sub_35868 */
            TRY(s3k_mgz_top_path_update(m,object));s3k_put16(o+0x24,(uint16_t)(s3k_be16(o+0x24)+4u));
            cpu_time(16,10);                                                        /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
        } else {
            cpu_time(12,10,12,20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_34D0E: tst.b, beq.s, loc_34D1E: move.b, jsr GetSineCosine */
            int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,o[38],&sine,&cosine));int16_t speed=(int16_t)s3k_be16(o+28);
            cpu_muls(speed,8);                                                      /* TONGARA-EXTRAS: 68000 time: muls.w */
            cpu_time(24,12);                                                        /* TONGARA-EXTRAS: 68000 time: asr.l, move.w */
            cpu_muls(speed,8);                                                      /* TONGARA-EXTRAS: 68000 time: muls.w */
            cpu_time(24,12,18);                                                     /* TONGARA-EXTRAS: 68000 time: asr.l, move.w, bsr.s sub_34DBC */
            s3k_put16(o+24,(uint16_t)asr32((uint32_t)((int16_t)cosine*speed),8));s3k_put16(o+26,(uint16_t)asr32((uint32_t)((int16_t)sine*speed),8));
            if (temporary) *temporary=(uint16_t)((s3k_be16(o+24)&0xff00u)|0x40u); /* sub_34DBC initial MOVE.B */
            if (known) *known=s3k_be16(o+28)==0;
            TRY(s3k_mgz_top_forward_collision(m,object));
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
            top_move_without_gravity(o);
            cpu_time(12,o[45]?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if (!o[45]) cpu_time(18);                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_34E6E */
            if (!o[45]) {TRY(s3k_mgz_top_ground_collision_result(m,object,temporary));if (known) *known=1;}
            cpu_time(16,12,s3k_be16(o+28)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_34D4E: addq.w, tst.w, bne.s */
            if (!s3k_be16(o+28)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: loc_34D5E: bsr.w sub_35666 */
            s3k_put16(o+0x24,(uint16_t)(s3k_be16(o+0x24)+4u));if (!s3k_be16(o+28)) o[0x34]=0;
            if (known && !get(m,S3K_RAM_DEBUG_PLACEMENT) && o[0x34]) *known=0;
            TRY(s3k_mgz_top_path_trigger(m,object));
        }
    }
    for (unsigned i=0;i<2u;i++) {
        uint32_t player=i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1;int pins=o[0x40+2*i]>=4u;
        cpu_time(8,8,4,18);                                                         /* TONGARA-EXTRAS: 68000 time: loc_34D62: lea, lea, moveq, bsr.w sub_35202 */
        TRY(s3k_mgz_top_pin_player(m,object,player,object+0x40u+2*i));
        if (pins) {if (temporary) *temporary=RAM(m,player)[0x44];if (known) *known=1;}
    }
    cpu_time(12,12,8,12,12);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, asr.w, andi.w, move.b, jmp Sprite_OnScreen_Test */
    o[34]=(uint8_t)((s3k_be16(o+0x24)>>3)&1u);TRY(s3k_sprite_onscreen_test(m,object));
    if (!s3k_be32(o)) {if (temporary) *temporary=0;if (known) *known=1;}
    return S3K_OK;
}
static S3kResult mgz_word_at(S3kMemory *m,uint32_t address,uint16_t *value) {
    uint8_t hi,lo;TRY(s3k_read8(m,address,&hi));TRY(s3k_read8(m,address+1u,&lo));*value=(uint16_t)((uint16_t)hi<<8|lo);return S3K_OK;
}
/* The path uses signed DIVS.W; overflow leaves the dividend unchanged. */
static S3kResult top_divide(uint16_t delta,uint16_t divisor,uint16_t *quotient) {
    if (!divisor) return S3K_BAD_STREAM;
    int32_t dividend=(int32_t)((uint32_t)delta<<16);int64_t q=(int64_t)dividend/(int16_t)divisor;
    *quotient=(q<-32768 || q>32767)?0:(uint16_t)q;return S3K_OK;
}
static S3kResult top_path_velocity(S3kMemory *m,uint32_t object,uint16_t tx,uint16_t ty,uint16_t speed) {
    uint8_t *o=RAM(m,object);uint16_t dx=(uint16_t)(tx-s3k_be16(o+16)),dy=(uint16_t)(ty-s3k_be16(o+20));
    uint16_t ax=dx,ay=dy,vx=speed,vy=speed,time,other;
    cpu_time(4,4,4,12,(dx&0x8000u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_35706: moveq, move.w, move.w, sub.w, bge.s */
    if (dx&0x8000u) cpu_time(4,4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
    cpu_time(4,4,12,(dy&0x8000u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_35716: moveq, move.w, sub.w, bge.s */
    if (dy&0x8000u) cpu_time(4,4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
    if (ax&0x8000u) {ax=(uint16_t)(0u-ax);vx=(uint16_t)(0u-vx);}
    if (ay&0x8000u) {ay=(uint16_t)(0u-ay);vy=(uint16_t)(0u-vy);}
    cpu_time(4,ay<ax?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: loc_35724: cmp.w, blo.s */
    cpu_time(4,4,12,4);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, swap */
    if (ay>=ax) {
        cpu_divs((int32_t)((uint32_t)dy<<16),(int16_t)vy,0);                        /* TONGARA-EXTRAS: 68000 time: divs.w */
        cpu_time(4,4,12,dx?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, beq.s */
        TRY(top_divide(dy,vy,&time));other=0;
        if (dx) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: swap */
        if (dx) cpu_divs((int32_t)((uint32_t)dx<<16),(int16_t)time,0);              /* TONGARA-EXTRAS: 68000 time: divs.w */
        if (dx) TRY(top_divide(dx,time,&other));
        s3k_put16(o+24,other);s3k_put16(o+26,vy);
    } else {
        cpu_divs((int32_t)((uint32_t)dx<<16),(int16_t)vx,0);                        /* TONGARA-EXTRAS: 68000 time: divs.w */
        cpu_time(4,4,12,dy?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, beq.s */
        TRY(top_divide(dx,vx,&time));other=0;
        if (dy) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: swap */
        if (dy) cpu_divs((int32_t)((uint32_t)dy<<16),(int16_t)time,0);              /* TONGARA-EXTRAS: 68000 time: divs.w */
        if (dy) TRY(top_divide(dy,time,&other));
        s3k_put16(o+26,other);s3k_put16(o+24,vx);
    }
    cpu_time(12,12,4,(time&0x8000u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, tst.w, bpl.s */
    if (time&0x8000u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    if (time&0x8000u) time=(uint16_t)(0u-time);
    s3k_put16(o+0x3a,time);return S3K_OK;
}
static uint16_t top_path_speed(const uint8_t *o) {
    uint16_t speed=s3k_be16(o+28);if (speed&0x8000u) speed=(uint16_t)(0u-speed);return speed?speed:0x800;
}
/* sub_35666: ROM-defined approach regions and signed entry velocities. */
S3kResult s3k_mgz_top_path_trigger(S3kMemory *m,uint32_t object) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    cpu_time(12,get(m,S3K_RAM_DEBUG_PLACEMENT)?10:8);                               /* TONGARA-EXTRAS: 68000 time: sub_35666: tst.w, bne.s */
    if (!get(m,S3K_RAM_DEBUG_PLACEMENT)) cpu_time(12,o[0x34]?8:10);                 /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (get(m,S3K_RAM_DEBUG_PLACEMENT) || !o[0x34]) cpu_time(16);                   /* TONGARA-EXTRAS: 68000 time: locret_356C8: rts */
    if (get(m,S3K_RAM_DEBUG_PLACEMENT) || !o[0x34]) return S3K_OK;
    cpu_time(12,12,(*RAM(m,S3K_RAM_CURRENT_ZONE+1u))?8:10);                         /* TONGARA-EXTRAS: 68000 time: lea, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_CURRENT_ZONE+1u)) cpu_time(12);                              /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(8,12,12);                                                              /* TONGARA-EXTRAS: 68000 time: loc_35684: move.w, move.w, move.w */
    uint32_t table=(*RAM(m,S3K_RAM_CURRENT_ZONE+1u))?0x357f6u:0x35784u;uint16_t count;TRY(mgz_word_at(m,table,&count));table+=2u;
    uint16_t x=s3k_be16(o+16),y=s3k_be16(o+20);
    do {
        const uint8_t *p;TRY(s3k_rom_slice(&m->rom,table,16,&p));
        int inx=(uint16_t)(s3k_be16(p)-x+16u)<32u,iny=inx && (uint16_t)(s3k_be16(p+2)-y+16u)<32u;(void)iny; /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,4,8,8,inx?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_3568E: move.w, sub.w, addi.w, cmpi.w, bhs.s */
        if (inx) cpu_time(12,4,8,8,iny?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
        if ((uint16_t)(s3k_be16(p)-x+16u)<32u && (uint16_t)(s3k_be16(p+2)-y+16u)<32u) {
            /* Original d2 low-byte overwrite survives a rejected direction. */
            x=(uint16_t)((x&0xff00u)|(p[4]&127u));uint16_t velocity=s3k_be16(o+28);if (p[4]&127u) velocity=(uint16_t)(0u-velocity);
            cpu_time(12,12,8,(p[4]&127u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.b, andi.b, beq.s */
            if (p[4]&127u) cpu_time(4);                                             /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(4,(velocity&0x8000u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_356BC: tst.w, bpl.s */
            if (!(velocity&0x8000u)) {
                cpu_time(16,20,8,8,12,8,4,12,8,(p[5]&127u)?8:10);                   /* TONGARA-EXTRAS: 68000 time: loc_356CA: move.b, move.w, addq.w, move.w, move.w, move.w, move.w, move.b, andi.b, beq.s */
                if (p[5]&127u) cpu_time(8);                                         /* TONGARA-EXTRAS: 68000 time: sub.w */
                cpu_time(12,16,12,(s3k_be16(o+28)&0x8000u)?8:10);                   /* TONGARA-EXTRAS: 68000 time: loc_356EE: move.w, move.l, move.w, bpl.s */
                if (s3k_be16(o+28)&0x8000u) cpu_time(4);                            /* TONGARA-EXTRAS: 68000 time: neg.w */
                cpu_time(4,s3k_be16(o+28)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_356FE: tst.w, bne.s */
                if (!s3k_be16(o+28)) cpu_time(8);                                   /* TONGARA-EXTRAS: 68000 time: move.w */
                o[0x35]=1;s3k_put16(o+0x3e,s3k_be16(p+4));s3k_put16(o+0x30,s3k_be16(p+6));
                uint16_t center=s3k_be16(p+8);if (p[5]&127u) center=(uint16_t)(center-s3k_be16(p+10));s3k_put16(o+0x32,center);s3k_put32(o+0x36,table+10u);
                return top_path_velocity(m,object,s3k_be16(p+6),s3k_be16(p+8),top_path_speed(o));
            }
        }
        cpu_time(12,count?10:14);                                                   /* TONGARA-EXTRAS: 68000 time: loc_356C0: adda.w, dbf */
        table+=16u;
    } while (count--);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_356C8: rts */
    return S3K_OK;
}
/* sub_35868: high-byte frame timer, sine arc and exit velocity handoff. */
S3kResult s3k_mgz_top_path_update(S3kMemory *m,uint32_t object) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    cpu_time(16,o[0x35]==2u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: sub_35868: cmpi.b, beq.s */
    if (o[0x35]!=2u) {
        o[0x3a]=(uint8_t)(o[0x3a]-1u);
        cpu_time(16,(o[0x3a]&128u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
        if (!(o[0x3a]&128u)) {
            cpu_time(16,16,12,4,24,8,12,4,24,8,16,16,16);                           /* TONGARA-EXTRAS: 68000 time: loc_358A8: move.l, move.l, move.w, ext.l, asl.l, add.l, move.w, ext.l, asl.l, add.l, move.l, move.l, rts */
            s3k_put32(o+16,s3k_be32(o+16)+((uint32_t)(int32_t)(int16_t)s3k_be16(o+24)<<8));
            s3k_put32(o+20,s3k_be32(o+20)+((uint32_t)(int32_t)(int16_t)s3k_be16(o+26)<<8));return S3K_OK;
        }
        cpu_time(16,o[0x35]==3u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (o[0x35]==3u) {                                                          /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,(o[0x3e]&128u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_358CE: tst.b, bpl.s */
            if (o[0x3e]&128u) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(16,16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_358D8: move.b, rts */
        } else {                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,16,16,8,12,12,8,(o[0x3f]&127u)?8:10);                       /* TONGARA-EXTRAS: 68000 time: move.w, move.b, movea.l, move.w, move.w, move.b, andi.b, beq.s */
            if (o[0x3f]&127u) cpu_time(12);                                         /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(16,10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_358A2: move.l, bra.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (o[0x35]==3u) {if (o[0x3e]&128u) s3k_put16(o+28,(uint16_t)(0u-s3k_be16(o+28)));o[0x35]=0;return S3K_OK;}
        s3k_put16(o+0x3c,0);o[0x35]=2;uint32_t source=s3k_be32(o+0x36);uint16_t extent;TRY(mgz_word_at(m,source,&extent));s3k_put16(o+0x2e,extent);
        if (o[0x3f]&127u) s3k_put16(o+0x3c,extent);
        s3k_put32(o+0x36,source+2u);
    }
    cpu_time(12,4,12,(o[0x3f]&128u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_358E0: move.w, add.w, tst.b, bpl.s */
    if (o[0x3f]&128u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_358EE: jsr GetSineCosine */
    uint16_t extent=s3k_be16(o+0x3c),angle=(uint16_t)(extent*2u);if (o[0x3f]&128u) angle=(uint16_t)(0u-angle);
    int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,angle,&sine,&cosine));
    cpu_muls(0x5800,4);                                                             /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(4,12,12,12,12,12,4,12,(s3k_be16(o+28)&0x8000u)?8:10);                  /* TONGARA-EXTRAS: 68000 time: swap, add.w, move.w, move.w, add.w, move.w, moveq, move.w, bpl.s */
    if (s3k_be16(o+28)&0x8000u) cpu_time(4);                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
    s3k_put16(o+16,(uint16_t)((uint32_t)((int16_t)sine*0x5800)>>16)+s3k_be16(o+0x30));s3k_put16(o+20,(uint16_t)(s3k_be16(o+0x32)+extent));
    uint16_t step=top_path_speed(o)==0xc00u?3u:2u;
    cpu_time(8,step==3u?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_35918: cmpi.w, bne.s */
    if (step==3u) cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,8,(o[0x3f]&127u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_35920: move.b, andi.b, beq.s */
    uint16_t next=(o[0x3f]&127u)?(uint16_t)(extent-step):(uint16_t)(extent+step);   /* TONGARA-EXTRAS: 68000 time */
    int stay=(o[0x3f]&127u)?(int16_t)next>0:s3k_be16(o+0x2e)>next;                  /* TONGARA-EXTRAS: 68000 time */
    if (o[0x3f]&127u) cpu_time(16,stay?10:8);                                       /* TONGARA-EXTRAS: 68000 time: sub.w, bgt.s */
    if ((o[0x3f]&127u) && !stay) cpu_time(10);                                      /* TONGARA-EXTRAS: 68000 time: bra.s */
    if (!(o[0x3f]&127u)) cpu_time(16,12,12,stay?10:8);                              /* TONGARA-EXTRAS: 68000 time: loc_35932: add.w, move.w, cmp.w, bhi.s */
    if (stay) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: locret_35962: rts */
    else {                                                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,8,8,12,(s3k_be16(o+28)&0x8000u)?8:10);                       /* TONGARA-EXTRAS: 68000 time: loc_35940: move.b, movea.l, move.w, move.w, move.w, bpl.s */
        if (s3k_be16(o+28)&0x8000u) cpu_time(4);                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(4,s3k_be16(o+28)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_35956: tst.w, bne.s */
        if (!s3k_be16(o+28)) cpu_time(8);                                           /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3595E: bra.w loc_35706 */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (o[0x3f]&127u) {extent=(uint16_t)(extent-step);s3k_put16(o+0x3c,extent);if ((int16_t)extent>0) return S3K_OK;}
    else {extent=(uint16_t)(extent+step);s3k_put16(o+0x3c,extent);if (s3k_be16(o+0x2e)>extent) return S3K_OK;}
    o[0x35]=3;uint32_t source=s3k_be32(o+0x36);uint16_t tx,ty;TRY(mgz_word_at(m,source,&tx));TRY(mgz_word_at(m,source+2u,&ty));
    return top_path_velocity(m,object,tx,ty,top_path_speed(o));
}
/* sub_34DBC: projected forward collision changes top velocity and push state. */
S3kResult s3k_mgz_top_forward_collision(S3kMemory *m,uint32_t object) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);uint16_t inertia=s3k_be16(o+28);
    cpu_time(8,12,inertia?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: sub_34DBC: move.b, tst.w, beq.s */
    if (!inertia) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: locret_34E36: rts */
    if (!inertia) return S3K_OK;
    cpu_time((inertia&0x8000u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: bmi.s */
    if (!(inertia&0x8000u)) cpu_time(4);                                            /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,4,8,16,16,20,20);                                                   /* TONGARA-EXTRAS: 68000 time: loc_34DCA: move.b, add.b, move.w, move.b, move.b, subi.w, jsr sub_F6B4 */
    uint8_t direction=(uint8_t)(o[38]+((inertia&0x8000u)?64u:(uint8_t)-64));o[30]=19;o[31]=24;
    s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)-12u));int16_t distance;uint8_t angle;
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_MGZ_TOP_WALL   /* TONGARA-EXTRAS */
    /* TONGARA-EXTRAS: sub_F6B4, as the original (it probes x_radius, 24, ahead; the player's */
       /* TONGARA-EXTRAS: sub_F61C the port used probes 10 ahead outside Competition mode, so the top ran 14 pixels */
       /* TONGARA-EXTRAS: further into a wall than the console's) */
    TRY(s3k_object_projected_distance(m,object,direction,&distance,&angle));s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+12u));   /* TONGARA-EXTRAS */
#else   /* TONGARA-EXTRAS */
    TRY(s3k_player_projected_distance(m,object,direction,&distance,&angle));s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+12u));
#endif   /* TONGARA-EXTRAS */
    cpu_time(20,8,4,distance>=0?10:8);                                              /* TONGARA-EXTRAS: 68000 time: addi.w, move.w, tst.w, bpl.s */
    if (distance>=0) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_34E36: rts */
    if (distance>=0) return S3K_OK;
    uint16_t correction=(uint16_t)((uint16_t)distance<<8);unsigned quadrant=(uint8_t)(direction+32u)&192u;
    int steep=(uint8_t)(angle+48u)>=96u,facing=(o[42]&1u)!=0;                       /* TONGARA-EXTRAS: 68000 time */
    cpu_time(22,8,8,quadrant?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: asl.w, addi.b, andi.b, beq.s */
    if (quadrant) cpu_time(8,quadrant==64u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    else cpu_time(16,16);                                                           /* TONGARA-EXTRAS: 68000 time: loc_34E68: add.w, rts */
    if (quadrant==128u || quadrant==192u) cpu_time(8,quadrant==128u?10:8);          /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (quadrant==128u) cpu_time(16,16);                                            /* TONGARA-EXTRAS: 68000 time: loc_34E38: sub.w, rts */
    if (quadrant==64u || quadrant==192u) cpu_time(8,8,steep?8:10);                  /* TONGARA-EXTRAS: 68000 time: addi.b, cmpi.b, blo.s */
    if ((quadrant==64u || quadrant==192u) && steep) cpu_time(16,16,16,16);          /* TONGARA-EXTRAS: 68000 time: add.w or sub.w, move.w, move.w, btst */
    if (quadrant==64u && steep) cpu_time(facing?8:10);                              /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (quadrant==192u && steep) cpu_time(facing?10:8);                             /* TONGARA-EXTRAS: 68000 time: bne.s */
    if ((quadrant==64u || quadrant==192u) && steep && (quadrant==64u?facing:!facing)) cpu_time(20);/* TONGARA-EXTRAS: 68000 time: bset */
    if (quadrant==64u || quadrant==192u) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (!quadrant) s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)+correction));
    else if (quadrant==128u) s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)-correction));
    else if ((uint8_t)(angle+48u)>=96u) {
        s3k_put16(o+24,(uint16_t)(s3k_be16(o+24)+(quadrant==64u?-correction:correction)));s3k_put16(o+26,0);s3k_put16(o+28,0);
        if (quadrant==64u?(o[42]&1u):!(o[42]&1u)) o[42]|=32u;
    }
    return S3K_OK;
}
/* sub_34E6E: top's constrained slope angle and speed-dependent floor snapping. */
S3kResult s3k_mgz_top_ground_collision(S3kMemory *m,uint32_t object) {
    return s3k_mgz_top_ground_collision_result(m,object,NULL);
}
S3kResult s3k_mgz_top_ground_collision_result(S3kMemory *m,uint32_t object,uint16_t *temporary) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);o[30]=12;o[31]=10;*RAM(m,S3K_RAM_PRIMARY_ANGLE)=3;*RAM(m,S3K_RAM_SECONDARY_ANGLE)=3;
    cpu_time(16,16,4,12,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: sub_34E6E: move.b, move.b, moveq, move.b, move.b, jsr Sonic_CheckFloor */
    int16_t distance,other;uint8_t angle;TRY(s3k_player_floor_distance(m,object,&distance,&other,&angle));
    if (temporary) *temporary=(uint16_t)distance;
    int raw=(int8_t)angle;                                                          /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,raw>=0?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
    if (raw<0) cpu_time(8,raw>=-30?10:8);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (raw<-30) cpu_time(8,10);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
    if (raw>=0) cpu_time(8,raw<=30?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_34E9A: cmpi.b, bls.s */
    if (raw>30) cpu_time(8);                                                        /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(12,4,distance?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_34EA4: move.b, tst.w, beq.s */
    if (distance) cpu_time(distance>0?10:8);                                        /* TONGARA-EXTRAS: 68000 time: bpl.s */
    if (distance<0) cpu_time(8,distance<-14?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
    if (distance<0 && distance>=-14) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: add.w */
    if (distance<=0) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_34EB8: rts */
    int slope=(int8_t)angle;if (slope<-30) slope=-30;else if (slope>30) slope=30;o[38]=(uint8_t)slope;
    if (distance<0) {if (distance>=-14) s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+distance));}
    else if (distance) {
        uint8_t speed=o[24];if (speed&128u) speed=(uint8_t)(0u-speed);unsigned limit=(uint8_t)(speed+4u);if (limit>=14u) limit=14;
        cpu_time(12,(o[24]&128u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_34EBA: move.b, bpl.s */
        if (o[24]&128u) cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: neg.b */
        cpu_time(4,8,(uint8_t)(speed+4u)<14u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: loc_34EC2: addq.b, cmpi.b, blo.s */
        if ((uint8_t)(speed+4u)>=14u) cpu_time(8);                                  /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(4,(int8_t)(uint8_t)distance>(int)limit?10:8);                      /* TONGARA-EXTRAS: 68000 time: loc_34ECE: cmp.b, bgt.s */
        if ((int8_t)(uint8_t)distance>(int)limit) cpu_time(20,20,16,16);            /* TONGARA-EXTRAS: 68000 time: loc_34ED8: bset, bclr, move.b, rts */
        else cpu_time(16,16);                                                       /* TONGARA-EXTRAS: 68000 time: add.w, rts */
        if ((int8_t)(uint8_t)distance<=(int)limit) s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+distance));
        else {o[42]=(uint8_t)((o[42]|2u)&223u);o[0x34]=0;}
    }
    return S3K_OK;
}
/* sub_34EEC: original four per-player top riding states. */
S3kResult s3k_mgz_top_ride_player(S3kMemory *m,uint32_t object,unsigned index,uint16_t controls,S3kZ80Bus bus,void *user) {
    if (!m || index>1u || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint32_t player=index?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1;uint8_t *o=RAM(m,object),*p=RAM(m,player),*state=o+0x40+2*index;unsigned bit=3u+index;
    cpu_time(4,8,14,14);                                                            /* TONGARA-EXTRAS: 68000 time: sub_34EEC: moveq, move.b, move.w, jmp */
    if (*state==6u) cpu_time(12,16);                                                /* TONGARA-EXTRAS: 68000 time: loc_34F00: clr.w, rts */
    if (*state==6u) {state[0]=0;state[1]=0;return S3K_OK;}
    if (*state==0u || *state==2u) {
        int initial=*state==0u;S3kSolidResult result;
        cpu_time(4,12,8,4,12,4,4,12,20);                                            /* TONGARA-EXTRAS: 68000 time: loc_34F04 or loc_34F4C: moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull_1P */
        TRY(s3k_solid_object_full_1p(m,object,player,(uint16_t)(o[7]+11u),o[6],(uint16_t)(o[6]+1u),s3k_be16(o+16),bit,0,bus?bus:null_bus,user,&result));
        bit=result.d6&7u;
        int standing=(o[42]&(1u<<bit))!=0;                                          /* TONGARA-EXTRAS: 68000 time */
        if (initial) {                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,standing?10:8);                                             /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
            if (!standing) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
            else {                                                                  /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,(p[0x37]&128u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_34F2A: tst.b, bmi.s */
                if (p[0x37]&128u) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: locret_34F4A: rts */
                else {                                                              /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(12,16,12,12,s3k_be16(o+16)<s3k_be16(p+16)?8:10);       /* TONGARA-EXTRAS: 68000 time: addq.b, move.b, move.w, sub.w, bcc.s */
                    if (s3k_be16(o+16)<s3k_be16(p+16)) cpu_time(16);                /* TONGARA-EXTRAS: 68000 time: move.b */
                    cpu_time(10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_34F48: bra.s loc_34F6A */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (initial) {
            if (!(o[42]&(1u<<bit)) || (p[0x37]&128u)) return S3K_OK;
            state[0]=(uint8_t)(state[0]+2u);state[1]=s3k_be16(o+16)<s3k_be16(p+16)?1:0;
        }
        cpu_time(12,standing?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_34F6A: btst, bne.s */
        if (!standing) cpu_time(12);                                                /* TONGARA-EXTRAS: 68000 time: clr.b */
        if (!(o[42]&(1u<<bit))) state[0]=0;
        uint16_t relative=(uint16_t)(s3k_be16(p+16)-s3k_be16(o+16)+(state[1]?15u:0u));
        cpu_time(12,12,12,state[1]?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_34F72: move.w, sub.w, tst.b, beq.s */
        if (state[1]) cpu_time(8);                                                  /* TONGARA-EXTRAS: 68000 time: addi.w */
        cpu_time(8,relative>=16u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_34F84: cmpi.w, bhs.s */
        if (relative>=16u) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_34FBA: rts */
        else cpu_time(20,12,8,12,20,16,16,20,20,12,16);                             /* TONGARA-EXTRAS: 68000 time: move.w, move.b, addi.b, move.b, bset, move.b, bclr, bclr, bset, addq.b, rts */
        if (relative>=16u) return S3K_OK;
        s3k_put16(p+16,s3k_be16(o+16));p[30]=(uint8_t)(p[0x44]+24u);p[46]|=1u;p[0x37]=128;
        o[42]&=(uint8_t)~(1u<<bit);p[42]=(uint8_t)((p[42]&247u)|2u);state[0]=(uint8_t)(state[0]+2u);return S3K_OK;
    }
    if (*state!=4u) return S3K_UNMAPPED;
    int valid=(p[4]&128u) && p[5]<4u && !get(m,S3K_RAM_DEBUG_PLACEMENT);
    cpu_time(12,(p[4]&128u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_34FBC: tst.b, bpl.s */
    if (p[4]&128u) cpu_time(16,p[5]>=4u?10:12);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    if ((p[4]&128u) && p[5]<4u) cpu_time(12,get(m,S3K_RAM_DEBUG_PLACEMENT)?10:8);   /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (valid) cpu_time(4,8,(controls&0x70u)?12:10);                                /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, beq.w */
    if (!valid || (controls&0x70u)) {
        if (valid) {
            cpu_time(16,16,16,16,16,20,8,20);                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, move.b, move.b, bset, move.w, jsr Play_SFX */
            s3k_put16(p+26,0xf980);p[0x40]=1;p[30]=14;p[31]=7;p[32]=2;p[42]|=4u;
            TRY(s3k_play_sfx(m,S3K_SOUND_JUMP,bus?bus:null_bus,user));
        }
        p[46]&=254u;p[0x37]=0;p[42]|=2u;state[0]=0;
        cpu_time(20,16,20,12,10,index?12:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_3500A: bclr, move.b, bset, clr.b, cmpa.w, beq.w */
        if (index) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_35026: rts */
        return index?S3K_OK:s3k_mgz_top_release_players(m,object);
    }
    cpu_time(4,8,(controls&0xc00u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_35028: move.w, andi.w, bne.s */
    if (!(controls&0xc00u)) {                                                       /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,s3k_be16(o+24)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (s3k_be16(o+24)) cpu_time(20,12,(s3k_be16(o+24)&0x8000u)?8:10);          /* TONGARA-EXTRAS: 68000 time: bclr, tst.w, bpl.s */
        if (s3k_be16(o+24)&0x8000u) cpu_time(20);                                   /* TONGARA-EXTRAS: 68000 time: bset */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,8,12,10,index?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_35048: move.b, addi.b, move.b, cmpa.w, bne.s */
    if (index) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(12,4,4,16,p[32]==16u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_3505C: move.l, movea.l, move.w, cmpi.b, beq.s */
    if (!index && p[32]!=16u) cpu_time(20);                                         /* TONGARA-EXTRAS: 68000 time: jsr sub_35504 */
    if (!(controls&0xc00u) && s3k_be16(o+24)) {p[42]&=254u;if (s3k_be16(o+24)&0x8000u) p[42]|=1u;}
    p[30]=(uint8_t)(p[0x44]+24u);if (index) return S3K_OK;
    if (p[32]!=16u) TRY(s3k_mgz_top_player_acceleration(m,player,controls,bus,user));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_35070: jsr Player_LevelBound */
    TRY(s3k_player_level_bound(m,player,bus?bus:null_bus,user));S3kObject moving;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    for (unsigned i=0;i<74u;i++) moving.bytes[i]=p[i];
    s3k_move_sprite2(&moving);for (unsigned i=0;i<74u;i++) p[i]=moving.bytes[i];
    cpu_time(12,16,p[32]==16u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: movea.l, cmpi.b, bne.s */
    if (p[32]==16u) cpu_time(20,20,20,20,16,16);                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addi.w, bset, move.b, rts */
    else {                                                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20,(p[0x37]&64u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_350A6: bclr, beq.s */
        if (p[0x37]&64u) cpu_time(16,16);                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
        cpu_time(20,(p[0x37]&32u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_350BA: bclr, beq.s */
        if (p[0x37]&32u) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(20,20,20,12,o[0x34]?10:12);                                        /* TONGARA-EXTRAS: 68000 time: loc_350C8: move.w, move.w, move.w, tst.b, bne.w */
        if (o[0x34]) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_35026: rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (p[32]==16u) {
        s3k_put16(o+24,s3k_be16(p+24));s3k_put16(o+26,s3k_be16(p+26));s3k_put16(p+26,(uint16_t)(s3k_be16(p+26)+56u));o[42]|=2u;o[0x34]=0;return S3K_OK;
    }
    if (p[0x37]&64u) {s3k_put16(o+28,0);s3k_put16(o+24,0);}p[0x37]&=191u;
    if (p[0x37]&32u) s3k_put16(o+26,0);
    p[0x37]&=223u;
    s3k_put16(p+24,s3k_be16(o+24));s3k_put16(p+26,s3k_be16(o+26));s3k_put16(o+70,s3k_be16(p+70));
    if (o[0x34]) return S3K_OK;
    uint16_t relative=(uint16_t)(s3k_be16(p+16)-s3k_be16(o+16)),vx=s3k_be16(o+24);
    cpu_time(12,12,relative?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, beq.w */
    if (!relative) {
        cpu_time(4,12,vx?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_35170: moveq, tst.w, beq.s */
        if (vx) {                                                                   /* TONGARA-EXTRAS: 68000 time */
            cpu_time((vx&0x8000u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: bmi.s */
            if (!(vx&0x8000u)) cpu_time(4);                                         /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: loc_3517C: add.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,12,(s3k_be16(o+26)&0x8000u)?8:10);                              /* TONGARA-EXTRAS: 68000 time: loc_35180: add.w, tst.w, bpl.s */
        if (s3k_be16(o+26)&0x8000u) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: clr.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_3518E: rts */
        int step=1;if (vx) {if (!(vx&0x8000u)) step=-1;s3k_put16(o+24,(uint16_t)(vx+step));}
        s3k_put16(o+0x24,(uint16_t)(s3k_be16(o+0x24)+step));if (s3k_be16(o+26)&0x8000u) s3k_put16(o+26,0);return S3K_OK;
    }
    int left=s3k_be16(p+16)<s3k_be16(o+16);
    cpu_time(left?12:10);                                                           /* TONGARA-EXTRAS: 68000 time: bcc.w */
    cpu_time(16,(left?((int16_t)vx>-0x200):((int16_t)vx<0x200))?8:10);              /* TONGARA-EXTRAS: 68000 time: cmpi.w, ble.s or bge.s */
    if (left?((int16_t)vx>-0x200):((int16_t)vx<0x200)) cpu_time(16,16,16,16);       /* TONGARA-EXTRAS: 68000 time: add.w, add.w, add.w, add.w */
    if (left?((int16_t)vx>-0x200):((int16_t)vx<0x200)) {vx=(uint16_t)(vx+4u*relative);s3k_put16(o+24,vx);}
    s3k_put16(o+0x24,(uint16_t)(s3k_be16(o+0x24)+relative));
    cpu_time(16,12,(left?(vx&0x8000u):!(vx&0x8000u))?8:10);                         /* TONGARA-EXTRAS: 68000 time: loc_3510A: add.w, move.w, bpl.s or bmi.s */
    if (left?(vx&0x8000u):!(vx&0x8000u)) {
        uint16_t falling=left?vx:(uint16_t)(0u-vx);falling=(uint16_t)((falling>>4)|((falling&0x8000u)?0xf000u:0));
        uint16_t vy=(uint16_t)(s3k_be16(o+26)-8u);s3k_put16(o+26,vy);
        if (!left) cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(14,20,16,(int16_t)vy>-0x100?8:10);                                 /* TONGARA-EXTRAS: 68000 time: asr.w, subi.w, cmpi.w, ble.s */
        if ((int16_t)vy>-0x100) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: add.w */
        if ((int16_t)vy>-0x100) s3k_put16(o+26,(uint16_t)(vy+falling));
    }
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_35128: bset, rts */
    o[42]|=2u;return S3K_OK;
}
/* sub_35202: riding player and top position handoff, including mud release. */
S3kResult s3k_mgz_top_pin_player(S3kMemory *m,uint32_t object,uint32_t player,uint32_t state) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u ||
        (player&0xffffffu)<0xff0000u || (player&65535u)>65536u-74u || (state&0xffffffu)<0xff0000u) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object),*p=RAM(m,player);
    cpu_time(16,(p[42]&8u)?10:8,12,*RAM(m,state)<4u?10:8);                          /* TONGARA-EXTRAS: 68000 time: sub_35202: btst, bne.s, cmpi.b, blo.s */
    if (*RAM(m,state)<4u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,state)<4u) return S3K_OK;
    if (!(p[42]&8u)) {
        cpu_time(12,8,4,12,4,12,20,16,16);                                          /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, moveq, move.b, sub.w, move.w, move.w, move.b, rts */
        s3k_put16(p+20,(uint16_t)(s3k_be16(o+20)-12u-p[0x44]));s3k_put16(p+16,s3k_be16(o+16));o[45]=0;
    } else {
        uint32_t platform=(uint32_t)s3k_signed16(s3k_be16(p+66));uint8_t bytes[4];
        for (unsigned i=0;i<4u;i++) TRY(s3k_read8(m,platform+i,bytes+i));
        cpu_time(12,20,s3k_be32(bytes)==0x32aaeu?8:10);                             /* TONGARA-EXTRAS: 68000 time: movea.w, cmpi.l, bne.s */
        if (s3k_be32(bytes)==0x32aaeu) cpu_time(18);                                /* TONGARA-EXTRAS: 68000 time: bsr.w sub_3519A */
        if (s3k_be32(bytes)==0x32aaeu) TRY(s3k_mgz_top_release_players(m,object));
        cpu_time(20,12,4,12,4,8,12,16,16);                                          /* TONGARA-EXTRAS: 68000 time: loc_35248: move.w, move.w, moveq, move.b, add.w, addi.w, move.w, move.b, rts */
        s3k_put16(p+16,s3k_be16(o+16));s3k_put16(o+20,(uint16_t)(s3k_be16(p+20)+p[0x44]+13u));o[45]=1;
    }
    return S3K_OK;
}
/* sub_3519A: release both player states before the top flies away. */
S3kResult s3k_mgz_top_release_players(S3kMemory *m,uint32_t object) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);s3k_put32(o,S3K_MGZ_TOP_RELEASED);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_3519A: move.l */
    for (unsigned i=0;i<2u;i++) cpu_time(8,16,o[0x40+2*i]==4u?8:10);                /* TONGARA-EXTRAS: 68000 time: lea, cmpi.b, bne.s */
    for (unsigned i=0;i<2u;i++) if (o[0x40+2*i]==4u) cpu_time(20,16,20);            /* TONGARA-EXTRAS: 68000 time: bclr, move.b, bset */
    for (unsigned i=0;i<2u;i++) cpu_time(12,o[0x40+2*i]?8:10);                      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    for (unsigned i=0;i<2u;i++) if (o[0x40+2*i]) cpu_time(20);                      /* TONGARA-EXTRAS: 68000 time: bclr */
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, rts */
    for (unsigned i=0;i<2u;i++) {
        uint8_t *p=RAM(m,i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);uint8_t state=o[0x40+2*i];
        if (state==4u) {p[46]&=254u;p[0x37]=0;p[42]|=2u;}
        if (state) p[42]&=247u;
    }
    o[0x40]=6;o[0x42]=6;return S3K_OK;
}
/* loc_34D92: detached top's gravity, animation phase and offscreen retirement. */
S3kResult s3k_mgz_top_released(S3kMemory *m,uint32_t object) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);S3kObject moving;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_34D92: jsr MoveSprite */
    for (unsigned i=0;i<74u;i++) moving.bytes[i]=o[i];
    s3k_move_sprite(&moving);
    for (unsigned i=0;i<74u;i++) o[i]=moving.bytes[i];
    uint16_t phase=(uint16_t)(s3k_be16(o+0x24)+4u);s3k_put16(o+0x24,phase);o[34]=(uint8_t)((phase>>3)&1u);
    cpu_time(16,12,12,8,12,12,(o[4]&128u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: addq.w, move.w, asr.w, andi.w, move.b, tst.b, bmi.s */
    if (!(o[4]&128u)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_34DB6: jmp Sprite_OnScreen_Test */
    if (!(o[4]&128u)) s3k_put16(o+16,0x7f00);
    return s3k_sprite_onscreen_test(m,object);
}
/* sub_3555C/sub_355E4: fixed ride speeds and unguarded original skid dust. */
S3kResult s3k_mgz_top_player_direction(S3kMemory *m,uint32_t player,int right,S3kZ80Bus bus,void *user) {
    if (!m || (player&0xffffffu)<0xff0000u || (player&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *p=RAM(m,player);uint16_t speed=s3k_be16(p+28);
    if (!right) cpu_time(12,speed?8:10);                                            /* TONGARA-EXTRAS: 68000 time: sub_3555C: move.w, beq.s */
    if (!right && speed) cpu_time((speed&0x8000u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: bpl.s */
    if (right) cpu_time(12,(speed&0x8000u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: sub_355E4: move.w, bmi.s */
    if (right?((int16_t)speed>=0):((int16_t)speed<=0)) {
        int was_facing=(p[42]&1u)!=0;if (right) p[42]&=254u;else p[42]|=1u;
        cpu_time(20,was_facing==right?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_35564: bset or bclr, bne.s or beq.s */
        if (was_facing==right) cpu_time(20,16);                                     /* TONGARA-EXTRAS: 68000 time: bclr, move.b */
        if (was_facing==right) {p[42]&=223u;p[33]=1;}
        uint16_t candidate=(uint16_t)(speed+(right?12u:(uint16_t)-12)),limit=right?0x600:0xfa00;
        int passed=right?((int16_t)candidate<(int16_t)limit):((int16_t)candidate>(int16_t)limit); /* TONGARA-EXTRAS: 68000 time */
        int held=right?((int16_t)speed>=(int16_t)limit):((int16_t)speed<=(int16_t)limit); /* TONGARA-EXTRAS: 68000 time */
        if (right) cpu_time(4,4,passed?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_355FE: add.w, cmp.w, blt.s */
        else cpu_time(4,4,4,4,passed?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_35578: sub.w, move.w, neg.w, cmp.w, bgt.s */
        if (!passed) cpu_time(4,4,held?10:8);                                       /* TONGARA-EXTRAS: 68000 time: add.w or sub.w, cmp.w, ble.s or bge.s */
        if (!passed && !held) cpu_time(4);                                          /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_3558A: move.w, move.b, rts */
        if (right?((int16_t)candidate>=(int16_t)limit):((int16_t)candidate<=(int16_t)limit)) {
            candidate=speed;if (right?((int16_t)speed<(int16_t)limit):((int16_t)speed>(int16_t)limit)) candidate=limit;
        }
        s3k_put16(p+28,candidate);p[32]=0;return S3K_OK;
    }
    uint16_t result=right?((uint32_t)speed+0x80u>65535u?0x80u:(uint16_t)(speed+0x80u)):(speed<0x80u?0xff80u:(uint16_t)(speed-0x80u));
    int carry=right?(uint32_t)speed+0x80u>65535u:speed<0x80u;                       /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,carry?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_35596: sub.w or add.w, bcc.s */
    if (carry) cpu_time(8);                                                         /* TONGARA-EXTRAS: 68000 time: move.w */
    s3k_put16(p+28,result);unsigned quadrant=(uint8_t)(p[38]+32u)&192u;
    uint16_t comparison=(uint16_t)((result&0xff00u)|quadrant);
    int skid=!quadrant && (right?((int16_t)comparison<=-0x400):((int16_t)comparison>=0x400)); /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,8,8,quadrant?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_3559E: move.w, move.b, addi.b, andi.b, bne.s */
    if (!quadrant) cpu_time(8,skid?8:10);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s or bgt.s */
    if (skid) cpu_time(16,20,8,20);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, bclr or bset, move.w, jsr Play_SFX */
    else cpu_time(16);                                                              /* TONGARA-EXTRAS: 68000 time: locret_355E2: rts */
    if (quadrant || (right?((int16_t)comparison>-0x400):((int16_t)comparison<0x400))) return S3K_OK;
    p[32]=13;if (right) p[42]|=1u;else p[42]&=254u;
    TRY(s3k_play_sfx(m,0x36,bus?bus:null_bus,user));
    cpu_time(4,12,12,16,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: movea.l, suba.w, adda.w, move.b, move.b, rts */
    uint32_t dust=0xffff0000u|(uint16_t)((uint16_t)player-(uint16_t)S3K_RAM_PLAYER_1+0xcc54u);
    *RAM(m,dust+5u)=6;*RAM(m,dust+34u)=21;return S3K_OK;
}
/* sub_35504: ride controls, neutral friction and flat velocity conversion. */
S3kResult s3k_mgz_top_player_acceleration(S3kMemory *m,uint32_t player,uint16_t controls,S3kZ80Bus bus,void *user) {
    if (!m || (player&0xffffffu)<0xff0000u || (player&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    cpu_time(8,8,8,10,(controls&0x400u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: sub_35504: move.w, move.w, move.w, btst, beq.s */
    if (controls&0x400u) cpu_time(18);                                              /* TONGARA-EXTRAS: 68000 time: bsr.w sub_3555C */
    if (controls&0x400u) TRY(s3k_mgz_top_player_direction(m,player,0,bus,user));
    cpu_time(10,(controls&0x800u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_3551A: btst, beq.s */
    if (controls&0x800u) cpu_time(18);                                              /* TONGARA-EXTRAS: 68000 time: bsr.w sub_355E4 */
    if (controls&0x800u) TRY(s3k_mgz_top_player_direction(m,player,1,bus,user));
    uint8_t *p=RAM(m,player);uint16_t speed=s3k_be16(p+28);
    cpu_time(4,8,(controls&0xc00u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_35524: move.w, andi.w, bne.s */
    if (!(controls&0xc00u)) {                                                       /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,speed?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if (speed) {                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time((speed&0x8000u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: bmi.s */
            cpu_time(4,((speed&0x8000u)?(uint32_t)speed+12u>65535u:speed<12u)?8:10); /* TONGARA-EXTRAS: 68000 time: sub.w or add.w, bcc.s */
            if ((speed&0x8000u)?(uint32_t)speed+12u>65535u:speed<12u) cpu_time(8);  /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_3553C: move.w */
            if (!(speed&0x8000u)) cpu_time(10);                                     /* TONGARA-EXTRAS: 68000 time: bra.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(20,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_3554E: move.w, move.w, rts */
    if (!(controls&0xc00u) && speed) {
        if (speed&0x8000u) speed=(uint32_t)speed+12u>65535u?0:(uint16_t)(speed+12u);
        else speed=speed<12u?0:(uint16_t)(speed-12u);
        s3k_put16(p+28,speed);
    }
    s3k_put16(p+24,speed);s3k_put16(p+26,0);return S3K_OK;
}
static void top_land(uint8_t *o,int16_t distance,uint8_t angle) {
    s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+distance));o[38]=angle;o[42]&=253u;o[45]=0;
}
/* sub_3526A: the top's four-quadrant airborne collision and slope landing. */
S3kResult s3k_mgz_top_air_collision(S3kMemory *m,uint32_t object) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);uint32_t map=o[70]==12u?S3K_RAM_PRIMARY_COLLISION_ADDRESS:S3K_RAM_SECONDARY_COLLISION_ADDRESS;
    s3k_put32(RAM(m,S3K_RAM_COLLISION_ADDRESS),s3k_be32(RAM(m,map)));uint16_t direction;
    cpu_time(28,16,o[70]==12u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: sub_3526A: move.l, cmpi.b, beq.s */
    if (o[70]!=12u) cpu_time(28);                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(12,12,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_3527E: move.b, move.w, move.w, jsr GetArcTan */
    TRY(s3k_arctan(&m->rom,s3k_be16(o+24),s3k_be16(o+26),&direction));unsigned quadrant=(uint8_t)(direction-32u)&192u;
    cpu_time(8,8,8,quadrant==64u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: subi.b, andi.b, cmpi.b, beq.w */
    if (quadrant!=64u) cpu_time(8,quadrant==128u?10:12);                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
    if (quadrant!=64u && quadrant!=128u) cpu_time(8,quadrant==192u?10:12);          /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    int16_t distance,other;uint8_t angle;unsigned solid=o[71];o[30]=12;o[31]=24;
    unsigned sides=quadrant==64u?1u:(quadrant==192u?2u:3u);
    for (unsigned side=0;side<2u;side++) {
        if (!(sides&(1u<<side))) continue;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_FD32 or jsr sub_FA1A */
        TRY(s3k_player_air_pair_distance(m,object,side?192:64,solid,&distance,&other,&angle));
        cpu_time(4,distance<0?8:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if (distance<0) {                                                           /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: sub.w or add.w */
            if (quadrant==64u || quadrant==192u) cpu_time(8,8,(uint8_t)(angle+0x30u)>=0x60u?8:10); /* TONGARA-EXTRAS: 68000 time: addi.b, cmpi.b, blo.s */
            if ((quadrant==64u || quadrant==192u) && (uint8_t)(angle+0x30u)>=0x60u) cpu_time(16,20); /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
            if (quadrant!=64u && quadrant!=192u) cpu_time(16);                      /* TONGARA-EXTRAS: 68000 time: move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (distance<0) {
            s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)+(side?distance:-distance)));
            if ((quadrant!=64u && quadrant!=192u) || (uint8_t)(angle+0x30u)>=0x60u) {
                s3k_put16(o+24,0);if (quadrant==64u || quadrant==192u) s3k_put16(o+28,s3k_be16(o+26));
            }
        }
    }
    o[30]=31;o[31]=10;
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    if (quadrant) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_FB5A */
        TRY(s3k_player_air_pair_distance(m,object,128,solid,&distance,&other,&angle));
        cpu_time(4,distance<0?8:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        int ceiling=distance<0 && quadrant==128u && ((uint8_t)(angle+32u)&64u);     /* TONGARA-EXTRAS: 68000 time */
        if (distance<0) {                                                           /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: sub.w */
            if (quadrant!=128u) cpu_time(12,(int16_t)s3k_be16(o+26)<0?8:10);        /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
            if (quadrant!=128u && (int16_t)s3k_be16(o+26)<0) cpu_time(16);          /* TONGARA-EXTRAS: 68000 time: move.w */
            if (quadrant==128u) cpu_time(4,8,8,ceiling?10:8);                       /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, andi.b, bne.s */
            if (quadrant==128u && !ceiling) cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (ceiling) cpu_time(12,20,16,20,4,(angle&128u)?8:10);                     /* TONGARA-EXTRAS: 68000 time: loc_3545A: move.b, bclr, move.b, move.w, tst.b, bpl.s */
        if (ceiling && (angle&128u)) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
        if (distance<0 || quadrant==128u) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: rts */
        if (distance>=0 && quadrant!=128u) cpu_time(12,(int16_t)s3k_be16(o+26)<0?10:8);/* TONGARA-EXTRAS: 68000 time: loc_353C6: tst.w, bmi.s */
        if (distance>=0 && quadrant!=128u && (int16_t)s3k_be16(o+26)<0) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: locret_353F6: rts */
        if (distance<0) {
            s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)-distance));
            if (quadrant!=128u) {if ((int16_t)s3k_be16(o+26)<0) s3k_put16(o+26,0);}
            else if (!((uint8_t)(angle+32u)&64u)) s3k_put16(o+26,0);
            else {o[38]=angle;o[42]&=253u;o[45]=0;uint16_t speed=s3k_be16(o+26);s3k_put16(o+28,(angle&128u)?(uint16_t)(0u-speed):speed);}
            return S3K_OK;
        }
        if (quadrant==128u || (int16_t)s3k_be16(o+26)<0) return S3K_OK;
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Sonic_CheckFloor */
    TRY(s3k_player_floor_distance(m,object,&distance,&other,&angle));
    cpu_time(4,distance>=0?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (distance>=0) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if (distance>=0) return S3K_OK;
    if (quadrant) cpu_time(16,12,20,16,16,20,16);                                   /* TONGARA-EXTRAS: 68000 time: add.w, move.b, bclr, move.b, move.w, move.w, rts */
    if (quadrant) {top_land(o,distance,angle);s3k_put16(o+26,0);s3k_put16(o+28,s3k_be16(o+24));return S3K_OK;}
    int8_t threshold=(int8_t)(uint8_t)(0u-(uint8_t)(o[26]+8u));
    cpu_time(12,4,4,4,(int8_t)(uint8_t)distance>=threshold?10:8);                   /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, neg.b, cmp.b, bge.s */
    if ((int8_t)(uint8_t)distance<threshold) cpu_time(4,(int8_t)(uint8_t)other<threshold?10:8);/* TONGARA-EXTRAS: 68000 time: cmp.b, blt.s */
    if ((int8_t)(uint8_t)distance<threshold && (int8_t)(uint8_t)other<threshold) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: locret_3536C: rts */
    if ((int8_t)(uint8_t)distance<threshold && (int8_t)(uint8_t)other<threshold) return S3K_OK;
    cpu_time(16,12,20,16,4,8,8,((uint8_t)(angle+32u)&64u)?10:8);                    /* TONGARA-EXTRAS: 68000 time: loc_3530A: add.w, move.b, bclr, move.b, move.b, addi.b, andi.b, bne.s */
    if (!((uint8_t)(angle+32u)&64u)) {                                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,8,8,((uint8_t)(angle+16u)&32u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, andi.b, beq.s */
        if ((uint8_t)(angle+16u)&32u) cpu_time(16,10);                              /* TONGARA-EXTRAS: 68000 time: asr, bra.s */
        else cpu_time(16,20,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_3533C: move.w, move.w, rts */
    } else cpu_time(16,16,(int16_t)s3k_be16(o+26)>0xfc0?8:10);                         /* TONGARA-EXTRAS: 68000 time: loc_3534A: move.w, cmpi.w, ble.s */
    if (((uint8_t)(angle+32u)&64u) && (int16_t)s3k_be16(o+26)>0xfc0) cpu_time(16);  /* TONGARA-EXTRAS: 68000 time: move.w */
    if (((uint8_t)(angle+32u)&64u) || ((uint8_t)(angle+16u)&32u)) cpu_time(20,4,(angle&128u)?8:10);/* TONGARA-EXTRAS: 68000 time: loc_3535E: move.w, tst.b, bpl.s */
    if ((((uint8_t)(angle+32u)&64u) || ((uint8_t)(angle+16u)&32u)) && (angle&128u)) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: neg.w */
    if (((uint8_t)(angle+32u)&64u) || ((uint8_t)(angle+16u)&32u)) cpu_time(16);     /* TONGARA-EXTRAS: 68000 time: locret_3536C: rts */
    top_land(o,distance,angle);
    if (!((uint8_t)(angle+32u)&64u)) {
        if (!((uint8_t)(angle+16u)&32u)) {s3k_put16(o+26,0);s3k_put16(o+28,s3k_be16(o+24));return S3K_OK;}
        uint16_t speed=s3k_be16(o+26);s3k_put16(o+26,(uint16_t)((speed>>1)|(speed&0x8000u)));
    } else {s3k_put16(o+24,0);if ((int16_t)s3k_be16(o+26)>0xfc0) s3k_put16(o+26,0xfc0);}
    uint16_t speed=s3k_be16(o+26);s3k_put16(o+28,(angle&128u)?(uint16_t)(0u-speed):speed);return S3K_OK;
}
static S3kResult pulley_player(S3kMemory *m,uint32_t object,unsigned index,S3kZ80Bus bus,void *user) {
    uint8_t *o=RAM(m,object);uint32_t player=index?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1;uint8_t *p=RAM(m,player),*state=o+0x38+index;
    int facing=(o[42]&1u)!=0;uint16_t controls=get(m,index?0xfffff606u:0xfffff604u);
    cpu_time(8,*state?12:10);                                                       /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
    if (!*state) {                                                                  /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,state[2]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (state[2]) cpu_time(16,state[2]!=1u?10:12);                              /* TONGARA-EXTRAS: 68000 time: subq.b, bne.w */
        if (state[2]>1u) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (*state) {
        cpu_time(12,(p[4]&128u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if (p[4]&128u) cpu_time(16,p[5]>=4u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if (!(p[4]&128u) || p[5]>=4u) cpu_time(16,12,16,16);                        /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, move.b, rts */
        if (!(p[4]&128u) || p[5]>=4u) {p[46]=0;*state=0;state[2]=60;return S3K_OK;}
        cpu_time(8,(controls&0x70u)?12:10);                                         /* TONGARA-EXTRAS: 68000 time: andi.b, beq.w */
        if (controls&0x70u) {                                                       /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,12,16,16,16,facing?8:10);                                   /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, move.b, move.w, btst, beq.s */
            if (facing) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(16,20,16,16,16,20,16);                                         /* TONGARA-EXTRAS: 68000 time: move.w, bset, move.b, move.b, move.b, bset, rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (controls&0x70u) {
            p[46]=0;*state=0;state[2]=60;s3k_put16(p+24,facing?0x400:0xfc00);s3k_put16(p+26,0xfa00);
            p[42]|=6u;p[30]=14;p[31]=7;p[32]=2;return S3K_OK;
        }
    } else if (state[2]) {state[2]=(uint8_t)(state[2]-1u);if (state[2]) return S3K_OK;}
    uint16_t length=s3k_be16(o+0x3c),half=(uint16_t)(length>>1);
    uint16_t x=(uint16_t)(s3k_be16(o+16)+(facing?38u:(uint16_t)-38)+(facing?half:(uint16_t)(0u-half)));
    uint16_t y=(uint16_t)(s3k_be16(o+20)+46u+length);
    cpu_time(12,12,8,8,12,4,8,16,facing?8:10);                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, subi.w, addi.w, move.w, add.w, lsr.w, btst, beq.s */
    if (facing) cpu_time(8,4);                                                      /* TONGARA-EXTRAS: 68000 time: addi.w, neg.w */
    if (*state) cpu_time(4,12,12,16);                                               /* TONGARA-EXTRAS: 68000 time: sub.w, move.w, move.w, rts */
    if (*state) {s3k_put16(p+16,x);s3k_put16(p+20,y);return S3K_OK;}
    uint16_t dx=(uint16_t)(s3k_be16(p+16)-x+12u),dy=(uint16_t)(s3k_be16(p+20)-y+12u); /* TONGARA-EXTRAS: 68000 time */
    int near=dx<24u && dy<24u;                                                      /* TONGARA-EXTRAS: 68000 time */
    int ready=near && !p[46] && p[5]<4u && !get(m,S3K_RAM_DEBUG_PLACEMENT);         /* TONGARA-EXTRAS: 68000 time */
    uint16_t pushing=facing?(uint16_t)(0u-s3k_be16(p+24)):s3k_be16(p+24);           /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,12,4,8,8,dx>=24u?10:12);                                             /* TONGARA-EXTRAS: 68000 time: sub.w, move.w, sub.w, addi.w, cmpi.w, bhs.w */
    if (dx<24u) cpu_time(12,4,8,8,dy>=24u?10:12);                                   /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
    if (near) {                                                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,p[46]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!p[46]) cpu_time(16,p[5]>=4u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if (!p[46] && p[5]<4u) cpu_time(12,get(m,S3K_RAM_DEBUG_PLACEMENT)?10:8);    /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (ready) {                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,16,facing?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
        if (facing) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(4,(pushing&0x8000u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (!ready || !(pushing&0x8000u)) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if ((uint16_t)(s3k_be16(p+16)-x+12u)>=24u || (uint16_t)(s3k_be16(p+20)-y+12u)>=24u || p[46] || p[5]>=4u || get(m,S3K_RAM_DEBUG_PLACEMENT)) return S3K_OK;
    uint16_t velocity=s3k_be16(p+24);if (facing) velocity=(uint16_t)(0u-velocity);if (!(velocity&0x8000u)) return S3K_OK;
    cpu_time(16,16,16,12,12,16,16,20,16,facing?8:10);                               /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, clr.w, move.w, move.w, move.b, move.b, bclr, btst, beq.s */
    if (facing) cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(16,12,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.b, moveq, jsr Play_SFX */
    s3k_put16(p+24,0);s3k_put16(p+26,0);s3k_put16(p+28,0);s3k_put16(p+16,x);s3k_put16(p+20,y);p[32]=11;p[46]=1;
    p[42]=(uint8_t)((p[42]&~1u)|(facing?1u:0u));s3k_put16(o+0x34,16);*state=1;
    S3kResult result=s3k_play_sfx(m,0x64,bus?bus:null_bus,user);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return result;
}
/* Obj_MGZPulley: return/hold/pull timing and the eight-piece rope object. */
S3kResult s3k_mgz_pulley(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user) {
    return s3k_mgz_pulley_fraction(m,code,object,bus,user,NULL,NULL);
}
S3kResult s3k_mgz_pulley_fraction(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,uint16_t *fraction,int *known) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    if (code==S3K_MGZ_PULLEY_ROPE) {
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jmp Sprite_OnScreen_Test2 */
        S3kResult result=s3k_sprite_onscreen_test2(m,object,s3k_be16(o+0x12));
        if (result==S3K_OK && !s3k_be32(o)) {if (fraction) *fraction=0;if (known) *known=1;}
        return result;
    }
    if (code==S3K_MGZ_PULLEY) {
        s3k_put32(o+12,0x2340c0);s3k_put16(o+10,0x235f);o[4]|=0x44;o[7]=32;o[6]=32;s3k_put16(o+8,0x280);s3k_put16(o+0x16,1);
        s3k_put16(o+0x18,s3k_be16(o+16));s3k_put16(o+0x1a,s3k_be16(o+20));s3k_put16(o+0x1c,0);
        uint16_t length=(uint16_t)(o[0x2c]<<3);s3k_put16(o+0x40,length);s3k_put16(o+0x3c,length);
        cpu_time(24,16,20,16,16,16,20,16,8,16,16,12,4,12,12,12,12,20);              /* TONGARA-EXTRAS: 68000 time: move.l to move.w, jsr AllocateObjectAfterCurrent */
        uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,object,&child,&counter,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if (found) {                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(20,28,20,20,16,16,16,20,20,20,20,16,(o[42]&1u)?8:10);          /* TONGARA-EXTRAS: 68000 time: move.l to btst, beq.s */
            if (o[42]&1u) cpu_time(20);                                             /* TONGARA-EXTRAS: 68000 time: addi.w */
            cpu_time(20,20,16,8,4,12,12,8,8,8,8);                                   /* TONGARA-EXTRAS: 68000 time: addi.w, bset, move.w, lea, moveq, move.w, move.w, subi.w, subi.w, subi.w, addi.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        for (unsigned i=0;found && i<8u;i++) cpu_time(8,8,12,8,8,i<7u?10:14);       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, subi.w, addi.w, dbf */
        if (found) cpu_time(16,12);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        if (found) {
            uint8_t *c=RAM(m,child);s3k_put32(c,S3K_MGZ_PULLEY_ROPE);s3k_put32(c+12,s3k_be32(o+12));s3k_put16(c+10,s3k_be16(o+10));c[4]=(uint8_t)(o[4]|64u);
            c[7]=96;c[6]=192;s3k_put16(c+8,0x300);s3k_put16(c+0x12,s3k_be16(o+16));
            s3k_put16(c+16,(uint16_t)(s3k_be16(o+16)+((o[42]&1u)?120u:(uint16_t)-120)));s3k_put16(c+20,(uint16_t)(s3k_be16(o+20)+208u));s3k_put16(c+0x16,8);
            uint16_t x=(uint16_t)(s3k_be16(o+16)-36u),y=(uint16_t)(s3k_be16(o+20)+40u);
            for (unsigned i=0;i<8u;i++) {s3k_put16(c+0x18+6*i,x);s3k_put16(c+0x1a+6*i,y);s3k_put16(c+0x1c+6*i,5);x=(uint16_t)(x-24u);y=(uint16_t)(y+48u);}
            s3k_put16(c+0x46,6);s3k_put16(o+0x3e,(uint16_t)child);
        }
        s3k_put32(o,S3K_MGZ_PULLEY_UPDATE);
    } else if (code!=S3K_MGZ_PULLEY_UPDATE) return S3K_UNMAPPED;
    uint16_t length=s3k_be16(o+0x3c),target=s3k_be16(o+0x40);int direction=0,moving=0;
    uint16_t held_timer=s3k_be16(o+0x34);                                           /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,12,o[0x38]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, tst.b, bne.s */
    if (!o[0x38]) {                                                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,length==target?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, beq.s */
        if (length!=target) cpu_time(length>target?10:8);                           /* TONGARA-EXTRAS: 68000 time: bcc.s */
        if (length<target) cpu_time(16,8,10);                                       /* TONGARA-EXTRAS: 68000 time: addq.w, move.b, bra.s */
        if (length>target) cpu_time(8,16,10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, subq.w, bra.s */
    } else {                                                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,held_timer?10:8);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!held_timer) {                                                          /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,length?8:10);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
            if (length) cpu_time(8,16,length>=4u?10:8);                             /* TONGARA-EXTRAS: 68000 time: move.b, subq.w, bcc.s */
            if (length && length<4u) cpu_time(16,10);                               /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
        } else cpu_time(16,16,held_timer-1u<12u?10:8);                                /* TONGARA-EXTRAS: 68000 time: subq.w, cmpi.w, blo.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    int pulling=o[0x38] && held_timer && held_timer-1u>=12u,full=length==(uint16_t)(target+8u); /* TONGARA-EXTRAS: 68000 time */
    if (pulling) cpu_time(12,4,12,full?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, cmp.w, beq.s */
    if (pulling && !full) cpu_time(16,8);                                           /* TONGARA-EXTRAS: 68000 time: addq.w, move.b */
    if (!o[0x38]) {
        if (length!=target) {if (length<target) {length=(uint16_t)(length+2u);direction=-1;}else {length=(uint16_t)(length-2u);direction=1;}moving=1;}
    } else {
        uint16_t timer=s3k_be16(o+0x34);
        if (!timer) {if (length) {length=length<4u?0:(uint16_t)(length-4u);direction=1;moving=1;}}
        else {timer=(uint16_t)(timer-1u);s3k_put16(o+0x34,timer);if (timer>=12u && length!=(uint16_t)(target+8u)) {length=(uint16_t)(length+2u);direction=-1;moving=1;}}
    }
    s3k_put16(o+0x3c,length);
    if (moving) {
        cpu_time(16,((uint8_t)(o[36]-1u)&128u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
        if ((uint8_t)(o[36]-1u)&128u) cpu_time(16,16,20);                           /* TONGARA-EXTRAS: 68000 time: move.b, add.b, andi.b */
        cpu_time(12,o[34]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!o[34]) cpu_time(4,direction?8:10);                                     /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (!o[34] && direction) cpu_time(16,10);                                   /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
        if (o[34]) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: move.b */
        o[36]=(uint8_t)(o[36]-1u);if (o[36]&128u) {o[36]=1;o[0x1d]=(uint8_t)((o[0x1d]+direction)&3u);}
        if (!o[34] && direction) o[34]=4;else o[34]=0;
    } else o[34]=0;
    if (!moving) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_34B22 */
    uint32_t child=(uint32_t)s3k_signed16(s3k_be16(o+0x3e));if ((child&0xffffffu)<0xff0000u || (child&65535u)>65536u-74u) return S3K_UNMAPPED;
    uint16_t value=(uint16_t)(length+24u),count=(uint16_t)(value/48u),remainder=(uint16_t)(value%48u),links;
    cpu_time(16,(o[42]&1u)?10:8,12,4,12,8);                                         /* TONGARA-EXTRAS: 68000 time: btst, bne.s, movea.w, moveq, move.w, addi.w */
    cpu_divu(value,0x30,4);                                                         /* TONGARA-EXTRAS: 68000 time: divu.w */
    cpu_time(12,4,8,12,12,8,8,4,8,count==8u?8:10);                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, lea, move.w, move.w, addi.w or subi.w, subi.w, swap, cmpi.w, bne.s */
    if (count==8u) cpu_time(8,4,10);                                                /* TONGARA-EXTRAS: 68000 time: move.w, moveq, bra.s */
    else cpu_time(16);                                                              /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(4,8,4);                                                                /* TONGARA-EXTRAS: 68000 time: add.w, lsr.w, sub.w or add.w */
    if (count==8u) {links=8;remainder=48;if (fraction) *fraction=0;if (known) *known=1;}else links=(uint16_t)(count+1u);
    put(m,child+0x16,links);uint16_t x=(uint16_t)(s3k_be16(o+16)+((o[42]&1u)?12u:(uint16_t)-12));uint16_t y=(uint16_t)(s3k_be16(o+20)-8u+remainder);
    x=(uint16_t)(x+((o[42]&1u)?(remainder>>1):(uint16_t)(0u-(remainder>>1))));
    for (unsigned i=0;i<links;i++) cpu_time(8,8,12,8,8,i+1u<links?10:14);           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, subi.w or addi.w, addi.w, dbf */
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_349A2 */
    cpu_time(8,8,12,18);                                                            /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, bsr.s sub_349BA */
    for (unsigned i=0;i<links;i++) {uint32_t at=child+0x18u+6u*i;put(m,at,x);put(m,at+2u,y);put(m,at+4u,5);x=(uint16_t)(x+((o[42]&1u)?24u:(uint16_t)-24));y=(uint16_t)(y+48u);}
    put(m,child+0x16u+6u*links,6);
    TRY(pulley_player(m,object,0,bus,user));
    cpu_time(8,8,12);                                                               /* TONGARA-EXTRAS: 68000 time: addq.w, lea, move.w */
    TRY(pulley_player(m,object,1,bus,user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    S3kResult result=s3k_sprite_onscreen_test(m,object);
    if (result==S3K_OK && !s3k_be32(o)) {if (fraction) *fraction=0;if (known) *known=1;}
    return result;
}
/* Obj_MGZMovingSpikePlatform / loc_34728 */
S3kResult s3k_mgz_moving_spike_platform(S3kMemory *m,uint32_t object,int initialize,S3kZ80Bus bus,void *user) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    if (initialize) {
        s3k_put32(o+12,0x233b98);s3k_put16(o+10,0x4001);o[4]|=4;s3k_put16(o+8,0x200);o[7]=24;o[6]=48;
        cpu_time(24,16,20,16,16,16,20,20,16,(o[42]&1u)?8:10);                       /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ori.b, move.w, move.b, move.b, move.w, move.w, btst, beq.s */
        if (o[42]&1u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_34722: move.l */
        s3k_put16(o+0x30,s3k_be16(o+16));s3k_put16(o+0x32,s3k_be16(o+20));if (o[42]&1u) o[0x34]=1;
        s3k_put32(o,S3K_MGZ_MOVING_SPIKE_PLATFORM_UPDATE);
    }
    uint16_t previous=s3k_be16(o+16),base=s3k_be16(o+0x30),next;
    int turn=o[0x34]?(uint16_t)(previous-1u)==(uint16_t)(base-80u):(uint16_t)(previous+1u)==(uint16_t)(base+80u); /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,12,o[0x34]?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_34728: move.w, tst.b, bne.s */
    if (!o[0x34]) cpu_time(16,12,8,12,turn?8:10);                                   /* TONGARA-EXTRAS: 68000 time: addq.w, move.w, addi.w, cmp.w, bne.s */
    if (!o[0x34] && turn) cpu_time(16,10);                                          /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
    if (o[0x34]) cpu_time(16,12,8,12,turn?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_3474C: subq.w, move.w, subi.w, cmp.w, bne.s */
    if (o[0x34] && turn) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(4,12,12,12,4,12,8,4,12,4,4,8,20);                                      /* TONGARA-EXTRAS: 68000 time: loc_34764: moveq, move.b, add.w, move.w, moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull */
    if (!o[0x34]) {next=(uint16_t)(previous+1u);if (next==(uint16_t)(base+80u)) o[0x34]=1;}
    else {next=(uint16_t)(previous-1u);if (next==(uint16_t)(base-80u)) o[0x34]=0;}
    s3k_put16(o+16,next);s3k_put16(o+20,(uint16_t)(s3k_be16(o+0x32)+*RAM(m,S3K_RAM_OSCILLATING_TABLE+0x12u)));
    S3kSolidResult result;TRY(s3k_solid_object_full(m,object,(uint16_t)(o[7]+11u),o[6],(uint16_t)(o[6]+1u),previous,0,bus?bus:null_bus,user,&result));
    unsigned contacts=(result.d6>>16)&3u;
    cpu_time(4,8,contacts?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: swap, andi.w, beq.s */
    if (contacts) cpu_time(4,8,(contacts&1u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
    for (unsigned i=0;i<2u;i++) {
        if (contacts && i) cpu_time(8,(contacts&2u)?8:10);                          /* TONGARA-EXTRAS: 68000 time: loc_347BC: andi.b, beq.s */
        if (!(contacts&(1u<<i))) continue;
        o[42]&=(uint8_t)~(0x20u<<i);uint32_t player=i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1;uint8_t *p=RAM(m,player);
        uint16_t relative=(uint16_t)(s3k_be16(p+20)-s3k_be16(o+20)+40u);
        cpu_time(20,8,12,12,8,(relative&0x8000u)?10:8);                             /* TONGARA-EXTRAS: 68000 time: bclr, lea, move.w, sub.w, addi.w, bmi.s */
        if (!(relative&0x8000u)) {                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr sub_24280 */
            cpu_time(16,(p[43]&2u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: sub_24280: btst, bne.s */
            if (!(p[43]&2u)) cpu_time(12,p[0x34]?10:8);                             /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if (!(p[43]&2u) && !p[0x34]) cpu_time(16,p[5]>=4u?10:8);                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
            if ((p[43]&2u) || p[0x34] || p[5]>=4u) cpu_time(16);                    /* TONGARA-EXTRAS: 68000 time: locret_242B4: rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if ((relative&0x8000u) || (p[43]&2u) || p[0x34] || p[5]>=4u) continue;
        cpu_time(16,12,4,24,8,16,4,4,20);                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ext.l, asl.l, sub.l, move.l, movea.l, movea.l, jsr HurtCharacter */
        s3k_put32(p+20,s3k_be32(p+20)-((uint32_t)(int32_t)(int16_t)s3k_be16(p+26)<<8));
        TRY(s3k_hurt_character(m,player,object,bus?bus:null_bus,user));
        cpu_time(4,16);                                                             /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    }
    o[36]=(uint8_t)(o[36]-1u);
    cpu_time(16,(o[36]&128u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_347E0: subq.b, bpl.s */
    if (o[36]&128u) cpu_time(16,16,20);                                             /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, andi.b */
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: loc_347F6: move.w, jmp Sprite_OnScreen_Test2 */
    if (o[36]&128u) {o[36]=7;o[34]=(uint8_t)((o[34]+1u)&3u);}
    return s3k_sprite_onscreen_test2(m,object,base);
}
/* Obj_MGZTriggerPlatform: shared switches drive horizontal removal or vertical motion. */
S3kResult s3k_mgz_trigger_platform(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);uint32_t trigger=0xfffff7e0u+(o[0x2c]&15u);
    if (code==S3K_MGZ_TRIGGER_PLATFORM) {
        unsigned variant=o[0x2c]>>4;const uint8_t *record;TRY(s3k_rom_slice(&m->rom,0x34568u+4u*variant,4,&record));
        cpu_time(12,8,10,12,16,16,16,4,8,12,10,12,24,16,20,16,20,4,variant?8:10);   /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, lsr.w, lea, move.b, move.b, move.b, moveq, move.b, move.w, lsr.w, move.w, move.l, move.w, ori.b, move.w, move.w, tst.w, beq.s */
        if (variant) {                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,8,8,14,*RAM(m,trigger)?8:10);                               /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, lea, tst.b, beq.s */
            if (*RAM(m,trigger)) cpu_time(12,16,(o[42]&1u)?8:10);                   /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
            if (*RAM(m,trigger) && (o[42]&1u)) cpu_time(4);                         /* TONGARA-EXTRAS: 68000 time: neg.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (variant && *RAM(m,trigger)) {uint16_t pass=s3k_be16(o+0x30);do {pass=(uint16_t)(pass-1u);cpu_time(16,16,pass?10:8);} while (pass);}/* TONGARA-EXTRAS: 68000 time: loc_345E0: add.w, subq.w, bne.s */
        if (variant && *RAM(m,trigger)) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: move.b */
        if (variant) cpu_time(20,10);                                               /* TONGARA-EXTRAS: 68000 time: loc_345F0: move.l, bra.w */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_345FA: move.l */
        o[7]=record[0];o[6]=record[1];o[34]=record[2];s3k_put16(o+0x30,record[3]);s3k_put16(o+0x34,(uint16_t)variant);
        s3k_put32(o+12,0x2339b2);s3k_put16(o+10,0x4001);o[4]|=4;s3k_put16(o+8,0x280);s3k_put16(o+0x36,s3k_be16(o+16));
        if (variant) {
            if (*RAM(m,trigger)) {
                uint16_t step=(o[42]&1u)?(uint16_t)(0u-variant):(uint16_t)variant;
                uint16_t count=s3k_be16(o+0x30);
                do {s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+step));count=(uint16_t)(count-1u);} while (count);
                s3k_put16(o+0x30,count);o[0x32]=255;
            }
            code=S3K_MGZ_TRIGGER_PLATFORM_VERTICAL;
        } else code=S3K_MGZ_TRIGGER_PLATFORM_HORIZONTAL;
        s3k_put32(o,code);
    }
    if (code==S3K_MGZ_TRIGGER_PLATFORM_HORIZONTAL) {
        cpu_time(12,8,8,14,*RAM(m,trigger)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_34600: move.b, andi.w, lea, tst.b, beq.s */
        if (*RAM(m,trigger)) {                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,16,(o[42]&1u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: moveq, btst, beq.s */
            if (o[42]&1u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(16,16,16,s3k_be16(o+0x30)!=1u?10:8);                           /* TONGARA-EXTRAS: 68000 time: loc_3461E: add.w, move.w, subq.w, bne.s */
            if (s3k_be16(o+0x30)==1u) cpu_time(16,16,16,16);                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (*RAM(m,trigger)) {
            s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)+((o[42]&1u)?(uint16_t)-2:2u)));put(m,S3K_RAM_SCREEN_SHAKE_FLAG,0xffff);
            uint16_t count=(uint16_t)(s3k_be16(o+0x30)-1u);s3k_put16(o+0x30,count);
            if (!count) {s3k_put16(o+16,0x7f00);s3k_put16(o+0x36,0x7f00);s3k_put16(o+0x48,0);put(m,S3K_RAM_SCREEN_SHAKE_FLAG,0);}
        }
    } else if (code==S3K_MGZ_TRIGGER_PLATFORM_VERTICAL) {
        cpu_time(12,8,8,14,*RAM(m,trigger)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_3466E: move.b, andi.w, lea, tst.b, beq.s */
        if (*RAM(m,trigger)) cpu_time(12,(o[0x32]&128u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
        if (*RAM(m,trigger) && !(o[0x32]&128u)) cpu_time(16);                       /* TONGARA-EXTRAS: 68000 time: move.b */
        int skipped=*RAM(m,trigger) && (o[0x32]&128u);                              /* TONGARA-EXTRAS: 68000 time */
        if (*RAM(m,trigger) && !(o[0x32]&128u)) o[0x32]=1;
        if (!skipped) cpu_time(12,o[0x32]?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_3468C: tst.b, beq.s */
        if (!skipped && o[0x32]) cpu_time((o[0x32]&128u)?10:8);                     /* TONGARA-EXTRAS: 68000 time: bmi.s */
        if (o[0x32] && !(o[0x32]&128u)) {                                           /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,16,(o[42]&1u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
            if (o[42]&1u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(16,16,16,s3k_be16(o+0x30)!=1u?10:8);                           /* TONGARA-EXTRAS: 68000 time: loc_346A2: add.w, move.w, subq.w, bne.s */
            if (s3k_be16(o+0x30)==1u) cpu_time(16,16);                              /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (o[0x32] && !(o[0x32]&128u)) {
            uint16_t step=s3k_be16(o+0x34);if (o[42]&1u) step=(uint16_t)(0u-step);
            s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+step));put(m,S3K_RAM_SCREEN_SHAKE_FLAG,0xffff);
            uint16_t count=(uint16_t)(s3k_be16(o+0x30)-1u);s3k_put16(o+0x30,count);
            if (!count) {o[0x32]=255;put(m,S3K_RAM_SCREEN_SHAKE_FLAG,0);}
        }
    } else return S3K_UNMAPPED;
    cpu_time(4,12,8,4,12,4,4,12,20);                                                /* TONGARA-EXTRAS: 68000 time: loc_34646: moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull */
    S3kSolidResult result;TRY(s3k_solid_object_full(m,object,(uint16_t)(o[7]+11u),o[6],(uint16_t)(o[6]+1u),s3k_be16(o+16),0,bus?bus:null_bus,user,&result));
    if (code==S3K_MGZ_TRIGGER_PLATFORM_HORIZONTAL) cpu_time(12,12);                 /* TONGARA-EXTRAS: 68000 time: move.w, jmp Sprite_OnScreen_Test2 */
    else cpu_time(12);                                                              /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return code==S3K_MGZ_TRIGGER_PLATFORM_HORIZONTAL?s3k_sprite_onscreen_test2(m,object,s3k_be16(o+0x36)):s3k_sprite_onscreen_test(m,object);
}
static S3kResult immediate_touch_cull(S3kMemory *m,uint32_t object,uint16_t x) {
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: Sprite_CheckDeleteTouch3: move.w */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    return dcrsdk_sprite_check_delete_touch3_x(m,object,x);                        /* TONGARA-EXTRAS: 68000 time: in the original's order */
#else
    if ((uint16_t)((x&0xff80u)-get(m,S3K_RAM_CAMERA_X_COARSE_BACK))<=0x280u) TRY(s3k_add_sprite_to_collision_list(m,object));
    return s3k_sprite_onscreen_test2(m,object,x);
#endif
}
/* Obj_MGZHeadTrigger and its projectile/animated fragment children. */
S3kResult s3k_mgz_head_trigger(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    if (code==S3K_MGZ_HEAD_PROJECTILE) {
        cpu_time(12,(o[4]&128u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_34518: tst.b, bpl.s */
        if (!(o[4]&128u)) cpu_time(12);                                             /* TONGARA-EXTRAS: 68000 time: loc_34530: jmp Delete_Current_Sprite */
        if (!(o[4]&128u)) return s3k_delete_sprite(m,object);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        S3kObject moving;for (unsigned i=0;i<74u;i++) moving.bytes[i]=o[i];s3k_move_sprite2(&moving);
        for (unsigned i=0;i<74u;i++) o[i]=moving.bytes[i];
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
        TRY(s3k_add_sprite_to_collision_list(m,object));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);
    }
    if (code==S3K_MGZ_HEAD_FRAGMENT) {
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_34536: lea, jsr Animate_Sprite */
        TRY(s3k_animate_sprite(&m->rom,(S3kObject *)o,0x34548,0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,object);
    }
    if (code==S3K_MGZ_HEAD_TRIGGER) {
        s3k_put32(o+12,0x233812);s3k_put16(o+10,0xa3ff);o[4]|=0x44;s3k_put16(o+8,0x280);o[7]=16;o[6]=56;
        o[34]=2;o[40]=0x17;o[41]=3;s3k_put16(o+0x16,1);s3k_put16(o+0x18,s3k_be16(o+16));s3k_put16(o+0x1a,s3k_be16(o+20));s3k_put16(o+0x1c,6);
        cpu_time(24,16,20,16,16,16,16,16,16,20,16,8,16,16,12,16,(o[42]&1u)?10:8);   /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ori.b, move.w, move.b, move.b, move.b, move.b, move.b, bset, move.w, lea, move.w, move.w, move.w, btst, bne.s */
        if (!(o[42]&1u)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,8,8,14,*RAM(m,0xfffff7e0u+(o[0x2c]&15u))?8:10);                 /* TONGARA-EXTRAS: 68000 time: loc_34364: move.b, andi.w, lea, tst.b, beq.s */
        if (*RAM(m,0xfffff7e0u+(o[0x2c]&15u))) cpu_time(16,16,16);                  /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_34388: move.l */
        if (!(o[42]&1u)) s3k_put16(o+0x30,0xc0);
        if (*RAM(m,0xfffff7e0u+(o[0x2c]&15u))) {o[0x34]=1;o[34]=0;o[40]=0;}
        s3k_put32(o,S3K_MGZ_HEAD_TRIGGER_UPDATE);
    } else if (code!=S3K_MGZ_HEAD_TRIGGER_UPDATE) return S3K_UNMAPPED;
    cpu_time(12,o[0x34]?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: loc_3438E: tst.b, bne.w */
    if (!o[0x34]) {
        uint16_t x=(uint16_t)(get(m,S3K_RAM_PLAYER_1+16u)-s3k_be16(o+16)+s3k_be16(o+0x30));
        uint16_t y=(uint16_t)(get(m,S3K_RAM_PLAYER_1+20u)-s3k_be16(o+20)+0x80u);
        cpu_time(12,12,12,8,x<0xc0u?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, cmpi.w, bhs.s */
        if (x<0xc0u) {                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,12,8,8,y<0xc0u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
            if (y<0xc0u) cpu_time(12,o[32]?10:8);                                   /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if (y<0xc0u && !o[32]) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (x<0xc0u && y<0xc0u && !o[32]) s3k_put16(o+32,0x100);
        cpu_time(12,o[40]?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: loc_343C6: tst.b, bne.w */
        if (!o[40]) {
            uint16_t timer=s3k_be16(o+0x32);
            cpu_time(12,timer?8:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
            if (timer) cpu_time(16,timer!=1u?10:12);                                /* TONGARA-EXTRAS: 68000 time: subq.w, bne.w */
            if (timer==1u) cpu_time(16,10);                                         /* TONGARA-EXTRAS: 68000 time: move.b, bra.w */
            if (!timer) cpu_time(16,20);                                            /* TONGARA-EXTRAS: 68000 time: loc_343E6: move.w, jsr AllocateObjectAfterCurrent */
            if (timer) {timer=(uint16_t)(timer-1u);s3k_put16(o+0x32,timer);if (!timer) o[40]=0x17;}
            else {
                s3k_put16(o+0x32,60);uint32_t child;uint16_t counter;int found;
                TRY(s3k_allocate_object_after(m,object,&child,&counter,&found));
                cpu_time(found?12:10);                                              /* TONGARA-EXTRAS: 68000 time: bne.w */
                if (found) {                                                        /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(20,12,o[41]?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.l, tst.b, bne.s */
                    if (!o[41]) cpu_time(20,16,16,16,16,12,8,8,18);                 /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, move.b, move.b, move.b, andi.w, lea, move.b */
                    cpu_time(20,20,20,20,20,28,20,16,16,16,16);                     /* TONGARA-EXTRAS: 68000 time: loc_34432: move.w, move.w, move.b, andi.b, move.b, move.l, move.w, move.w, move.b, move.b, move.b */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
                cpu_time(4,20);                                                     /* TONGARA-EXTRAS: 68000 time: loc_34474: moveq, jsr Play_SFX */
                if (found) {
                    uint8_t *c=RAM(m,child);s3k_put32(c,S3K_MGZ_HEAD_FRAGMENT);
                    if (!o[41]) {
                        s3k_put32(c,0x1e5e0);s3k_put16(c+10,0x8000);c[5]=2;o[0x34]=1;o[34]=0;*RAM(m,0xfffff7e0u+(o[0x2c]&15u))=1;
                    }
                    s3k_put16(c+16,s3k_be16(o+16));s3k_put16(c+20,s3k_be16(o+20));c[4]=(uint8_t)(o[4]&0xbfu);c[42]=o[42];
                    s3k_put32(c+12,s3k_be32(o+12));s3k_put16(c+10,s3k_be16(o+10));s3k_put16(c+8,0x200);c[7]=8;c[6]=8;c[32]=2;
                }
                TRY(s3k_play_sfx(m,0x6e,bus?bus:null_bus,user));
            }
        }
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_3447C: lea, jsr Animate_Sprite */
        TRY(s3k_animate_sprite(&m->rom,(S3kObject *)o,0x34548,0));
        cpu_time(12,o[5]?12:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
        if (o[5]) cpu_time(16,20);                                                  /* TONGARA-EXTRAS: 68000 time: clr.b, jsr AllocateObjectAfterCurrent */
        if (o[5]) {
            o[5]=0;uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,object,&child,&counter,&found));
            cpu_time(found?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: bne.w */
            if (found) {                                                            /* TONGARA-EXTRAS: 68000 time */
                cpu_time(20,20,20,20,20,20,20,28,20,20,16,16,16,16,16,16,(o[42]&1u)?8:10); /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, addi.w, addi.w, move.b, andi.b, move.l, move.w, andi.w, move.w, move.b, move.b, move.b, move.w, btst, beq.s */
                if (o[42]&1u) cpu_time(16,20);                                      /* TONGARA-EXTRAS: 68000 time: neg.w, subi.w */
                cpu_time(4,20);                                                     /* TONGARA-EXTRAS: 68000 time: loc_3450A: moveq, jsr Play_SFX */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if (found) {
                uint8_t *c=RAM(m,child);s3k_put32(c,S3K_MGZ_HEAD_PROJECTILE);s3k_put16(c+16,(uint16_t)(s3k_be16(o+16)+16u));s3k_put16(c+20,(uint16_t)(s3k_be16(o+20)+32u));
                c[4]=(uint8_t)(o[4]&0xbfu);s3k_put32(c+12,s3k_be32(o+12));s3k_put16(c+10,(uint16_t)(s3k_be16(o+10)&0x7fffu));
                s3k_put16(c+8,0x300);c[7]=16;c[6]=4;c[40]=0x9b;s3k_put16(c+24,0xfc00);
                if (o[42]&1u) {s3k_put16(c+24,0x400);s3k_put16(c+16,(uint16_t)(s3k_be16(c+16)-32u));}
                TRY(s3k_play_sfx(m,0x67,bus?bus:null_bus,user));
            }
        }
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_34512: jmp Sprite_CheckDeleteTouch3 */
    return immediate_touch_cull(m,object,s3k_be16(o+16));
}
/* Obj_MGZSwingingSpikeBall: four visible links plus the fifth anchor piece. */
S3kResult s3k_mgz_swing_spike(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user) {
    return s3k_mgz_swing_spike_result(m,code,object,bus,user,0,NULL);
}
S3kResult s3k_mgz_swing_spike_result(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,uint16_t fraction,uint32_t *result) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    if (code==S3K_MGZ_SWING_SPIKE_CHAIN) {
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_34244: jmp Sprite_OnScreen_Test */
        TRY(s3k_sprite_onscreen_test(m,object));
        if (result && !s3k_be32(o)) *result=0;
        return S3K_OK;
    }
    if (code==S3K_MGZ_SWING_SPIKE) {
        s3k_put32(o+12,0x233572);s3k_put16(o+10,0x235f);o[4]|=4;o[7]=32;o[6]=32;s3k_put16(o+8,0x200);
        s3k_put16(o+0x30,s3k_be16(o+16));s3k_put16(o+0x32,s3k_be16(o+20));o[34]=3;o[40]=0x8f;
        cpu_time(24,16,20,16,16,16,20,20,16,16,20);                                 /* TONGARA-EXTRAS: 68000 time: move.l to move.b, jsr AllocateObjectAfterCurrent */
        uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,object,&child,&counter,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if (found) cpu_time(20,24,16,20,16,16,16,20,20,20,16,8,12);                 /* TONGARA-EXTRAS: 68000 time: move.l to move.w, lea, move.w */
        for (unsigned i=0;found && i<5u;i++) cpu_time(16,16,12,i<4u?10:14);         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, dbf */
        if (found) cpu_time(16,16,12);                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.w */
        cpu_time(12,o[0x2c]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_34180: move.b, beq.s */
        if (o[0x2c]) cpu_time(16,16,16,16,20,10);                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.w, move.w, move.l, bra.s */
        else {                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,16,(o[42]&2u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_341A6: moveq, btst, beq.s */
            if (o[42]&2u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(12,20);                                                        /* TONGARA-EXTRAS: 68000 time: loc_341B2: move.b, move.l */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (found) {
            uint8_t *c=RAM(m,child);s3k_put32(c,S3K_MGZ_SWING_SPIKE_CHAIN);s3k_put32(c+12,0x233572);s3k_put16(c+10,0x235f);
            c[4]=(uint8_t)(o[4]|64u);c[7]=80;c[6]=80;s3k_put16(c+8,0x280);s3k_put16(c+16,s3k_be16(o+16));s3k_put16(c+20,s3k_be16(o+20));
            s3k_put16(c+0x16,4);
            for (unsigned i=0;i<5u;i++) {s3k_put16(c+0x18+6*i,s3k_be16(o+16));s3k_put16(c+0x1a+6*i,s3k_be16(o+20));s3k_put16(c+0x1c+6*i,0);}
            s3k_put16(c+0x34,1);c[34]=1;s3k_put16(o+0x3c,(uint16_t)child);
            if (o[0x2c]) {s3k_put16(c+0x34,2);c[34]=2;}
        } else if (o[0x2c]) {
            /* The source writes through allocator scratch a1/a2 on this failure.
             * That invalid initial state remains a failure, not a replacement child. */
            return S3K_UNMAPPED;
        }
        if (o[0x2c]) {s3k_put16(o+0x34,0x8000);s3k_put16(o+0x36,0x100);code=S3K_MGZ_SWING_SPIKE_VERTICAL;}
        else {o[0x36]=(o[42]&2u)?254:2;code=S3K_MGZ_SWING_SPIKE_HORIZONTAL;}
        s3k_put32(o,code);
    }
    int vertical=code==S3K_MGZ_SWING_SPIKE_VERTICAL;
    if (!vertical && code!=S3K_MGZ_SWING_SPIKE_HORIZONTAL) return S3K_UNMAPPED;
    uint32_t child=(uint32_t)s3k_signed16(s3k_be16(o+0x3c));
    if ((child&0xffffffu)<0xff0000u || (child&65535u)>65536u-74u) return S3K_UNMAPPED;
    uint8_t *c=RAM(m,child);uint8_t angle=o[0x34];int behind=(angle&128u)!=0;
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: movea.w, bsr.w sub_3424A or sub_342A6 */
    cpu_time(16,16,16,12,behind?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.w, move.b, bpl.s */
    if (behind) cpu_time(16,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.w */
    s3k_put16(o+8,behind?0x300:0x200);c[34]=behind?(vertical?2:1):0;s3k_put16(c+0x16,behind?4:5);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr GetSineCosine */
    int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,angle,&sine,&cosine));
    cpu_time(12,4,16,4,8,4);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, swap, asr.l, move.l, lea, moveq */
    for (unsigned i=0;i<4u;i++) cpu_time(4,4,4,8,8,8,i<3u?10:14);                   /* TONGARA-EXTRAS: 68000 time: move.l, swap, add.w, move.w, add.l, addq.w, dbf */
    cpu_time(8,4,4,12,16);                                                          /* TONGARA-EXTRAS: 68000 time: add.l, swap, add.w, move.w, rts */
    if (!vertical) cpu_time(12,12,16);                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.b, add.b */
    else {                                                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,behind?8:10,20);                                                /* TONGARA-EXTRAS: 68000 time: move.b, bpl.s, addi.w or subi.w */
        if (behind) cpu_time(10);                                                   /* TONGARA-EXTRAS: 68000 time: bra.s */
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_34216: move.w, add.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    uint32_t step=asr32(((uint32_t)(uint16_t)cosine<<16)|fraction,4),position=step;unsigned axis=vertical?20:16;
    if (result) *result=step;
    uint16_t base=s3k_be16(o+(vertical?0x32:0x30));
    for (unsigned i=0;i<4u;i++) {s3k_put16(c+(vertical?0x1a:0x18)+6*i,(uint16_t)((position>>16)+base));position+=step;}
    position+=step;s3k_put16(o+axis,(uint16_t)((position>>16)+base));
    if (vertical) {
        uint16_t speed=(uint16_t)(s3k_be16(o+0x36)+((angle&128u)?16u:(uint16_t)-16));s3k_put16(o+0x36,speed);
        s3k_put16(o+0x34,(uint16_t)(s3k_be16(o+0x34)+speed));
    } else o[0x34]=(uint8_t)(angle+o[0x36]);
    int seen=(o[4]&128u)!=0,flipped=((angle^o[0x34])&64u)!=0,down=(o[0x34]&64u)!=0; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,seen?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
    if (seen) {                                                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,4,8,flipped?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.b, eor.b, andi.b, beq.s */
        if (flipped) cpu_time(8,down?8:10);                                         /* TONGARA-EXTRAS: 68000 time: andi.b, beq.s */
        if (flipped && down) cpu_time(4,20);                                        /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if ((o[4]&128u) && ((angle^o[0x34])&64u) && (o[0x34]&64u)) TRY(s3k_play_sfx(m,0xc9,bus?bus:null_bus,user));
    uint16_t x=vertical?s3k_be16(o+16):s3k_be16(o+0x30);
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: move.w and jmp loc_1B666, or jmp Sprite_CheckDeleteTouch3 and move.w */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    TRY(dcrsdk_sprite_check_delete_touch3_x(m,object,x));                         /* TONGARA-EXTRAS: 68000 time: in the original's order */
#else
    uint16_t relative=(uint16_t)((x&0xff80u)-get(m,S3K_RAM_CAMERA_X_COARSE_BACK));
    if (relative<=0x280u) TRY(s3k_add_sprite_to_collision_list(m,object));
    TRY(s3k_sprite_onscreen_test2(m,object,x));
#endif
    if (result && !s3k_be32(o)) *result=0;
    return S3K_OK;
}
/* Obj_MGZSwingingPlatform, its moving solid and separate four-link chain. */
S3kResult s3k_mgz_swing_platform(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user) {
    return s3k_mgz_swing_platform_result(m,code,object,bus,user,NULL);
}
S3kResult s3k_mgz_swing_platform_result(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,uint16_t *collision_result) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    if (code==S3K_MGZ_SWING_CHAIN) {
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        TRY(s3k_sprite_onscreen_test(m,object));
        if (collision_result && !s3k_be32(o)) *collision_result=0; /* Delete_Referenced_Sprite */
        return S3K_OK;
    }
    if (code==S3K_MGZ_SWING_PLATFORM) {
        s3k_put32(o+12,0x233318);s3k_put16(o+10,0x435f);o[4]=4;o[7]=24;o[6]=12;s3k_put16(o+8,0x200);
        s3k_put16(o+0x30,s3k_be16(o+16));s3k_put16(o+0x32,s3k_be16(o+20));o[34]=2;
        cpu_time(24,16,16,16,16,16,20,20,16,20);                                    /* TONGARA-EXTRAS: 68000 time: move.l to move.b, jsr AllocateObjectAfterCurrent */
        uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,object,&child,&counter,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if (found) {                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(20,24,16,16,16,16,16,20,20,16,(o[42]&2u)?10:8);                /* TONGARA-EXTRAS: 68000 time: move.l to btst, bne.s */
            if (!(o[42]&2u)) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(20,16,12);                                                     /* TONGARA-EXTRAS: 68000 time: bset, move.w, move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,16,(o[42]&1u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: moveq, btst, beq.s */
        if (o[42]&1u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,12,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.l */
        if (found) {
            uint8_t *c=RAM(m,child);s3k_put32(c,S3K_MGZ_SWING_CHAIN);s3k_put32(c+12,0x233318);s3k_put16(c+10,0x435f);
            c[4]=0x44;c[7]=80;c[6]=80;s3k_put16(c+8,0x280);s3k_put16(c+16,s3k_be16(o+16));s3k_put16(c+20,s3k_be16(o+20));
            if (!(o[42]&2u)) c[34]=1;
            s3k_put16(c+0x16,4);s3k_put16(o+0x3c,(uint16_t)child);
        }
        o[0x36]=(o[42]&1u)?255:1;o[0x34]=o[0x2c];s3k_put32(o,S3K_MGZ_SWING_PLATFORM_UPDATE);
    } else if (code!=S3K_MGZ_SWING_PLATFORM_UPDATE) return S3K_UNMAPPED;
    uint16_t previous=s3k_be16(o+16);uint32_t child=(uint32_t)s3k_signed16(s3k_be16(o+0x3c));
    if ((child&0xffffffu)<0xff0000u || (child&65535u)>65536u-74u) return S3K_UNMAPPED;
    uint8_t *c=RAM(m,child);uint16_t count=s3k_be16(c+0x16);
    if (!count || count>8u) return S3K_BAD_STREAM;
    cpu_time(16,12,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, movea.w, bsr.w sub_34074 */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, jsr GetSineCosine */
    int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,o[0x34],&sine,&cosine));
    cpu_time(12,12,4,4,16,16,4,4,8,12,4);                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, swap, swap, asr.l, asr.l, move.l, move.l, lea, move.w, subq.w */
    uint32_t dy=asr32((uint32_t)(uint16_t)sine<<16,4),dx=asr32((uint32_t)(uint16_t)cosine<<16,4),y=dy,x=dx;
    for (unsigned i=0;i<count;i++) {
        cpu_movem_l(2,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(4,4,4,4,8,8);                                                      /* TONGARA-EXTRAS: 68000 time: swap, swap, add.w, add.w, move.w, move.w */
        cpu_movem_l(2,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(8,8,8,i+1u<count?10:14);                                           /* TONGARA-EXTRAS: 68000 time: add.l, add.l, addq.w, dbf */
        uint32_t at=child+0x18u+6u*i;put(m,at,(uint16_t)((x>>16)+s3k_be16(o+0x30)));put(m,at+2u,(uint16_t)((y>>16)+s3k_be16(o+0x32)));
        x+=dx;y+=dy;
    }
    s3k_put16(o+16,(uint16_t)((x>>16)+s3k_be16(o+0x30)));s3k_put16(o+20,(uint16_t)((y>>16)+s3k_be16(o+0x32)));
    o[0x34]=(uint8_t)(o[0x34]+o[0x36]);
    cpu_time(4,4,4,4,12,12,16);                                                     /* TONGARA-EXTRAS: 68000 time: swap, swap, add.w, add.w, move.w, move.w, rts */
    cpu_time(12,16,4,12,4,12,4,8,20);                                               /* TONGARA-EXTRAS: 68000 time: move.b, add.b, moveq, move.b, moveq, move.b, addq.w, move.w, jsr SolidObjectTop */
    if (collision_result) {
        /* SolidObjectTop restores its width/height inputs after player1,
           then leaves player2's exact low-word result in the caller. */
        uint16_t unused;
        cpu_time(8,4);                                                              /* TONGARA-EXTRAS: 68000 time: SolidObjectTop: lea, moveq */
        cpu_movem_l(4,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.s SolidObjectTop_1P */
        TRY(s3k_solid_object_top_1p_legacy_result(m,object,S3K_RAM_PLAYER_1,o[7],(uint16_t)(o[6]+1u),previous,3,bus?bus:null_bus,user,&unused));
        cpu_movem_l(4,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(8,4);                                                              /* TONGARA-EXTRAS: 68000 time: lea, addq.b */
        TRY(s3k_solid_object_top_1p_legacy_result(m,object,S3K_RAM_PLAYER_2,o[7],(uint16_t)(o[6]+1u),previous,4,bus?bus:null_bus,user,collision_result));
    }else TRY(s3k_solid_object_top(m,object,o[7],(uint16_t)(o[6]+1u),previous,bus?bus:null_bus,user));
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jmp Sprite_OnScreen_Test2 */
    TRY(s3k_sprite_onscreen_test2(m,object,s3k_be16(o+0x30)));
    if (collision_result && !s3k_be32(o)) *collision_result=0;
    return S3K_OK;
}
/* sub_25EA6 */
static S3kResult dash_launch(S3kMemory *m,uint32_t object,uint32_t player,S3kZ80Bus bus,void *user) {
    uint8_t *o=RAM(m,object),*p=RAM(m,player);uint16_t angle;int32_t sine,cosine;
    cpu_time(12,8,16,(o[42]&1u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: sub_25EA6: move.w, subi.w, btst, beq.s */
    if (o[42]&1u) cpu_time(8);                                                      /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(12,8,12,12,20);                                                        /* TONGARA-EXTRAS: 68000 time: loc_25EBA: move.w, addi.w, sub.w, sub.w, jsr GetArcTan */
    uint16_t x=(uint16_t)(s3k_be16(o+16)-16u+((o[42]&1u)?32u:0u));
    uint16_t y=(uint16_t)(s3k_be16(o+20)+16u);
    TRY(s3k_arctan(&m->rom,(uint16_t)(x-s3k_be16(p+16)),(uint16_t)(y-s3k_be16(p+20)),&angle));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr GetSineCosine */
    TRY(s3k_sine_cosine(&m->rom,angle,&sine,&cosine));
    cpu_muls(-0x700,4);                                                             /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12);                                                                /* TONGARA-EXTRAS: 68000 time: asr.l, move.w */
    cpu_muls(-0x700,4);                                                             /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12,20,20,20,16,16,4,20);                                            /* TONGARA-EXTRAS: 68000 time: asr.l, move.w, bset, bclr, bclr, clr.b, clr.b, moveq, jsr Play_SFX */
    s3k_put16(p+24,(uint16_t)asr32((uint32_t)((int16_t)cosine*-0x700),8));
    s3k_put16(p+26,(uint16_t)asr32((uint32_t)((int16_t)sine*-0x700),8));
    p[42]=(uint8_t)((p[42]|2u)&~(0x10u|0x20u));p[0x40]=0;p[0x3d]=0;
    S3kResult e=s3k_play_sfx(m,0x7b,bus?bus:null_bus,user);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}
/* Obj_MGZDashTrigger and its sixty-frame activation. */
S3kResult s3k_mgz_dash_trigger(S3kMemory *m,uint32_t object,int initialize,S3kZ80Bus bus,void *user) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    if (initialize) {
        s3k_put32(o+12,0x224b88);s3k_put16(o+10,0x235f);o[4]|=0x44;o[7]=16;o[6]=16;s3k_put16(o+8,0x280);
        s3k_put16(o+0x16,1);s3k_put16(o+0x18,s3k_be16(o+16));s3k_put16(o+0x1a,s3k_be16(o+20));s3k_put16(o+0x1c,0);
        cpu_time(24,16,20,16,16,16,20,16,8,16,16,12,20);                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ori.b, move.b, move.b, move.w, bset, move.w, lea, move.w, move.w, move.w, move.l */
        s3k_put32(o,S3K_MGZ_DASH_TRIGGER_UPDATE);
    }
    cpu_time(8,8,12,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_25D9C: move.w, move.w, move.w, lea, jsr sub_1DD0E */
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: sub_1DD0E: lea, moveq */
    cpu_movem_l(4,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s sub_1DD24 */
    S3kSolidResult result;uint16_t x=s3k_be16(o+16);
    TRY(s3k_solid_object_sloped_1p(m,object,S3K_RAM_PLAYER_1,0x1b,0x10,x,0x25f0e,3,bus?bus:null_bus,user,&result));
    cpu_movem_l(4,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, addq.b */
    uint32_t flags=(result.d6&0xffffff00u)|((result.d6+1u)&255u);
    TRY(s3k_solid_object_sloped_1p(m,object,S3K_RAM_PLAYER_2,0x1b,0x10,x,0x25f0e,flags,bus?bus:null_bus,user,&result));
    unsigned contacts=(result.d6>>16)&0x33u;
    cpu_time(4,8,contacts?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: swap, andi.w, beq.s */
    if (contacts) cpu_time(4,8,(contacts&0x11u)?8:10);                              /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
    for (unsigned i=0;i<2u;i++) {
        uint8_t *p=RAM(m,i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);
        if (contacts && i) cpu_time(8,(contacts&0x22u)?8:10);                       /* TONGARA-EXTRAS: 68000 time: loc_25DF0: andi.b, beq.s */
        if (contacts&(0x11u<<i)) {                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,16,p[32]==9u?8:10);                                          /* TONGARA-EXTRAS: 68000 time: lea, cmpi.b, bne.s */
            if (p[32]==9u) cpu_time(16,16,12,12,8,((p[42]+o[42])&1u)?10:8);         /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, add.b, andi.b, bne.s */
            if (p[32]==9u && !((p[42]+o[42])&1u)) cpu_time(16);                     /* TONGARA-EXTRAS: 68000 time: move.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if ((contacts&(0x11u<<i)) && p[32]==9u) {s3k_put16(o+0x30,60);o[0x32]=((p[42]+o[42])&1u)?1:255;}
    }
    uint16_t timer=s3k_be16(o+0x30);
    cpu_time(12,timer?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_25E22: tst.w, beq.s */
    if (timer) cpu_time(12,8,8,12,16,timer!=1u?10:8);                               /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, lea, lea, subq.w, bne.s */
    if (timer==1u) cpu_time(12,16,10);                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bra.s */
    if (timer) {
        timer=(uint16_t)(timer-1u);s3k_put16(o+0x30,timer);uint32_t trigger=0xfffff7e0u+(o[0x2c]&15u);
        *RAM(m,trigger)=timer?1:0;
        if (!timer) o[34]=0;
        else {
            unsigned standing=o[42]&0x18u;
            cpu_time(12,12,8,standing?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_25E4A: move.b, move.b, andi.w, beq.s */
            if (standing) cpu_time(4,8,(standing&8u)?8:10);                         /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, beq.s */
            for (unsigned i=0;i<2u;i++) {
                if (standing&(8u<<i)) cpu_time(8,18);                               /* TONGARA-EXTRAS: 68000 time: lea, bsr.s sub_25EA6 */
                if (standing&(8u<<i)) TRY(dash_launch(m,object,i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1,bus,user));
                if (!i && standing) cpu_time(8,(standing&16u)?8:10);                /* TONGARA-EXTRAS: 68000 time: loc_25E66: andi.w, beq.s */
            }
            o[36]=(uint8_t)(o[36]-1u);
            cpu_time(16,(o[36]&128u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_25E72: subq.b, bpl.s */
            if (o[36]&128u) cpu_time(16,12,16,20);                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.b, add.b, andi.b */
            cpu_time(12,o[34]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_25E8C: tst.b, beq.s */
            if (o[34]) cpu_time(16,10);                                             /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
            else cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_25E9A: move.b */
            if (o[36]&128u) {o[36]=1;o[0x1d]=(uint8_t)((o[0x1d]+o[0x32])&3u);}
            o[34]=o[34]?0:4;
        }
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_25EA0: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,object);
}
/* Obj_MGZLBZSmashingPillar / loc_2927C, preserving the shared LBZ variant. */
S3kResult s3k_mgz_smashing_pillar(S3kMemory *m,uint32_t object,int initialize,S3kZ80Bus bus,void *user) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);int mgz=*RAM(m,S3K_RAM_CURRENT_ZONE)==2u;
    if (initialize) {
        cpu_time(24,16,16,16,16,16,mgz?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, move.b, move.w, cmpi.b, bne.s */
        if (mgz) cpu_time(24,16,16,16,16);                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, move.b, move.w */
        cpu_time(16,20,4,12,12,12,20);                                              /* TONGARA-EXTRAS: 68000 time: loc_2925E: move.b, move.w, moveq, move.b, lsl.w, move.w, move.l */
        s3k_put32(o+12,mgz?0x228246u:0x228236u);s3k_put16(o+10,mgz?0x4001:0x4455);
        o[7]=mgz?32:16;o[6]=mgz?40:16;s3k_put16(o+8,mgz?0x280:0x80);o[4]=4;
        s3k_put16(o+0x30,s3k_be16(o+20));s3k_put16(o+0x38,(uint16_t)(o[0x2c]<<3));s3k_put32(o,S3K_MGZ_SMASHING_PILLAR_UPDATE);
    }
    cpu_time(12,o[0x32]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: loc_2927C: tst.b, bne.s */
    if (!o[0x32]) {
        int16_t speed=(int16_t)s3k_be16(o+26);s3k_put16(o+26,(uint16_t)(speed+0x80));
        s3k_put32(o+0x34,s3k_be32(o+0x34)+((uint32_t)(int32_t)speed<<8));
        int landed=s3k_be16(o+0x34)>=s3k_be16(o+0x38);                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,20,4,24,24,12,12,landed?8:10);                                  /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, ext.l, lsl.l, add.l, move.w, cmp.w, blo.s */
        if (landed) {                                                               /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,20,16,12,(o[4]&128u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, move.b, tst.b, bpl.s */
            if (o[4]&128u) {                                                        /* TONGARA-EXTRAS: 68000 time */
                cpu_time(4,16,mgz?10:8);                                            /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.b, beq.s */
                if (!mgz) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: moveq */
                cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_292C0: jsr Play_SFX */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (s3k_be16(o+0x34)>=s3k_be16(o+0x38)) {
            s3k_put16(o+26,0);s3k_put16(o+0x34,s3k_be16(o+0x38));o[0x32]=1;
            if (o[4]&128u) TRY(s3k_play_sfx(m,mgz?0x5f:0x96,bus?bus:null_bus,user));
        }
        if (landed && (o[4]&128u)) cpu_time(10);                                    /* TONGARA-EXTRAS: 68000 time: bra.s */
    } else {
        uint16_t offset=s3k_be16(o+0x34);
        cpu_time(12,offset?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_292C8: move.w, beq.s */
        if (offset) cpu_time(4,12,10);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, move.w, bra.s */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: loc_292D6: move.b */
        if (offset) s3k_put16(o+0x34,(uint16_t)(offset-1u));else o[0x32]=0;
    }
    cpu_time(12,12,12,4,12,8,4,12,4,4,12,20);                                       /* TONGARA-EXTRAS: 68000 time: loc_292DC: move.w, add.w, move.w, moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull */
    s3k_put16(o+20,(uint16_t)(s3k_be16(o+0x30)+s3k_be16(o+0x34)));
    S3kSolidResult result;TRY(s3k_solid_object_full(m,object,(uint16_t)(o[7]+11u),o[6],(uint16_t)(o[6]+1u),s3k_be16(o+16),0,bus?bus:null_bus,user,&result));
    unsigned contacts=(result.d6>>16)&12u;
    cpu_time(4,8,contacts?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: swap, andi.w, bne.s */
    if (contacts) cpu_time(4,8,(contacts&4u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: loc_29314: move.b, andi.b, beq.s */
    for (unsigned i=0;i<2u;i++) {
        if (contacts && i) cpu_time(8,(contacts&8u)?8:10);                          /* TONGARA-EXTRAS: 68000 time: loc_29324: andi.b, beq.s */
        if (!(contacts&(4u<<i))) continue;
        uint32_t address=i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1;uint8_t *p=RAM(m,address);
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_24280 */
        cpu_time(16,(p[43]&2u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: sub_24280: btst, bne.s */
        if (!(p[43]&2u)) cpu_time(12,p[0x34]?10:8);                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!(p[43]&2u) && !p[0x34]) cpu_time(16,p[5]>=4u?10:8);                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if ((p[43]&2u) || p[0x34] || p[5]>=4u) cpu_time(16);                        /* TONGARA-EXTRAS: 68000 time: locret_242B4: rts */
        /* sub_24280, the same guarded side-contact damage used in HCZ. */
        if ((p[43]&2u) || p[0x34] || p[5]>=4u) continue;
        cpu_time(16,12,4,24,8,16,4,4,20);                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ext.l, asl.l, sub.l, move.l, movea.l, movea.l, jsr HurtCharacter */
        s3k_put32(p+20,s3k_be32(p+20)-((uint32_t)(int32_t)(int16_t)s3k_be16(p+26)<<8));
        TRY(s3k_hurt_character(m,address,object,bus?bus:null_bus,user));
        cpu_time(4,16);                                                             /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,object);
}
static S3kResult bg_spawn(S3kMemory *m,uint32_t code) {
    uint32_t object;uint16_t counter;int found;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    TRY(s3k_allocate_object(m,&object,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (found) cpu_time(12);                                                        /* TONGARA-EXTRAS: 68000 time: move.l */
    if (found) s3k_put32(RAM(m,object),code);
    return S3K_OK;
}
static S3kResult bg_clear_bottom(S3kMemory *m,uint32_t layout) {
    cpu_time(8,4,12,12,12,16);                                                      /* TONGARA-EXTRAS: 68000 time: MGZ2_ClearBottomBG: move.w, addq.w, move.w, move.w, move.w, rts */
    uint8_t hi,lo;TRY(s3k_read8(m,layout,&hi));TRY(s3k_read8(m,layout+1u,&lo));
    uint16_t row=(uint16_t)(((uint16_t)hi<<8|lo)+8u);
    for (unsigned offset=0x74;offset<=0x7c;offset+=4) {TRY(s3k_write8(m,layout+offset,(uint8_t)(row>>8)));TRY(s3k_write8(m,layout+offset+1u,(uint8_t)row));}
    return S3K_OK;
}
static S3kResult bg_apply(S3kMemory *m) {
    S3kDeformation state={S3K_MGZ_BG_DEFORM_ARRAY,S3K_RAM_HSCROLL_TABLE+8u,0,0,0,0};
    return s3k_apply_deformation(m,&state);
}
/* MGZ2_BackgroundInit */
S3kResult s3k_mgz2_background_init(S3kVdp *v,const S3kTileDraw *draw) {
    if (!v || !v->memory || !draw) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MGZ2_ClearBottomBG */
    TRY(bg_clear_bottom(m,draw->layout));put(m,S3K_RAM_EVENTS_BG,4);put(m,S3K_MGZ__UNKEEA2,0);
    uint16_t x=get(m,S3K_RAM_PLAYER_1+16u),y=get(m,S3K_RAM_PLAYER_1+20u);uint32_t spawn=0;
    cpu_time(16,16,12,12,8,y>=0x500u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, move.w, move.w, cmpi.w, bhs.s */
    if (y<0x500u) {                                                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,x<0x3800u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (x>=0x3800u) cpu_time(16,12,8,x<0x3a80u?10:8);                           /* TONGARA-EXTRAS: 68000 time: move.w, move.l, cmpi.w, blo.s */
        if (x>=0x3a80u) cpu_time(16,10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
    } else cpu_time(8,y<0x800u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (y>=0x800u) {                                                                /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,x<0x34c0u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (x>=0x34c0u) cpu_time(16,12,8,x<0x3800u?10:8);                           /* TONGARA-EXTRAS: 68000 time: move.w, move.l, cmpi.w, blo.s */
        if (x>=0x3800u) cpu_time(16,10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (y>=0x500u && y<0x800u) cpu_time(8,x<0x3900u?10:8);                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (y>=0x500u && y<0x800u && x>=0x3900u) cpu_time(16,16,16,24,10);              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, st, clr.l, bra.s */
    if (y<0x500u) {
        if (x>=0x3800u) {put(m,EV(0),4);if (x>=0x3a80u) put(m,EV(2),0x220);else spawn=S3K_MGZ_BG_MOVE_KNUX;}
    } else if (y>=0x800u) {
        if (x>=0x34c0u) {put(m,EV(0),8);if (x>=0x3800u) put(m,EV(2),0x1d0);else spawn=S3K_MGZ_BG_MOVE_SONIC;}
    } else if (x>=0x3900u) {put(m,EV(0),12);put(m,EV(2),0x1d0);*RAM(m,EV(0xe))=255;s3k_put32(RAM(m,S3K_RAM_HSCROLL_TABLE+0x38u),0);}
    if (spawn) TRY(bg_spawn(m,spawn));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MGZ2_BGDeform */
    TRY(s3k_mgz2_bg_deform(m));uint16_t bx,by;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    TRY(s3k_reset_tile_position_eff(m,&bx,&by));
    cpu_time(24,12,12,8,18);                                                        /* TONGARA-EXTRAS: 68000 time: clr.l, move.w, lea, lea, jsr Refresh_PlaneTileDeform */
    s3k_put32(RAM(m,S3K_RAM_HSCROLL_TABLE),0);put(m,S3K_RAM_HSCROLL_TABLE+6u,(uint16_t)(bx&0xfff0u));
    S3kPlaneDeformation state={S3K_MGZ_BG_DRAW_ARRAY,S3K_RAM_HSCROLL_TABLE,by};
    TRY(s3k_refresh_plane_tile_deform(v,draw,&state));
    cpu_time(12,8,10);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp ApplyDeformation */
    return bg_apply(m);
}
/* MGZ2_BackgroundEvent: normal trigger and incremental background refresh. */
S3kResult s3k_mgz2_background_event(S3kMemory *m,S3kTileDraw *draw) {
    if (!m || !draw) return S3K_BAD_ARGUMENT;
    uint16_t state=get(m,S3K_RAM_EVENTS_BG);int refresh=0;
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    if (!state) cpu_time(18);                                                       /* TONGARA-EXTRAS: 68000 time: jsr MGZ2_ClearBottomBG */
    if (state==4u) cpu_time(18);                                                    /* TONGARA-EXTRAS: 68000 time: jsr MGZ2_BGEventTrigger */
    if (!state) {TRY(bg_clear_bottom(m,draw->layout));s3k_put32(RAM(m,S3K_RAM_HSCROLL_TABLE),0);put(m,S3K_RAM_EVENTS_BG,4);refresh=1;}
    else if (state==4u) TRY(s3k_mgz2_bg_trigger(m,&refresh));
    else if (state!=8u) return S3K_UNMAPPED;
    if (!state) cpu_time(24,16,10);                                                 /* TONGARA-EXTRAS: 68000 time: clr.l, addq.w, bra.s */
    if (state==4u) cpu_time(refresh?10:8);                                          /* TONGARA-EXTRAS: 68000 time: bne.s */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MGZ2_BGDeform */
    TRY(s3k_mgz2_bg_deform(m));
    if (refresh) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
        uint16_t bx,by;TRY(s3k_reset_tile_position_eff(m,&bx,&by));put(m,S3K_RAM_HSCROLL_TABLE+6u,(uint16_t)(bx&0xfff0u));
        put(m,S3K_RAM_DRAW_DELAYED_POSITION,(uint16_t)((by+0xe0u)&get(m,S3K_RAM_CAMERA_Y_MASK)));put(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT,15);
        put(m,S3K_RAM_EVENTS_BG,(uint16_t)(get(m,S3K_RAM_EVENTS_BG)+4u));
        cpu_time(12,8,12,12,16,16,10);                                              /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, and.w, move.w, move.w, addq.w, bra.s */
    }
    if (refresh || state==8u) {
        cpu_time(12,8,12,18);                                                       /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, jsr Draw_PlaneVertBottomUpComplex */
        uint16_t remaining;TRY(s3k_draw_plane_vert_bottom_up_complex(m,draw,S3K_MGZ_BG_DRAW_ARRAY,S3K_RAM_HSCROLL_TABLE-4u,get(m,S3K_RAM_CAMERA_BG_Y_COPY),&remaining));
        cpu_time(remaining&0x8000u?12:10);                                          /* TONGARA-EXTRAS: 68000 time: bpl.w */
        if (remaining&0x8000u) cpu_time(16,10);                                     /* TONGARA-EXTRAS: 68000 time: subq.w, bra.w */
        if (remaining&0x8000u) put(m,S3K_RAM_EVENTS_BG,(uint16_t)(get(m,S3K_RAM_EVENTS_BG)-4u));
    }
    cpu_time(12,8,4,4,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jsr Draw_BG */
    TRY(s3k_draw_bg(m,draw,S3K_MGZ_BG_DRAW_ARRAY,S3K_RAM_HSCROLL_TABLE,32,2));
    cpu_time(12,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr ApplyDeformation */
    TRY(bg_apply(m));
    cpu_time(12,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Apply_FGVScroll */
    TRY(s3k_apply_fg_vscroll(m,S3K_MGZ_FG_VSCROLL_ARRAY,S3K_RAM_HSCROLL_TABLE+0x126u));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Get_BGActualEffectiveDiff */
    TRY(s3k_bg_actual_effective_diff(m));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr ShakeScreen_Setup */
    TRY(s3k_shake_screen_setup(m));
    cpu_time(12,*RAM(m,S3K_RAM_BACKGROUND_COLLISION)?8:10);                         /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (*RAM(m,S3K_RAM_BACKGROUND_COLLISION)) cpu_time(10);                         /* TONGARA-EXTRAS: 68000 time: jmp Go_CheckPlayerRelease */
    else cpu_time(16);                                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,S3K_RAM_BACKGROUND_COLLISION)) return s3k_go_check_player_release(m);
    return S3K_OK;
}
/* MGZ2_BGEventTrigger: return the source's Z/non-Z refresh decision. */
S3kResult s3k_mgz2_bg_trigger(S3kMemory *m,int *refresh) {
    if (!m || !refresh) return S3K_BAD_ARGUMENT;
    *refresh=0;
    cpu_time(12,get(m,S3K_MGZ__UNKEEA2)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (get(m,S3K_MGZ__UNKEEA2)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if (get(m,S3K_MGZ__UNKEEA2)) {*refresh=1;return S3K_OK;}
    uint16_t x=get(m,S3K_RAM_PLAYER_1+16u),y=get(m,S3K_RAM_PLAYER_1+20u),state=get(m,EV(0));
    cpu_time(12,12,12,14);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, jmp */
    if (state!=12u) cpu_time(10);                                                   /* TONGARA-EXTRAS: 68000 time: bra.w */
    if (state==12u) {
        cpu_time(16,8,y<0x800u?10:12);                                              /* TONGARA-EXTRAS: 68000 time: clr.b, cmpi.w, blo.w */
        if (y>=0x800u) cpu_time(8,x<0x3a40u?10:12);                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
        if (y>=0x800u && x>=0x3a40u) cpu_time(16,16);                               /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        else cpu_time(4,16);                                                        /* TONGARA-EXTRAS: 68000 time: moveq, rts */
        *RAM(m,S3K_RAM_BACKGROUND_COLLISION)=0;
        if (y>=0x800u && x>=0x3a40u) {put(m,EV(0),8);*refresh=1;}
    } else if (state==8u) {
        cpu_time(16,8,y>=0x800u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: st, cmpi.w, bhs.s */
        if (y<0x800u) cpu_time(8,x<0x3900u?10:12);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
        if (y<0x800u && x>=0x3900u) cpu_time(16,24,4,10);                           /* TONGARA-EXTRAS: 68000 time: st, clr.l, moveq, bra.s */
        if (y>=0x800u) {                                                            /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,y>=0x900u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w */
            if (y<0x900u) cpu_time(8,x>=0x34c0u?10:12);                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w */
            if (y<0x900u && x<0x34c0u) cpu_time(4);                                 /* TONGARA-EXTRAS: 68000 time: moveq */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        int set=(y<0x800u && x>=0x3900u) || (y>=0x800u && y<0x900u && x<0x34c0u);   /* TONGARA-EXTRAS: 68000 time */
        if (set) cpu_time(12,4,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, moveq, rts */
        else cpu_time(4,16);                                                        /* TONGARA-EXTRAS: 68000 time: moveq, rts */
        *RAM(m,S3K_RAM_BACKGROUND_COLLISION)=255;
        if (y<0x800u) {
            if (x>=0x3900u) {*RAM(m,EV(0xe))=255;s3k_put32(RAM(m,S3K_RAM_HSCROLL_TABLE+0x38u),0);put(m,EV(0),12);*refresh=1;}
        } else if (y<0x900u && x<0x34c0u) {put(m,EV(0),0);*refresh=1;}
    } else if (state==4u) {
        cpu_time(16,8,y>=0x100u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: st, cmpi.w, bhs.s */
        if (y<0x100u) cpu_time(8,x<0x3c00u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (y<0x100u && x>=0x3c00u) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: clr.b */
        cpu_time(8,y<0x80u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (y>=0x80u) cpu_time(8,y>=0x180u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (y>=0x80u && y<0x180u) cpu_time(8,x>=0x3800u?10:8);                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (y>=0x80u && y<0x180u && x<0x3800u) cpu_time(16,4,16);                   /* TONGARA-EXTRAS: 68000 time: clr.w, moveq, rts */
        else cpu_time(4,16);                                                        /* TONGARA-EXTRAS: 68000 time: moveq, rts */
        *RAM(m,S3K_RAM_BACKGROUND_COLLISION)=(y<0x100u && x>=0x3c00u)?0:255;
        if (y>=0x80u && y<0x180u && x<0x3800u) {put(m,EV(0),0);*refresh=1;}
    } else if (!state) {
        cpu_time(16,8,y<0x80u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: clr.b, cmpi.w, blo.s */
        if (y>=0x80u) {                                                             /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,y>=0x180u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if (y<0x180u) cpu_time(8,x<0x3800u?10:8);                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
            if (y<0x180u && x>=0x3800u) cpu_time(4,12,10);                          /* TONGARA-EXTRAS: 68000 time: moveq, move.l, bra.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (y>=0x180u) cpu_time(8,y<0x800u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (y>=0x800u) {                                                            /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,y>=0x900u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if (y<0x900u) cpu_time(8,x<0x34c0u?10:8);                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
            if (y<0x900u && x>=0x34c0u) cpu_time(4,12);                             /* TONGARA-EXTRAS: 68000 time: moveq, move.l */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        *RAM(m,S3K_RAM_BACKGROUND_COLLISION)=0;
        uint32_t code=0;
        if (y>=0x80u && y<0x180u && x>=0x3800u) {state=4;code=S3K_MGZ_BG_MOVE_KNUX;}
        else if (y>=0x800u && y<0x900u && x>=0x34c0u) {state=8;code=S3K_MGZ_BG_MOVE_SONIC;}
        if (code) cpu_time(12,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, clr.w */
        else cpu_time(4,16);                                                        /* TONGARA-EXTRAS: 68000 time: moveq, rts */
        if (code) {put(m,EV(0),state);put(m,EV(2),0);TRY(bg_spawn(m,code));*refresh=1;}
        if (code) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
    } else return S3K_UNMAPPED;
    return S3K_OK;
}
/* Both movement-object entries and their shared fixed-point update. */
S3kResult s3k_mgz2_bg_move(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    if (code!=S3K_MGZ_BG_MOVE_ACTIVE) {
        int sonic=code==S3K_MGZ_BG_MOVE_SONIC;
        if (!sonic && code!=S3K_MGZ_BG_MOVE_KNUX) return S3K_UNMAPPED;
        if (sonic) cpu_time(4,8,8,8,8,16);                                          /* TONGARA-EXTRAS: 68000 time: Obj_MGZ2BGMoveSonic: moveq, move.w, move.w, move.w, move.w, st */
        else cpu_time(4,8,8,8,8,10);                                                /* TONGARA-EXTRAS: 68000 time: Obj_MGZ2BGMoveKnux: moveq, move.w, move.w, move.w, move.w, bra.s */
        cpu_time(12,get(m,EV(0))==(sonic?8u:4u)?10:8);                              /* TONGARA-EXTRAS: 68000 time: loc_51AE6: cmp.w, beq.s */
        int low=get(m,S3K_RAM_PLAYER_1+20u)<=(sonic?0xa80u:0x400u),left=get(m,S3K_RAM_PLAYER_1+16u)<=(sonic?0x36d0u:0x38a0u); /* TONGARA-EXTRAS: 68000 time */
        if (get(m,EV(0))==(sonic?8u:4u)) {                                          /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,low?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_51AF2: cmp.w, bhs.s */
            if (!low) cpu_time(12,left?8:10);                                       /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
            if (low || left) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_51AFE: rts */
            else cpu_time(12,12,12,12,20,20);                                       /* TONGARA-EXTRAS: 68000 time: loc_51B00: move.w, move.w, move.w, move.w, bset, move.l */
        } else cpu_time(12);                                                        /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        if (sonic) o[0x38]=255;
        if (get(m,EV(0))!=(sonic?8u:4u)) return s3k_delete_sprite(m,object);
        if (get(m,S3K_RAM_PLAYER_1+20u)<=(sonic?0xa80u:0x400u) || get(m,S3K_RAM_PLAYER_1+16u)<=(sonic?0x36d0u:0x38a0u)) return S3K_OK;
        s3k_put16(o+0x2e,sonic?0x1d0u:0x220u);s3k_put16(o+0x32,0x6000);
        put(m,S3K_RAM_CAMERA_MIN_X,get(m,S3K_RAM_CAMERA_COPY));*RAM(m,S3K_SETUP_DISABLE_WALL_GRAB)|=128u;
        s3k_put32(o,S3K_MGZ_BG_MOVE_ACTIVE);
    }
    uint16_t old=get(m,EV(2));
    cpu_time(12,12,old<s3k_be16(o+0x2e)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_51B1C: move.w, cmp.w, blo.s */
    if (old>=s3k_be16(o+0x2e)) cpu_time(4,20);                                      /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if (old>=s3k_be16(o+0x2e)) {
        TRY(s3k_play_sfx(m,0x5f,bus?bus:null_bus,user));put(m,S3K_RAM_SCREEN_SHAKE_FLAG,14);
        cpu_time(16,16,20,12);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, bclr, jmp Delete_Current_Sprite */
        put(m,S3K_MGZ_EVENTS_FG_0,0);*RAM(m,S3K_SETUP_DISABLE_WALL_GRAB)&=127u;
        return s3k_delete_sprite(m,object);
    }
    uint16_t next;
    cpu_time(12,12,12,o[0x39]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_51B44: move.w, move.w, tst.b, beq.s */
    if (o[0x39]) cpu_time(4,4,10);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, bra.s */
    if (o[0x39]) next=(uint16_t)(old+1u);
    else {
        uint16_t x=get(m,S3K_RAM_PLAYER_1+16u),y=get(m,S3K_RAM_PLAYER_1+20u);
        cpu_time(12,o[0x38]?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_51B58: tst.b, bne.s */
        if (o[0x38]) cpu_time(8,x<0x3d50u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_51B6C: cmpi.w, blo.s */
        else {                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,y>=0x200u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if (y<0x200u) cpu_time(8,x<0x3cb0u?10:8);                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
            if (y<0x200u && x>=0x3cb0u) cpu_time(10);                               /* TONGARA-EXTRAS: 68000 time: bra.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (o[0x38]?x>=0x3d50u:(y<0x200u && x<0x3cb0u)) cpu_time(16);               /* TONGARA-EXTRAS: 68000 time: loc_51B72: st */
        cpu_time(16,18,16,4);                                                       /* TONGARA-EXTRAS: 68000 time: loc_51B76: move.l, add.l, move.l, swap */
        if (o[0x38]?x>=0x3d50u:(y<0x200u && x<0x3cb0u)) o[0x39]=255;
        uint32_t position=s3k_be32(o+0x34)+s3k_be32(o+0x30);s3k_put32(o+0x34,position);next=(uint16_t)(position>>16);
    }
    cpu_time(12,4,16,16,16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_51B84: move.w, sub.w, sub.w, sub.w, rts */
    put(m,EV(2),next);uint16_t delta=(uint16_t)(next-old);
    put(m,S3K_RAM_PLAYER_1+20u,(uint16_t)(get(m,S3K_RAM_PLAYER_1+20u)-delta));
    put(m,S3K_RAM_PLAYER_2+20u,(uint16_t)(get(m,S3K_RAM_PLAYER_2+20u)-delta));
    return S3K_OK;
}
/* MGZ2_ModifyChunk/sub_517EA: replace two chunks, advancing the shared frame after each. */
S3kResult s3k_mgz2_modify_chunk(S3kMemory *m,uint16_t frame) {
    if (!m) return S3K_BAD_ARGUMENT;
    const uint32_t destinations[]={0xff5880u,0xff7500u};
    for (unsigned i=0;i<2u;i++) {
        if (!i) cpu_time(12,12,18);                                                 /* TONGARA-EXTRAS: 68000 time: lea, lea, bsr.s sub_517EA */
        else cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(12,18,4);                                                          /* TONGARA-EXTRAS: 68000 time: lea, adda.w, moveq */
        for (unsigned j=0;j<8u;j++) cpu_time(20,20,20,20,j<7u?10:14);               /* TONGARA-EXTRAS: 68000 time: move.l four times, dbf */
        cpu_time(4,12,16);                                                          /* TONGARA-EXTRAS: 68000 time: addq.w, move.w, rts */
        const uint8_t *offset,*data;
        uint32_t entry=(uint32_t)(S3K_MGZ_CHUNK_REPLACE_ARRAY+(int32_t)(int16_t)frame);
        TRY(s3k_rom_slice(&m->rom,entry,2,&offset));
        uint32_t source=(uint32_t)(S3K_MGZ_QUAKE_CHUNKS+(int32_t)(int16_t)s3k_be16(offset));
        TRY(s3k_rom_slice(&m->rom,source,128,&data));
        for (unsigned word=0;word<32u;word++) s3k_put32(RAM(m,destinations[i]+4u*word),s3k_be32(data+4u*word));
        frame=(uint16_t)(frame+2u);put(m,EV(6),frame);
    }
    return S3K_OK;
}
/* MGZ2_ChunkEvent: original trigger, seven-frame replacement cadence and clipped row redraws. */
S3kResult s3k_mgz2_chunk_event(S3kMemory *m,S3kTileDraw *draw) {
    if (!m || !draw) return S3K_BAD_ARGUMENT;
    uint16_t state=get(m,EV(4));
    cpu_time(12,14);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jmp */
    if (state<=16u) cpu_time(10);                                                   /* TONGARA-EXTRAS: 68000 time: bra.w */
    else if (state==20u) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (!state) {
        uint16_t x=get(m,S3K_RAM_PLAYER_1+16u),y=get(m,S3K_RAM_PLAYER_1+20u);
        cpu_time(12,12,12,4,4);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, lea, moveq, moveq */
        const uint8_t *records;TRY(s3k_rom_slice(&m->rom,S3K_MGZ_CHUNK_EVENT_ARRAY,36,&records));
        for (unsigned i=0;i<3u;i++) {
            const uint8_t *p=records+12u*i;
            uint16_t left=s3k_be16(p),right=s3k_be16(p+2),high=s3k_be16(p+4),low=s3k_be16(p+6); /* TONGARA-EXTRAS: 68000 time */
            int inside=!(x<left || x>=right || y<high || y>=low),in_x=x>=left && x<right; /* TONGARA-EXTRAS: 68000 time */
            int taken=inside && (i || (get(m,S3K_RAM_SCREEN_SHAKE_FLAG)&0x8000u));  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,x<left?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
            if (x>=left) cpu_time(12,x>=right?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
            if (in_x) cpu_time(12,y<high?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
            if (in_x && y>=high) cpu_time(12,y>=low?10:8);                          /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
            if (inside) cpu_time(8,i?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
            if (inside && !i) cpu_time(12,taken?10:8);                              /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
            if (!taken) cpu_time(8,4,i<2u?10:14);                                   /* TONGARA-EXTRAS: 68000 time: lea, addq.w, dbf */
            if (!taken && i==2u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
            if (taken) cpu_time(12,16,16,20,20);                                    /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, clr.w, move.w, move.w */
            if (x<s3k_be16(p) || x>=s3k_be16(p+2) || y<s3k_be16(p+4) || y>=s3k_be16(p+6)) continue;
            if (!i && !(get(m,S3K_RAM_SCREEN_SHAKE_FLAG)&0x8000u)) continue;
            state=(uint16_t)(4u+4u*i);put(m,EV(4),state);put(m,EV(6),0);put(m,EV(8),0);
            put(m,EV(0xa),s3k_be16(p+8));put(m,EV(0xc),s3k_be16(p+10));
            /* Original trigger falls directly into the first event body. */
            break;
        }
        if (!state) return S3K_OK;
    } else if (state==16u) {
        cpu_time(16,get(m,S3K_RAM_PLAYER_1+16u)<0x2a00u?10:8);                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (get(m,S3K_RAM_PLAYER_1+16u)>=0x2a00u) cpu_time(16,4,10);                /* TONGARA-EXTRAS: 68000 time: clr.w, moveq, bra.s MGZ2_ModifyChunk */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if (get(m,S3K_RAM_PLAYER_1+16u)>=0x2a00u) {put(m,EV(4),0);return s3k_mgz2_modify_chunk(m,0x5c);}
        return S3K_OK;
    } else if (state==20u) return S3K_OK;
    else if (state!=4u && state!=8u && state!=12u) return S3K_UNMAPPED;
    uint16_t frame=get(m,EV(6));
    cpu_time(12,8,frame<0x5cu?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blo.s */
    if (frame>=0x5cu && state==4u) cpu_time(16,16,16,16,16);                        /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, clr.w, move.w, rts */
    if (frame>=0x5cu && state!=4u) cpu_time(8,12,16,16);                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, rts */
    if (frame>=0x5cu) {
        if (state==4u) {put(m,S3K_RAM_SCREEN_SHAKE_FLAG,0);put(m,S3K_MGZ_EVENTS_FG_0,0);put(m,S3K_RAM_CAMERA_MIN_X,0);put(m,EV(4),16);}
        else {put(m,S3K_RAM_CAMERA_MAX_X,0x6000);put(m,EV(4),20);}
        return S3K_OK;
    }
    uint16_t timer=(uint16_t)(get(m,EV(8))-1u);put(m,EV(8),timer);
    cpu_time(16,(timer&0x8000u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (!(timer&0x8000u)) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(timer&0x8000u)) return S3K_OK;
    cpu_time(16,4,18);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bsr.s MGZ2_ModifyChunk */
    put(m,EV(8),6);TRY(s3k_mgz2_modify_chunk(m,frame));
    uint16_t x=(uint16_t)(get(m,EV(0xa))+0x80u),camera=get(m,S3K_RAM_CAMERA_COPY);
    cpu_time(12,8,12,x<camera?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, sub.w, bcs.s */
    if (x>=camera) cpu_time(8,(uint16_t)(x-camera)>=0x1c0u?10:8);                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (x<camera || (uint16_t)(x-camera)>=0x1c0u) cpu_time(16);                     /* TONGARA-EXTRAS: 68000 time: rts */
    if (x<camera || (uint16_t)(x-camera)>=0x1c0u) return S3K_OK;
    cpu_time(12,12,14,14);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, lea, add.w, move.w */
    const uint8_t *record;TRY(s3k_rom_slice(&m->rom,S3K_MGZ_SCREEN_REDRAW_ARRAY+frame,4,&record));
    uint16_t y=(uint16_t)(get(m,EV(0xc))+s3k_be16(record)),remaining=s3k_be16(record+2);
    do {
        uint16_t top=(uint16_t)(get(m,S3K_RAM_CAMERA_Y_COPY)&get(m,S3K_RAM_CAMERA_Y_MASK));
        cpu_time(12,12,4,y<top?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.w, and.w, cmp.w, blo.s */
        if (y>=top) cpu_time(8,4,y>=(uint16_t)(top+0xf0u)?10:8);                    /* TONGARA-EXTRAS: 68000 time: addi.w, cmp.w, bhs.s */
        if (y>=top && y<(uint16_t)(top+0xf0u)) cpu_time(12,4,4,18);                 /* TONGARA-EXTRAS: 68000 time: move.w, moveq, swap, jsr Setup_TileRowDraw */
        if (y>=top && y<(uint16_t)(top+0xf0u)) TRY(s3k_setup_tile_row_draw(m,draw,get(m,EV(0xa)),y,8));
        if (y>=top && y<(uint16_t)(top+0xf0u)) cpu_time(4);                         /* TONGARA-EXTRAS: 68000 time: swap */
        cpu_time(8,remaining?10:14);                                                /* TONGARA-EXTRAS: 68000 time: addi.w, dbf */
        y=(uint16_t)(y+16u);
    } while (remaining--);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static void quake_reset_y(S3kMemory *m) {
    cpu_time(8,12,12,16,16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_516A2: move.w, move.w, move.w, clr.w, rts */
    put(m,S3K_RAM_CAMERA_MAX_Y,0x1000);put(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS,0x1000);put(m,EV(0x10),0);
}
static void quake_retreat(S3kMemory *m) {
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.l */
    quake_reset_y(m);s3k_put32(RAM(m,S3K_RAM_CAMERA_MIN_X),0x6000);
}
/* MGZ2_QuakeEvent and its seven original state entries. */
S3kResult s3k_mgz2_quake_event(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint16_t flag=get(m,S3K_MGZ_EVENTS_FG_2);
    cpu_time(12,flag?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (flag) cpu_time((flag&0x8000u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: bpl.s */
    if (flag&0x8000u) cpu_time(16,s3k_be32(RAM(m,S3K_RAM_NEM_QUEUE))?10:8);         /* TONGARA-EXTRAS: 68000 time: tst.l, bne.s */
    if ((flag&0x8000u) && !s3k_be32(RAM(m,S3K_RAM_NEM_QUEUE))) cpu_time(16);        /* TONGARA-EXTRAS: 68000 time: move.w */
    if (flag) {
        if ((flag&0x8000u) && !s3k_be32(RAM(m,S3K_RAM_NEM_QUEUE))) {flag=255;put(m,S3K_MGZ_EVENTS_FG_2,flag);}
        if (!(flag&0x8000u)) {
            uint16_t y=get(m,S3K_RAM_CAMERA_MIN_Y);
            cpu_time(12,y?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
            if (y) {                                                                /* TONGARA-EXTRAS: 68000 time */
                cpu_time(8,y==0x1e0u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
                if (y!=0x1e0u) cpu_time(4,y>=2u?10:8);                              /* TONGARA-EXTRAS: 68000 time: subq.w, bcc.s */
                if (y<2u) cpu_time(4,12);                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.w */
                if (y!=0x1e0u) cpu_time(12);                                        /* TONGARA-EXTRAS: 68000 time: move.w */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if (y && y!=0x1e0u) {
                if (y<2u) {y=0;put(m,S3K_MGZ_EVENTS_FG_2,0);} else y=(uint16_t)(y-2u);
                put(m,S3K_RAM_CAMERA_MIN_Y,y);
            }
        }
    }
    uint16_t x=get(m,S3K_RAM_PLAYER_1+16u),y=get(m,S3K_RAM_PLAYER_1+20u),state=get(m,EV(0x10));
    cpu_time(12,12,12,14,10);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, jmp, bra.w */
    if (!state) {                                                      /* MGZ2_QuakeEventCheck */
        cpu_time(8,12,4,4);                                                         /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq */
        const uint8_t *records;TRY(s3k_rom_slice(&m->rom,S3K_MGZ_QUAKE_EVENT_ARRAY,36,&records));
        for (unsigned i=0;i<3u;i++) {
            const uint8_t *p=records+12u*i;
            uint16_t left=s3k_be16(p),right=s3k_be16(p+2);                          /* TONGARA-EXTRAS: 68000 time */
            uint16_t high=s3k_be16(p+4),low=s3k_be16(p+6);                          /* TONGARA-EXTRAS: 68000 time */
            int done=*RAM(m,EV(0x12u+i))!=0;                                        /* TONGARA-EXTRAS: 68000 time */
            int in_x=!done && x>=left && x<right;                                   /* TONGARA-EXTRAS: 68000 time */
            int hit=!(done || x<left || x>=right || y<high || y>=low);              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,done?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if (!done) cpu_time(8,x<left?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
            if (!done && x>=left) cpu_time(12,x>=right?10:8);                       /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
            if (in_x) cpu_time(12,y<high?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
            if (in_x && y>=high) cpu_time(12,y>=low?10:8);                          /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
            if (hit) cpu_time(12,12,12,12,12,8,i?10:8);                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, move.w, cmpi.w, bne.s */
            if (hit) cpu_time(12,16);                                               /* TONGARA-EXTRAS: 68000 time: move.w, rts */
            else cpu_time(8,8,4,i<2u?10:14);                                        /* TONGARA-EXTRAS: 68000 time: lea, addq.w, addq.w, dbf */
            if (!hit && i==2u) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: rts */
            if (*RAM(m,EV(0x12u+i)) || x<s3k_be16(p) || x>=s3k_be16(p+2) || y<s3k_be16(p+4) || y>=s3k_be16(p+6)) continue;
            put(m,EV(0x10),(uint16_t)(4u+4u*i));
            put(m,S3K_RAM_CAMERA_MAX_Y,s3k_be16(p+8));put(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS,s3k_be16(p+8));
            put(m,i?S3K_RAM_CAMERA_MIN_X:S3K_RAM_CAMERA_MAX_X,s3k_be16(p+10));break;
        }
        return S3K_OK;
    }
    if (state==16u) {
        cpu_time(16,x>=0x980u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (x<0x980u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
        if (x>=0x980u) quake_reset_y(m);
        return S3K_OK;
    }
    if (state==20u) {
        cpu_time(16,y>=0x100u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (y<0x100u) cpu_time(16,x<0x2f80u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (y<0x100u && x>=0x2f80u) cpu_time(8,12,10);                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bra.s */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if (y<0x100u && x>=0x2f80u) {put(m,S3K_RAM_CAMERA_MAX_X,0x6000);quake_reset_y(m);}return S3K_OK;
    }
    if (state==24u) {
        cpu_time(16,x<0x3200u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (x>=0x3200u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (x<0x3200u) quake_reset_y(m);
        return S3K_OK;
    }
    if (state!=4u && state!=8u && state!=12u) return S3K_UNMAPPED;
    if (state==4u) {
        cpu_time(8,x<0x780u?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
        if (x<0x780u) {quake_retreat(m);return S3K_OK;}
        cpu_time(12,12,get(m,S3K_RAM_CAMERA_MAX_X)>get(m,S3K_RAM_CAMERA_X)?10:8);   /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhi.s */
        if (get(m,S3K_RAM_CAMERA_MAX_X)>get(m,S3K_RAM_CAMERA_X)) cpu_time(16);      /* TONGARA-EXTRAS: 68000 time: rts */
        uint16_t edge=get(m,S3K_RAM_CAMERA_MAX_X);if (edge>get(m,S3K_RAM_CAMERA_X)) return S3K_OK;
        put(m,S3K_RAM_CAMERA_MIN_X,edge);
    } else {
        cpu_time(8,(x>=(state==8u?0x3200u:0x3480u))==(state==12u)?10:8);            /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s or bhs.s */
        if (state==8u && x>=0x3200u) cpu_time(16,10);                               /* TONGARA-EXTRAS: 68000 time: move.w, bra.w */
        if (x>=(state==8u?0x3200u:0x3480u)) {
            if (state==8u) put(m,S3K_RAM_CAMERA_MIN_Y,0x1df);
            quake_retreat(m);return S3K_OK;
        }
        if (state==8u) {
            uint16_t edge=get(m,S3K_RAM_CAMERA_MAX_Y);
            int at_bottom=edge==get(m,S3K_RAM_CAMERA_Y),at_top=edge==get(m,S3K_RAM_CAMERA_MIN_Y); /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,12,at_bottom?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bne.s */
            if (at_bottom) cpu_time(12,at_top?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmp.w, beq.s */
            if (at_bottom && !at_top) cpu_time(12,16);                              /* TONGARA-EXTRAS: 68000 time: move.w, st */
            if (edge==get(m,S3K_RAM_CAMERA_Y) && edge!=get(m,S3K_RAM_CAMERA_MIN_Y)) {
                put(m,S3K_RAM_CAMERA_MIN_Y,edge);*RAM(m,S3K_MGZ_EVENTS_FG_2+1u)=255;
            }
        }
        cpu_time(12,12,get(m,S3K_RAM_CAMERA_MIN_X)<get(m,S3K_RAM_CAMERA_X)?10:8);   /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.s */
        if (get(m,S3K_RAM_CAMERA_MIN_X)<get(m,S3K_RAM_CAMERA_X)) cpu_time(16);      /* TONGARA-EXTRAS: 68000 time: rts */
        uint16_t edge=get(m,S3K_RAM_CAMERA_MIN_X);if (edge<get(m,S3K_RAM_CAMERA_X)) return S3K_OK;
        put(m,S3K_RAM_CAMERA_MAX_X,edge);
    }
    unsigned event=state/4u-1u;*RAM(m,EV(0x12u+event))=255;put(m,EV(0x10),(uint16_t)(state+12u));
    cpu_time(12,16,20,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, st, addi.w, jsr AllocateObject */
    uint32_t object;uint16_t counter;int found;TRY(s3k_allocate_object(m,&object,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (found) {                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        if (event) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, st, st */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (found) {
        s3k_put32(RAM(m,object),S3K_MGZ_OBJ_DRILLING_ROBOTNIK);
        if (event) *RAM(m,object+4u)|=1u;
        put(m,object+16u,event==0?0x8e0u:event==1?0x2fa0u:0x3300u);
        put(m,object+20u,event==0?0x690u:event==1?0x2d0u:0x790u);
        *RAM(m,S3K_RAM_SCREEN_SHAKE_FLAG)=255;*RAM(m,S3K_MGZ_EVENTS_FG_0)=255;
    }
    return S3K_OK;
}
static S3kResult clear_collapse_chunks(S3kMemory *m,uint32_t layout,uint16_t row) {
    uint32_t cursor=(uint32_t)s3k_signed16(get(m,layout+row))+0x79u;
    int32_t step=s3k_signed16((uint16_t)(get(m,layout-8u)-3u));
    cpu_time(12,8,12,4,4);                                                          /* TONGARA-EXTRAS: 68000 time: movea.w, lea, move.w, subq.w, moveq */
    for (unsigned line=0;line<3u;line++) {
        cpu_time(12,12,12,8,line<2u?10:14);                                         /* TONGARA-EXTRAS: 68000 time: loc_51372: clr.b, clr.b, clr.b, adda.w, dbf */
        for (unsigned column=0;column<3u;column++) {TRY(s3k_write8(m,cursor,0));cursor++;}
        cursor=(uint32_t)(cursor+step);
    }
    return S3K_OK;
}
static void collapse_platform(S3kMemory *m,uint32_t address,uint16_t x,uint16_t y,uint32_t scroll) {
    s3k_put32(RAM(m,address),S3K_MGZ_OBJ_MGZ2LEVELCOLLAPSESOLID);put(m,address+16u,x);
    put(m,address+0x2eu,y);s3k_put32(RAM(m,address+0x30u),scroll);
}
/* MGZ2_LevelCollapse: chunk removal, paired platforms and ten falling strips. */
S3kResult s3k_mgz2_level_collapse(S3kMemory *m,uint32_t layout,S3kZ80Bus bus,void *user) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(16,*RAM(m,S3K_RAM_PLAYER_1+5u)>=6u?10:12);                             /* TONGARA-EXTRAS: 68000 time: MGZ2_LevelCollapse: cmpi.b, bhs.w */
    if (*RAM(m,S3K_RAM_PLAYER_1+5u)>=6u) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: locret_514A8: rts */
    if (*RAM(m,S3K_RAM_PLAYER_1+5u)>=6u) return S3K_OK;
    uint16_t shake=get(m,S3K_RAM_SCREEN_SHAKE_FLAG);
    cpu_time(12,(shake&0x8000u)?10:12);                                             /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w */
    if (!(shake&0x8000u)) cpu_time(shake?10:12);                                    /* TONGARA-EXTRAS: 68000 time: bne.w */
    if (shake && !(shake&0x8000u)) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: locret_514A8: rts */
    if (!(shake&0x8000u)) {
        if (shake) return S3K_OK;
        TRY(clear_collapse_chunks(m,layout,0x38));
        cpu_time(8,8,8,12,12,4);                                                    /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, move.w, and.w, moveq */
        uint16_t y=(uint16_t)(get(m,S3K_RAM_CAMERA_Y_COPY)&get(m,S3K_RAM_CAMERA_Y_MASK));
        for (unsigned i=0;i<10u;i++) {
            cpu_time(8,8,20,20,i<9u?10:14);                                         /* TONGARA-EXTRAS: 68000 time: loc_51394: move.w, addq.w, clr.l, clr.l, dbf */
            put(m,S3K_RAM_HSCROLL_TABLE+0x102u+4u*i,y);
            s3k_put32(RAM(m,S3K_RAM_HSCROLL_TABLE+0x13cu+4u*i),0);
            s3k_put32(RAM(m,S3K_RAM_HSCROLL_TABLE+0x164u+4u*i),0);
        }
        uint32_t address;uint16_t counter;int found;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        TRY(s3k_allocate_object(m,&address,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (found) cpu_time(8,12,12,4);                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.l, moveq */
        if (found) {
            uint16_t x=0x3c90;uint32_t scroll=S3K_RAM_HSCROLL_TABLE+0x13cu;
            for (unsigned column=0;column<10u;column++) {
                if (column) cpu_time(10);                                           /* TONGARA-EXTRAS: 68000 time: dbne */
                cpu_time(20,12,12,16,4,20);                                         /* TONGARA-EXTRAS: 68000 time: loc_513BA: move.l, move.w, move.w, move.l, swap, jsr CreateNewSprite4 */
                collapse_platform(m,address,x,0x0790,scroll);
                TRY(s3k_create_new_sprite4(m,&address,&counter,&found));if (!found) break;
                cpu_time(8,20,12,12,16,8,4,8,20);                                   /* TONGARA-EXTRAS: 68000 time: bne.s, move.l, move.w, move.w, move.l, addi.w, swap, addq.l, jsr CreateNewSprite4 */
                collapse_platform(m,address,x,0x05c0,scroll);
                x=(uint16_t)(x+32u);scroll+=4u;
                TRY(s3k_create_new_sprite4(m,&address,&counter,&found));if (!found) break;
            }
            cpu_time(found?14:10);                                                  /* TONGARA-EXTRAS: 68000 time: dbne or bne.s */
        }
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_513FA: st, clr.w, st, move.w */
        *RAM(m,S3K_RAM_SCREEN_SHAKE_FLAG)=255;put(m,EV(6),0);
        *RAM(m,S3K_MGZ__UNKEEA2)=255;put(m,S3K_RAM_SPECIAL_VINT_ROUTINE,4);
    }
    cpu_time(8,8,8,12,12,16,4,4);                                                   /* TONGARA-EXTRAS: 68000 time: loc_5140C: lea, lea, lea, lea, move.w, addq.w, moveq, moveq */
    const uint8_t *delays;TRY(s3k_rom_slice(&m->rom,S3K_MGZ_COLLAPSE_SCROLL_DELAY,20,&delays));
    uint16_t elapsed=get(m,EV(6));put(m,EV(6),(uint16_t)(elapsed+1u));unsigned active=10;
    for (unsigned i=0;i<10u;i++) {
        uint32_t velocity_at=S3K_RAM_HSCROLL_TABLE+0x164u+4u*i;
        uint32_t velocity=s3k_be32(RAM(m,velocity_at));
        cpu_time(8,elapsed>=s3k_be16(delays+2u*i)?8:10);                            /* TONGARA-EXTRAS: 68000 time: loc_5142A: cmp.w, blo.s */
        if (elapsed>=s3k_be16(delays+2u*i)) cpu_time(32);                           /* TONGARA-EXTRAS: 68000 time: addi.l */
        if (elapsed>=s3k_be16(delays+2u*i)) {velocity+=0x500u;s3k_put32(RAM(m,velocity_at),velocity);}
        uint32_t position_at=S3K_RAM_HSCROLL_TABLE+0x13cu+4u*i;
        uint32_t position=s3k_be32(RAM(m,position_at))+velocity;s3k_put32(RAM(m,position_at),position);
        cpu_time(16,20,12,8,(uint16_t)(position>>16)>=0x2e0u?8:10);                 /* TONGARA-EXTRAS: 68000 time: loc_51436: move.l, add.l, move.w, cmpi.w, blo.s */
        if ((uint16_t)(position>>16)>=0x2e0u) cpu_time(8,4);                        /* TONGARA-EXTRAS: 68000 time: move.w, subq.w */
        cpu_time(12,4,8,8,8,i<9u?10:14);                                            /* TONGARA-EXTRAS: 68000 time: loc_5144C: move.w, sub.w, move.w, move.w, addq.w, dbf */
        uint16_t offset=(uint16_t)(position>>16);if (offset>=0x2e0u) {offset=0x2e0;active--;}
        uint16_t y=(uint16_t)(get(m,S3K_RAM_CAMERA_Y_COPY)-offset);
        put(m,S3K_RAM_HSCROLL_TABLE+0x128u+2u*i,y);put(m,S3K_RAM_HSCROLL_TABLE+0x100u+4u*i,y);
    }
    cpu_time(12,4,8,((uint16_t)(get(m,S3K_RAM_LEVEL_FRAME_COUNTER)-1u)&15u)?10:8);  /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, andi.w, bne.s */
    if (!((uint16_t)(get(m,S3K_RAM_LEVEL_FRAME_COUNTER)-1u)&15u)) cpu_time(4,20);   /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if (!((uint16_t)(get(m,S3K_RAM_LEVEL_FRAME_COUNTER)-1u)&15u))
        TRY(s3k_play_sfx(m,S3K_MGZ_SFX_BIG_RUMBLE,bus?bus:null_bus,user));
    cpu_time(4,active?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: loc_51470: tst.w, bne.s */
    if (active) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_514A8: rts */
    if (!active) {
        TRY(clear_collapse_chunks(m,layout,0x2c));put(m,S3K_RAM_SCREEN_SHAKE_FLAG,0);
        cpu_time(16,24,20,16,16,16);                                                /* TONGARA-EXTRAS: 68000 time: clr.w, clr.l, move.w, move.w, addq.w, rts */
        s3k_put32(RAM(m,EV(8)),0);put(m,EV(0xc),get(m,S3K_RAM_CAMERA_COPY));
        put(m,S3K_RAM_SPECIAL_VINT_ROUTINE,12);
        put(m,S3K_SETUP_EVENTS_ROUTINE_FG,(uint16_t)(get(m,S3K_SETUP_EVENTS_ROUTINE_FG)+4u));
    }
    return S3K_OK;
}
/* MGZ2_BGDeform, original lock-on routine. */
S3kResult s3k_mgz2_bg_deform(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint16_t state=get(m,EV(0));
    cpu_time(12,14);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jmp */
    if (state!=12u) cpu_time(10);                                                   /* TONGARA-EXTRAS: 68000 time: bra.w */
    if (state==8u) cpu_time(8,8,10);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bra.s */
    if (state==4u) cpu_time(8,8);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    if (state==4u || state==8u) cpu_time(12,4,12,12,12,4,12,12,12,10);              /* TONGARA-EXTRAS: 68000 time: move.w to bra.s */
    if (state==12u) cpu_time(8,10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
    if (!state) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: moveq */
    if (!state || state==12u) cpu_time(12,12,4,4,4,4,16,4,8,8,4,4,12,16,16,16);     /* TONGARA-EXTRAS: 68000 time: move.w to clr.w */
    if (state==4u || state==8u) {
        uint16_t y=(uint16_t)(get(m,S3K_RAM_CAMERA_Y_COPY)-(state==4u?0x1e0u:0x8f0u)+get(m,EV(2)));
        uint16_t x=(uint16_t)(get(m,S3K_RAM_CAMERA_COPY)-(state==4u?0x3580u:0x3200u));
        put(m,S3K_RAM_CAMERA_BG_Y_COPY,y);put(m,S3K_RAM_CAMERA_BG_X_COPY,x);
        put(m,S3K_RAM_HSCROLL_TABLE+4u,x);put(m,S3K_RAM_HSCROLL_TABLE+0x36u,x);
    } else if (state==0u || state==12u) {
        uint16_t shake=get(m,S3K_SETUP_SCREEN_SHAKE_OFFSET);
        uint16_t y=(uint16_t)(get(m,S3K_RAM_CAMERA_Y_COPY)-shake-(state==12u?0x500u:0u));
        uint32_t part=asr32((uint32_t)y<<16,4),sum=part+part+part;
        put(m,S3K_RAM_CAMERA_BG_Y_COPY,(uint16_t)((sum>>16)+shake));
        put(m,S3K_RAM_CAMERA_BG_X_COPY,0);put(m,S3K_RAM_HSCROLL_TABLE+4u,0);put(m,S3K_RAM_HSCROLL_TABLE+0x36u,0);
    } else return S3K_UNMAPPED;
    int boss=get(m,S3K_SETUP_EVENTS_ROUTINE_FG)==8u;                                /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,16,boss?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, bne.s */
    if (boss) cpu_time(12);                                                         /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(4,4,10,4,14,4,12,8,4);                                                 /* TONGARA-EXTRAS: 68000 time: swap, clr.w, asr.l, move.l, asr.l, move.l, asr.l, lea, moveq */
    for (unsigned i=0;i<8u;i++) cpu_time(4,8,4,8,i<7u?10:14);                       /* TONGARA-EXTRAS: 68000 time: swap, move.w, swap, sub.l, dbf */
    cpu_time(12,get(m,EV(0xe))?10:8);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!get(m,EV(0xe))) cpu_time(32);                                              /* TONGARA-EXTRAS: 68000 time: addi.l */
    cpu_time(16,8,8,4,10,4);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, lea, lea, move.l, asr.l, moveq */
    for (unsigned i=0;i<15u;i++) cpu_time(8,8,4,14,4,8,i<14u?10:14);                /* TONGARA-EXTRAS: 68000 time: move.w, add.l, swap, move.w, swap, add.l, dbf */
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    for (unsigned i=0;i<23u;i++) cpu_time(8,12,i<22u?10:14);                        /* TONGARA-EXTRAS: 68000 time: move.w, add.w, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    uint16_t x=get(m,get(m,S3K_SETUP_EVENTS_ROUTINE_FG)==8u?EV(0xc):S3K_RAM_CAMERA_COPY);
    uint32_t d0=asr32((uint32_t)x<<16,1),d1=asr32(d0,3),d2=asr32(d1,2);
    uint32_t cursor=S3K_RAM_HSCROLL_TABLE+0x36u;
    for (unsigned i=0;i<8u;i++) {cursor-=2u;put(m,cursor,(uint16_t)(d0>>16));d0-=d1;}
    uint32_t cloud=s3k_be32(RAM(m,S3K_RAM_HSCROLL_TABLE+0x38u));
    if (!get(m,EV(0xe))) {cloud+=0x800u;s3k_put32(RAM(m,S3K_RAM_HSCROLL_TABLE+0x38u),cloud);}
    d0=d2;d2=asr32(d2,1);
    const uint8_t *indices,*offsets;
    TRY(s3k_rom_slice(&m->rom,S3K_MGZ_BGDEFORM_INDEX,30,&indices));
    TRY(s3k_rom_slice(&m->rom,S3K_MGZ_BGDEFORM_OFFSET,46,&offsets));
    for (unsigned i=0;i<15u;i++) {
        d0+=cloud;int16_t offset=(int16_t)s3k_be16(indices+2u*i);
        put(m,(uint32_t)(S3K_RAM_HSCROLL_TABLE+8u+(int32_t)offset),(uint16_t)(d0>>16));d0+=d2;
    }
    for (unsigned i=0;i<23u;i++) {
        uint32_t at=S3K_RAM_HSCROLL_TABLE+8u+2u*i;
        put(m,at,(uint16_t)(get(m,at)+s3k_be16(offsets+2u*i)));
    }
    return S3K_OK;
}
/* MGZ1_Deform, Lockon S3/Screen Events.asm. */
S3kResult s3k_mgz1_deform(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(20,12,4,4,12,4,16,8,4);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, swap, clr.w, asr.l, move.l, asr.l, lea, moveq */
    put(m,S3K_RAM_CAMERA_BG_Y_COPY,get(m,S3K_SETUP_SCREEN_SHAKE_OFFSET));
    uint32_t d0=asr32((uint32_t)get(m,S3K_RAM_CAMERA_COPY)<<16,2),d1=asr32(d0,4);
    uint32_t a=S3K_RAM_HSCROLL_TABLE+28u;
    for (unsigned i=0;i<9u;i++) cpu_time(4,8,4,8,i<8u?10:14);                       /* TONGARA-EXTRAS: 68000 time: swap, move.w, swap, sub.l, dbf */
    for (unsigned i=0;i<9u;i++) {a-=2;put(m,a,(uint16_t)(d0>>16));d0-=d1;}
    cpu_time(8,16,32,10,4);                                                         /* TONGARA-EXTRAS: 68000 time: lea, move.l, addi.l, asr.l, moveq */
    uint32_t d2=s3k_be32(RAM(m,S3K_RAM_HSCROLL_TABLE+28u));
    s3k_put32(RAM(m,S3K_RAM_HSCROLL_TABLE+28u),d2+0x500u);
    d0=asr32(d0,1);a=S3K_RAM_HSCROLL_TABLE;
    for (unsigned i=0;i<5u;i++) cpu_time(8,16,4,8,4,8,i<4u?10:14);                  /* TONGARA-EXTRAS: 68000 time: add.l, addi.l, swap, move.w, swap, add.l, dbf */
    for (unsigned i=0;i<5u;i++) {d0+=d2;d2+=0x500u;put(m,a,(uint16_t)(d0>>16));a+=2;d0+=d1;}
    cpu_time(12,20,12,16);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, rts */
    uint16_t last=get(m,a-2u);put(m,a-2u,get(m,a-4u));put(m,a-4u,last);
    return S3K_OK;
}
/* AnimateTiles_MGZ */
S3kResult s3k_mgz_animate_tiles(S3kMemory *m,uint32_t scripts) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,*RAM(m,S3K_RAM_BOSS_FLAG)?12:10);                                   /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
    if (*RAM(m,S3K_RAM_BOSS_FLAG)) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(8);                                                               /* TONGARA-EXTRAS: 68000 time: lea */
    return *RAM(m,S3K_RAM_BOSS_FLAG)?S3K_OK:s3k_animate_tiles_scripts(m,scripts,S3K_RAM_ANIM_COUNTERS);
}
/* Do_ShakeSound */
S3kResult s3k_mgz_shake_sound(S3kMemory *m,S3kZ80Bus bus,void *user) {
    if (!m) return S3K_BAD_ARGUMENT;
    int dying=*RAM(m,S3K_RAM_PLAYER_1+5u)>=6u,flag=get(m,EV(0x16))!=0;              /* TONGARA-EXTRAS: 68000 time */
    int steady=!(get(m,S3K_RAM_SCREEN_SHAKE_FLAG)&0x8000u),off=((uint16_t)(get(m,S3K_RAM_LEVEL_FRAME_COUNTER)-1u)&15u)!=0; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,dying?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (!dying) {                                                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,flag?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!flag) cpu_time(12,steady?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if (!flag && !steady) cpu_time(12,4,8,off?10:8);                            /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, andi.w, bne.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (dying || flag || steady || off) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,S3K_RAM_PLAYER_1+5u)>=6u || get(m,EV(0x16)) || !(get(m,S3K_RAM_SCREEN_SHAKE_FLAG)&0x8000u) ||
        ((uint16_t)(get(m,S3K_RAM_LEVEL_FRAME_COUNTER)-1u)&15u)) return S3K_OK;
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    S3kResult result=s3k_play_sfx(m,S3K_MGZ_SFX_RUMBLE2,bus?bus:null_bus,user);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return result;
}
static S3kResult apply_background(S3kMemory *m) {
    S3kDeformation s={S3K_MGZ_MGZ1_BGDEFORMARRAY,S3K_RAM_HSCROLL_TABLE,0,0,0,0};
    return s3k_apply_deformation(m,&s);
}
/* MGZ1_ScreenInit */
S3kResult s3k_mgz1_screen_init(S3kVdp *v,const S3kTileDraw *draw) {
    if (!v || !v->memory || !draw) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t x,y;put(m,EV(0x16),0);
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: clr.w, jsr Reset_TileOffsetPositionActual */
    TRY(s3k_reset_tile_position_actual(m,&x,&y));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);
}
/* MGZ2_ScreenInit */
S3kResult s3k_mgz2_screen_init(S3kVdp *v,const S3kTileDraw *draw) {
    if (!v || !v->memory || !draw) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t x,y;
    s3k_put32(RAM(m,EV(0x10)),0);s3k_put32(RAM(m,EV(0x14)),0);
    put(m,S3K_MGZ_EVENTS_FG_0,0);put(m,S3K_MGZ_EVENTS_FG_2,0);
    cpu_time(24,24,16,16,18);                                                       /* TONGARA-EXTRAS: 68000 time: clr.l, clr.l, clr.w, clr.w, jsr Reset_TileOffsetPositionActual */
    TRY(s3k_reset_tile_position_actual(m,&x,&y));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);
}
/* MGZ2_ScreenEvent: all three foreground states through native drawing. */
S3kResult s3k_mgz2_screen_event(S3kMemory *m,S3kTileDraw *draw,S3kZ80Bus bus,void *user) {
    if (!m || !draw) return S3K_BAD_ARGUMENT;
    cpu_time(12,16,12,get(m,S3K_MGZ_EVENTS_FG_0)?8:10);                             /* TONGARA-EXTRAS: 68000 time: move.w, add.w, tst.w, beq.s */
    if (get(m,S3K_MGZ_EVENTS_FG_0)) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: st */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Do_ShakeSound */
    put(m,S3K_RAM_CAMERA_Y_COPY,(uint16_t)(get(m,S3K_RAM_CAMERA_Y_COPY)+get(m,S3K_SETUP_SCREEN_SHAKE_OFFSET)));
    if (get(m,S3K_MGZ_EVENTS_FG_0)) *RAM(m,S3K_RAM_SCREEN_SHAKE_FLAG)=255;
    TRY(s3k_mgz_shake_sound(m,bus,user));
    uint16_t state=get(m,S3K_SETUP_EVENTS_ROUTINE_FG);
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    if (!state) {
        cpu_time(12,get(m,S3K_RAM_EVENTS_FG_4)?10:8);                               /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!get(m,S3K_RAM_EVENTS_FG_4)) {
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr MGZ2_QuakeEvent */
            TRY(s3k_mgz2_quake_event(m));
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr MGZ2_ChunkEvent */
            TRY(s3k_mgz2_chunk_event(m,draw));
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: jmp DrawTilesAsYouMove */
            return s3k_draw_tiles_as_you_move(m,draw);
        }
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: clr.w, st, move.w, addq.w */
        put(m,S3K_RAM_EVENTS_FG_4,0);*RAM(m,EV(0x16))=255;put(m,S3K_RAM_SCREEN_SHAKE_FLAG,0x14);
        put(m,S3K_SETUP_EVENTS_ROUTINE_FG,(uint16_t)(get(m,S3K_SETUP_EVENTS_ROUTINE_FG)+4u));state=4;
    }
    if (state==4u) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MGZ2_LevelCollapse */
        TRY(s3k_mgz2_level_collapse(m,draw->layout,bus,user));
        cpu_time(12,(get(m,S3K_RAM_SCREEN_SHAKE_FLAG)&0x8000u)?10:8);               /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (get(m,S3K_RAM_SCREEN_SHAKE_FLAG)&0x8000u) cpu_time(12,8,4,4,10);        /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jmp DrawTilesVDeform */
        else cpu_time(10);                                                          /* TONGARA-EXTRAS: 68000 time: jmp DrawTilesAsYouMove */
        if (get(m,S3K_RAM_SCREEN_SHAKE_FLAG)&0x8000u)
            return s3k_draw_tiles_vdeform(m,draw,S3K_MGZ_FG_VSCROLL_ARRAY,S3K_RAM_HSCROLL_TABLE+0x100u,15,10,0);
        return s3k_draw_tiles_as_you_move(m,draw);
    }
    if (state==8u) {
        cpu_time(16,14,s3k_be32(RAM(m,EV(8)))>=0x50000u?10:8);                      /* TONGARA-EXTRAS: 68000 time: move.l, cmpi.l, bhs.s */
        if (s3k_be32(RAM(m,EV(8)))<0x50000u) cpu_time(16,16);                       /* TONGARA-EXTRAS: 68000 time: addi.l, move.l */
        cpu_time(4,16,10);                                                          /* TONGARA-EXTRAS: 68000 time: swap, add.w, jmp DrawTilesAsYouMove */
        uint32_t speed=s3k_be32(RAM(m,EV(8)));
        if (speed<0x50000u) {speed+=0x800u;s3k_put32(RAM(m,EV(8)),speed);}
        put(m,EV(0xc),(uint16_t)(get(m,EV(0xc))+(uint16_t)(speed>>16)));
        return s3k_draw_tiles_as_you_move(m,draw);
    }
    return S3K_UNMAPPED;
}
/* Obj_MGZ2LevelCollapseSolid: invisible platforms follow per-column V-scroll. */
S3kResult s3k_mgz2_collapse_solid(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user) {
    if (!m || (a0&0xffffffu)<0xff0000u || (a0&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    cpu_time(16,get(m,S3K_SETUP_EVENTS_ROUTINE_FG)==8u?8:10);                       /* TONGARA-EXTRAS: 68000 time: Obj_MGZ2LevelCollapseSolid: cmpi.w, bne.s */
    if (get(m,S3K_SETUP_EVENTS_ROUTINE_FG)==8u) cpu_time(12);                       /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if (get(m,S3K_SETUP_EVENTS_ROUTINE_FG)==8u) return s3k_delete_sprite(m,a0);
    cpu_time(16,12,8,12,16,20,4,4,4,12,12);                                         /* TONGARA-EXTRAS: 68000 time: loc_51818: movea.l, move.w, add.w, move.w, move.b, bset, moveq, moveq, moveq, move.w, jmp SolidObjectFull2 */
    uint32_t scroll=s3k_be32(RAM(m,a0+0x30u));uint8_t hi,lo;
    TRY(s3k_read8(m,scroll,&hi));TRY(s3k_read8(m,scroll+1u,&lo));
    put(m,a0+20u,(uint16_t)(get(m,a0+0x2eu)+(uint16_t)((uint16_t)hi<<8|lo)));
    *RAM(m,a0+7u)=16;*RAM(m,a0+0x2au)|=128u;
    S3kSolidResult result;return s3k_solid_object_full(m,a0,0x1b,0x40,0x40,get(m,a0+16u),1,bus?bus:null_bus,user,&result);
}
/* MGZ1_ScreenEvent */
S3kResult s3k_mgz1_screen_event(S3kMemory *m,S3kTileDraw *draw,S3kZ80Bus bus,void *user) {
    if (!m || !draw) return S3K_BAD_ARGUMENT;
    put(m,S3K_RAM_CAMERA_Y_COPY,(uint16_t)(get(m,S3K_RAM_CAMERA_Y_COPY)+get(m,S3K_SETUP_SCREEN_SHAKE_OFFSET)));
    cpu_time(12,16,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, add.w, jsr Do_ShakeSound */
    TRY(s3k_mgz_shake_sound(m,bus,user));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp DrawTilesAsYouMove */
    return s3k_draw_tiles_as_you_move(m,draw);
}
/* MGZ1_BackgroundInit */
S3kResult s3k_mgz1_background_init(S3kVdp *v,const S3kTileDraw *draw) {
    if (!v || !v->memory || !draw) return S3K_BAD_ARGUMENT;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MGZ1_Deform */
    TRY(s3k_mgz1_deform(v->memory));
    cpu_time(4,4,18);                                                               /* TONGARA-EXTRAS: 68000 time: moveq, moveq, jsr Refresh_PlaneFull */
    TRY(s3k_refresh_plane_full(v,draw,0,0));
    cpu_time(12,8,10);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp ApplyDeformation */
    return apply_background(v->memory);
}
/* MGZ1_BackgroundEvent, including both original act-transition states. */
S3kResult s3k_mgz1_background_event(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint16_t state=get(m,S3K_RAM_EVENTS_BG);
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    if (!state) {                                                       /* MGZ1BGE_Normal */
        cpu_time(12,get(m,S3K_MGZ_EVENTS_FG_5)?8:10);                               /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (get(m,S3K_MGZ_EVENTS_FG_5)) {
            put(m,S3K_MGZ_EVENTS_FG_5,0);
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: clr.w */
            cpu_movem_l(4,8);                                                       /* TONGARA-EXTRAS: 68000 time: movem.l */
            cpu_time(12,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
            TRY(s3k_queue_kos(m,S3K_MGZ_MGZ2_128X128_SECONDARY_KOS,0xff6b00));
            cpu_time(12,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
            TRY(s3k_queue_kos(m,S3K_MGZ_MGZ2_16X16_SECONDARY_KOS,S3K_RAM_BLOCK_TABLE+0xc60u));
            cpu_time(12,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
            TRY(s3k_queue_kos_module(m,S3K_MGZ_MGZ2_8X8_SECONDARY_KOSM,0x4a40));
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
            TRY(s3k_load_plc(m,0x14,0));put(m,S3K_RAM_EVENTS_BG,(uint16_t)(get(m,S3K_RAM_EVENTS_BG)+4u));
            cpu_movem_l(4,12);                                                      /* TONGARA-EXTRAS: 68000 time: movem.l */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: addq.w */
        }
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MGZ1_Deform */
        TRY(s3k_mgz1_deform(m));
        cpu_time(12,8,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr ApplyDeformation */
        TRY(apply_background(m));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp ShakeScreen_Setup */
        return s3k_shake_screen_setup(m);
    }
    if (state!=4u) return S3K_UNMAPPED;
    cpu_time(12,*RAM(m,S3K_RAM_KOS_MODULES_LEFT)?10:12);                            /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if (!*RAM(m,S3K_RAM_KOS_MODULES_LEFT)) {                              /* MGZ1BGE_Transition */
        put(m,S3K_RAM_CURRENT_ZONE,0x201);
        *RAM(m,S3K_RAM_DYNAMIC_RESIZE_ROUTINE)=0;*RAM(m,S3K_RAM_OBJECT_LOAD_ROUTINE)=0;
        *RAM(m,S3K_MGZ_RINGS_MANAGER_ROUTINE)=0;*RAM(m,S3K_RAM_BOSS_FLAG)=0;*RAM(m,S3K_RAM_RESPAWN_KEEP)=0;
        cpu_time(16,16,16,16,16,16,18);                                             /* TONGARA-EXTRAS: 68000 time: move.w, clr.b five times, jsr Clear_Switches */
        TRY(s3k_clear_switches(m));
        cpu_movem_l(4,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Load_Level */
        TRY(s3k_load_level_layout(m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr LoadSolids */
        TRY(s3k_load_solids(m));
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr LoadPalette_Immediate */
        TRY(s3k_load_palette(m,S3K_MGZ_PALID_MGZ2,1));
        cpu_movem_l(4,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(8,8,16,16,16,16,18);                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, sub.w four times, jsr Offset_ObjectsDuringTransition */
        for (unsigned player=0;player<2u;player++) {
            uint32_t a=player?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1;
            put(m,a+16u,(uint16_t)(get(m,a+16u)-0x2e00u));put(m,a+20u,(uint16_t)(get(m,a+20u)-0x600u));
        }
        TRY(s3k_offset_objects_during_transition(m,0x2e00,0x600));
        const uint32_t xs[]={S3K_RAM_CAMERA_X,S3K_RAM_CAMERA_COPY,S3K_RAM_CAMERA_MIN_X,S3K_RAM_CAMERA_MAX_X};
        const uint32_t ys[]={S3K_RAM_CAMERA_Y,S3K_RAM_CAMERA_Y_COPY,S3K_RAM_CAMERA_MIN_Y,S3K_RAM_CAMERA_MAX_Y};
        for (unsigned i=0;i<4u;i++) {put(m,xs[i],(uint16_t)(get(m,xs[i])-0x2e00u));put(m,ys[i],(uint16_t)(get(m,ys[i])-0x600u));}
        put(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS,get(m,S3K_RAM_CAMERA_MAX_Y));
        cpu_time(16,16,16,16,16,16,16,16,20,18);                                    /* TONGARA-EXTRAS: 68000 time: sub.w eight times, move.w, jsr Reset_TileOffsetPositionActual */
        TRY(s3k_reset_tile_position_actual(m,NULL,NULL));
        cpu_time(24,16,16,16,16,16);                                                /* TONGARA-EXTRAS: 68000 time: clr.l, clr.w five times */
        s3k_put32(RAM(m,EV(0x10)),0);put(m,EV(0x14),0);put(m,S3K_MGZ__UNKEEA2,0);
        put(m,S3K_MGZ_EVENTS_FG_0,0);put(m,S3K_MGZ_EVENTS_FG_2,0);put(m,S3K_RAM_EVENTS_BG,0);
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MGZ1_Deform */
    TRY(s3k_mgz1_deform(m));
    cpu_time(12,8,10);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp ApplyDeformation */
    return apply_background(m);                                          /* loc_51268 */
}

/* sub_33C34: twisting paths take ownership without changing ground velocity. */
static S3kResult twisting_loop_attach(S3kMemory *m,uint32_t object,uint32_t player,unsigned bit,S3kZ80Bus bus,void *user) {
    uint8_t *o=RAM(m,object),*p=RAM(m,player);
    cpu_time(16,(p[42]&8u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: sub_33C34: btst, beq.s */
    if (p[42]&8u) cpu_time(12,16);                                                  /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    if (p[42]&8u) *RAM(m,(0xffff0000u|get(m,player+66u))+42u)&=(uint8_t)~(1u<<(bit&7u));
    put(m,player+66u,(uint16_t)object);
    int air=(p[42]&2u)!=0;                                                          /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,16,air?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_33C44: move.w, btst, beq.s */
    if (air) cpu_time(16,12,4,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.l, movea.l, jsr Player_TouchFloor */
    if (p[42]&2u) {put(m,player+24u,0);TRY(s3k_player_touch_floor(m,player,bus?bus:null_bus,user));}
    if (air) cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: movea.l */
    cpu_time(20,20,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: loc_33C62: bset, bclr, bset, rts */
    p[42]=(uint8_t)((p[42]|8u)&~2u);o[42]|=(uint8_t)(1u<<(bit&7u));return S3K_OK;
}
/* sub_33CAC; the selector is local legacy state shared by the two player calls. */
static S3kResult twisting_loop_player(S3kMemory *m,uint32_t object,uint32_t player,unsigned scratch,uint16_t buttons,uint32_t *selector,S3kZ80Bus bus,void *user) {
    uint8_t *o=RAM(m,object),*p=RAM(m,player),*s=o+scratch;unsigned bit=*selector&7u;
    cpu_time(12,(o[42]&(1u<<bit))?10:12);                                           /* TONGARA-EXTRAS: 68000 time: sub_33CAC: btst, bne.w */
    if (!(o[42]&(1u<<bit))) {
        cpu_time(12,s[4]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (s[4]) cpu_time(16,s[4]!=1u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
        if (s[4]==1u) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: bclr */
        if (s[4]) cpu_time(12,4,24,24,12,20,4,24,24,16);                            /* TONGARA-EXTRAS: 68000 time: loc_33CC6: move.w, ext.l, lsl.l, add.l, move.w, addi.w, ext.l, lsl.l, add.l, rts */
        if (s[4]) {
            if (!--s[4]) p[46]&=(uint8_t)~1u;
            s3k_put32(p+16,s3k_be32(p+16)+(uint32_t)((int32_t)(int16_t)get(m,player+24u)*256));
            uint16_t velocity=get(m,player+26u);put(m,player+26u,(uint16_t)(velocity+0x38u));
            s3k_put32(p+20,s3k_be32(p+20)+(uint32_t)((int32_t)(int16_t)velocity*256));return S3K_OK;
        }
        uint16_t radius=(uint16_t)(p[30]+0x24u),x=(uint16_t)(get(m,player+16u)-get(m,object+16u)+radius);
        int c1=x<(uint16_t)(radius*2u);                                             /* TONGARA-EXTRAS: 68000 time */
        int c2=c1 && (uint16_t)(get(m,player+20u)-get(m,object+20u))<0x20u;         /* TONGARA-EXTRAS: 68000 time */
        int c3=c2 && !p[46];                                                        /* TONGARA-EXTRAS: 68000 time */
        int c4=c3 && !get(m,S3K_RAM_DEBUG_PLACEMENT);                               /* TONGARA-EXTRAS: 68000 time */
        int c5=c4 && !(p[42]&2u);                                                   /* TONGARA-EXTRAS: 68000 time */
        int c6=c5 && (p[38]&0x7fu)==0x40u;                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,12,8,12,12,4,4,4,c1?12:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_33CE6: moveq, move.b, addi.w, move.w, sub.w, add.w, add.w, cmp.w, bhs.w */
        if (c1) cpu_time(12,12,8,c2?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmpi.w, bhs.s */
        if (c2) cpu_time(12,c3?8:10);                                               /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (c3) cpu_time(12,c4?8:10);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (c4) cpu_time(16,c5?8:10);                                               /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (c5) cpu_time(12,8,8,c6?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, cmpi.w, bne.s */
        if (c6) cpu_time(24,8,12,8,18);                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, sub.w, move.w, bsr.w sub_33C34 */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: locret_33D88: rts */
        if (x>=(uint16_t)(radius*2u)||(uint16_t)(get(m,player+20u)-get(m,object+20u))>=0x20u||p[46]||get(m,S3K_RAM_DEBUG_PLACEMENT)||(p[42]&2u)||(p[38]&0x7fu)!=0x40u) return S3K_OK;
        s3k_put32(s,s3k_be32(p+20));s3k_put16(s,(uint16_t)(s3k_be16(s)-get(m,object+20u)));
        TRY(twisting_loop_attach(m,object,player,bit,bus,user));p[38]=0xc0;p[4]&=(uint8_t)~1u;s[5]=0x80;
        cpu_time(16,20,16,12,12,get(m,player+16u)>=get(m,object+16u)?8:10);         /* TONGARA-EXTRAS: 68000 time: move.b, bclr, move.b, move.w, sub.w, bcs.s */
        if (get(m,player+16u)>=get(m,object+16u)) cpu_time(16,20,16);               /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.b */
        cpu_time(20,20,20,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_33D70: bset, bset, bset, move.b, rts */
        if (get(m,player+16u)>=get(m,object+16u)) {p[38]=0x40;p[4]|=1u;s[5]=0;}
        p[4]|=2u;p[46]|=0x42;p[32]=0;return S3K_OK;
    }
    int release=get(m,S3K_RAM_DEBUG_PLACEMENT)!=0;
    cpu_time(12,release?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: loc_33D8A: tst.w, bne.w */
    if (!release) cpu_time(8,(buttons&0x70u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: andi.w, beq.s */
    if (!release && (buttons&0x70u)) {
        cpu_time(16,20,20,16,16,16,20,12,12,get(m,player+16u)>=get(m,object+16u)?12:10);/* TONGARA-EXTRAS: 68000 time: move.b, bset, bset, move.b, move.w, move.w, bset, move.w, sub.w, bcs.w */
        if (get(m,player+16u)>=get(m,object+16u)) cpu_time(16,20,10);               /* TONGARA-EXTRAS: 68000 time: neg.w, bclr, bra.w */
        s[4]=8;p[46]|=1u;p[42]|=2u;p[64]=0;put(m,player+24u,0xf800);put(m,player+26u,0xfe00);p[42]|=1u;
        if (get(m,player+16u)>=get(m,object+16u)) {put(m,player+24u,0x800);p[42]&=(uint8_t)~1u;}
        release=1;
    }
    if (!release) {
        int16_t speed=(int16_t)get(m,player+28u);unsigned magnitude=speed<0?(unsigned)(-(int32_t)speed):(unsigned)speed;
        cpu_time(12,speed<0?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_33DDC: move.w, bpl.s */
        if (speed<0) cpu_time(4,8,magnitude>=0x400u?10:8);                          /* TONGARA-EXTRAS: 68000 time: neg.w, cmpi.w, bhs.s */
        if (speed<0 && magnitude<0x400u) cpu_time(16,10);                           /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
        if (speed>=0) cpu_time(8,magnitude>=0x400u?10:8);                           /* TONGARA-EXTRAS: 68000 time: loc_33DF2: cmpi.w, bhs.s */
        if (speed>=0 && magnitude<0x400u) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: move.w */
        if (magnitude<0x400u) {speed=speed<0?-0x400:0x400;put(m,player+28u,(uint16_t)speed);}
        int exiting=(uint16_t)(get(m,player+20u)-get(m,object+20u))>=get(m,object+0x3cu);
        magnitude=speed<0?(unsigned)(-(int32_t)speed):(unsigned)speed;
        cpu_time(12,12,12,exiting?12:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_33DFE: move.w, sub.w, cmp.w, blo.w */
        cpu_time(12,speed<0?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
        if (speed<0) cpu_time(4,8,magnitude>=0xc00u?8:10);                          /* TONGARA-EXTRAS: 68000 time: neg.w, cmpi.w, blo.s */
        if (speed<0 && magnitude>=0xc00u) cpu_time(16,16,10);                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bra.s */
        if (speed>=0) cpu_time(8,magnitude>=0xc00u?8:10);                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (speed>=0 && magnitude>=0xc00u) cpu_time(16,16);                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
        if (magnitude>=0xc00u) {put(m,player+28u,speed<0?0xf400:0xc00);put(m,player+26u,0xc00);}
        uint32_t advance=(uint32_t)((int32_t)(int16_t)get(m,player+26u)*192),position=s3k_be32(s)+advance;
        if (!exiting) s3k_put32(s,position);
        if (exiting) cpu_time(12,4,20,4,8,8,14,4,4);                                /* TONGARA-EXTRAS: 68000 time: loc_33E3C: move.w, ext.l, lsl.l, move.l, add.l, add.l, add.l, swap, moveq */
        else cpu_time(12,4,20,4,8,8,20,4,4,8);                                      /* TONGARA-EXTRAS: 68000 time: loc_33EEC: move.w, ext.l, lsl.l, move.l, add.l, add.l, add.l, moveq, moveq, move.w */
        cpu_mulu(0x155,4);                                                          /* TONGARA-EXTRAS: 68000 time: mulu.w */
        uint16_t phase=(uint16_t)((((position>>16)&65535u)*0x155u)>>8);int32_t sine,cosine;
        cpu_time(24,4,12,20);                                                       /* TONGARA-EXTRAS: 68000 time: lsr.l, move.w, add.b, jsr GetSineCosine */
        TRY(s3k_sine_cosine(&m->rom,(uint8_t)(phase+s[5]),&sine,&cosine));
        cpu_time(4,12,12,4,12);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, asr.w, add.w, moveq, move.b */
        cpu_muls((int16_t)cosine,0);                                                /* TONGARA-EXTRAS: 68000 time: muls.w */
        cpu_time(22,4,12);                                                          /* TONGARA-EXTRAS: 68000 time: asr.w, add.w, move.w */
        int32_t curve=s3k_signed16((uint16_t)cosine);
        uint16_t new_x=(uint16_t)(get(m,object+16u)+(int32_t)asr32((uint32_t)curve,3)+(int32_t)asr32((uint32_t)(curve*p[30]),8));
        put(m,player+16u,new_x);
        if (exiting) release=1;
        else {
            cpu_time(8,12,12,4,20,8,(uint8_t)phase>=0x80u?10:8);                    /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, moveq, andi.w, cmpi.b, bhs.s */
            if ((uint8_t)phase<0x80u) cpu_time(20);                                 /* TONGARA-EXTRAS: 68000 time: ori.w */
            cpu_time(8,4,8);                                                        /* TONGARA-EXTRAS: 68000 time: loc_33F4A: subi.b, neg.b, andi.w */
            cpu_divu((uint8_t)(0u-(uint8_t)((uint8_t)phase-0x40u)),11,4);           /* TONGARA-EXTRAS: 68000 time: divu.w */
            cpu_time(22,4,12,12);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, jmp Perform_Player_DPLC */
            put(m,player+20u,(uint16_t)(s3k_be16(s)+get(m,object+20u)));put(m,player+10u,(uint16_t)(get(m,player+10u)&0x7fffu));
            if ((uint8_t)phase<0x80u) put(m,player+10u,(uint16_t)(get(m,player+10u)|0x8000u));
            uint8_t index=(uint8_t)(0u-(uint8_t)((uint8_t)phase-0x40u));uint8_t frame;TRY(s3k_read8(m,0x33f6cu+index/11u,&frame));p[34]=frame;
            return s3k_perform_player_dplc_legacy_selector(m,player,frame,selector);
        }
    }
    cpu_time(16,(o[42]&1u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_33E7A: btst, beq.s */
    if (o[42]&1u) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: addi.b */
    cpu_time(20,16,16,16,20,16,20,20,20,16);                                        /* TONGARA-EXTRAS: 68000 time: loc_33E88: bclr, move.b, move.b, move.w, bclr, bclr, bclr, bclr, andi.w, rts */
    if (o[42]&1u) p[38]=(uint8_t)(p[38]+0x80u);
    p[42]&=(uint8_t)~(4u|8u);p[30]=0x13;p[31]=9;put(m,player+32u,1);o[42]&=(uint8_t)~(1u<<bit);p[46]&=(uint8_t)~0x42u;put(m,player+10u,(uint16_t)(get(m,player+10u)&0x7fffu));return S3K_OK;
}
S3kResult s3k_mgz_twisting_loop(S3kMemory *m,uint32_t object,int initialize,S3kZ80Bus bus,void *user) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    if (initialize) cpu_time(4,12,14,12,20);                                        /* TONGARA-EXTRAS: 68000 time: Obj_MGZTwistingLoop: moveq, move.b, lsl.w, move.w, move.l */
    cpu_time(8,8,4,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: loc_33C86: lea, lea, moveq, move.w, bsr.s sub_33CAC */
    uint8_t *o=RAM(m,object);if (initialize) {put(m,object+0x3cu,(uint16_t)(o[44]<<4));s3k_put32(o,0x33c86);}
    uint32_t selector=3;TRY(twisting_loop_player(m,object,S3K_RAM_PLAYER_1,0x30,get(m,S3K_LEVEL_CTRL_1_LOGICAL),&selector,bus,user));
    cpu_time(8,8,4,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, addq.b, move.w, bsr.s sub_33CAC */
    selector=(selector&0xffffff00u)|((selector+1u)&255u);
    TRY(twisting_loop_player(m,object,S3K_RAM_PLAYER_2,0x36,get(m,S3K_LEVEL_CTRL_2_LOGICAL),&selector,bus,user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,object);
}
