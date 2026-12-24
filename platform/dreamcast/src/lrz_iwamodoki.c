/* Iwamodoki: original proximity fuse, explosion and four fragments. */
#include "s3k.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
S3kResult s3k_lrz_iwamodoki_state(S3kMemory *m,uint32_t a,uint32_t code,S3kZ80Bus bus,void *user);
typedef struct{S3kZ80Bus bus;void *user;} Host;
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *counter){(void)counter;Host *h=user;return s3k_lrz_iwamodoki_state(m,*a,code,h->bus,h->user);}
S3kResult s3k_lrz_iwamodoki_state(S3kMemory *m,uint32_t a,uint32_t code,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=R(a);Host h={bus,user};
    if(code==0x8fae6u)cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_Iwamodoki: jsr Obj_WaitOffscreen */
    if(code==0x8fae6u)return s3k_obj_wait_offscreen(m,a,0x8faecu);
    if(code==0x8fb76u){
        cpu_time(20,20,16,8,12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_8FB76: move.l, bset, clr.b, lea, jmp CreateChild2_Complex */
        s3k_put32(o,0x1e5e0u);o[42]|=0x80;o[5]=0;uint32_t last=0;int failed;return s3k_create_child2_complex(m,a,0x8fbd6u,&last,&failed);}
    if(code==0x8fb90u){
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_8FB90: movea.l, jsr SetUp_ObjAttributes3 */
        uint32_t table=s3k_be32(o+62);TRY(s3k_set_up_obj_attributes(m,a,&table,3));
        cpu_time(20,20,12,10,4,12,12);                                              /* TONGARA-EXTRAS: 68000 time: bset, move.l, move.b, lsr.b, addq.b, move.b, jmp Sprite_CheckDeleteTouchXY */
        o[43]|=8;s3k_put32(o,0x86d5eu);o[34]=(uint8_t)((o[44]>>2)+6u);return s3k_sprite_check_delete(m,a,0,1,1);
    }
    if(code==0x8fbb8u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8FBB8: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_Raw */
        uint16_t counter=0;return s3k_animate_raw(m,&a,&counter,callback,&h);}
    if(code!=0x8faecu)return S3K_UNMAPPED;
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    switch(o[5]){
    case 0:{
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8FB42: lea, jmp SetUp_ObjAttributes */
        uint32_t table=0x8fbc4u;TRY(s3k_set_up_obj_attributes(m,a,&table,1));break;}
    case 2:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8FB4C: jsr Find_SonicTails */
        uint16_t direction,vertical,dx,dy;uint32_t player;s3k_find_sonic_tails(m,a,&direction,&vertical,&dx,&dy,&player);
        cpu_time(8,dx>=0x40u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(dx<0x40u)cpu_time(16,24,24);                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_8FB6E: rts */
        if(dx<0x40u){o[5]=4;s3k_put32(o+48,0x8fc30u);s3k_put32(o+52,0x8fb76u);}break;}
    case 4:{
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8FB70: jmp Animate_RawMultiDelay */
        uint16_t counter=0;int changed;TRY(s3k_animate_raw_multi_delay(m,&a,0,1,&counter,callback,&h,&changed));o=R(a);break;}
    default:return S3K_UNMAPPED;
    }
    uint16_t distance=(uint16_t)((s3k_be16(o+16)&0xff80u)-s3k_be16(R(S3K_RAM_CAMERA_COARSE_BACK)));
    cpu_time(12,8,12,8,distance>0x280u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w, bhi.s */
    if(distance>0x280u)cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: loc_8FB2A: jsr Displace_PlayerOffObject */
    if(distance>0x280u){s3k_displace_player_off_object(m,a);uint16_t respawn=s3k_be16(o+72);
        cpu_time(12,12,respawn?8:10);                                               /* TONGARA-EXTRAS: 68000 time: jmp loc_85088, move.w, beq.s */
        if(respawn)cpu_time(4,16);                                                  /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
        cpu_time(20,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_85094: bset, move.l, rts */
        if(respawn)*R(respawn)&=0x7f;
        o[42]|=0x80;s3k_put32(o,S3K_ROM_DELETE_CURRENT_SPRITE);return S3K_OK;}
    cpu_time(16,(o[42]&0x80u)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if(o[42]&0x80u)cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_8FB36: jmp Displace_PlayerOffObject */
    if(o[42]&0x80u){s3k_displace_player_off_object(m,a);return S3K_OK;}
    cpu_time(4,4,4,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: moveq, moveq, moveq, move.w, jsr SolidObjectFull */
    S3kSolidResult result;TRY(s3k_solid_object_full(m,a,0x17,12,11,s3k_be16(o+16),0,bus,user,&result));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a);
}
S3kResult s3k_lrz_iwamodoki_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x8fae6u||code==0x8faecu||code==0x8fb76u||code==0x8fb90u||code==0x8fbb8u;
    if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    return s3k_lrz_iwamodoki_state(m,a,code,bus,user);
}
