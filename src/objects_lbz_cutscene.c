/* LBZ Act 1 Knuckles scene: proximity lock, thrown bomb and falling towers. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#include "s3k_badniks.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
void s3k_lbz_scene_lock_player(S3kMemory *m,uint32_t player){
    uint8_t *p=RAM(m,player);*RAM(m,0xfffffaa9u)=255;
    cpu_time(16,4,16,p[5]>=6?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: sub_62800: st, movea.w, cmpi.b, bhs.s */
    if(p[5]<6) cpu_time(16,20,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, bclr, bclr */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(p[5]>=6)return;
    p[46]=0x81;p[4]&=254u;p[42]&=254u;
}
typedef struct{S3kZ80Bus bus;void *user;} SceneHost;
static S3kResult scene_callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){
    (void)counter;SceneHost *h=user;if(code==0x83e70)return s3k_boss_explosion_control(m,*object,code);
    int handled;S3kResult r=s3k_level_object_call(m,code,*object,h->bus,h->user,&handled);return handled?r:S3K_UNMAPPED;
}
static void bomb_move(uint8_t *o){
    cpu_time(4,12,4,24,24,12,16,4,24,24,16);                                        /* TONGARA-EXTRAS: 68000 time: MoveSprite_LightGravity: moveq to rts */
    int16_t vx=(int16_t)s3k_be16(o+24),vy=(int16_t)s3k_be16(o+26);
    s3k_put32(o+16,s3k_be32(o+16)+(uint32_t)((int32_t)vx*256));s3k_put16(o+26,(uint16_t)(vy+32));s3k_put32(o+20,s3k_be32(o+20)+(uint32_t)((int32_t)vy*256));
}
static S3kResult scene_child(S3kMemory *m,uint32_t object,uint32_t table,int simple){unsigned made=0;return simple?s3k_create_child6_simple(m,object,&table,&made):s3k_create_child1_normal(m,object,&table,&made);}
static S3kResult scene_palette(S3kMemory *m,uint32_t table){return s3k_pal_load_line1(m,&table);}
static S3kResult scene_parent(S3kMemory *m,uint32_t object,SceneHost *host){
    uint8_t *o=RAM(m,object);
    cpu_time(16,RAM(m,S3K_RAM_PLAYER_1)[56]==2?10:12);                              /* TONGARA-EXTRAS: 68000 time: CutsceneKnux_LBZ1: cmpi.b, beq.w */
    if(RAM(m,S3K_RAM_PLAYER_1)[56]==2) cpu_time(12);                                /* TONGARA-EXTRAS: 68000 time: CutsceneKnux_Delete: jmp Delete_Current_Sprite */
    if(RAM(m,S3K_RAM_PLAYER_1)[56]==2)return s3k_delete_sprite(m,object);
    uint16_t count=0;
    if(o[5]<=14 && !(o[5]&1u)) cpu_time(4,12,14,22);                                /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    switch(o[5]){
    case 0:
        cpu_time(12,12,s3k_be16(RAM(m,S3K_RAM_PLAYER_1)+16)>=s3k_be16(o+16)?10:8);  /* TONGARA-EXTRAS: 68000 time: loc_62678: move.w, cmp.w, bhs.s */
        if(s3k_be16(RAM(m,S3K_RAM_PLAYER_1)+16)>=s3k_be16(o+16)) cpu_time(12,20,20);/* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_SpriteSlotted2: move.l, bset */
        if(s3k_be16(RAM(m,S3K_RAM_PLAYER_1)+16)>=s3k_be16(o+16)){s3k_put32(o,S3K_ROM_DELETE_CURRENT_SPRITE);o[42]|=128u;TRY(s3k_remove_from_tracking_slot(m,object));}
        else{
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributesSlotted */
            uint32_t attributes=0x663ba;int allocated;TRY(s3k_set_up_obj_attributes_slotted(m,object,&attributes,&allocated));if(!allocated)return S3K_OK;
            cpu_time(16,16,8,20);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.w, lea, jsr PalLoad_Line1 */
            o[34]=0x16;s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_Y),0xa0);TRY(scene_palette(m,0x66912));
            cpu_time(8,12);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
            TRY(scene_child(m,object,0x6657c,0));}break;
    case 2:
        cpu_time(16,(o[56]&8u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_626B2: btst, bne.s */
        if(!(o[56]&8u)) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(o[56]&8u){o[5]=4;
            cpu_time(16,18,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w sub_65DD6: jsr AllocateObject */
            uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object(m,&child,&counter,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found) cpu_time(20,16);                                              /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
            cpu_time(16,16,24,16);                                                  /* TONGARA-EXTRAS: 68000 time: rts, move.w, move.l, rts */
            if(found){s3k_put32(RAM(m,child),0x85b30);RAM(m,child)[44]=0x1f;}s3k_put16(o+46,59);s3k_put32(o+52,0x626d6);}break;
    case 4:case 8:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_62014: jmp Obj_Wait */
        TRY(s3k_object_wait(m,&object,&count,scene_callback,host));break;
    case 6:{
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_626EE: jmp Animate_RawMultiDelay */
        int changed;TRY(s3k_animate_raw_multi_delay(m,&object,0,1,&count,scene_callback,host,&changed));break;}
    case 10:case 12:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_62354: jsr Animate_Raw */
        TRY(s3k_animate_raw(m,&object,&count,scene_callback,host));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(s3k_object_wait(m,&object,&count,scene_callback,host));break;
    case 14:
        cpu_time(12,(o[4]&128u)?10:12);                                             /* TONGARA-EXTRAS: 68000 time: loc_62778: tst.b, bpl.w */
        if(o[4]&128u) cpu_time(16,12);                                              /* TONGARA-EXTRAS: 68000 time: addq.w, jmp Animate_Raw */
        if(o[4]&128u){s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)+2u));TRY(s3k_animate_raw(m,&object,&count,scene_callback,host));}
        else{
            cpu_time(16,16,16,16,12,20);                                            /* TONGARA-EXTRAS: 68000 time: loc_6278A: clr.b, clr.b, clr.b, move.w, lea, jsr CreateChild6_Simple */
            *RAM(m,0xfffffaa9u)=0;RAM(m,S3K_RAM_PLAYER_1)[46]=0;RAM(m,S3K_RAM_PLAYER_2)[46]=0;s3k_put16(RAM(m,0xfffffa92u),0x3b60);TRY(scene_child(m,object,0x84b00,1));
            cpu_time(16,20);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, jsr Remove_From_TrackingSlot */
            s3k_put16(RAM(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS),0x148);TRY(s3k_remove_from_tracking_slot(m,object));
            cpu_time(12,20);                                                        /* TONGARA-EXTRAS: 68000 time: lea, jsr PalLoad_Line1 */
            TRY(scene_palette(m,0xa929c));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
            TRY(s3k_go_delete_sprite(m,object));}break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
    uint32_t dplc=0x6666a;TRY(s3k_perform_dplc(m,object,&dplc));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouchSlotted */
    return s3k_sprite_check_delete_touch_slotted(m,object);
}
S3kResult s3k_lbz_cutscene_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=(code==0x61d4c && RAM(m,object)[44]==20u) || code==0x62640 || code==0x626d6 || code==0x626f4 || code==0x62726 || code==0x6273e || code==0x62760 || code==0x627c6 || code==0x6282a || code==0x6284e || code==0x6285a || code==0x628a0;if(!*handled)return S3K_OK;
    uint8_t *o=RAM(m,object);
    SceneHost host={bus,user};
    if(code==0x61d4c){uint16_t count=0;return s3k_cutscene_knuckles_select(m,&object,&count,scene_callback,&host);}
    if(code==0x62640)return scene_parent(m,object,&host);
    switch(code){
    case 0x626d6:
        cpu_time(16,24,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_626D6: move.b, move.l, move.l, rts */
        o[5]=6;s3k_put32(o+48,0x666c3);s3k_put32(o+52,0x626f4);return S3K_OK;
    case 0x626f4:
        cpu_time(16,16,24,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_626F4: move.b, move.w, move.l, moveq, jsr Play_SFX */
        o[5]=8;s3k_put16(o+46,15);s3k_put32(o+52,0x62726);TRY(s3k_play_sfx(m,0x51,bus,user));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        TRY(scene_child(m,object,0x66584,0));
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jmp Load_PLC_Raw */
        return s3k_load_plc_raw(m,0x83d64);
    case 0x62726:
        cpu_time(16,16,24,10,24,16,16,16,16);                                       /* TONGARA-EXTRAS: 68000 time: loc_62726: move.b, move.w, move.l, bra.w, loc_62056: move.l, clr.b, clr.b, move.b, rts */
        o[5]=10;s3k_put16(o+46,127);s3k_put32(o+52,0x6273e);s3k_put32(o+48,0x666b9);o[36]=0;o[35]=0;o[34]=0x1c;return S3K_OK;
    case 0x6273e:
        cpu_time(16,16,16,24,8,12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_6273E: move.b, st, move.w, move.l, lea, jmp CreateChild6_Simple */
        o[5]=12;*RAM(m,S3K_RAM_SCREEN_SHAKE_FLAG)=255;s3k_put16(o+46,95);s3k_put32(o+52,0x62760);return scene_child(m,object,0x6658c,1);
    case 0x62760:
        cpu_time(16,24,16,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_62760: move.b, move.l, clr.b, clr.b, rts */
        o[5]=14;s3k_put32(o+48,0x6669f);o[36]=0;o[35]=0;return S3K_OK;
    }
    if(code==0x627c6){
        uint32_t parent=(uint32_t)(int32_t)(int16_t)s3k_be16(o+70)&0xffffffu;uint8_t status;TRY(s3k_read8(m,parent+42,&status));
        cpu_time(12,16,(status&128u)?10:12);                                        /* TONGARA-EXTRAS: 68000 time: loc_627C6: movea.w, btst, bne.w */
        if(status&128u) cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: CutsceneKnux_Delete: jmp Delete_Current_Sprite */
        if(status&128u)return s3k_delete_sprite(m,object);
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Check_PlayerInRange */
        uint32_t players;TRY(s3k_check_player_in_range(m,object,0x62822,&players));
        cpu_time(4,players?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.l, beq.s */
        if(players) cpu_time(4,(players&65535u)?8:10);                              /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if(players&65535u) cpu_time(12,20,18);                                      /* TONGARA-EXTRAS: 68000 time: movea.w, bset, bsr.w sub_62800 */
        if(players&65535u){uint8_t flags;TRY(s3k_read8(m,parent+56,&flags));if(parent>=0xff0000u)*RAM(m,parent+56)=(uint8_t)(flags|8u);s3k_lbz_scene_lock_player(m,(uint32_t)(int32_t)(int16_t)players);}
        if(players) cpu_time(4,4,(players>>16)?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_627F4: swap, tst.w, beq.s */
        if(players>>16) cpu_time(18);                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_62800 */
        if(players>>16)s3k_lbz_scene_lock_player(m,(uint32_t)(int32_t)(int16_t)(players>>16));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_627FE: rts */
        return S3K_OK;
    }
    if(code==0x6282a){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6282A: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x6640e;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(20,16,16,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, moveq, jsr Play_SFX */
        s3k_put32(o,0x6284e);s3k_put16(o+24,0xfe00);s3k_put16(o+26,0xfc00);TRY(s3k_play_sfx(m,0x51,bus,user));code=0x6284e;}
    if(code==0x6284e){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6284E: jsr MoveSprite_LightGravity */
        bomb_move(o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteXY */
        return s3k_sprite_check_delete(m,object,0,0,1);}
    if(code==0x6285a){
        cpu_time(20,24,4,12,4,12,16,16,16,16,16,16);                                /* TONGARA-EXTRAS: 68000 time: loc_6285A: move.l to rts */
        s3k_put32(o,0x628a0);s3k_put32(o+52,0x83e70);const uint8_t *position;TRY(s3k_rom_slice(&m->rom,0x62890u+2u*o[44],4,&position));s3k_put16(o+16,s3k_be16(position));s3k_put16(o+20,s3k_be16(position+2));o[57]=32;o[58]=32;o[59]=32;return S3K_OK;}
    cpu_time(16,12);                                                                /* TONGARA-EXTRAS: 68000 time: loc_628A0: subq.w, jmp Obj_Wait */
    s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)-4u));uint16_t count=0;return s3k_object_wait(m,&object,&count,scene_callback,&host);
}
