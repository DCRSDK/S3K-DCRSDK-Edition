/* Distinct lower-route box/camera/controller source; player integration deferred. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_endsign.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t word(const uint8_t *o,unsigned a){return s3k_be16(o+a);}
static S3kResult music(S3kMemory *m,uint32_t code,unsigned subtype){
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    uint32_t actor;uint16_t counter;int found;TRY(s3k_allocate_object(m,&actor,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    if(found && subtype) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.b */
    if(subtype) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_8D12A: rts */
    if(found){s3k_put32(RAM(m,actor),code);if(subtype)RAM(m,actor)[44]=(uint8_t)subtype;}return S3K_OK;}
static S3kResult child(S3kMemory *m,uint32_t object,uint32_t table,int simple){unsigned made;return simple?s3k_create_child6_simple(m,object,&table,&made):s3k_create_child1_normal(m,object,&table,&made);}
typedef struct{S3kZ80Bus bus;void *user;} Host;
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){(void)counter;Host *h=user;int handled;if(code==S3K_ROM_GO_DELETE_SPRITE)return s3k_go_delete_sprite(m,*object);if(code==0x85ba8){S3kResult r=s3k_endsign_objects_call(m,code,*object,h->bus,h->user,&handled);return handled?r:S3K_UNMAPPED;}S3kResult r=s3k_lbz1_route_box_call(m,code,*object,h->bus,h->user,&handled);return handled?r:S3K_UNMAPPED;}
S3kResult s3k_lbz1_route_box_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);uint32_t target=s3k_be32(o+52);
    *handled=code==0x8cf80 || code==0x8cfb2 || code==0x8cfc8 || code==0x8d018 || code==0x8d02e || code==0x8d046 || code==0x8d056 || code==0x8d082 || code==0x8d0ae || (code==S3K_ROM_OBJ_WAIT && (target==0x8d082 || (target==S3K_ROM_GO_DELETE_SPRITE && word(o,20)==0xa20))) || (code==0x85668 && target==0x85ba8);if(!*handled)return S3K_OK;
    Host host={bus,user};uint16_t counter=0;if(code==S3K_ROM_OBJ_WAIT)return s3k_object_wait(m,&object,&counter,callback,&host);if(code==0x85668)return s3k_wait_fade_to_level_music(m,&object,callback,&host);
    switch(code){
    case 0x8cf80:{
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Check_CameraInRange */
        int alive;TRY(s3k_boss_check_camera_in_range(m,object,0x8cf70,0x8cf8a,&alive));if(!alive)return S3K_OK;
        cpu_time(16,16,16,16,16,18,12,8,20);                                        /* TONGARA-EXTRAS: 68000 time: move.w to move.w, bsr.w sub_8D0EA: lea, move.w, jsr Queue_Kos_Module */
        s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_Y),0x7b6);s3k_put16(RAM(m,S3K_RAM_CAMERA_MAX_Y),0x936);s3k_put16(RAM(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS),0x936);s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_X),0x3bc0);s3k_put16(RAM(m,S3K_RAM_CAMERA_MAX_X),0x3c80);TRY(s3k_queue_kos_module(m,0x375358,0x9ac0));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,0x37567a,0x8ac0));
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jmp Load_PLC_Raw */
        TRY(s3k_load_plc_raw(m,0x83d64));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        TRY(child(m,object,0x8d26c,0));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,0x8cfb2);}
    /* fall through */
    case 0x8cfb2:
        cpu_time(16,s3k_be16(RAM(m,S3K_RAM_CAMERA_Y))<0x932u?10:8);                 /* TONGARA-EXTRAS: 68000 time: loc_8CFB2: cmpi.w, blo.s */
        if(s3k_be16(RAM(m,S3K_RAM_CAMERA_Y))>=0x932u) cpu_time(20,20);              /* TONGARA-EXTRAS: 68000 time: move.l, bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(s3k_be16(RAM(m,S3K_RAM_CAMERA_Y))>=0x932u){s3k_put32(o,0x8cfc8);o[56]|=2u;}return S3K_OK;
    case 0x8cfc8:
        cpu_time(12,8,8,(o[56]&5u)!=5u?10:12);                                      /* TONGARA-EXTRAS: 68000 time: loc_8CFC8: move.b, andi.b, cmpi.b, bne.w */
        if((o[56]&5u)!=5u) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_8CF08: rts */
        if((o[56]&5u)!=5u)return S3K_OK;
        cpu_time(20,16,8,12,12);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, move.w */
        s3k_put32(o,0x8d018);s3k_put16(o+46,31);s3k_put16(RAM(m,0xfffffa98u),0xa80);s3k_put16(RAM(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS),0xa80);TRY(music(m,0x85b0a,0));
        cpu_time(16,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_8CFFE: clr.b, lea, jsr CreateChild6_Simple */
        *RAM(m,0xfffffe1eu)=0;TRY(child(m,object,0x84b12,1));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild6_Simple */
        return child(m,object,0x8d27a,1);
    case 0x8d018:
        cpu_time(16,(uint16_t)(word(o,46)-1u)&0x8000u?10:8);                        /* TONGARA-EXTRAS: 68000 time: loc_8D018: subq.w, bmi.s */
        if(!((uint16_t)(word(o,46)-1u)&0x8000u)) cpu_time(16);                      /* TONGARA-EXTRAS: 68000 time: rts */
        if((uint16_t)(word(o,46)-1u)&0x8000u) cpu_time(20,16,16);                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w, rts */
        s3k_put16(o+46,(uint16_t)(word(o,46)-1u));if(word(o,46)&0x8000u){s3k_put32(o,0x8d02e);s3k_put16(RAM(m,S3K_RAM_EVENTS_FG_4),0x55);}return S3K_OK;
    case 0x8d02e:
        cpu_time(16,s3k_be16(RAM(m,S3K_RAM_CAMERA_Y))<0xa7cu?10:8);                 /* TONGARA-EXTRAS: 68000 time: loc_8D02E: cmpi.w, blo.s */
        if(s3k_be16(RAM(m,S3K_RAM_CAMERA_Y))>=0xa7cu) cpu_time(20,24);              /* TONGARA-EXTRAS: 68000 time: move.l, move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(s3k_be16(RAM(m,S3K_RAM_CAMERA_Y))>=0xa7cu){s3k_put32(o,0x85668);s3k_put32(o+52,0x85ba8);}return S3K_OK;
    case 0x8d046:{
        cpu_time(20,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: loc_8D046: move.l, lea, jmp CreateChild3_NormalRepeated */
        s3k_put32(o,0x8d056);uint32_t last;int failed;return s3k_create_child3_normal_repeated(m,object,0x8d25c,&last,&failed);}
    case 0x8d056:{uint32_t parent=(uint32_t)(int32_t)(int16_t)word(o,70)&0xffffffu;uint8_t flag;TRY(s3k_read8(m,parent+56,&flag));
        cpu_time(12,16,(flag&2u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_8D056: movea.w, btst, beq.s */
        if(flag&2u) cpu_time(20,16,24,12,o[44]?10:8);                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.l, tst.b, bne.s */
        if((flag&2u) && !o[44]) cpu_time(18);                                       /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8D116 */
        if(flag&2u){s3k_put32(o,S3K_ROM_OBJ_WAIT);s3k_put16(o+46,119);s3k_put32(o+52,0x8d082);if(!o[44])TRY(music(m,0x85b30,0x2e));}
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_8D080: rts */
        return S3K_OK;}
    case 0x8d082:{
        cpu_time(20,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_8D082: bset, moveq, jsr Play_SFX */
        o[56]|=8u;TRY(s3k_play_sfx(m,0x50,bus,user));uint32_t last;uint16_t count;int found;
        cpu_uncounted(1);                                                           /* TONGARA-EXTRAS: the port finding a1; the 68000 makes no such call */
        S3kResult e=s3k_allocate_object_after(m,object,&last,&count,&found);
        cpu_uncounted(0);                                                           /* TONGARA-EXTRAS: counted again */
        TRY(e);
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        uint32_t table=0x8d264;unsigned made;TRY(s3k_create_child1_normal(m,object,&table,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(made) cpu_time(12,12,20);                                                /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, move.b */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8D0AA: jmp Go_Delete_Sprite_2 */
        if(made){s3k_put16(RAM(m,last)+70,word(o,70));RAM(m,last)[44]=o[44];}return s3k_go_delete_sprite2(m,object);}
    case 0x8d0ae:{
        cpu_time(20,16,24,4,12,22,16,12,12);                                        /* TONGARA-EXTRAS: 68000 time: loc_8D0AE: move.l to jmp CreateChild1_Normal */
        s3k_put32(o,S3K_ROM_OBJ_WAIT);s3k_put16(o+46,255);s3k_put32(o+52,S3K_ROM_GO_DELETE_SPRITE);const uint8_t *x;TRY(s3k_rom_slice(&m->rom,0x8d0e0u+o[44],2,&x));s3k_put16(o+16,s3k_be16(x));s3k_put16(o+20,0xa20);return child(m,object,0x83fee,0);}
    }
    return S3K_UNMAPPED;
}
