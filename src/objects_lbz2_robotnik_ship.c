/* Original LBZ2 boarding ride, Knuckles/platform triggers and final-boss handoff. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory*m,uint32_t a){return s3k_be16(RAM(m,a));}
static void put(S3kMemory*m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
static void follow(S3kMemory*m,uint32_t object){
    cpu_time(18,8,12,4,12,12,8,12,16);                                              /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8D506: lea, move.w, subq.w, move.w, move.w, subi.w, move.w, rts */
    put(m,S3K_RAM_PLAYER_1+16u,(uint16_t)(w(m,object+16u)-4u));put(m,S3K_RAM_PLAYER_1+20u,(uint16_t)(w(m,object+20u)-18u));
}
static S3kResult pose(S3kMemory*m){
    uint8_t*p=RAM(m,S3K_RAM_PLAYER_1);uint8_t frame,hi,lo;
    cpu_time(18,8,4,12,22,4,14,12,12);                                              /* TONGARA-EXTRAS: 68000 time: jsr sub_8D53E: lea, moveq, move.b, move.b, add.w, movea.w, clr.b, jmp Player_Load_PLC */
    cpu_time(12,8,4,12,10,18,16);                                                   /* TONGARA-EXTRAS: 68000 time: Player_Load_PLC: move.l, lea, moveq, move.b, lsl.w, movea.l, jsr (a1) */
    if(p[56]==2) cpu_time(4,12);                                                    /* TONGARA-EXTRAS: 68000 time: Knuckles_Load_PLC: moveq, move.b */
    TRY(s3k_read8(m,0x8d55cu+p[56],&frame));p[34]=frame;TRY(s3k_read8(m,0x8d55eu+2u*p[56],&hi));TRY(s3k_read8(m,0x8d55fu+2u*p[56],&lo));uint32_t cache=(uint32_t)s3k_signed16((uint16_t)((unsigned)hi*256u+lo));if((cache&0xffffffu)>=0xff0000u)*RAM(m,cache)=0;
    S3kResult e;
    if(p[56]==0)e=s3k_sonic_load_plc(m,S3K_RAM_PLAYER_1);else if(p[56]==1)e=s3k_tails_load_plc(m,S3K_RAM_PLAYER_1);else if(p[56]==2)e=s3k_knuckles_load_plc_frame(m,frame);else return S3K_UNMAPPED;
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    return e;
}
static S3kResult swing(S3kMemory*m,uint32_t object){int changed;return s3k_swing(m,object,0,&changed);}
static S3kResult callback(void*user,S3kMemory*m,uint32_t code,uint32_t*object,uint16_t*count){(void)count;S3kRingObjectHost*h=user;uint32_t a=*object;uint8_t*o=RAM(m,a);
    switch(code){case 0x8d344:
        cpu_time(20,20,16,16,24,12);                                                /* TONGARA-EXTRAS: 68000 time: loc_8D344: move.l, move.w, move.w, move.w, move.l, jmp Swing_Setup1 */
        s3k_put32(o,0x8d36a);put(m,a+58u,w(m,a+20u));put(m,a+24u,0x100);put(m,a+46u,0x1df);s3k_put32(o+52,0x8d38a);return s3k_swing_setup1(m,a);
    case 0x8d38a:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_8D38A: move.w, clr.w, move.l, rts */
        put(m,a+46u,63);put(m,a+24u,0);s3k_put32(o+52,0x8d39e);return S3K_OK;
    case 0x8d39e:
        cpu_time(20,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_8D39E: move.l, move.w, rts */
        s3k_put32(o,0x8d3ac);put(m,a+24u,0x100);return S3K_OK;
    case 0x8d3f2:{
        cpu_time(20,16,16,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_8D3F2: move.l, move.w, move.w, moveq, jsr Play_SFX */
        s3k_put32(o,0x8d40e);put(m,a+24u,0xfe00);put(m,a+26u,0xfe00);S3kResult result=s3k_play_sfx(m,0x49,h->bus,h->user);
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return result;}
    case 0x8d450:
        cpu_time(20,16,16,16,24,16);                                                /* TONGARA-EXTRAS: 68000 time: loc_8D450: move.l, st, st, move.w, move.l, rts */
        s3k_put32(o,0x8d36a);*RAM(m,S3K_RAM_SCREEN_SHAKE_FLAG)=255;*RAM(m,0xffffeec6u)=255;put(m,a+46u,255);s3k_put32(o+52,0x8d46e);return S3K_OK;
    case 0x8d46e:
        cpu_time(20,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_8D46E: move.l, move.w, rts */
        s3k_put32(o,0x8d47c);put(m,a+24u,0x100);return S3K_OK;default:return S3K_UNMAPPED;}
}
static void gravity(uint8_t*o){
    cpu_time(20,4);                                                                 /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity: moveq */
    s3k_move_sprite2((S3kObject*)(void*)o);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: add.w */
    s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)+32u));
}
S3kResult s3k_lbz2_robotnik_ship_call(S3kMemory*m,uint32_t code,uint32_t object,S3kZ80Bus bus,void*user,int*handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x8d29cu || code==0x8d2b6u || code==0x8d370u || code==0x8d36au || code==0x8d3acu || code==0x8d40eu || code==0x8d47cu || code==0x8d4ccu || code==0x8d344u || code==0x8d38au || code==0x8d39eu || code==0x8d3f2u || code==0x8d450u || code==0x8d46eu;if(!*handled)return S3K_OK;uint8_t*o=RAM(m,object),*p=RAM(m,S3K_RAM_PLAYER_1);S3kRingObjectHost host={bus,user};
    if(code==0x8d344u || code==0x8d38au || code==0x8d39eu || code==0x8d3f2u || code==0x8d450u || code==0x8d46eu)return callback(&host,m,code,&object,NULL);
    if(code==0x8d29cu){
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: Obj_LBZ2RobotnikShip: move.w, lea, jsr SetUp_ObjAttributes */
        put(m,0xffffeed2u,(uint16_t)object);uint32_t table=0x8d562;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, bset */
        s3k_put32(o,0x8d2b6);o[4]|=1u;code=0x8d2b6;}
    if(code==0x8d2b6u){
        uint8_t contact=o[41];
        cpu_time(4,12,contact?12:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_8D2B6: moveq, move.b, beq.w */
        if(contact) cpu_time(16,8,contact==2?10:12);                                /* TONGARA-EXTRAS: 68000 time: clr.b, cmpi.b, beq.w */
        if(contact && contact!=2) cpu_time(8,12,p[46]?10:12);                       /* TONGARA-EXTRAS: 68000 time: lea, tst.b, bne.w */
        if(contact){o[41]=0;if(contact!=2 && !p[46]){
            cpu_time(20,16,20,20,16,20,16,16,24,4,20);                              /* TONGARA-EXTRAS: 68000 time: move.l to jsr Play_SFX */
            s3k_put32(o,0x8d370);p[46]=0x83;p[4]&=(uint8_t)~1u;p[42]&=(uint8_t)~1u;p[32]=5;p[10]|=128u;put(m,object+26u,0xff00);put(m,object+46u,63);s3k_put32(o+52,0x8d344);TRY(s3k_play_sfx(m,0xd0,bus,user));
            cpu_time(16,16,12,20);                                                  /* TONGARA-EXTRAS: 68000 time: st, move.w, lea, jsr CreateChild6_Simple */
            RAM(m,S3K_RAM_ANIM_COUNTERS)[15]=255;put(m,0xfffffa92u,0x6000);uint32_t table=0x84b00;unsigned made;TRY(s3k_create_child6_simple(m,object,&table,&made));
            cpu_time(12,20);                                                        /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
            table=0x681b4;TRY(s3k_create_child1_normal(m,object,&table,&made));TRY(pose(m));}}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8D33E: jmp Sprite_CheckDeleteTouch */
        return s3k_sprite_check_delete(m,object,0,1,0);}
    if(code==0x8d4ccu){
        cpu_time(12,(o[4]&128u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_8D4CC: tst.b, bpl.s */
        if(!(o[4]&128u)){
            uint32_t boss;uint16_t n;int found;
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_8D4E4: jsr AllocateObject */
            TRY(s3k_allocate_object(m,&boss,&n,&found));
            cpu_time(found?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: bne.w */
            if(!found) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_8D47A: rts */
            else cpu_time(20,16,16,12);                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, jmp Go_Delete_Sprite_2 */
            if(!found)return S3K_OK;
            s3k_put32(RAM(m,boss),0x729ba);put(m,boss+16u,0x44a0);put(m,boss+20u,0x780);return s3k_go_delete_sprite2(m,object);}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(swing(m,object));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject*)(void*)o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch2 */
        return s3k_sprite_check_delete(m,object,1,1,0);}
    if(code==0x8d36au || code==0x8d3acu || code==0x8d47cu) cpu_time(20);            /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
    if(code==0x8d36au || code==0x8d3acu || code==0x8d47cu){TRY(swing(m,object));}
    if(code!=0x8d40eu) cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    if(code==0x8d40eu)gravity(o);else s3k_move_sprite2((S3kObject*)(void*)o);follow(m,object);
    if(code==0x8d47cu) cpu_time(16,w(m,object+16u)>=0x4440u?8:10);                  /* TONGARA-EXTRAS: 68000 time: loc_8D47C: cmpi.w, blo.s */
    if(code==0x8d47cu && w(m,object+16u)>=0x4440u) cpu_time(20,16,8,16,20,16,16,16,16);/* TONGARA-EXTRAS: 68000 time: move.l, clr.w, lea, clr.b, bset, move.w, move.w, move.b, clr.b */
    if(code==0x8d370u || code==0x8d36au){
        uint16_t n=0;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
        TRY(s3k_object_wait(m,&object,&n,callback,&host));}
    else if(code==0x8d3acu){
        uint32_t knux=(uint32_t)s3k_signed16(w(m,0xfffffaa4u));uint8_t hi,lo;TRY(s3k_read8(m,knux+16u,&hi));TRY(s3k_read8(m,knux+17u,&lo));
        cpu_time(12,12,12,8,(uint16_t)(((unsigned)hi*256u+lo)-w(m,object+16u))>=80u?10:8);/* TONGARA-EXTRAS: 68000 time: movea.w, move.w, sub.w, cmpi.w, bhs.s */
        if((uint16_t)(((unsigned)hi*256u+lo)-w(m,object+16u))<80u) cpu_time(20,20,16,24);/* TONGARA-EXTRAS: 68000 time: bset, move.l, move.w, move.l */
        if((uint16_t)(((unsigned)hi*256u+lo)-w(m,object+16u))<80u){uint8_t flags;TRY(s3k_read8(m,knux+56u,&flags));if((knux&0xffffffu)>=0xff0000u)RAM(m,knux)[56]=(uint8_t)(flags|2u);s3k_put32(o,0x8d36a);put(m,object+46u,31);s3k_put32(o+52,0x8d3f2);}}
    else if(code==0x8d40eu){
        cpu_time(12,(w(m,object+26u)&0x8000u)?10:8);                                /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(!(w(m,object+26u)&0x8000u)) cpu_time(12,12,w(m,object+20u)<w(m,object+58u)?10:8);/* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.s */
        if(!(w(m,object+26u)&0x8000u) && w(m,object+20u)>=w(m,object+58u)) cpu_time(20,16,16,24,20);/* TONGARA-EXTRAS: 68000 time: move.l, clr.w, move.w, move.l, jsr Swing_Setup1 */
        if(!(w(m,object+26u)&0x8000u) && w(m,object+20u)>=w(m,object+58u)){s3k_put32(o,0x8d36a);put(m,object+24u,0);put(m,object+46u,95);s3k_put32(o+52,0x8d450);TRY(s3k_swing_setup1(m,object));}}
    else if(code==0x8d47cu && w(m,object+16u)>=0x4440u){s3k_put32(o,0x8d4cc);put(m,S3K_RAM_SCREEN_SHAKE_FLAG,0);p[46]=0;p[42]|=2u;put(m,S3K_RAM_PLAYER_1+24u,0xff00);put(m,S3K_RAM_PLAYER_1+26u,0xfa00);p[32]=2;p[64]=0;}
    TRY(pose(m));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite or Sprite_CheckDeleteTouch */
    return code==0x8d47cu?s3k_draw_sprite(m,object):s3k_sprite_check_delete(m,object,0,1,0);
}
