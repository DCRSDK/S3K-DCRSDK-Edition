/* Carnival Night Act1 miniboss, original lock-on logic and quirks. */
#include "s3k_cnz_miniboss.h"
#include "dcrsdk_extras.h"
#include "s3k_cnz.h"
#include "s3k_rom_symbols.h"
#include "s3k_scenery.h"
#define ROM(name) S3K_CNZB_##name
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do {S3kResult r_=(e);if(r_!=S3K_OK)return r_;} while(0)
typedef struct {S3kZ80Bus bus;void *user;uint32_t object;} BossHost;
static uint16_t w(const uint8_t *o,unsigned off){return s3k_be16(o+off);}
static void put(uint8_t *o,unsigned off,uint16_t value){s3k_put16(o+off,value);}
static uint16_t mw(S3kMemory *m,uint32_t a){return s3k_be16(RAM(m,a));}
static void mp(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
static S3kResult read_word(S3kMemory *m,uint32_t a,uint16_t *value){uint8_t hi,lo;TRY(s3k_read8(m,a,&hi));TRY(s3k_read8(m,a+1,&lo));*value=(uint16_t)(hi<<8|lo);return S3K_OK;}
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter);
static S3kResult wait(S3kMemory *m,uint32_t object,BossHost *h){uint16_t c=0;return s3k_object_wait(m,&object,&c,callback,h);}
static S3kResult multi(S3kMemory *m,uint32_t object,BossHost *h){uint16_t c=0;int changed;return s3k_animate_raw_multi_delay(m,&object,0,1,&c,callback,h,&changed);}
static S3kResult raw(S3kMemory *m,uint32_t object,BossHost *h){uint16_t c=0;return s3k_animate_raw(m,&object,&c,callback,h);}
static S3kResult faster(S3kMemory *m,uint32_t object,BossHost *h){uint16_t c=0;int changed;return s3k_animate_raw_get_faster(m,&object,&c,callback,h,&changed);}
static void move(S3kMemory *m,uint32_t object){s3k_move_sprite2((S3kObject *)(void *)RAM(m,object));}
static S3kResult setup(S3kMemory *m,uint32_t object,uint32_t table,unsigned type){return s3k_set_up_obj_attributes(m,object,&table,type);}
static S3kResult child(S3kMemory *m,uint32_t object,uint32_t table,uint32_t *result,int *made){
    uint32_t first;uint16_t counter;int found;
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: the port finds the child slot first */
    S3kResult e=s3k_allocate_object_after(m,object,&first,&counter,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: counted again */
    TRY(e);
    unsigned count;TRY(s3k_create_child1_normal(m,object,&table,&count));if(result)*result=first;if(made)*made=count!=0;return S3K_OK;
}
static S3kResult pal_start(S3kMemory *m,uint32_t table,int terminate){const uint8_t *p;TRY(s3k_rom_slice(&m->rom,table,8,&p));for(unsigned i=0;i<8;i++)RAM(m,ROM(Palette_rotation_data))[i]=p[i];if(terminate)mp(m,ROM(Palette_rotation_data)+8,0);return S3K_OK;}
static S3kResult pal_custom(void *user,S3kMemory *m,uint32_t code,uint32_t entry){
    BossHost *h=user;if(code!=ROM(CNZMiniboss_MakeTimedSparks))return S3K_UNMAPPED;
    cpu_time(12,20,20,8,12);                                                        /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.l, lea, jmp CreateChild1_Normal */
    const uint8_t *p;TRY(s3k_rom_slice(&m->rom,ROM(PalSPtr_CNZMinibossSparks),8,&p));for(unsigned i=0;i<8;i++)RAM(m,entry)[i]=p[i];return child(m,h->object,ROM(Child1_CNZMinibossTimedSparks),NULL,NULL);
}
static void swing_setup(uint8_t *o){put(o,62,0x60);put(o,26,0x60);put(o,64,8);o[56]&=254u;}
static S3kResult boss_player_hit(S3kMemory *m,uint8_t *o){
    cpu_time(12,o[40]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(o[40])cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if(o[40])return S3K_OK;
    unsigned was=o[56]&4u;o[56]|=4u;
    cpu_time(20,was?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: bset, bne.s */
    if(!was){                                                                       /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,20,(o[56]&8u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: addq.b, move.b, bset, bne.s */
        if(!(o[56]&8u))cpu_time(16,24,24,12,8,20,20);                               /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.l, lea, lea, move.l, move.l */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(!was){o[41]++;o[58]=16;was=o[56]&8u;o[56]|=8u;if(!was){o[5]=8;s3k_put32(o+48,ROM(AniRaw_CNZMinibossOpening));s3k_put32(o+52,ROM(Obj_CNZMinibossOpenGo));TRY(pal_start(m,ROM(PalSPtr_CNZMinibossOpen),0));}}
    cpu_time(16,(uint8_t)(o[58]-1u)&128u?8:10);                                     /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if((uint8_t)(o[58]-1u)&128u)cpu_time(20,20);                                    /* TONGARA-EXTRAS: 68000 time: bclr, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    o[58]--;if(o[58]&128u){o[56]&=251u;o[40]=o[37];}return S3K_OK;
}
static S3kResult boss_top_hit(S3kMemory *m,uint32_t object,BossHost *h){
    uint8_t *o=RAM(m,object);
    cpu_time(12,o[68]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(!o[68])cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if(!o[68])return S3K_OK;
    cpu_time(12,o[32]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(!o[32]){                                                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,o[69]==1u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: subq.b, beq.s */
        if(o[69]==1u)cpu_time(20,20,24,16,16,8,20);                                 /* TONGARA-EXTRAS: 68000 time: move.l, bset, move.l, move.w, st, lea, jsr CreateChild1_Normal */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(!o[32]){o[69]--;if(!o[69]){s3k_put32(o,ROM(Wait_FadeToLevelMusic));o[42]|=128u;s3k_put32(o+52,ROM(Obj_CNZMinibossEnd));mp(m,ROM(Normal_palette_line_2)+20,0x20);RAM(m,ROM(Events_fg_5))[0]=255;TRY(child(m,object,ROM(Child1_CNZMinibossExplosion),NULL,NULL));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp BossDefeated_StopTimer */
        return s3k_boss_defeated(m,object,1,h->bus,h->user);}
        cpu_time(20,16,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: bset, move.b, moveq, jsr Play_SFX */
        o[42]|=64u;o[32]=32;TRY(s3k_play_sfx(m,(uint8_t)ROM(sfx_BossHit),h->bus,h->user));}
    cpu_time(4,16,(o[32]&1u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, btst, bne.s */
    if(!(o[32]&1u))cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(18,8,12,8,12,8,12,8,12,8,12,8,12,16);                                  /* TONGARA-EXTRAS: 68000 time: bsr.w CNZMiniboss_BossFlash: lea to rts */
    cpu_time(16,o[32]!=1u?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if(o[32]==1u)cpu_time(20,16);                                                   /* TONGARA-EXTRAS: 68000 time: bclr, clr.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    TRY(s3k_copy_word_data(m,ROM(word_6E146),ROM(word_6E150)+((o[32]&1u)?0u:10u),5));o[32]--;if(!o[32]){o[42]&=191u;o[68]=0;}return S3K_OK;
}
static S3kResult parent(S3kMemory *m,uint32_t object,BossHost *h){
    uint8_t *o=RAM(m,object);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr CNZMiniboss_Index */
    switch(o[5]){
    case 0:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,object,ROM(ObjDat_CNZMiniboss),1));
        cpu_time(16,16,20,16,16,24,8,12);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bset, move.w, move.w, move.l, lea, jmp CreateChild1_Normal */
        o[41]=6;o[69]=4;o[56]|=8u;put(o,26,0x80);put(o,46,0x11f);s3k_put32(o+52,ROM(Obj_CNZMinibossGo2));TRY(child(m,object,ROM(Child1_CNZMinibossMakeTop),NULL,NULL));break;
    case 2:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move(m,object);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,object,h));break;
    case 4:case 6:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        int turned;TRY(s3k_swing(m,object,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move(m,object);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,object,h));break;}
    case 8:case 12:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawMultiDelay */
        TRY(multi(m,object,h));break;
    case 10:
        cpu_time(16,(o[42]&64u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if(o[42]&64u)cpu_time(16,20,24,24);                                         /* TONGARA-EXTRAS: 68000 time: move.b, bclr, move.l, move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(o[42]&64u){o[5]=12;o[56]&=191u;s3k_put32(o+48,ROM(AniRaw_CNZMinibossClosing));s3k_put32(o+52,ROM(Obj_CNZMinibossCloseGo));}break;
    case 14:
        cpu_time(16,16,(uint8_t)(o[67]-1u)&128u?10:8);                              /* TONGARA-EXTRAS: 68000 time: addq.w, subq.b, bmi.s */
        if((uint8_t)(o[67]-1u)&128u)cpu_time(20);                                   /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        put(o,20,(uint16_t)(w(o,20)+1));o[67]--;if(o[67]&128u)o[5]=o[66];break;
    default:return S3K_UNMAPPED;
    }
    uint16_t scroll=mw(m,ROM(Events_bg)+4);
    cpu_time(18,12,12,scroll!=w(o,60)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: bsr.w CNZMiniboss_MoveDown: move.w, cmp.w, beq.s */
    if(scroll!=w(o,60))cpu_time(12,20,16,16);                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, move.b */
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: rts, jsr Run_PalRotationScript */
    if(scroll!=w(o,60)){put(o,60,scroll);o[66]=o[5];o[5]=14;o[67]=31;}
    TRY(s3k_run_pal_rotation_script(m,pal_custom,h));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w CNZMiniboss_CheckPlayerHit */
    TRY(boss_player_hit(m,o));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w CNZMiniboss_CheckTopHit */
    TRY(boss_top_hit(m,object,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,object);
}
static S3kResult child_touch(S3kMemory *m,uint32_t object){uint8_t *o=RAM(m,object);uint32_t parent=(uint32_t)s3k_signed16(w(o,70));
    cpu_time(12,16,(RAM(m,parent)[42]&128u)?10:12);                                 /* TONGARA-EXTRAS: 68000 time: Child_DrawTouch_Sprite: movea.w, btst, bne.w */
    if(RAM(m,parent)[42]&128u)return s3k_go_delete_sprite(m,object);
    return s3k_draw_and_touch_sprite(m,object);}
static S3kResult coil(S3kMemory *m,uint32_t object,uint32_t code){
    uint8_t *o=RAM(m,object);
    if(code==ROM(Obj_CNZMinibossCoil))cpu_time(20,16,16,20,16);                     /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b, bclr, rts */
    if(code==ROM(Obj_CNZMinibossCoil)){s3k_put32(o,ROM(Obj_CNZMinibossCoilClose));o[40]=0x1a;o[41]=0x70;o[56]&=251u;return S3K_OK;}
    uint8_t *p=RAM(m,(uint32_t)s3k_signed16(w(o,70)));
    if(code==ROM(Obj_CNZMinibossCoilOpen)){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
        TRY(s3k_refresh_child_position(m,object));
        cpu_time(12,16,(p[42]&128u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if(p[42]&128u)cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        if(p[42]&128u)return s3k_delete_sprite(m,object);
        cpu_time(16,(p[56]&64u)?12:10);                                             /* TONGARA-EXTRAS: 68000 time: btst, beq.w */
        if(!(p[56]&64u))return coil(m,object,ROM(Obj_CNZMinibossCoil));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Add_SpriteToCollisionResponseList */
        return s3k_add_sprite_to_collision_list(m,object);}
    cpu_time(12,16,(p[42]&128u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
    if(p[42]&128u)cpu_time(12);                                                     /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if(p[42]&128u)return s3k_delete_sprite(m,object);
    cpu_time(16,(p[56]&64u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if(p[56]&64u)cpu_time(20,16,16);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.b, rts */
    if(p[56]&64u){s3k_put32(o,ROM(Obj_CNZMinibossCoilOpen));o[40]=0xa9;return S3K_OK;}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,object));
    cpu_time(12,12,o[40]?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: movea.w, tst.b, bne.s */
    if(!o[40]){                                                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20,(o[56]&4u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: bset, bne.s */
        if(!(o[56]&4u)){                                                            /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,16,(p[56]&4u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.b, btst, bne.s */
            if(!(p[56]&4u))cpu_time(20,16,16);                                      /* TONGARA-EXTRAS: 68000 time: move.b, clr.b, subq.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(!o[40]){unsigned was=o[56]&4u;o[56]|=4u;if(!was){o[58]=16;if(!(p[56]&4u)){p[37]=p[40];p[40]=0;p[41]--;}}
        cpu_time(16,(uint8_t)(o[58]-1u)&128u?12:10);                                /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.w */
        if(!((uint8_t)(o[58]-1u)&128u))cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: rts */
        if((uint8_t)(o[58]-1u)&128u)cpu_time(20,20);                                /* TONGARA-EXTRAS: 68000 time: bclr, move.b */
        o[58]--;if(!(o[58]&128u))return S3K_OK;o[56]&=251u;o[40]=o[37];}
    cpu_time(16,12);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, jmp Add_SpriteToCollisionResponseList */
    o[41]=0x70;return s3k_add_sprite_to_collision_list(m,object);
}
static S3kResult sparks(S3kMemory *m,uint32_t object,uint32_t code,BossHost *h){
    uint8_t *o=RAM(m,object);
    if(code==ROM(loc_6DEDE))cpu_time(20,16,16);                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.b, rts */
    if(code==ROM(loc_6DEDE)){s3k_put32(o,ROM(loc_6DEEC));o[40]=0xaa;return S3K_OK;}
    if(code==ROM(loc_6DEEC))cpu_time(20);                                           /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    if(code==ROM(loc_6DEEC)){TRY(s3k_refresh_child_position(m,object));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Add_SpriteToCollisionResponseList */
        return s3k_add_sprite_to_collision_list(m,object);}
    if(code==ROM(Obj_CNZMinibossTimedSparks))cpu_time(8,20);                        /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
    if(code==ROM(Obj_CNZMinibossTimedSparks)){TRY(setup(m,object,ROM(ObjDat3_CNZMinibossSpark),3));
        cpu_time(20,20,24,24,12,o[44]?8:10);                                        /* TONGARA-EXTRAS: 68000 time: bset, move.l, move.l, move.l, tst.b, beq.s */
        if(o[44])cpu_time(24,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        o[43]|=32u;s3k_put32(o,ROM(Obj_Wait));s3k_put32(o+52,ROM(Obj_CNZMinibossTimedSparksGo));s3k_put32(o+48,ROM(AniRaw_CNZMinibossTimedSparkLeft));if(o[44]){s3k_put32(o+48,ROM(AniRaw_CNZMinibossTimedSparkRight));put(o,46,2);}return S3K_OK;}
    if(code==ROM(Obj_CNZMinibossTimedSparksMain)){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
        TRY(s3k_refresh_child_position(m,object));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(multi(m,object,h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
        TRY(wait(m,object,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite */
        return child_touch(m,object);}
    if(code==ROM(Obj_CNZMinibossSparks))cpu_time(8,20);                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
    if(code==ROM(Obj_CNZMinibossSparks)){TRY(setup(m,object,ROM(ObjDat3_CNZMinibossSpark),3));
        cpu_time(20,20,4,12,4,30,16);                                               /* TONGARA-EXTRAS: 68000 time: bset, move.l, moveq, move.b, add.w, move.l, rts */
        o[43]|=32u;s3k_put32(o,ROM(Obj_CNZMinibossSparksMain));const uint8_t *p;TRY(s3k_rom_slice(&m->rom,0x6df88u+o[44]*2u,4,&p));s3k_put32(o+48,s3k_be32(p));return S3K_OK;}
    uint8_t *p=RAM(m,(uint32_t)s3k_signed16(w(o,70)));
    cpu_time(12,16,(p[56]&64u)?12:10);                                              /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.w */
    if(!(p[56]&64u))cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if(!(p[56]&64u))return s3k_delete_sprite(m,object);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,object));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
    TRY(multi(m,object,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite */
    return child_touch(m,object);
}
static S3kResult debris(S3kMemory *m,uint32_t object){uint8_t *o=RAM(m,object);
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(setup(m,object,ROM(ObjDat_CNZMinibossDebris),1));
    cpu_time(20,4,12,22,8,22,20);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, move.w, lsr.w, move.b, jsr Refresh_ChildPosition */
    s3k_put32(o,ROM(Obj_FlickerMove));const uint8_t *p;TRY(s3k_rom_slice(&m->rom,ROM(byte_6E022)+o[44],2,&p));put(o,66,s3k_be16(p));TRY(s3k_rom_slice(&m->rom,ROM(CNZMinibossDebris_Frames)+(o[44]>>1),1,&p));o[34]=*p;TRY(s3k_refresh_child_position(m,object));
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Set_IndexedVelocity */
    return s3k_set_indexed_velocity(m,object,0);}
static S3kResult scroll_control(S3kMemory *m,uint32_t object){
    uint8_t *o=RAM(m,object);uint32_t bg=ROM(Events_bg);uint16_t phase=o[5];
    cpu_time(4,12,14,10);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, jmp, bra.w */
    if(!phase)cpu_time(8,12,12,16,12,8,8,12,12,8,12,8,12,16);                       /* TONGARA-EXTRAS: 68000 time: Obj_CNZMinibossScrollInit: lea to addq.b */
    if(!phase){uint16_t ptr,width;TRY(read_word(m,S3K_RAM_LAYOUT_HEADER+8u+20u,&ptr));uint32_t row=(uint32_t)s3k_signed16(ptr);uint8_t chunk;TRY(s3k_read8(m,row+0x63,&chunk));TRY(read_word(m,S3K_RAM_LAYOUT_HEADER,&width));TRY(s3k_write8(m,row+(uint32_t)(0u-width)+0x63u,chunk));uint32_t layout=S3K_RAM_LAYOUT_HEADER+10u;TRY(read_word(m,layout,&ptr));row=(uint32_t)s3k_signed16(ptr);TRY(s3k_read8(m,row+4u,&chunk));TRY(read_word(m,layout-8u,&width));row+=width;TRY(s3k_write8(m,row+4u,chunk));row+=width;TRY(s3k_write8(m,row+4u,chunk));o[5]+=4;phase=4;}
    if(phase==4u){                                                                  /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,mw(m,ROM(Events_fg_5))?10:8);                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if(!mw(m,ROM(Events_fg_5))){                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,14,s3k_be32(RAM(m,bg+12))>=0x40000u?10:8);                  /* TONGARA-EXTRAS: 68000 time: move.l, cmpi.l, bhs.s */
            if(s3k_be32(RAM(m,bg+12))<0x40000u)cpu_time(16,16);                     /* TONGARA-EXTRAS: 68000 time: addi.l, move.l */
            cpu_time(24,16);                                                        /* TONGARA-EXTRAS: 68000 time: add.l, rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(mw(m,ROM(Events_fg_5)))cpu_time(16,16);                                  /* TONGARA-EXTRAS: 68000 time: clr.w, addq.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(phase==4u){if(!mw(m,ROM(Events_fg_5))){uint32_t speed=s3k_be32(RAM(m,bg+12));if(speed<0x40000u){speed+=0x200u;s3k_put32(RAM(m,bg+12),speed);}s3k_put32(RAM(m,bg+8),s3k_be32(RAM(m,bg+8))+speed);return S3K_OK;}mp(m,ROM(Events_fg_5),0);o[5]+=4;phase=8;}
    if(phase==8u){                                                                  /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,8,8,(mw(m,bg+8)&255u)<4u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, cmpi.w, blo.s */
        cpu_time((mw(m,bg+8)&255u)>=4u?16:16);                                      /* TONGARA-EXTRAS: 68000 time: move.l or addq.b */
        if((mw(m,bg+8)&255u)>=4u)cpu_time(24,16);                                   /* TONGARA-EXTRAS: 68000 time: add.l, rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(phase==8u){if((mw(m,bg+8)&255u)>=4u){s3k_put32(RAM(m,bg+8),s3k_be32(RAM(m,bg+8))+s3k_be32(RAM(m,bg+12)));return S3K_OK;}o[5]+=4;phase=12;}
    if(phase==12u){                                                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,14,s3k_be32(RAM(m,bg+12))>0x10000u?8:10);                       /* TONGARA-EXTRAS: 68000 time: move.l, cmpi.l, bls.s */
        if(s3k_be32(RAM(m,bg+12))>0x10000u)cpu_time(16,16,24,16);                   /* TONGARA-EXTRAS: 68000 time: subi.l, move.l, add.l, rts */
        if(s3k_be32(RAM(m,bg+12))<=0x10000u)cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: addq.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(phase==12u){uint32_t speed=s3k_be32(RAM(m,bg+12));if(speed>0x10000u){speed-=0x400u;s3k_put32(RAM(m,bg+12),speed);s3k_put32(RAM(m,bg+8),s3k_be32(RAM(m,bg+8))+speed);return S3K_OK;}o[5]+=4;phase=16;}
    if(phase==16u){                                                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,8,8,(mw(m,bg+8)&255u)<4u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, cmpi.w, blo.s */
        if((mw(m,bg+8)&255u)>=4u)cpu_time(16,24,16);                                /* TONGARA-EXTRAS: 68000 time: move.l, add.l, rts */
        if((mw(m,bg+8)&255u)<4u)cpu_time(12,16,16,16,12,8,12,4,4);                  /* TONGARA-EXTRAS: 68000 time: move.w to moveq */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(phase==16u && (mw(m,bg+8)&255u)<4u){                                         /* TONGARA-EXTRAS: 68000 time */
        for(unsigned i=0;i<7u;i++)cpu_time(8,8,i<6u?10:14);                         /* TONGARA-EXTRAS: 68000 time: move.b, adda.w, dbf */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: addq.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(phase==16u){uint16_t offset=mw(m,bg+8)&255u;if(offset>=4u){s3k_put32(RAM(m,bg+8),s3k_be32(RAM(m,bg+8))+s3k_be32(RAM(m,bg+12)));return S3K_OK;}mp(m,bg+8,offset);mp(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS,0x1000);RAM(m,S3K_RAM_BACKGROUND_COLLISION)[0]=255;mp(m,0xffffeec2u,(uint16_t)(mw(m,0xffffeec2u)+4u));uint16_t ptr,width;TRY(read_word(m,S3K_RAM_LAYOUT_HEADER+8u,&ptr));TRY(read_word(m,S3K_RAM_LAYOUT_HEADER,&width));uint32_t row=(uint32_t)(s3k_signed16(ptr)+0x67);for(unsigned i=0;i<7;i++,row+=width)TRY(s3k_write8(m,row,0));o[5]+=4;phase=20;}
    if(phase==20u){                                                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,mw(m,bg+8)>=0x1c0u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(mw(m,bg+8)<0x1c0u)cpu_time(16,24,16);                                    /* TONGARA-EXTRAS: 68000 time: move.l, add.l, rts */
        if(mw(m,bg+8)>=0x1c0u)cpu_time(16,12);                                      /* TONGARA-EXTRAS: 68000 time: st, jmp Delete_Current_Sprite */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(phase==20u){if(mw(m,bg+8)<0x1c0u){s3k_put32(RAM(m,bg+8),s3k_be32(RAM(m,bg+8))+s3k_be32(RAM(m,bg+12)));return S3K_OK;}RAM(m,ROM(Events_fg_5))[0]=255;return s3k_delete_sprite(m,object);}return S3K_UNMAPPED;
}
static int range_hit(const uint8_t *p,uint16_t x,uint16_t y,int16_t dx,uint16_t width,int16_t dy,uint16_t height){uint16_t left=(uint16_t)(w(p,16)+(uint16_t)dx),top=(uint16_t)(w(p,20)+(uint16_t)dy);return x>=left && x<(uint16_t)(left+width) && y>=top && y<(uint16_t)(top+height);}
static int top_base_hit(S3kMemory *m,uint8_t *o,uint16_t x,uint16_t y){uint8_t *p=RAM(m,(uint32_t)s3k_signed16(w(o,70)));
    uint16_t bx=w(p,16),by=w(p,20);int open=(p[56]&64u)!=0;                         /* TONGARA-EXTRAS: 68000 time */
    int b1=x>=(uint16_t)(bx-24u),b2=b1 && x<(uint16_t)(bx+24u),b3=b2 && y>=(uint16_t)(by-16u),b4=b3 && y<(uint16_t)(by+16u); /* TONGARA-EXTRAS: 68000 time */
    int c1=x>=(uint16_t)(bx-12u),c2=c1 && x<(uint16_t)(bx+12u),c3=c2 && y>=(uint16_t)(by+16u),c4=c3 && y<(uint16_t)(by+16u+(open?56u:24u)); /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,8,12,8,4,b1?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: movea.w, lea, move.w, add.w, cmp.w, blo.s */
    if(b1)cpu_time(8,4,b2?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bhs.s */
    if(b2)cpu_time(12,8,4,b3?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, add.w, cmp.w, blo.s */
    if(b3)cpu_time(8,4,b4?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, blo.s */
    if(!b4){                                                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,16,open?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: lea, btst, beq.s */
        if(open)cpu_time(8);                                                        /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(12,8,4,c1?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, add.w, cmp.w, blo.s */
        if(c1)cpu_time(8,4,c2?8:10);                                                /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bhs.s */
        if(c2)cpu_time(12,8,4,c3?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, add.w, cmp.w, blo.s */
        if(c3)cpu_time(8,4,c4?10:8);                                                /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, blo.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(b4 || c4){                                                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,open?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(open)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: st */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    (void)b4;(void)c4;                                                              /* TONGARA-EXTRAS: 68000 time */
    int hit=range_hit(p,x,y,-24,48,-16,32) || range_hit(p,x,y,-12,24,16,(p[56]&64u)?56:24);if(hit && (p[56]&64u))p[68]=255;return hit;}
static int player_bounce(S3kMemory *m,uint8_t *o){
    for(unsigned i=0;i<2;i++){uint8_t *p=RAM(m,i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: lea */
        if(!i)cpu_time(18);                                                         /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6E1A8 */
        cpu_time(12,(w(p,26)&0x8000u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if(w(p,26)&0x8000u)cpu_time(16,p[32]!=2u?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if(!(w(p,26)&0x8000u) || p[32]!=2u){                                        /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,16);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, rts */
            if(!i)cpu_time(8);                                                      /* TONGARA-EXTRAS: 68000 time: bne.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!(w(p,26)&0x8000u) || p[32]!=2u)continue;
        uint16_t left=(uint16_t)(w(p,16)-16u),upper=(uint16_t)(w(p,20)-16u),ty=(uint16_t)(w(o,20)+12u);
        int c1=w(o,16)>=left;                                                       /* TONGARA-EXTRAS: 68000 time */
        int c2=c1 && w(o,16)<(uint16_t)(left+32u);                                  /* TONGARA-EXTRAS: 68000 time */
        int c3=c2 && ty>=upper;                                                     /* TONGARA-EXTRAS: 68000 time */
        int c4=c3 && ty<(uint16_t)(upper+32u);                                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,8,12,8,4,c1?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addi.w, move.w, subi.w, cmp.w, blo.s */
        if(c1)cpu_time(8,4,c2?8:10);                                                /* TONGARA-EXTRAS: 68000 time: addi.w, cmp.w, bhs.s */
        if(c2)cpu_time(12,8,4,c3?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, cmp.w, blo.s */
        if(c3)cpu_time(8,4,c4?8:10);                                                /* TONGARA-EXTRAS: 68000 time: addi.w, cmp.w, bhs.s */
        if(!c4){                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,16);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, rts */
            if(!i)cpu_time(8);                                                      /* TONGARA-EXTRAS: 68000 time: bne.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(w(o,16)<left || w(o,16)>=(uint16_t)(left+32u) || ty<upper || ty>=(uint16_t)(upper+32u))continue;
        int pneg=(w(p,24)&0x8000u)!=0,oneg=(w(o,24)&0x8000u)!=0;                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,pneg?10:8,12);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s, tst.w */
        if(!pneg){                                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(oneg?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: bpl.s */
            if(oneg)cpu_time(10);                                                   /* TONGARA-EXTRAS: 68000 time: bra.w */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(oneg?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: bmi.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(pneg!=oneg)cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w */
        if((w(p,24)^w(o,24))&0x8000u)put(o,24,(uint16_t)(0u-w(o,24)));
        cpu_time(12,(w(o,26)&0x8000u)?10:12,4,16);                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w, moveq, rts */
        if(!i){                                                                     /* TONGARA-EXTRAS: 68000 time */
            cpu_time((w(o,26)&0x8000u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(!(w(o,26)&0x8000u))cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!(w(o,26)&0x8000u))return 1;
    }return 0;
}
static S3kResult block_explosion(S3kMemory *m,uint32_t object){
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
    uint32_t effect;int made;TRY(child(m,object,ROM(Child1_CNZMinibossExplosion),&effect,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(made)cpu_time(16,12,8,8,12,12,8,8,12);                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.w, andi.w, addi.w, move.w, move.w, andi.w, addi.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(made){uint8_t *e=RAM(m,effect);e[44]=6;put(e,16,(uint16_t)((mw(m,ROM(Events_bg))&0xffe0u)+16u));put(e,20,(uint16_t)((mw(m,ROM(Events_bg)+2)&0xffe0u)+16u));}return S3K_OK;}
static void displace(S3kMemory *m,uint8_t *o){
    unsigned standing=o[42]&0x18u;                                                  /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,8,standing?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
    if(standing)cpu_time(20,(standing&8u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
    if(standing&8u)cpu_time(8,20,20);                                               /* TONGARA-EXTRAS: 68000 time: lea, bclr, bset */
    if(standing)cpu_time(20,(standing&16u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
    if(standing&16u)cpu_time(8,20,20);                                              /* TONGARA-EXTRAS: 68000 time: lea, bclr, bset */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    for(unsigned i=0;i<2;i++){unsigned bit=8u<<i;if(o[42]&bit){o[42]&=(uint8_t)~bit;uint8_t *p=RAM(m,i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);p[42]=(uint8_t)((p[42]&~8u)|2u);}}}
static S3kResult top_main(S3kMemory *m,uint32_t object,BossHost *h){
    uint8_t *o=RAM(m,object);uint8_t *p=RAM(m,(uint32_t)s3k_signed16(w(o,70)));
    cpu_time(12,16,(p[42]&128u)?10:12);                                             /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.w */
    if(p[42]&128u)cpu_time(8,20);                                                   /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
    if(p[42]&128u){uint32_t effect;TRY(child(m,object,ROM(Child1_CNZMinibossExplosion),&effect,NULL));
        cpu_time(16,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, clr.b, jsr Displace_PlayerOffObject */
        RAM(m,effect)[44]=6;o[40]=0;displace(m,o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
        return s3k_go_delete_sprite(m,object);}
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr MoveSprite2 */
    uint16_t previous_x=w(o,16);move(m,object);
    cpu_time(4,4,4,8,20);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, moveq, moveq, move.w, jsr SolidObjectFull */
    S3kSolidResult solid;TRY(s3k_solid_object_full(m,object,19,12,8,previous_x,0,h->bus,h->user,&solid));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
    TRY(raw(m,object,h));
    int left=(w(o,24)&0x8000u)!=0;int16_t distance;uint8_t angle;
    cpu_time(12,left?10:8,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s, moveq, jsr ObjCheckRightWallDist or ObjCheckLeftWallDist */
    TRY(s3k_object_wall_distance(m,object,left?0xfff0:0x10,left,0,&distance,&angle));
    cpu_time(4,distance<0?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w */
    if(distance<0){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        uint32_t effect;int made;TRY(child(m,object,ROM(Child1_CNZBounceEffect),&effect,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(made){                                                                   /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,(w(o,24)&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
            if(!(w(o,24)&0x8000u))cpu_time(20);                                     /* TONGARA-EXTRAS: 68000 time: bset */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,16,(w(o,24)&0x8000u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: moveq, neg.w, bmi.s */
        if(w(o,24)&0x8000u)cpu_time(4);                                             /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(made && !(w(o,24)&0x8000u))RAM(m,effect)[4]|=1u;
        put(o,24,(uint16_t)(0u-w(o,24)));uint16_t x=(uint16_t)(w(o,16)+((w(o,24)&0x8000u)?16u:0xfff0u));
        cpu_time(12,8,x<=0x3200u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: add.w, cmpi.w, bls.s */
        if(x>0x3200u){                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,x>=0x3380u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if(x<0x3380u)cpu_time(12,20,18);                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bsr.w CNZMiniboss_BlockExplosion */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(x>0x3200u && x<0x3380u){mp(m,ROM(Events_bg),x);mp(m,ROM(Events_bg)+2,w(o,20));TRY(block_explosion(m,object));}
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;}
    uint16_t probe=(uint16_t)(w(o,16)+(left?0xfff0u:16u));int beyond=left?probe<0x3200u:probe>=0x3380u;
    cpu_time(12,8,8,beyond?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, addi.w or subi.w, cmpi.w, bhs.w or blo.w */
    if(!beyond)cpu_time(12,18);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w CNZMinibossTop_CheckHitBase */
    int based=!beyond && top_base_hit(m,o,probe,w(o,20));
    if(!beyond)cpu_time(based?10:12);                                               /* TONGARA-EXTRAS: 68000 time: bne.w */
    if(beyond || based)cpu_time(16,16);                                             /* TONGARA-EXTRAS: 68000 time: neg.w, rts */
    if(!beyond && !based && !left)cpu_time(10);                                     /* TONGARA-EXTRAS: 68000 time: bra.w */
    if(beyond || based){put(o,24,(uint16_t)(0u-w(o,24)));return S3K_OK;}
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w CNZMinibossTop_CheckPlayerBounce */
    int bounced=player_bounce(m,o);
    cpu_time(bounced?10:12);                                                        /* TONGARA-EXTRAS: 68000 time: bne.w */
    if(bounced)cpu_time(16,16);                                                     /* TONGARA-EXTRAS: 68000 time: neg.w, rts */
    if(bounced){put(o,26,(uint16_t)(0u-w(o,26)));return S3K_OK;}
    int up=(w(o,26)&0x8000u)!=0;
    cpu_time(12,up?10:8,20);                                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s, jsr ObjCheckFloorDist or ObjCheckCeilingDist */
    TRY(s3k_object_floor_distance(m,object,0,up,&distance,&angle));
    cpu_time(4,distance<0?10:(up?8:12));                                            /* TONGARA-EXTRAS: 68000 time: tst.w, bmi */
    if(distance<0){
        cpu_time(12,4,16,(w(o,26)&0x8000u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: move.w, moveq, neg.w, bmi.s */
        if(w(o,26)&0x8000u)cpu_time(4);                                             /* TONGARA-EXTRAS: 68000 time: neg.w */
        put(o,26,(uint16_t)(0u-w(o,26)));uint16_t y=(uint16_t)(w(o,20)+((w(o,26)&0x8000u)?8u:0xfff8u));
        int a1=w(o,16)>0x3200u;                                                     /* TONGARA-EXTRAS: 68000 time */
        int a2=a1 && w(o,16)<0x3380u;                                               /* TONGARA-EXTRAS: 68000 time */
        int a3=a2 && y>=0x300u;                                                     /* TONGARA-EXTRAS: 68000 time */
        int a4=a3 && y<0x3380u;                                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,8,a1?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: add.w, cmpi.w, bls.s */
        if(a1)cpu_time(8,a2?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(a2)cpu_time(8,a3?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(a3)cpu_time(8,a4?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(a4)cpu_time(12,12,18);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bsr.w CNZMiniboss_BlockExplosion */
        if(w(o,16)>0x3200u && w(o,16)<0x3380u && y>=0x300u && y<0x3380u){mp(m,ROM(Events_bg),w(o,16));mp(m,ROM(Events_bg)+2,y);TRY(block_explosion(m,object));}
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;}
    uint16_t y=(uint16_t)(w(o,20)+(up?0xfff8u:8u));int boundary=up?(y<=mw(m,S3K_RAM_CAMERA_Y) || y<=0x240u):(y>=(uint16_t)(mw(m,S3K_RAM_CAMERA_Y)+0xe0u) || y>0x380u);
    int edge=up?y<=mw(m,S3K_RAM_CAMERA_Y):y>=(uint16_t)(mw(m,S3K_RAM_CAMERA_Y)+0xe0u); /* TONGARA-EXTRAS: 68000 time */
    if(up)cpu_time(12,12,4,12,edge?10:12);                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, subq.w, cmp.w, bls.w */
    if(!up)cpu_time(12,12,4,12,8,4,edge?10:12);                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, move.w, addi.w, cmp.w, bhs.w */
    if(!edge)cpu_time(8,boundary?10:12);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bls.w or bhi.w */
    if(!boundary)cpu_time(18);                                                      /* TONGARA-EXTRAS: 68000 time: bsr.w CNZMinibossTop_CheckHitBase */
    if(boundary || top_base_hit(m,o,w(o,16),y)){
        if(!boundary)cpu_time(10);                                                  /* TONGARA-EXTRAS: 68000 time: bne.w */
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: neg.w, rts */
        put(o,26,(uint16_t)(0u-w(o,26)));}
    else {
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: bne.w, rts */
    }
    return S3K_OK;
}
static S3kResult top(S3kMemory *m,uint32_t object,BossHost *h){uint8_t *o=RAM(m,object);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr CNZMinibossTop_Index */
    switch(o[5]){
    case 0:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,object,ROM(ObjDat3_CNZMinibossTop),3));
        cpu_time(16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.b, rts */
        o[31]=16;o[30]=8;break;
    case 2:{uint8_t *p=RAM(m,(uint32_t)s3k_signed16(w(o,70)));
        cpu_time(12,16,(p[56]&2u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if(!(p[56]&2u))cpu_time(12);                                                /* TONGARA-EXTRAS: 68000 time: jmp Refresh_ChildPosition */
        if(p[56]&2u)cpu_time(16,24,24,16);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.l, rts */
        if(!(p[56]&2u))TRY(s3k_refresh_child_position(m,object));else{o[5]=4;s3k_put32(o+48,ROM(AniRaw_CNZMinibossTop));s3k_put32(o+52,ROM(Obj_CNZMinibossTopGo));}break;}
    case 4:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
        TRY(s3k_refresh_child_position(m,object));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawGetFaster */
        TRY(faster(m,object,h));break;
    case 6:TRY(top_main(m,object,h));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,object);
}
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){
    (void)counter;BossHost *h=user;uint8_t *o=RAM(m,*object);
    switch(code){
    case ROM(Obj_CNZMinibossGo):{
        cpu_time(20,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, moveq, jsr Play_Music */
        s3k_put32(o,ROM(Obj_CNZMinibossStart));TRY(s3k_play_music(m,(uint8_t)ROM(mus_Miniboss),h->bus,h->user));
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, jsr AllocateObject */
        RAM(m,ROM(Current_music)+1)[0]=(uint8_t)ROM(mus_Miniboss);uint32_t child_object;uint16_t c;int found;TRY(s3k_allocate_object(m,&child_object,&c,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(found)s3k_put32(RAM(m,child_object),ROM(Obj_CNZMinibossScrollControl));
        return S3K_OK;}
    case ROM(Obj_CNZMinibossGo2):
        cpu_time(16,16,20,16,24,10,8,12,12,16,20,16);                               /* TONGARA-EXTRAS: 68000 time: move.b, clr.w, bset, move.w, move.l, bra.w, SetUp_CNZMinibossSwing */
        o[5]=4;put(o,26,0);o[56]|=2u;put(o,46,0x90);s3k_put32(o+52,ROM(Obj_CNZMinibossGo3));swing_setup(o);return S3K_OK;
    case ROM(Obj_CNZMinibossGo3):
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
        put(o,24,0x100);put(o,46,0x9f); /* fall through */
    case ROM(Obj_CNZMinibossCloseGo):
        cpu_time(16,24,20,12,8,20,20,12,24,16);                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.l, bclr, lea, lea, move.l, move.l, clr.w, move.l, rts */
        o[5]=6;s3k_put32(o+52,ROM(Obj_CNZMinibossChangeDir));o[56]&=247u;TRY(pal_start(m,ROM(PalSPtr_CNZMinibossNormal),1));s3k_put32(RAM(m,ROM(Palette_rotation_custom)),ROM(CNZMiniboss_MakeTimedSparks));return S3K_OK;
    case ROM(Obj_CNZMinibossChangeDir):
        cpu_time(16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: neg.w, move.w, rts */
        put(o,24,(uint16_t)(0u-w(o,24)));put(o,46,0x13f);return S3K_OK;
    case ROM(Obj_CNZMinibossOpenGo):
        cpu_time(16,24,20,16,8,12);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.l, bset, move.b, lea, jmp CreateChild1_Normal */
        o[5]=10;s3k_put32(o+52,ROM(Obj_CNZMinibossChangeDir));o[56]|=64u;o[59]=127;return child(m,*object,ROM(Child1_CNZCoilOpenSparks),NULL,NULL);
    case ROM(Obj_CNZMinibossEnd):{
        cpu_time(20,16,20,24,8,12);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, st, bset, move.l, lea, jmp CreateChild6_Simple */
        s3k_put32(o,ROM(Obj_Wait));m->ram[0xfaa8]=255;o[56]|=16u;s3k_put32(o+52,ROM(Obj_CNZMinibossEndGo));uint32_t table=ROM(Child6_CNZMinibossMakeDebris);unsigned made;return s3k_create_child6_simple(m,*object,&table,&made);}
    case ROM(Obj_CNZMinibossEndGo):
        cpu_time(20,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, clr.b, jsr AfterBoss_Cleanup */
        s3k_put32(o,ROM(Obj_EndSignControlAwaitStart));RAM(m,S3K_RAM_BOSS_FLAG)[0]=0;TRY(s3k_after_boss_cleanup(m));
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jmp Load_PLC_Raw */
        return s3k_load_plc_raw(m,ROM(PLC_EndSignStuff));
    case ROM(Obj_CNZMinibossTopGo):
        cpu_time(16,24,16,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.w, move.w, rts */
        o[5]=6;s3k_put32(o+48,ROM(AniRaw_CNZMinibossTop2));put(o,24,0x200);put(o,26,0x200);return S3K_OK;
    case ROM(Obj_CNZMinibossTimedSparksGo):
        cpu_time(20,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.l, rts */
        s3k_put32(o,ROM(Obj_CNZMinibossTimedSparksMain));put(o,46,0x7f);s3k_put32(o+52,ROM(Go_Delete_Sprite));return S3K_OK;
    case ROM(Go_Delete_Sprite):return s3k_go_delete_sprite(m,*object);
    default:return S3K_UNMAPPED;
    }
}
S3kResult s3k_cnz_miniboss_objects_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=1;BossHost h={bus,user,object};uint8_t *o=RAM(m,object);
    switch(code){
    case ROM(Obj_CNZMiniboss):
        cpu_time(8,12,mw(m,S3K_RAM_CAMERA_X)<0x31e0?8:10);                          /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bls.s */
        if(mw(m,S3K_RAM_CAMERA_X)<0x31e0)cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: rts */
        if(mw(m,S3K_RAM_CAMERA_X)<0x31e0)return S3K_OK;
        cpu_time(20,16,12,8,12,16,16,20,16,24,4,20);                                /* TONGARA-EXTRAS: 68000 time: move.w to jsr Play_Music */
        mp(m,ROM(Camera_stored_max_X_pos),mw(m,S3K_RAM_CAMERA_MAX_X));mp(m,S3K_RAM_CAMERA_MIN_Y,0x1c0);mp(m,S3K_RAM_CAMERA_MIN_X,0x31e0);mp(m,S3K_RAM_CAMERA_MAX_X,0x3260);mp(m,S3K_RAM_CAMERA_MAX_Y,0x2b8);mp(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS,0x2b8);s3k_put32(o,ROM(Obj_Wait));put(o,46,120);s3k_put32(o+52,ROM(Obj_CNZMinibossGo));TRY(s3k_play_music(m,(uint8_t)ROM(cmd_FadeOut),bus,user));
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Load_PLC */
        RAM(m,S3K_RAM_BOSS_FLAG)[0]=1;TRY(s3k_load_plc(m,0x5d,0));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp PalLoad_Line1 */
        {uint32_t table=ROM(Pal_CNZMiniboss);return s3k_pal_load_line1(m,&table);}
    case ROM(Obj_CNZMinibossStart):return parent(m,object,&h);
    case ROM(Obj_CNZMinibossScrollControl):return scroll_control(m,object);
    case ROM(Obj_CNZMinibossTop):return top(m,object,&h);
    case ROM(Obj_CNZMinibossCoil):case ROM(Obj_CNZMinibossCoilClose):case ROM(Obj_CNZMinibossCoilOpen):return coil(m,object,code);
    case ROM(loc_6DEDE):case ROM(loc_6DEEC):case ROM(Obj_CNZMinibossTimedSparks):case ROM(Obj_CNZMinibossTimedSparksMain):case ROM(Obj_CNZMinibossSparks):case ROM(Obj_CNZMinibossSparksMain):return sparks(m,object,code,&h);
    case ROM(Obj_CNZMinibossDebris):return debris(m,object);
    case ROM(Obj_CNZMinibossBounceEffect):
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,object,ROM(ObjDat3_CNZMbossBounceEffect),3));
        cpu_time(20,20,16,16,(o[4]&1u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: bset, move.l, move.w, btst, beq.s */
        if(o[4]&1u)cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(24,24,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.l, rts */
        o[43]|=32u;s3k_put32(o,ROM(AnimateRaw_DrawTouch));put(o,16,(o[4]&1u)?0x3378:0x3208);s3k_put32(o+48,ROM(AniRaw_CNZMBossBoundEffect));s3k_put32(o+52,ROM(Go_Delete_Sprite));return S3K_OK;
    case ROM(Obj_Wait):if(s3k_be32(o+52)==ROM(Obj_CNZMinibossGo) || s3k_be32(o+52)==ROM(Obj_CNZMinibossEndGo) || s3k_be32(o+52)==ROM(Obj_CNZMinibossTimedSparksGo))return wait(m,object,&h);break;
    case ROM(Wait_FadeToLevelMusic):if(s3k_be32(o+52)==ROM(Obj_CNZMinibossEnd))return s3k_wait_fade_to_level_music(m,&object,callback,&h);break;
    case ROM(Obj_CNZMinibossGo):case ROM(Obj_CNZMinibossGo2):case ROM(Obj_CNZMinibossGo3):case ROM(Obj_CNZMinibossCloseGo):case ROM(Obj_CNZMinibossChangeDir):case ROM(Obj_CNZMinibossOpenGo):case ROM(Obj_CNZMinibossEnd):case ROM(Obj_CNZMinibossEndGo):case ROM(Obj_CNZMinibossTopGo):case ROM(Obj_CNZMinibossTimedSparksGo):{uint16_t c=0;return callback(&h,m,code,&object,&c);}
    }
    *handled=0;return S3K_OK;
}
