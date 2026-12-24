/* LRZ boss-area stationary platforms, attached effects and debris helpers. */
#include "s3k.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
typedef struct{S3kZ80Bus bus;void *user;} Host;
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *n){Host *h=user;int handled;(void)n;S3kResult r=s3k_level_object_call(m,code,*a,h->bus,h->user,&handled);return handled?r:S3K_UNMAPPED;}
static S3kResult attributes(S3kMemory *m,uint32_t a,uint32_t t,unsigned entry){return s3k_set_up_obj_attributes(m,a,&t,entry);}
static int in_view(S3kMemory *m,uint32_t a){
    int x_in=(uint16_t)(s3k_be16(R(a+16u))-s3k_be16(R(S3K_RAM_CAMERA_X)))<0x140u,y_in=(uint16_t)(s3k_be16(R(a+20u))-s3k_be16(R(S3K_RAM_CAMERA_Y)))<0xe0u;(void)y_in; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,8,x_in?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: sub_7A040: move.w, sub.w, cmpi.w, bhs.s */
    if(x_in)cpu_time(12,12,8,y_in?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmpi.w, bhs.s */
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    return (uint16_t)(s3k_be16(R(a+16u))-s3k_be16(R(S3K_RAM_CAMERA_X)))<0x140u&&(uint16_t)(s3k_be16(R(a+20u))-s3k_be16(R(S3K_RAM_CAMERA_Y)))<0xe0u;}
static S3kResult spawn_platform(S3kMemory *m,uint32_t a,int first){unsigned count;uint32_t last,t=0x7a1b0;
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
    TRY(s3k_create_child6_simple_last(m,a,&t,&count,&last));
    cpu_time(count?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(count&&first)cpu_time(20,20,16);                                             /* TONGARA-EXTRAS: 68000 time: addi.w, move.b, move.w */
    if(count&&!first)cpu_time(20,16);                                               /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
    if(!first)cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: locret_79CCC: rts */
    if(count){uint8_t *p=R(last);p[44]=*R(a+44u);s3k_put16(p+46,first?0x37f:0x4ff);if(first)s3k_put16(p+20,(uint16_t)(s3k_be16(p+20)+0xc0u));}return S3K_OK;}
static S3kResult displace_delete(S3kMemory *m,uint32_t a){
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_79DB6: jsr Displace_PlayerOffObject */
    s3k_displace_player_off_object(m,a);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
    return s3k_go_delete_sprite(m,a);}
/* The source discards the caller's return address after destruction. */
static S3kResult boss_contact(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user,int *destroyed){
    uint32_t boss=(uint32_t)(int32_t)s3k_signed16(s3k_be16(R(0xfffffaa4u)));uint16_t code;uint8_t hi,lo;*destroyed=0;
    TRY(s3k_read8(m,boss,&hi));TRY(s3k_read8(m,boss+1u,&lo));code=(uint16_t)((unsigned)hi*256u+lo);
    cpu_time(12,8,code?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: sub_79FFE: movea.w, tst.w, beq.w */
    if(!code)cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: locret_797F8: rts */
    if(!code)return S3K_OK;
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Check_InTheirRange */
    for(unsigned axis=16;axis<=20;axis+=4){int16_t pos=s3k_signed16(s3k_be16(R(a+axis)));int16_t low=s3k_signed16((uint16_t)(s3k_be16(R(boss+axis))-0x40u)),high=s3k_signed16((uint16_t)(s3k_be16(R(boss+axis))+0x40u));
        cpu_time(12,12,8,4,pos<low?10:8);                                           /* TONGARA-EXTRAS: 68000 time: Check_InTheirRange: move.w, move.w, add.w, cmp.w, blt.s */
        if(pos>=low)cpu_time(8,4,pos>=high?10:8);                                   /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bge.s */
        if(pos<low||pos>=high)cpu_time(4,16,10,16);                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts, beq.w, rts */
        if(pos<low||pos>=high)return S3K_OK;}
    cpu_time(4,16,12,8,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, rts, beq.w, lea, jsr CreateChild6_Simple */
    unsigned count;uint32_t table=0x7a1bc;TRY(s3k_create_child6_simple(m,a,&table,&count));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Go_Delete_Sprite */
    TRY(s3k_go_delete_sprite(m,a));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Displace_PlayerOffObject */
    s3k_displace_player_off_object(m,a);
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    TRY(s3k_play_sfx(m,0x9e,bus,user));
    cpu_time(8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: addq.w, rts */
    *destroyed=1;return S3K_OK;
}
static S3kResult move_solid(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user){uint16_t x=s3k_be16(R(a+16u));
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: sub_7A064: move.w, jsr MoveSprite2 */
    s3k_move_sprite2((S3kObject *)R(a));
    cpu_time(4,4,4,8,12);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, moveq, moveq, move.w, jmp SolidObjectTop */
    return s3k_solid_object_top(m,a,0x23,0xd,x,bus,user);}
/* Only the low byte left by SolidObjectTop is tested by loc_79D82. */
static S3kResult moving_solid(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user,uint8_t *low){
    uint8_t *o=R(a);uint16_t previous=s3k_be16(o+16);
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: sub_7A064: move.w, jsr MoveSprite2 */
    s3k_move_sprite2((S3kObject *)o);*low=0;
    cpu_time(4,4,4,8,12);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, moveq, moveq, move.w, jmp SolidObjectTop */
    for(unsigned player=0;player<2;player++){
        uint32_t address=player?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1;uint8_t *p=R(address);unsigned bit=player?4:3;int reverse=*R(S3K_RAM_REVERSE_GRAVITY)!=0;
        uint16_t x=(uint16_t)(s3k_be16(p+16)-s3k_be16(o+16)+0x23u);int standing=(o[42]&(1u<<bit))!=0;
        if(standing){if(!(p[42]&2u)){*low=(uint8_t)x;if(!(x&0x8000u)&&x<0x46u){uint16_t y=(uint16_t)(s3k_be16(o+20)+(reverse?13:-13));if(!(p[46]&128u)&&p[5]<6u&&!s3k_be16(R(S3K_RAM_DEBUG_PLACEMENT)))y=(uint16_t)(y+(reverse?p[30]:-(int)p[30]));*low=(uint8_t)y;}}}
        else if(!(s3k_be16(p+26)&0x8000u)){
            *low=(uint8_t)x;if(!(x&0x8000u)&&x<0x46u){uint16_t surface=(uint16_t)(s3k_be16(o+20)+(reverse?13:-13));uint16_t foot=(uint16_t)(s3k_be16(p+20)+(reverse?-(int)(int8_t)p[30]-4:(int)(int8_t)p[30]+4));uint16_t distance=reverse?(uint16_t)(foot-surface):(uint16_t)(surface-foot);*low=(uint8_t)(reverse?surface:distance);
                if((reverse?foot<=surface:surface<=foot)&&distance>=0xfff0u&&!(p[46]&128u)&&p[5]<6u&&(p[42]&2u)){
                    int delta=(int8_t)(uint8_t)(p[30]-p[68]);if(reverse)delta=-delta;*low=p[30];if(p[42]&4u)*low=(uint8_t)delta;
                    if(!p[56]&&p[47]&&!*R(S3K_RAM_SUPER_FLAG)&&(p[43]&64u))*low=S3K_SOUND_BUBBLE_ATTACK;
                }
            }
        }
        if(!player){                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,4);                                                          /* TONGARA-EXTRAS: 68000 time: SolidObjectTop: lea, moveq */
            cpu_movem_l(4,8);                                                       /* TONGARA-EXTRAS: 68000 time: movem.l */
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.s SolidObjectTop_1P */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_movem_l(4,12);                                                      /* TONGARA-EXTRAS: 68000 time: movem.l */
            cpu_time(8,4);                                                          /* TONGARA-EXTRAS: 68000 time: lea, addq.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        TRY(s3k_solid_object_top_1p(m,a,address,0x23,13,previous,bit,bus,user));
    }return S3K_OK;
}
static S3kResult platform_ready(S3kMemory *m,uint32_t a,uint8_t low){uint8_t *o=R(a);
    int boss=s3k_be16(R(0xfffffaa4u))!=0,shown=(o[4]&128u)!=0,taken=*R(0xfffffaa9u)!=0,high=s3k_be16(o+20)>0x612u; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,boss?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_79D82: tst.w, beq.s */
    if(boss){                                                                       /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,shown?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if(shown){                                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,low?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if(!low){                                                               /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,taken?10:8);                                            /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
                if(!taken)cpu_time(16,high?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhi.s */
                if(!taken&&!high)cpu_time(20,16);                                   /* TONGARA-EXTRAS: 68000 time: move.l, st */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(!boss||shown)cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: loc_79DAA: jmp Draw_Sprite */
    if(s3k_be16(R(0xfffffaa4u))){if(!(o[4]&128u))return displace_delete(m,a);if(!low&&!*R(0xfffffaa9u)&&s3k_be16(o+20)<=0x612u){s3k_put32(o,0x79dc2);*R(0xfffffaa9u)=255;}}return s3k_draw_sprite(m,a);}
static S3kResult debris(S3kMemory *m,uint32_t a){
    uint8_t *o=R(a);unsigned sub=o[44];const uint8_t *p;uint32_t parent=(uint32_t)(int32_t)s3k_signed16(s3k_be16(o+70));
    cpu_time(4,12,4,8,22,12,12,12,12,8,4,4,8,4,4,12,12,4,30,16);                    /* TONGARA-EXTRAS: 68000 time: sub_7A07C: moveq to move.l, rts */
    TRY(s3k_rom_slice(&m->rom,0x7a0bau+(sub>>1),1,&p));o[34]=*p;
    TRY(s3k_rom_slice(&m->rom,0x7a0c4u+sub,2,&p));s3k_put16(o+16,(uint16_t)(s3k_be16(R(parent+16u))+(int8_t)p[0]));s3k_put16(o+20,(uint16_t)(s3k_be16(R(parent+20u))+(int8_t)p[1]));
    TRY(s3k_rom_slice(&m->rom,0x7a0d8u+sub*2u,4,&p));s3k_put32(o+24,s3k_be32(p));return S3K_OK;
}
S3kResult s3k_lrz3_platform_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    switch(code){case 0x79d28:case 0x79d44:case 0x79d52:case 0x79d6e:case 0x79c52:case 0x79c72:case 0x79c9e:case 0x79cb4:case 0x79cce:case 0x79db6:case 0x79dc2:case 0x79dea:case 0x79dfc:case 0x79e34:case 0x79e50:case 0x79e5a:case 0x79ffe:case 0x79cde:case 0x79cee:case 0x79cf8:case 0x79d08:case 0x79e6c:case 0x79e7c:case 0x79e9c:case 0x79f14:case 0x79f30:case 0x7a064:case 0x7a07c:*handled=1;break;default:*handled=0;return S3K_OK;}
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a);Host host={bus,user};
    switch(code){
    case 0x79d28:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_79D28: lea, jsr SetUp_ObjAttributes */
        TRY(attributes(m,a,0x7a16c,1));
        cpu_time(20,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
        s3k_put32(o,0x79d44);s3k_put16(o+26,0xff80);s3k_put16(o+58,0x20);/* fall through */
    case 0x79d44:{uint16_t time=(uint16_t)(s3k_be16(o+58)-1u);s3k_put16(o+58,time);
        cpu_time(16,(time&0x8000u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_79D44: subq.w, bmi.s */
        if(!(time&0x8000u))cpu_time(18);                                            /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7A064 */
        if(!(time&0x8000u)){uint8_t low;TRY(moving_solid(m,a,bus,user,&low));
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.w loc_79D82 */
            return platform_ready(m,a,low);}}/* fall through */
    case 0x79d52:{unsigned count;uint32_t table=0x7a1b6;
        cpu_time(20,16,16,8,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_79D52: move.l, move.w, move.w, lea, jsr CreateChild6_Simple */
        s3k_put32(o,0x79d6e);s3k_put16(o+8,0x180);s3k_put16(o+26,0x80);TRY(s3k_create_child6_simple(m,a,&table,&count));}/* fall through */
    case 0x79d6e:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_79D6E: bsr.w sub_7A064 */
        TRY(move_solid(m,a,bus,user));
        cpu_time(12,8,o[44]==1?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.b, beq.s */
        if(o[44]==1)cpu_time(12,(o[4]&128u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: loc_79DB0: tst.b, bmi.s */
        if(o[44]==1&&(o[4]&128u))cpu_time(12);                                      /* TONGARA-EXTRAS: 68000 time: loc_79DAA: jmp Draw_Sprite */
        if(o[44]==1)return o[4]&128u?s3k_draw_sprite(m,a):displace_delete(m,a);
        {uint16_t time=(uint16_t)(s3k_be16(o+46)-1u);s3k_put16(o+46,time);
        cpu_time(16,(time&0x8000u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
        if(time&0x8000u)return displace_delete(m,a);}return platform_ready(m,a,o[44]);
    case 0x79c52:{static const uint32_t init[]={0x79c72,0x79cce,0x79cce,0x79cde,0x79cf8};if(o[44]>=5)return S3K_UNMAPPED;
        cpu_time(4,12,10,14,10);                                                    /* TONGARA-EXTRAS: 68000 time: Obj_LRZ3Platform: moveq, move.b, lsl.w, jmp, bra.w */
        return s3k_lrz3_platform_call(m,init[o[44]],a,bus,user,handled);}
    case 0x79c72:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_79C72: bsr.w sub_7A040 */
        {int seen=in_view(m,a);
        cpu_time(seen?12:10);                                                       /* TONGARA-EXTRAS: 68000 time: beq.w */
        if(seen)cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: locret_797F8: rts */
        if(!seen)return S3K_OK;}s3k_put32(o,0x79c9e);TRY(spawn_platform(m,a,1));/* fall through */
    case 0x79c9e:
        cpu_time(12,s3k_be16(R(0xfffffaa4u))?10:12);                                /* TONGARA-EXTRAS: 68000 time: loc_79C9E: tst.w, bne.w */
        if(s3k_be16(R(0xfffffaa4u)))return displace_delete(m,a);
        {uint16_t timer=(uint16_t)(s3k_be16(o+46)-1u);s3k_put16(o+46,timer);
        cpu_time(16,(timer&0x8000u)?12:10);                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.w, or rts at locret_797F8 */
        if(!(timer&0x8000u))return S3K_OK;
        s3k_put16(o+46,0x17f);}/* fall through */
    case 0x79cb4:return spawn_platform(m,a,0);
    case 0x79cce:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_79CCE: bsr.w sub_7A040 */
        {int seen=in_view(m,a);
        cpu_time(seen?12:10);                                                       /* TONGARA-EXTRAS: 68000 time: beq.w */
        if(seen)cpu_time(18);                                                       /* TONGARA-EXTRAS: 68000 time: bsr.s sub_79CB4 */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: locret_797F8: rts */
        if(!seen)return S3K_OK;}TRY(spawn_platform(m,a,0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        return s3k_delete_sprite(m,a);
    case 0x79db6:return displace_delete(m,a);
    case 0x79dc2:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_79DC2: bsr.w sub_7A064 */
        TRY(move_solid(m,a,bus,user));
        cpu_time(16,s3k_be16(o+20)>=0x612u?8:10);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(s3k_be16(o+20)>=0x612u)cpu_time(20,20,16,20);                            /* TONGARA-EXTRAS: 68000 time: move.l, bset, clr.w, bset */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        if(s3k_be16(o+20)>=0x612u){s3k_put32(o,0x79dea);*R(0xfffffa88u)|=1;s3k_put16(o+26,0);o[42]|=128;}return s3k_draw_sprite(m,a);
    case 0x79e5a:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_79E5A: lea, jsr SetUp_ObjAttributes */
        TRY(attributes(m,a,0x7a16c,1));
        cpu_time(8,12,8);                                                           /* TONGARA-EXTRAS: 68000 time: lea, move.l, jmp */
        s3k_put32(o,0x79dea);/* fall through */
    case 0x79dea:{int destroyed;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_79DEA: bsr.w sub_79FFE */
        TRY(boss_contact(m,a,bus,user,&destroyed));if(destroyed)return S3K_OK;
        cpu_time(12,*R(0xfffffaa3u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(!*R(0xfffffaa3u))cpu_time(12,(o[4]&128u)?12:10);                         /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
        if(!*R(0xfffffaa3u)&&!(o[4]&128u))return displace_delete(m,a);}/* fall through */
    case 0x79dfc:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_79DFC: bsr.w sub_79F14 */
        TRY(s3k_lrz3_platform_call(m,0x79f14,a,bus,user,handled));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7A064 */
        TRY(move_solid(m,a,bus,user));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_79F30 */
        TRY(s3k_lrz3_platform_call(m,0x79f30,a,bus,user,handled));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDelete */
        return s3k_sprite_check_delete(m,a,0,0,0);
    case 0x79e34:{int turned;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_79E34: jsr Swing_UpAndDown */
        TRY(s3k_swing(m,a,0,&turned));
        cpu_time(16,s3k_be16(o+16)>=0xb60u?8:10);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(s3k_be16(o+16)>=0xb60u)cpu_time(20,16,16);                               /* TONGARA-EXTRAS: 68000 time: move.l, clr.w, clr.w */
        if(s3k_be16(o+16)>=0xb60u){s3k_put32(o,0x79e50);s3k_put32(o+24,0);}}/* fall through */
    case 0x79e50:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_79E50: bsr.w sub_7A064 */
        TRY(move_solid(m,a,bus,user));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDelete */
        return s3k_sprite_check_delete(m,a,0,0,0);
    case 0x79ffe:{int destroyed;return boss_contact(m,a,bus,user,&destroyed);}
    case 0x79cde:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_79CDE: lea, jsr SetUp_ObjAttributes */
        TRY(attributes(m,a,0x7a16c,1));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,0x79cee);/* fall through */
    case 0x79cee:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_79CEE: bsr.w sub_7A064 */
        TRY(move_solid(m,a,bus,user));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDelete */
        return s3k_sprite_check_delete(m,a,0,0,0);
    case 0x79cf8:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_79CF8: lea, jsr SetUp_ObjAttributes */
        TRY(attributes(m,a,0x7a178,1));
#if DCRSDK_FIX_LRZ_BOSS_PLATFORM
        if(dcrsdk_feature(m,DCRSDK_FEATURE_FIX_LRZ_BOSS_PLATFORM))s3k_put16(R(a+10u),0x4001);   /* TONGARA-EXTRAS: BUG FIXES: LRZ BOSS PLATFORM, palette line 2, not 3 */
#endif
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,0x79d08);/* fall through */
    case 0x79d08:{uint16_t n=0;S3kSolidResult solid;
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_79D08: lea, jsr Animate_RawNoSST */
        TRY(s3k_animate_raw_no_sst(m,&a,0x7a1e9,&n,callback,&host));
        cpu_time(4,4,4,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: moveq, moveq, moveq, move.w, jsr SolidObjectFull */
        TRY(s3k_solid_object_full(m,a,0x2b,0x18,0x19,s3k_be16(o+16),0,bus,user,&solid));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDelete */
        return s3k_sprite_check_delete(m,a,0,0,0);}
    case 0x79e6c:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_79E6C: lea, jsr SetUp_ObjAttributes2 */
        TRY(attributes(m,a,0x7a184,2));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,0x79e7c);/* fall through */
    case 0x79e7c:{uint16_t n=0;uint32_t parent=(uint32_t)(int32_t)s3k_signed16(s3k_be16(o+70));
        cpu_time(12,20,20,8,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_79E7C: movea.w, move.w, move.w, lea, jsr Animate_RawNoSST */
        s3k_put16(o+16,s3k_be16(R(parent+16u)));s3k_put16(o+20,s3k_be16(R(parent+20u)));TRY(s3k_animate_raw_no_sst(m,&a,0x7a1e5,&n,callback,&host));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
        return s3k_child_draw_sprite(m,a);}
    case 0x79e9c:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_79E9C: lea, jsr SetUp_ObjAttributes */
        TRY(attributes(m,a,0x7960e,1));
        cpu_time(20,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w sub_7A07C */
        s3k_put32(o,0x85102);TRY(debris(m,a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);
    case 0x79f14:{uint16_t velocity=(uint16_t)((s3k_be16(R(0xffffeedcu))+(s3k_be16(R(0xfffffa84u))>>2))*2u);
        cpu_time(12,12,10,4,4,12,*R(0xfffffaa2u)?10:8);                             /* TONGARA-EXTRAS: 68000 time: sub_79F14: move.w, move.w, lsr.w, add.w, add.w, tst.b, bne.s */
        if(!*R(0xfffffaa2u))cpu_time(4);                                            /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_79F2A: move.w, rts */
        if(!*R(0xfffffaa2u))velocity=(uint16_t)(0u-velocity);
        s3k_put16(o+24,velocity);return S3K_OK;}
    case 0x79f30:{
        cpu_time(12,8,8,8,4,14,8,4,8,12,12,16);                                     /* TONGARA-EXTRAS: 68000 time: sub_79F30: move.w to move.w, rts */
        uint16_t index=(uint16_t)(s3k_be16(o+16)-0x9e0u);index>>=1;uint32_t address=(S3K_RAM_HSCROLL_TABLE+0x100u+(uint32_t)s3k_signed16(index))&0xffffffu;uint8_t height;if(address>=0xff0000u)height=*R(address);else{const uint8_t *p;TRY(s3k_rom_slice(&m->rom,address,1,&p));height=*p;}s3k_put16(o+20,(uint16_t)(0x642u-height+s3k_be16(o+38)));return S3K_OK;}
    case 0x7a064:return move_solid(m,a,bus,user);
    case 0x7a07c:return debris(m,a);
    default:return S3K_UNMAPPED;
    }
}
