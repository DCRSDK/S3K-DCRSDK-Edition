/* Distinct LBZ2 Knuckles encounter before the Death Egg rises. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_badniks.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static S3kResult callback(void*user,S3kMemory*m,uint32_t code,uint32_t*object,uint16_t*count){
    (void)user;(void)count;if(code!=0x62932u)return S3K_UNMAPPED;uint8_t*o=RAM(m,*object);
    cpu_time(16,20,10,24,16,16,16,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_62932: move.b, bclr, bra.w loc_62056: move.l, clr.b, clr.b, move.b, rts */
    o[5]=6;o[4]&=(uint8_t)~1u;s3k_put32(o+48,0x666b9);o[36]=0;o[35]=0;o[34]=28;return S3K_OK;
}
static void light_gravity(uint8_t*o){
    cpu_time(4,12,4,24,24,12,16,4,24,24,16);                                        /* TONGARA-EXTRAS: 68000 time: MoveSprite_LightGravity: moveq to rts */
    for(unsigned i=0;i<2;i++){int16_t speed=s3k_signed16(s3k_be16(o+24+2*i));s3k_put32(o+16+4*i,s3k_be32(o+16+4*i)+(uint32_t)((int32_t)speed*256));}
    s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)+32u));
}
S3kResult s3k_lbz2_knuckles_call(S3kMemory*m,uint32_t code,uint32_t object,S3kZ80Bus bus,void*user,int*handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    uint8_t*o=RAM(m,object);*handled=code==0x628aau || code==0x62932u || (code==0x61d4cu && o[44]==24);if(!*handled)return S3K_OK;
    if(code==0x62932u)return callback(NULL,m,code,&object,NULL);
    if(code==0x61d4cu) cpu_time(12,4,12,18,12,8);                                   /* TONGARA-EXTRAS: 68000 time: Obj_CutsceneKnuckles: move.w, moveq, move.b, movea.l, move.l, jmp */
    if(code==0x61d4cu){s3k_put16(RAM(m,0xfffffaa4u),(uint16_t)object);s3k_put32(o,0x628aa);}
    cpu_time(16,RAM(m,S3K_RAM_PLAYER_1)[56]==2?10:12);                              /* TONGARA-EXTRAS: 68000 time: CutsceneKnux_LBZ2: cmpi.b, beq.w */
    if(RAM(m,S3K_RAM_PLAYER_1)[56]==2) cpu_time(12);                                /* TONGARA-EXTRAS: 68000 time: CutsceneKnux_Delete: jmp Delete_Current_Sprite */
    if(RAM(m,S3K_RAM_PLAYER_1)[56]==2)return s3k_delete_sprite(m,object);
    uint16_t count=0;
    if(o[5]<=12u && !(o[5]&1u)) cpu_time(4,12,14,22);                               /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    switch(o[5]){
    case 0:{uint32_t table=0x663ba;int allocated;
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_628E0: lea, jsr SetUp_ObjAttributesSlotted */
        TRY(s3k_set_up_obj_attributes_slotted(m,object,&table,&allocated));if(!allocated)return S3K_OK;
        cpu_time(20,16,18,20);                                                      /* TONGARA-EXTRAS: 68000 time: bset, move.b, bsr.w sub_65DD6: jsr AllocateObject */
        o[4]|=1u;o[34]=32;uint32_t song;uint16_t n;int found;TRY(s3k_allocate_object(m,&song,&n,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found) cpu_time(20,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
        cpu_time(16,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: locret_65DEA: rts, lea, jsr PalLoad_Line1 */
        if(found){s3k_put32(RAM(m,song),0x85b30);RAM(m,song)[44]=31;}uint32_t palette=0x66912;TRY(s3k_pal_load_line1(m,&palette));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild3_NormalRepeated */
        uint32_t last;int failed;TRY(s3k_create_child3_normal_repeated(m,object,0x66592,&last,&failed));break;}
    case 2:
        cpu_time(16,(o[56]&2u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_6290E: btst, bne.s */
        if(!(o[56]&2u)) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,24,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_62918: move.b, move.l, rts */
        if(o[56]&2u){o[5]=4;s3k_put32(o+52,0x62932);}break;
    case 4:{int changed;
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_62928: lea, jmp Animate_RawNoSSTMultiDelay */
        TRY(s3k_animate_raw_multi_delay(m,&object,0x666d2,0,&count,callback,NULL,&changed));break;}
    case 6:
        cpu_time(12,*RAM(m,S3K_RAM_SCREEN_SHAKE_FLAG)?8:10);                        /* TONGARA-EXTRAS: 68000 time: loc_62942: tst.b, beq.s */
        if(*RAM(m,S3K_RAM_SCREEN_SHAKE_FLAG)) cpu_time(16,24,16,16);                /* TONGARA-EXTRAS: 68000 time: move.b, move.l, clr.b, clr.b */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6295E: jmp Animate_Raw */
        if(*RAM(m,S3K_RAM_SCREEN_SHAKE_FLAG)){o[5]=8;s3k_put32(o+48,0x6669a);o[36]=0;o[35]=0;}TRY(s3k_animate_raw(m,&object,&count,callback,NULL));break;
    case 8:
        cpu_time(16,(o[56]&8u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_62964: btst, bne.s */
        if(!(o[56]&8u)) cpu_time(12,16,12);                                         /* TONGARA-EXTRAS: 68000 time: move.w, add.w, jmp Animate_Raw */
        else cpu_time(16,20,16,16,16,20);                                           /* TONGARA-EXTRAS: 68000 time: loc_6297A: move.b to move.w, jsr AllocateObject */
        if(o[56]&8u){
            o[5]=10;o[4]|=1u;o[34]=9;s3k_put16(o+24,0x200);s3k_put16(o+26,0xff00);uint32_t song;uint16_t n;int found;TRY(s3k_allocate_object(m,&song,&n,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_629A6: rts */
            if(found)s3k_put32(RAM(m,song),0x85b0a);}else{s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+s3k_be16(RAM(m,0xffffeee6u))));TRY(s3k_animate_raw(m,&object,&count,callback,NULL));}break;
    case 10:
        cpu_time(12,12,s3k_be16(o+20)<s3k_be16(RAM(m,S3K_RAM_WATER_LEVEL))?10:8);   /* TONGARA-EXTRAS: 68000 time: loc_629A8: move.w, cmp.w, blo.s */
        if(s3k_be16(o+20)>=s3k_be16(RAM(m,S3K_RAM_WATER_LEVEL))) cpu_time(4,20);    /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if(s3k_be16(o+20)>=s3k_be16(RAM(m,S3K_RAM_WATER_LEVEL))){
            TRY(s3k_play_sfx(m,0x39,bus,user));
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: move.b */
            o[5]=12;}/* fall through */
    case 12:
        cpu_time(12,16,12);                                                         /* TONGARA-EXTRAS: 68000 time: loc_629C0: move.w, add.w, jmp MoveSprite_LightGravity */
        s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+s3k_be16(RAM(m,0xffffeee6u))));light_gravity(o);break;
    default:return S3K_UNMAPPED;}
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
    uint32_t dplc=0x6666a;TRY(s3k_perform_dplc(m,object,&dplc));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouchSlotted */
    return s3k_sprite_check_delete_touch_slotted(m,object);
}

static S3kResult on_screen(S3kMemory*m,uint32_t object){
    uint8_t*o=RAM(m,object);uint16_t distance=(uint16_t)((s3k_be16(o+16)&0xff80u)-s3k_be16(RAM(m,S3K_RAM_CAMERA_COARSE_BACK)));
    cpu_time(12,8,12,8,distance>0x280?10:12);                                       /* TONGARA-EXTRAS: 68000 time: Sprite_OnScreen_Test: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if(distance<=0x280) cpu_time(10);                                               /* TONGARA-EXTRAS: 68000 time: bra.w Draw_Sprite */
    if(distance<=0x280)return s3k_draw_sprite(m,object);
    uint16_t respawn=s3k_be16(o+72);
    cpu_time(12,respawn?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_1B5A0: move.w, beq.s */
    if(respawn) cpu_time(4,16);                                                     /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_1B5AC: bra.w Delete_Current_Sprite */
    if(respawn)*RAM(m,(uint32_t)s3k_signed16(respawn))&=127u;
    return s3k_delete_sprite(m,object);
}
S3kResult s3k_lbz2_knuckles_pillar_call(S3kMemory*m,uint32_t code,uint32_t object,int*handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x629ceu || code==0x62a0au || code==0x62a28u || code==0x62aaeu || code==0x62ac2u || code==0x62aeeu;if(!*handled)return S3K_OK;uint8_t*o=RAM(m,object);
    if(code==0x629ceu){
        uint32_t table=0x6641a;
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_629CE: lea, jsr SetUp_ObjAttributes */
        TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(20,4,12,4,30,12,16,20,16);                                         /* TONGARA-EXTRAS: 68000 time: move.l to move.w, rts */
        s3k_put32(o,0x62a0a);const uint8_t*values;TRY(s3k_rom_slice(&m->rom,0x629fau+2u*o[44],4,&values));s3k_put32(o+62,s3k_be32(values));s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+16u*o[44]));s3k_put16(o+58,s3k_be16(o+16));return S3K_OK;}
    if(code==0x62ac2u){
        uint32_t table=0x66426;
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: Obj_LBZKnuxPillar: lea, jsr SetUp_ObjAttributes */
        TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(20,(o[4]&2u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
        if(o[4]&2u) cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(20,(o[4]&1u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_62ADA: bclr, beq.s */
        if(o[4]&1u) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_62AE8: move.l */
        if(o[4]&2u){o[4]&=(uint8_t)~2u;o[10]|=128u;}if(o[4]&1u){o[4]&=(uint8_t)~1u;s3k_put16(o+8,0);}s3k_put32(o,0x62aee);code=0x62aee;}
    if(code==0x62aeeu){
        cpu_time(12,16,12);                                                         /* TONGARA-EXTRAS: 68000 time: loc_62AEE: move.w, add.w, jmp Sprite_OnScreen_Test */
        s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+s3k_be16(RAM(m,0xffffeee6u))));return on_screen(m,object);}
    if(code==0x62a0au){
        cpu_time(12,*RAM(m,S3K_RAM_SCREEN_SHAKE_FLAG)?8:10);                        /* TONGARA-EXTRAS: 68000 time: loc_62A0A: tst.b, beq.s */
        if(*RAM(m,S3K_RAM_SCREEN_SHAKE_FLAG)) cpu_time(20,20,16);                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_62A22: jmp Sprite_CheckDeleteXY */
        if(*RAM(m,S3K_RAM_SCREEN_SHAKE_FLAG)){s3k_put32(o,0x62a28);s3k_put16(o+24,s3k_be16(o+62));o[57]=6;}return s3k_sprite_check_delete(m,object,0,0,1);}
    s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+s3k_be16(RAM(m,0xffffeee6u))));if(code==0x62aaeu){
        cpu_time(12,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_62AAE: move.w, add.w, jsr MoveSprite_LightGravity */
        light_gravity(o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteXY */
        return s3k_sprite_check_delete(m,object,0,0,1);}
    uint16_t acceleration=s3k_be16(o+64);uint8_t side=s3k_be16(o+16)<s3k_be16(o+58)?255:0;
    cpu_time(12,16,12,12,12,side?6:4,side?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_62A28: move.w, add.w, move.w, move.w, cmp.w, scs, bcs.s */
    if(!side) cpu_time(4);                                                          /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16,12,side==o[60]?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_62A42: add.w, cmp.b, beq.s */
    if(side!=o[60]) cpu_time(12,16,o[57]==3?8:10);                                  /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.b, bne.s */
    if(side!=o[60] && o[57]==3) cpu_time(4,12,4,30,20);                             /* TONGARA-EXTRAS: 68000 time: moveq, move.b, add.w, move.l, move.w */
    if(side!=o[60]) cpu_time(16,o[57]!=1?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_62A6C: subq.b, bne.s */
    if(side!=o[60] && o[57]==1) cpu_time(20,12,20);                                 /* TONGARA-EXTRAS: 68000 time: move.l, movea.w, bset */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_62A82: jsr MoveSprite2 */
    if(!side)acceleration=(uint16_t)(0u-acceleration);
    s3k_put16(o+24,(uint16_t)(s3k_be16(o+24)+acceleration));if(side!=o[60]){o[60]=side;if(o[57]==3){const uint8_t*values;TRY(s3k_rom_slice(&m->rom,0x62a9eu+2u*o[44],4,&values));s3k_put32(o+62,s3k_be32(values));s3k_put16(o+24,s3k_be16(o+62));}o[57]--;if(!o[57]){s3k_put32(o,0x62aae);uint32_t parent=(uint32_t)s3k_signed16(s3k_be16(o+70));uint8_t flags;TRY(s3k_read8(m,parent+56u,&flags));if((parent&0xffffffu)>=0xff0000u)RAM(m,parent)[56]=(uint8_t)(flags|8u);}}
    s3k_move_sprite2((S3kObject*)(void*)o);
    cpu_time(12,o[44]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(!o[44]) cpu_time(12,20);                                                     /* TONGARA-EXTRAS: 68000 time: movea.w, move.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_62A98: jmp Sprite_CheckDeleteXY */
    if(!o[44]){uint32_t parent=(uint32_t)s3k_signed16(s3k_be16(o+70));if((parent&0xffffffu)>=0xff0000u)s3k_put16(RAM(m,parent+16u),s3k_be16(o+16));}return s3k_sprite_check_delete(m,object,0,0,1);
}
