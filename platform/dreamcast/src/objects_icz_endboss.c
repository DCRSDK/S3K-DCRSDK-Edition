/* Original IceCap end-boss frost attacks. ROM tables retain attack geometry. */
#include "s3k_icz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_endsign.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(const uint8_t *o,unsigned a){return s3k_be16(o+a);}
static void put(uint8_t *o,unsigned a,uint16_t v){s3k_put16(o+a,v);}
static uint8_t *parent(S3kMemory *m,uint8_t *o){return RAM(m,(uint32_t)s3k_signed16(w(o,70)));}
static S3kResult word(S3kMemory *m,uint32_t a,uint16_t *v){const uint8_t *p;TRY(s3k_rom_slice(&m->rom,a,2,&p));*v=s3k_be16(p);return S3K_OK;}
static S3kResult frost_setup(S3kMemory *m,uint32_t object){
    uint8_t *o=RAM(m,object),*p=parent(m,o);uint16_t mode=w(p,38),offset,value;unsigned subtype=o[44];
    cpu_time(12,12,4,12,8,14,8,22,8,14,8,14,16,8,14,8,22,8,(uint8_t)mode==6?10:8);  /* TONGARA-EXTRAS: 68000 time: loc_72168: movea.w to cmpi.b, beq.s */
    if((uint8_t)mode==6) cpu_time(24,16);                                           /* TONGARA-EXTRAS: 68000 time: move.l, rts */
    if((uint8_t)mode!=6) cpu_time(4,30,16);                                         /* TONGARA-EXTRAS: 68000 time: add.w, move.l, rts */
    TRY(word(m,0x721f4u+mode,&offset));TRY(word(m,0x721f4u+offset+subtype,&value));put(o,66,value);
    TRY(word(m,0x7222cu+mode,&offset));const uint8_t *flags;TRY(s3k_rom_slice(&m->rom,0x7222cu+offset+subtype,1,&flags));o[4]|=*flags;
    TRY(word(m,0x721c2u+mode,&offset));TRY(word(m,0x721c2u+offset+subtype,&value));put(o,46,value);
    if((uint8_t)mode==6)s3k_put32(o+48,0x7239c);
    else{const uint8_t *animation;TRY(s3k_rom_slice(&m->rom,0x721d8u+2u*subtype,4,&animation));s3k_put32(o+48,s3k_be32(animation));}
    return S3K_OK;
}
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){
    (void)user;(void)counter;uint8_t *o=RAM(m,*object);
    if(code==0x71e82) cpu_time(16,16,8,12);                                         /* TONGARA-EXTRAS: 68000 time: loc_71E82: move.w, move.w, lea, jmp CreateChild6_Simple */
    if(code==0x71e82){put(o,46,0x17);put(o,38,6);uint32_t table=0x7235e;unsigned made;return s3k_create_child6_simple(m,*object,&table,&made);}
    if(code==0x71f1e) cpu_time(16,12,20,16);                                        /* TONGARA-EXTRAS: 68000 time: loc_71F1E: move.b, movea.w, move.b, rts */
    if(code==0x71f1e){o[5]=2;o[58]=parent(m,o)[56];return S3K_OK;}
    if(code==0x7203c) cpu_time(12,20,16,w(parent(m,o),38)==6?8:10);                 /* TONGARA-EXTRAS: 68000 time: loc_7203C: movea.w, move.l, cmpi.w, bne.s */
    if(code==0x7203c && w(parent(m,o),38)==6) cpu_time(20);                         /* TONGARA-EXTRAS: 68000 time: move.l */
    if(code==0x7203c) cpu_time(24,16);                                              /* TONGARA-EXTRAS: 68000 time: move.l, rts */
    if(code==0x7203c){s3k_put32(o,w(parent(m,o),38)==6?0x72092:0x7205e);s3k_put32(o+52,S3K_ROM_GO_DELETE_SPRITE);return S3K_OK;}
    if(code==S3K_ROM_GO_DELETE_SPRITE)return s3k_go_delete_sprite(m,*object);
    return S3K_UNMAPPED;
}
static S3kResult wait(S3kMemory *m,uint32_t object){
    uint16_t counter=0;
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
    return s3k_object_wait(m,&object,&counter,callback,NULL);
}
static S3kResult fragment(S3kMemory *m,uint32_t object,unsigned index){
    uint8_t *o=RAM(m,object);
    cpu_time(20,20,16,18);                                                          /* TONGARA-EXTRAS: 68000 time: loc_849D8: bset, move.l, clr.b, bsr.w Set_IndexedVelocity */
    o[42]|=128;s3k_put32(o,S3K_ROM_OBJ_FLICKERMOVE);o[40]=0;TRY(s3k_set_indexed_velocity(m,object,(uint16_t)index));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,object);
}
static S3kResult shell(S3kMemory *m,uint32_t object,int platform,S3kZ80Bus bus,void *user){
    uint8_t *o=RAM(m,object),*p=parent(m,o);uint16_t old_x=w(o,16);unsigned state=o[5];
    if(platform) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_71F30: move.w */
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    if(!state && !platform) cpu_time(8,12);                                         /* TONGARA-EXTRAS: 68000 time: loc_71ECA: lea, jmp SetUp_ObjAttributes3 */
    if(!state && platform) cpu_time(8,20);                                          /* TONGARA-EXTRAS: 68000 time: loc_71F7A: lea, jsr SetUp_ObjAttributes3 */
    if(!state){
        uint32_t table=platform?0x7231e:0x72318;TRY(s3k_set_up_obj_attributes(m,object,&table,3));
        if(platform) cpu_time(12,8,12);                                             /* TONGARA-EXTRAS: 68000 time: movea.w, lea, jmp CreateChild1_Normal */
        if(platform){table=0x72364;unsigned made;TRY(s3k_create_child1_normal(m,object,&table,&made));}}
    else if(state==2 || state==4){
        if(platform) cpu_time(12,16,(p[56]&2)?8:10);                                /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
        if(platform && (p[56]&2)) cpu_time(18,12,8,w(p,38)==2?10:12);               /* TONGARA-EXTRAS: 68000 time: bsr.w loc_72006: move.w, cmpi.w, beq.w */
        if(platform && (p[56]&2) && w(p,38)==2) cpu_time(16);                       /* TONGARA-EXTRAS: 68000 time: rts */
        if(platform && (p[56]&2) && w(p,38)!=2) cpu_time(12,8,12);                  /* TONGARA-EXTRAS: 68000 time: move.w, lea, jmp CreateChild6_Simple */
        if(platform && (p[56]&2) && w(p,38)!=2){put(o,38,w(p,38));uint32_t table=0x72358;unsigned made;TRY(s3k_create_child6_simple(m,object,&table,&made));}
        if(state==2 && !platform) cpu_time(12);                                     /* TONGARA-EXTRAS: 68000 time: loc_71ED4: movea.w */
        if(state==2) cpu_time(12,12,12,4,8,((o[58]^p[56])&4)?8:10);                 /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, eor.b, andi.b, beq.s */
        if(state==2 && ((o[58]^p[56])&4)) cpu_time(4,10,(p[56]&4)?10:8);            /* TONGARA-EXTRAS: 68000 time: moveq, btst, bne.s */
        if(state==2 && ((o[58]^p[56])&4) && !(p[56]&4)) cpu_time(4);                /* TONGARA-EXTRAS: 68000 time: neg.b */
        if(state==2 && ((o[58]^p[56])&4)) cpu_time(12,16,16,24);                    /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.l */
        if(state==2) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if(state==2){unsigned changed=(o[58]^p[56])&4;o[58]=p[56];if(changed){o[64]=(p[56]&4)?1:255;o[5]=4;put(o,46,platform?0x42:0x24);s3k_put32(o+52,0x71f1e);}}
        else{
            cpu_time(12,16);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, add.b */
            o[67]=(uint8_t)(o[67]+o[64]);TRY(wait(m,object));}
    }else return S3K_UNMAPPED;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,object));
    if(platform) cpu_time(4,4,4,8,20);                                              /* TONGARA-EXTRAS: 68000 time: moveq, moveq, moveq, move.w, jsr SolidObjectFull */
    if(platform){S3kSolidResult result;TRY(s3k_solid_object_full(m,object,0x23,4,0xa,old_x,0,bus,user,&result));}
    cpu_time(4,12,12,p[59]?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, movea.w, tst.b, bne.s */
    if(!p[59]) cpu_time(12);                                                        /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if(!p[59])return s3k_draw_sprite(m,object);
    unsigned velocity_index=platform?(o[42]&24u):0;
    if(platform) cpu_time(20,12,8,(o[42]&24u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: jsr Displace_PlayerOffObject: move.b, andi.b, beq.s */
    if(platform && (o[42]&24u)) cpu_time(20,(o[42]&8u)?8:10);                       /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
    if(platform && (o[42]&8u)) cpu_time(8,20,20);                                   /* TONGARA-EXTRAS: 68000 time: lea, bclr, bset */
    if(platform && (o[42]&24u)) cpu_time(20,(o[42]&16u)?8:10);                      /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
    if(platform && (o[42]&16u)) cpu_time(8,20,20);                                  /* TONGARA-EXTRAS: 68000 time: lea, bclr, bset */
    if(platform) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp loc_849D8 */
    if(platform)for(unsigned i=0;i<2;i++){unsigned bit=8u<<i;if(o[42]&bit){o[42]&=(uint8_t)~bit;uint8_t *rider=RAM(m,i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);rider[42]=(uint8_t)((rider[42]&247u)|2u);}}
    return fragment(m,object,velocity_index);
}
typedef struct{S3kZ80Bus bus;void *user;} Host;
static S3kResult ship(S3kMemory *m,uint32_t object){
    cpu_time(12,20,4,8,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal: moveq, move.w, jsr AllocateObjectAfterCurrent */
    uint32_t allocated;uint16_t count;int found;TRY(s3k_allocate_object_after(m,object,&allocated,&count,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(!found) cpu_time(16,10);                                                     /* TONGARA-EXTRAS: 68000 time: rts, bne.s */
    if(!found)return S3K_OK;
    cpu_time(12,28,20,20,12,12,8,12,4,4,12,12,8,12,4,4,12,4,14,4,16);               /* TONGARA-EXTRAS: 68000 time: move.w to dbf, moveq, rts */
    cpu_time(8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: bne.s, move.b */
    uint8_t *o=RAM(m,allocated),*p=RAM(m,object);const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x72338,6,&data));
    put(o,70,(uint16_t)object);s3k_put32(o+12,s3k_be32(p+12));put(o,10,w(p,10));s3k_put32(o,s3k_be32(data));o[44]=9;o[66]=data[4];o[67]=data[5];put(o,16,(uint16_t)(w(p,16)+(int8_t)data[4]));put(o,20,(uint16_t)(w(p,20)+(int8_t)data[5]));return S3K_OK;
}
static S3kResult children(S3kMemory *m,uint32_t object,uint32_t table,int simple){unsigned made;return simple?s3k_create_child6_simple(m,object,&table,&made):s3k_create_child1_normal(m,object,&table,&made);}
static S3kResult parent_callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){
    (void)counter;Host *h=user;uint8_t *o=RAM(m,*object);
    switch(code){
    case 0x71c0e:
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_71C0E: move.l, rts */
        s3k_put32(o,0x71c16);return S3K_OK;
    case 0x71c84:
        cpu_time(16,18,8,12,12,16,20,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_71C84: move.w, bsr.w sub_72120: move.w to rts */
        cpu_time(16,16,24,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, move.w, rts */
        put(o,68,0x7fff);put(o,62,0xc0);put(o,26,0xc0);put(o,64,0x10);o[56]&=254;o[5]=4;put(o,46,63);s3k_put32(o+52,0x71cec);put(o,70,0xbf);return S3K_OK;
    case 0x71cec:
        cpu_time(20,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_71CEC: bset, move.w, move.l, rts */
        o[56]|=4;put(o,46,63);s3k_put32(o+52,0x71d02);return S3K_OK;
    case 0x71d02:
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_71D02: move.w, move.w, move.w, move.l, rts */
        put(o,46,63);put(o,24,0xff80);put(o,68,0x17f);s3k_put32(o+52,0x71d1e);return S3K_OK;
    case 0x71d1e:{
        cpu_time(24,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_71D1E: move.l, moveq, jsr Play_SFX */
        s3k_put32(o+52,0x71d46);TRY(s3k_play_sfx(m,0x7f,h->bus,h->user));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7213A */
        int handled;TRY(s3k_icz_endboss_call(m,0x7213a,*object,h->bus,h->user,&handled));
        cpu_time(16,w(o,38)!=2?10:12);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.w */
        if(w(o,38)!=2) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
        if(w(o,38)==2) cpu_time(8,12);                                              /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild6_Simple */
        return w(o,38)==2?children(m,*object,0x72352,1):S3K_OK;}
    case 0x71d46:
        cpu_time(20,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_71D46: bclr, move.w, move.l, rts */
        o[56]&=253;put(o,46,63);s3k_put32(o+52,0x71d1e);return S3K_OK;
    case 0x71d80:
        cpu_time(20,20,24,8,12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_71D80: move.l, bset, move.l, lea, jmp CreateChild1_Normal */
        s3k_put32(o,S3K_ROM_OBJ_WAIT);o[56]|=16;s3k_put32(o+52,0x71d9e);return children(m,*object,0x7236c,0);
    case 0x71d9e:{
        cpu_time(20,16,16,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_71D9E: move.l, st, clr.b, jsr AllocateObject */
        s3k_put32(o,0x71de2);RAM(m,0xfffffaa8)[0]=255;RAM(m,S3K_RAM_BOSS_FLAG)[0]=0;uint32_t allocated;uint16_t count;int found;TRY(s3k_allocate_object(m,&allocated,&count,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found) cpu_time(20,16,16);                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
        cpu_time(12,8,12,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, move.w, jsr AllocateObject */
        if(found){uint8_t *capsule=RAM(m,allocated);s3k_put32(capsule,0x86540);put(capsule,16,0x4560);put(capsule,20,0x6a3);}
        s3k_put16(RAM(m,0xfffffa92),(uint16_t)(s3k_be16(RAM(m,0xfffffab4))+0x130));TRY(s3k_allocate_object(m,&allocated,&count,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(found)s3k_put32(RAM(m,allocated),0x84a48);
        return S3K_OK;}
    default:return S3K_UNMAPPED;
    }
}
static S3kResult parent_wait(S3kMemory *m,uint32_t object,Host *h){uint16_t counter=0;return s3k_object_wait(m,&object,&counter,parent_callback,h);}
static S3kResult boss_body(S3kMemory *m,uint32_t object,Host *h){
    uint8_t *o=RAM(m,object);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_71C16: moveq, move.b, move.w, jsr */
    switch(o[5]){
    case 0:{
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_71C36: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x72306;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(16,16,16,24);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.l */
        o[41]=8;put(o,26,0x80);put(o,46,0xcf);s3k_put32(o+52,0x71c84);TRY(ship(m,object));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        TRY(children(m,object,0x7233e,0));break;}
    case 2:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_71C78: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(parent_wait(m,object,h));break;
    case 4:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_71CAA: jsr Swing_UpAndDown */
        int turned;TRY(s3k_swing(m,object,0,&turned));
        cpu_time(16,w(o,68)!=0?10:8);                                               /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if(w(o,68)==0) cpu_time(16,20,16);                                          /* TONGARA-EXTRAS: 68000 time: neg.w, bchg, move.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        put(o,68,(uint16_t)(w(o,68)-1));if(w(o,68)&0x8000){put(o,24,(uint16_t)(0u-w(o,24)));o[4]^=1;put(o,68,0x17f);}s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(16,RAM(m,S3K_RAM_PLAYER_1)[56]==2?8:10);                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if(RAM(m,S3K_RAM_PLAYER_1)[56]==2) cpu_time(16,w(o,70)!=0?10:8);            /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if(RAM(m,S3K_RAM_PLAYER_1)[56]==2 && w(o,70)==0) cpu_time(16,20);           /* TONGARA-EXTRAS: 68000 time: move.w, bchg */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        if(RAM(m,S3K_RAM_PLAYER_1)[56]==2){put(o,70,(uint16_t)(w(o,70)-1));if(w(o,70)&0x8000){put(o,70,0x7f);o[56]^=4;}}TRY(parent_wait(m,object,h));break;}
    case 6:
        cpu_time(16,w(o,60)==0?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_71D64: subq.w, bmi.s */
        if(w(o,60)==0) cpu_time(16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.b, rts */
        if(w(o,60)!=0) cpu_time(32,12);                                             /* TONGARA-EXTRAS: 68000 time: addi.l, jmp Obj_Wait */
        put(o,60,(uint16_t)(w(o,60)-1));if(w(o,60)&0x8000)o[5]=4;else{s3k_put32(o+20,s3k_be32(o+20)+0x8000);TRY(parent_wait(m,object,h));}break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(18,12,o[40]?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7225C: tst.b, bne.s */
    if(o[40]) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if(!o[40]){
        cpu_time(12,o[41]?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
        int snow_there=!o[41] && s3k_be32(RAM(m,(uint32_t)s3k_signed16(s3k_be16(RAM(m,0xfffffaae)))))==0x8b660;   /* TONGARA-EXTRAS: 68000 time: for the costs */
        if(!o[41]) cpu_time(20,24,12,20,snow_there?8:10);                           /* TONGARA-EXTRAS: 68000 time: loc_722C6: move.l, move.l, movea.w, cmpi.l, bne.s */
        if(snow_there) cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: bset */
        if(!o[41]) cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: jmp BossDefeated_StopTimer */
        if(!o[41]){s3k_put32(o,0x85668);s3k_put32(o+52,0x71d80);uint8_t *snow=RAM(m,(uint32_t)s3k_signed16(s3k_be16(RAM(m,0xfffffaae))));if(s3k_be32(snow)==0x8b660)snow[56]|=32;TRY(s3k_boss_defeated(m,object,1,h->bus,h->user));}
        else{
            cpu_time(12,o[32]?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if(!o[32]) cpu_time(8,o[41]==2?8:10);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
            if(!o[32] && o[41]==2) cpu_time(16,16,16);                              /* TONGARA-EXTRAS: 68000 time: st, move.b, move.w */
            if(!o[32]) cpu_time(16,4,20);                                           /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
            if(!o[32]){if(o[41]==2){o[59]=255;o[5]=6;put(o,60,0x7f);}o[32]=32;TRY(s3k_play_sfx(m,0x6e,h->bus,h->user));}
            cpu_time(20,4,16,(o[32]&1)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: bset, moveq, btst, bne.s */
            if(!(o[32]&1)) cpu_time(8);                                             /* TONGARA-EXTRAS: 68000 time: addi.w */
            cpu_time(18,8,12,12);                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_722EC: lea, lea, jmp CopyWordData_2 */
            o[42]|=64;TRY(s3k_copy_word_data(m,0x722fa,0x722feu+((o[32]&1)?0:4),2));
            cpu_time(16,o[32]!=1?10:8);                                             /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
            if(o[32]==1) cpu_time(20,16,o[34]?10:8);                                /* TONGARA-EXTRAS: 68000 time: bclr, cmpi.b, bne.s */
            if(o[32]==1 && !o[34]) cpu_time(20);                                    /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            o[32]--;if(!o[32]){o[42]&=191;if(!o[34])o[40]=o[37];}}
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,object);
}
S3kResult s3k_icz_endboss_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    (void)bus;(void)user;if(!m || !handled)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);*handled=1;
    Host host={bus,user};
    if(code==0x72168)return frost_setup(m,object);
    if(code==0x71bce || code==0x71bd8){if(code==0x71bce){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: Obj_ICZEndBoss: lea, jsr Check_CameraInRange */
        int alive;TRY(s3k_boss_check_camera_in_range(m,object,0x71bbe,0x71bd8,&alive));if(!alive)return S3K_OK;}
        cpu_time(20,24,8,16,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.l, lea, move.b, jsr sub_85D6A */
        s3k_put32(o,0x71c08);s3k_put32(o+52,0x71c0e);o[38]=0x19;TRY(s3k_boss_arena_start(m,object,0x71bc6,bus,user));
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
        TRY(s3k_load_plc(m,0x70,0));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp PalLoad_Line1 */
        uint32_t palette=0x723b0;return s3k_pal_load_line1(m,&palette);}
    if(code==0x71c08) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_71C08: jmp loc_85CA4 */
    if(code==0x71c08)return s3k_boss_arena_run(m,object,bus,user,parent_callback,&host);
    if(code==0x71c16)return boss_body(m,object,&host);
    if(code==0x85668 && s3k_be32(o+52)==0x71d80)return s3k_wait_fade_to_level_music(m,&object,parent_callback,&host);
    if(code==S3K_ROM_OBJ_WAIT && s3k_be32(o+52)==0x71d9e)return parent_wait(m,object,&host);
    if(code==0x71c0e || code==0x71c84 || code==0x71cec || code==0x71d02 || code==0x71d1e || code==0x71d46 || code==0x71d80 || code==0x71d9e)return parent_callback(&host,m,code,&object,NULL);
    if(code==0x71de2){
        cpu_time(20,12,RAM(m,0xfffffaa8)[0]?10:12);                                 /* TONGARA-EXTRAS: 68000 time: loc_71DE2: move.w, tst.b, bne.w */
        if(RAM(m,0xfffffaa8)[0]) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,20);                                                       /* TONGARA-EXTRAS: 68000 time: clr.b, jsr Restore_PlayerControl */
        s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_X),s3k_be16(RAM(m,S3K_RAM_CAMERA_X)));if(RAM(m,0xfffffaa8)[0])return S3K_OK;RAM(m,0xfffffaa8)[0]=0;s3k_restore_player_control(m,S3K_RAM_PLAYER_1);
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Restore_PlayerControl2 */
        s3k_restore_player_control(m,S3K_RAM_PLAYER_2);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Restore_LevelMusic */
        TRY(s3k_restore_level_music(m,bus,user));
        cpu_time(20,16,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, lea, jsr CreateChild6_Simple */
        s3k_put16(RAM(m,0xffffee12),s3k_be16(RAM(m,0xfffffa98)));s3k_put16(RAM(m,0xfffffa92),0x47c0);TRY(children(m,object,0x84b00,1));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite_2 */
        return s3k_go_delete_sprite2(m,object);}
    if(code==0x71e98 || code==0x71f30)return shell(m,object,code==0x71f30,bus,user);
    if(code==0x71e28){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_71E28: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,object));
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
        if(!o[5]) cpu_time(8,12);                                                   /* TONGARA-EXTRAS: 68000 time: loc_71E4A: lea, jmp SetUp_ObjAttributes3 */
        if(o[5]==2) cpu_time(12,12,parent(m,o)[59]?10:8);                           /* TONGARA-EXTRAS: 68000 time: loc_71E54: movea.w, tst.b, bne.s */
        if(o[5]==2 && !parent(m,o)[59]) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(o[5]==2 && parent(m,o)[59]) cpu_time(16,16,16,24,16);                    /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.l, rts */
        if(!o[5]){uint32_t table=0x72312;TRY(s3k_set_up_obj_attributes(m,object,&table,3));}
        else if(o[5]==2){if(parent(m,o)[59]){o[5]=4;o[34]=4;put(o,46,14);s3k_put32(o+52,0x71e82);}}
        else if(o[5]==4)TRY(wait(m,object));else return S3K_UNMAPPED;
        cpu_time(4,12,12,16,(parent(m,o)[42]&128)?10:8);                            /* TONGARA-EXTRAS: 68000 time: moveq, jmp Child_Draw_Sprite_FlickerMove: movea.w, btst, bne.s */
        if(!(parent(m,o)[42]&128)) cpu_time(12);                                    /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return (parent(m,o)[42]&128)?fragment(m,object,12):s3k_draw_sprite(m,object);
    }
    if(code==0x71e82 || code==0x71f1e)return callback(NULL,m,code,&object,NULL);
    if(code==0x720c6) cpu_time(20,16,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_720C6: move.l, move.b, rts */
    if(code==0x720c6){s3k_put32(o,0x720d4);o[40]=0x9b;return S3K_OK;}
    if(code==0x720d4) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: loc_720D4: jsr Refresh_ChildPosition */
    if(code==0x720d4){
        TRY(s3k_refresh_child_position(m,object));
        cpu_time(12,16,(parent(m,o)[42]&128)?10:8,12);                              /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s, jmp */
        return (parent(m,o)[42]&128)?s3k_delete_sprite(m,object):s3k_add_sprite_to_collision_list(m,object);}
    if(code==0x72120) cpu_time(8,12,12,16,20,16);                                   /* TONGARA-EXTRAS: 68000 time: sub_72120 */
    if(code==0x72120){put(o,62,0xc0);put(o,26,0xc0);put(o,64,0x10);o[56]&=254;return S3K_OK;}
    if(code==0x7213a) cpu_time(20,12,o[59]?10:8);                                   /* TONGARA-EXTRAS: 68000 time: sub_7213A: bset, tst.b, bne.s */
    if(code==0x7213a && o[59]) cpu_time(16,16);                                     /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    if(code==0x7213a && !o[59]) cpu_time(12,8,8,22,4,12,16);                        /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, lea, move.b, addq.b, move.b, rts */
    if(code==0x7213a){o[56]|=2;if(o[59])put(o,38,2);else{const uint8_t *mode;unsigned index=o[58]&15u;TRY(s3k_rom_slice(&m->rom,0x723d0u+index,1,&mode));o[39]=*mode;o[58]=(uint8_t)(index+1);}return S3K_OK;}
    if(code==0x72020) cpu_time(8,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_72020: lea, jsr SetUp_ObjAttributes */
    if(code==0x72020){
        uint32_t table=0x72324;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(20,24,10);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.l, bra.w loc_72168 */
        s3k_put32(o,S3K_ROM_OBJ_WAIT);s3k_put32(o+52,0x7203c);return frost_setup(m,object);}
    if(code==S3K_ROM_OBJ_WAIT && s3k_be32(o+52)==0x7203c){uint16_t counter=0;return s3k_object_wait(m,&object,&counter,callback,NULL);}
    if(code==0x7203c)return callback(NULL,m,code,&object,NULL);
    if(code==0x7205e || code==0x72092){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition or Refresh_ChildPositionAdjusted */
        TRY(code==0x7205e?s3k_refresh_child_position(m,object):s3k_refresh_child_position_adjusted(m,object));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        uint16_t counter=0;int changed;TRY(s3k_animate_raw_multi_delay(m,&object,0,1,&counter,callback,NULL,&changed));o=RAM(m,object);
        cpu_time(16,o[35]<4?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
        if(o[35]>=4) cpu_time(16,o[35]>8?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhi.s */
        if(o[35]>=4 && o[35]<9) cpu_time(8,20);                                     /* TONGARA-EXTRAS: 68000 time: lea, jsr sub_8A9C6 */
        if(o[35]>=4 && o[35]<9)TRY(s3k_icz_freeze_players(m,object,code==0x7205e?0x7208a:0x720be));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
        return s3k_child_draw_sprite(m,object);
    }
    if(code==0x720f2) cpu_time(8,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_720F2: lea, jsr SetUp_ObjAttributes3 */
    if(code==0x720f2){
        uint32_t table=0x72330;TRY(s3k_set_up_obj_attributes(m,object,&table,3));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,object));
        cpu_time(20,4,12,8,8,12,4,12);                                              /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, lsr.w, addi.b, move.b, moveq, jmp Set_IndexedVelocity */
        s3k_put32(o,S3K_ROM_OBJ_FLICKERMOVE);o[34]=(uint8_t)((o[44]>>1)+0x16);return s3k_set_indexed_velocity(m,object,0x34);}
    *handled=0;return S3K_OK;
}
