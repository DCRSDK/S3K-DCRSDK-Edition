/* Original ICZ path-follow platform's ten states and linked ice-block support. */
#include "s3k_icz.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(const uint8_t *o,unsigned off){return s3k_be16(o+off);}
static void put(uint8_t *o,unsigned off,uint16_t v){s3k_put16(o+off,v);}
static void fast_scroll(S3kMemory *m,uint8_t *o){
    cpu_time(16,12,w(o,24)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: sub_8A3C4: clr.b, tst.w, bne.s */
    if(!w(o,24)) cpu_time(12,w(o,26)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(w(o,24) || w(o,26)) cpu_time(16,(o[42]&8u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: loc_8A3D4: btst, beq.s */
    if((w(o,24) || w(o,26)) && (o[42]&8u)) cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: st */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    *RAM(m,0xffffee39u)=0;if((w(o,24)||w(o,26)) && (o[42]&8u))*RAM(m,0xffffee39u)=255;}
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){(void)user;(void)counter;if(code!=0x89feau)return S3K_UNMAPPED;
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_89FEA: move.b, rts */
    RAM(m,*object)[5]=10;return S3K_OK;}
static void falling_speed(uint8_t *o){uint16_t speed=(uint16_t)(w(o,26)+0x38u);int32_t signed_speed=s3k_signed16(speed);
    cpu_time(12,8,8,signed_speed<-0xc00?10:8);                                      /* TONGARA-EXTRAS: 68000 time: sub_8A36C: move.w, addi.w, cmpi.w, blt.s */
    if(signed_speed>=-0xc00) cpu_time(8,signed_speed>0xc00?10:8);                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.s */
    if(signed_speed>=-0xc00 && signed_speed<=0xc00) cpu_time(12);                   /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(signed_speed>=-0xc00 && signed_speed<=0xc00)put(o,26,speed);}
static void leave_floor(uint8_t *o){unsigned phase=(o[38]>>3)&14u;uint16_t speed=w(o,24);
    cpu_time(12,12,8,12,(speed&0x8000u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: sub_8A386: move.b, lsr.b, andi.w, move.w, bpl.s */
    if(speed&0x8000u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(14,14);                                                                /* TONGARA-EXTRAS: 68000 time: loc_8A398: move.w, jmp */
    if(!(phase&6u)) cpu_time(16,16);                                                /* TONGARA-EXTRAS: 68000 time: loc_8A3B0: clr.w, rts */
    if((phase&6u) && phase!=4u && phase!=12u) cpu_time(8,12,16);                    /* TONGARA-EXTRAS: 68000 time: loc_8A3B6: lsr.w, move.w, rts */
    if(phase==4u || phase==12u) cpu_time(12,16);                                    /* TONGARA-EXTRAS: 68000 time: loc_8A3BE: move.w, rts */
    if(speed&0x8000u)speed=(uint16_t)(0u-speed);
    if(!(phase&6u))speed=0;else if(phase!=4u && phase!=12u)speed>>=1;put(o,26,speed);}
static void displace(S3kMemory *m,uint8_t *o){
    cpu_time(12,8,(o[42]&24u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: Displace_PlayerOffObject: move.b, andi.b, beq.s */
    if(o[42]&24u) cpu_time(20,(o[42]&8u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
    if(o[42]&8u) cpu_time(8,20,20);                                                 /* TONGARA-EXTRAS: 68000 time: lea, bclr, bset */
    if(o[42]&24u) cpu_time(20,(o[42]&16u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_85970: bclr, beq.s */
    if(o[42]&16u) cpu_time(8,20,20);                                                /* TONGARA-EXTRAS: 68000 time: lea, bclr, bset */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    for(unsigned i=0;i<2;i++){unsigned bit=8u<<i;if(o[42]&bit){o[42]&=(uint8_t)~bit;uint8_t *p=RAM(m,i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);p[42]=(uint8_t)((p[42]&~8u)|2u);}}}
static S3kResult right_impact(S3kMemory *m,uint32_t object){uint8_t *o=RAM(m,object);
    cpu_time(16,16,16,16,12,o[44]?12:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_8A0AA: move.b, clr.b, clr.w, clr.w, tst.b, beq.w */
    if(!o[44]) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    o[5]=12;*RAM(m,0xffffee39u)=0;put(o,24,0);put(o,26,0);if(!o[44])return S3K_OK;
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
    uint32_t table=0x8a42au;unsigned created;TRY(s3k_create_child6_simple(m,object,&table,&created));uint32_t spring;uint16_t counter;int found;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
    TRY(s3k_allocate_object_after(m,object,&spring,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found) cpu_time(20,16,16,16);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_8A0EC: jsr Displace_PlayerOffObject */
    if(found){uint8_t *p=RAM(m,spring);s3k_put32(p,0x22d06u);put(p,16,0x5d5a);put(p,20,0x27a);p[44]=0;}displace(m,o);uint16_t respawn=w(o,72);
    cpu_time(10,12,respawn?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: jmp loc_85088: move.w, beq.s */
    if(respawn) cpu_time(4,16);                                                     /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    if(respawn)*RAM(m,respawn)&=127u;
    return s3k_go_delete_sprite(m,object);}
S3kResult s3k_icz_path_platform_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);*handled=1;
    if(code==0x8a1d4u){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8A1D4: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x8a412u;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(20,24,4,12,22,18);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.l, moveq, move.b, move.w, jsr Refresh_ChildPosition */
        s3k_put32(o,0x856ccu);s3k_put32(o+48,0x8a43eu);const uint8_t *p;TRY(s3k_rom_slice(&m->rom,0x8a200u+o[44],2,&p));o[66]=p[0];o[67]=p[1];TRY(s3k_refresh_child_position(m,object));
        cpu_time(4,10);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jmp Set_IndexedVelocity */
        return s3k_set_indexed_velocity(m,object,8);}
    if(code==0x8a304u){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8A304: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x8a3fau;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(20,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, jmp Sprite_OnScreen_Test */
        s3k_put32(o,0x8a318u);return s3k_sprite_onscreen_test(m,object);}
    if(code==0x8a318u){uint8_t *parent=RAM(m,(uint32_t)s3k_signed16(w(o,70)));
        cpu_time(12,16,(parent[42]&8u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_8A318: movea.w, btst, beq.s */
        if(parent[42]&8u) cpu_time(20);                                             /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8A32A: jmp Sprite_OnScreen_Test */
        if(parent[42]&8u)s3k_put32(o,0x856d0u);
        return s3k_sprite_onscreen_test(m,object);}
    if(code==0x8a330u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_WaitOffscreen */
        return s3k_obj_wait_offscreen(m,object,0x8a336u);}
    if(code==0x8a336u){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8A336: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x8a3eeu;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,0x8a344u);code=0x8a344u;}
    if(code==0x8a344u){
        cpu_time(4,4,4,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_8A344: moveq, moveq, moveq, move.w, jsr SolidObjectTop */
        TRY(s3k_solid_object_top(m,object,27,17,w(o,16),bus,user));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,object);}
    if(code==0x89f32u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_WaitOffscreen */
        return s3k_obj_wait_offscreen(m,object,0x89f38u);}
    if(code!=0x89f38u && code!=0x89feau){*handled=0;return S3K_OK;}
    if(code==0x89feau){o[5]=10;return S3K_OK;}
    uint16_t previous_x=w(o,16);int16_t distance;uint8_t angle;
    cpu_time(4,12,14,16,22);                                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, move.w, jsr ICZPathFollowPlatform_Index */
    switch(o[5]){
    case 0:{
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_89F7E: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x8a3e2u;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(12,16,16,4,12,8,22,4,(o[44]>>1)?10:12);                            /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, moveq, move.b, lsr.w, move.b, tst.w, bne.w */
        cpu_time((o[44]>>1)?16:8);                                                  /* TONGARA-EXTRAS: 68000 time: rts or lea */
        if(!(o[44]>>1)) cpu_time(10);                                               /* TONGARA-EXTRAS: 68000 time: jmp CreateChild1_Normal */
        s3k_put16(RAM(m,0xfffffaa4u),(uint16_t)object);o[31]=32;o[30]=18;const uint8_t *p;TRY(s3k_rom_slice(&m->rom,0x89fb2u+(o[44]>>1),1,&p));o[5]=*p;if(!(o[44]>>1)){table=0x8a436u;unsigned created;TRY(s3k_create_child1_normal(m,object,&table,&created));}break;}
    case 2:
        cpu_time(16,(o[42]&8u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_89FB6: btst, bne.s */
        if(o[42]&8u) cpu_time(16,16,24);                                            /* TONGARA-EXTRAS: 68000 time: loc_89FC0: move.b, move.w, move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(o[42]&8u){o[5]=4;put(o,46,15);s3k_put32(o+52,0x89feau);}break;
    case 4:{
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: loc_89FD6: moveq */
        vints=*RAM(m,S3K_RAM_VINT_COUNT+3u);                                        /* TONGARA-EXTRAS: 68000 time: the btst's read */
        cpu_time(16,(vints&1u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(vints&1u) cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16,10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_89FE2: add.w, jmp Obj_Wait */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        put(o,16,(uint16_t)(w(o,16)+((vints&1u)?0xffffu:1u)));uint16_t counter=0;TRY(s3k_object_wait(m,&object,&counter,callback,NULL));break;} /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        put(o,16,(uint16_t)(w(o,16)+((*RAM(m,S3K_RAM_VINT_COUNT+3u)&1u)?0xffffu:1u)));uint16_t counter=0;TRY(s3k_object_wait(m,&object,&counter,callback,NULL));break;}
#endif
    case 6:{
        int pushing=(o[42]&32u)!=0,held=(*RAM(m,0xfffff604u)&12u)!=0;               /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,pushing?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_89FF2: btst, beq.s */
        if(pushing) cpu_time(12,8,held?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
        if(!pushing || !held) cpu_time(16,16);                                      /* TONGARA-EXTRAS: 68000 time: loc_8A004: clr.b, rts */
        if(pushing && held) cpu_time(16,16,(uint8_t)(o[57]+1u)<16u?10:12);          /* TONGARA-EXTRAS: 68000 time: loc_8A00A: addq.b, cmpi.b, blo.w */
        if(pushing && held && (uint8_t)(o[57]+1u)<16u) cpu_time(16);                /* TONGARA-EXTRAS: 68000 time: rts */
        if(pushing && held && (uint8_t)(o[57]+1u)>=16u) cpu_time(16,8,18);          /* TONGARA-EXTRAS: 68000 time: move.b, lea, jsr Find_SonicTails */
        if((o[42]&32u) && (*RAM(m,0xfffff604u)&12u)){o[57]++;if(o[57]>=16u){o[5]=8;uint16_t dir,vertical,dx,dy;uint32_t player;s3k_find_sonic_tails(m,object,&dir,&vertical,&dx,&dy,&player);
            cpu_time(8,4,dir?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, beq.s */
            if(dir) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(12,16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_8A030: move.w, rts */
            put(o,24,dir?0xff80:0x80);}}else o[57]=0;break;}
    case 8:{
        int wrap=s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u;                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,wrap?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_8A036: cmpi.w, bne.s */
        if(wrap) cpu_time(12,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, and.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8A046: jsr MoveSprite2 */
        if(s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u)put(o,20,w(o,20)&s3k_be16(RAM(m,S3K_RAM_Y_WRAP)));
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        TRY(s3k_object_floor_distance(m,object,0,0,&distance,&angle));
        cpu_time(8,distance>=8?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
        if(distance>=8) cpu_time(16,18);                                            /* TONGARA-EXTRAS: 68000 time: loc_8A09E: move.b, bsr.w sub_8A386 */
        if(distance>=8){o[5]=10;leave_floor(o);
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            break;}
        uint8_t steep=(uint8_t)(((angle&128u)?(uint8_t)(0u-angle):angle)&248u);     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,16,4,(angle&128u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.b, add.w, move.b, bpl.s */
        if(angle&128u) cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.b */
        cpu_time(8,steep?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_8A066: andi.b, beq.s */
        if(steep) cpu_time(12,4,4,8,4,18);                                          /* TONGARA-EXTRAS: 68000 time: move.w, add.w, ext.w, asr.w, add.w, bsr.w sub_8A35A */
        o[38]=angle;put(o,20,(uint16_t)(w(o,20)+distance));{uint8_t absolute=(angle&128u)?(uint8_t)(0u-angle):angle;if(absolute&248u){int16_t slope=(int8_t)(uint8_t)(angle*2u);slope=(int16_t)((slope>>1));uint16_t speed=(uint16_t)(w(o,24)+slope);
            cpu_time(8,s3k_signed16(speed)<-0xc00?10:8);                            /* TONGARA-EXTRAS: 68000 time: sub_8A35A: cmpi.w, blt.s */
            if(s3k_signed16(speed)>=-0xc00) cpu_time(8,s3k_signed16(speed)>0xc00?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.s */
            if(s3k_signed16(speed)>=-0xc00 && s3k_signed16(speed)<=0xc00) cpu_time(12);/* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            if(s3k_signed16(speed)>=-0xc00 && s3k_signed16(speed)<=0xc00)put(o,24,speed);}}
        cpu_time(12,(w(o,24)&0x8000u)?10:8,4,20);                                   /* TONGARA-EXTRAS: 68000 time: loc_8A07C: tst.w, bmi.s, moveq, jsr ObjCheckRightWallDist or ObjCheckLeftWallDist */
        TRY(s3k_object_wall_distance(m,object,(w(o,24)&0x8000u)?0xffe4:28,(w(o,24)&0x8000u)!=0,0,&distance,&angle));
        cpu_time(4,distance<0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(distance>=0) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(distance<0 && (w(o,24)&0x8000u)) cpu_time(16,16);                        /* TONGARA-EXTRAS: 68000 time: loc_8A0F4: move.b, rts */
        if(distance<0){if(w(o,24)&0x8000u)o[5]=12;else TRY(right_impact(m,object));}break;}
    case 10:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8A11C: bsr.w sub_8A36C */
        falling_speed(o);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        TRY(s3k_object_floor_distance(m,object,0,0,&distance,&angle));
        cpu_time(4,distance<0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(distance<0) cpu_time(16,12,10,(angle&64u)?8:10);                         /* TONGARA-EXTRAS: 68000 time: loc_8A15E: move.b, move.w, btst, beq.s */
        if(distance<0 && (angle&64u)) cpu_time(4);                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(distance<0) cpu_time(12,16);                                             /* TONGARA-EXTRAS: 68000 time: loc_8A170: move.w, rts */
        if(distance<0){o[5]=8;put(o,24,(angle&64u)?(uint16_t)(0u-w(o,26)):w(o,26));break;}
        cpu_time(12,w(o,24)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if(w(o,24)) cpu_time((w(o,24)&0x8000u)?10:8,4,20);                          /* TONGARA-EXTRAS: 68000 time: bmi.s, moveq, jsr ObjCheckRightWallDist or ObjCheckLeftWallDist */
        if(w(o,24)){int left=(w(o,24)&0x8000u)!=0;TRY(s3k_object_wall_distance(m,object,left?0xffe0:32,left,0,&distance,&angle));
            if(!left) cpu_time(4,distance<0?10:8);                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
            if(!left && distance>=0) cpu_time(10);                                  /* TONGARA-EXTRAS: 68000 time: bra.w */
            if(left) cpu_time(4,distance>=0?10:8);                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
            if(distance<0) cpu_time(16,16);                                         /* TONGARA-EXTRAS: 68000 time: loc_8A154: add.w, clr.w */
            if(distance<0){put(o,16,(uint16_t)(w(o,16)+distance));put(o,24,0);}}
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_8A15C: rts */
        break;
    case 12:
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8A176: rts */
        break;
    case 14:
        cpu_time(12,8,(o[42]&24u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_8A178: move.b, andi.b, bne.s */
        if(o[42]&24u) cpu_time(16,20);                                              /* TONGARA-EXTRAS: 68000 time: loc_8A184: move.b, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(o[42]&24u){o[5]=16;put(o,58,w(o,20));}break;
    case 16:
        cpu_time(12,8,(o[42]&24u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_8A192: move.b, andi.b, beq.s */
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: addq.w, rts or move.b, clr.w */
        if(!(o[42]&24u)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
        if(o[42]&24u)put(o,20,(uint16_t)(w(o,20)+1u));else{o[5]=18;put(o,26,0);}break;
    case 18:
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_8A1AE: addi.w, jsr MoveSprite2 */
        put(o,26,(uint16_t)(w(o,26)-32u));s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(12,12,w(o,20)<=w(o,58)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bls.s */
        if(w(o,20)<=w(o,58)) cpu_time(16,20);                                       /* TONGARA-EXTRAS: 68000 time: loc_8A1C6: move.b, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(w(o,20)<=w(o,58)){o[5]=14;put(o,20,w(o,58));}break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(4,4,4,8,16,(o[42]&128u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: moveq, moveq, moveq, move.w, btst, bne.s */
    if(!(o[42]&128u)) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: jsr SolidObjectFull */
    if(!(o[42]&128u)){S3kSolidResult result;TRY(s3k_solid_object_full(m,object,43,20,20,previous_x,0,bus,user,&result));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8A3C4 */
        fast_scroll(m,o);}
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_89F64: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,object);
}
