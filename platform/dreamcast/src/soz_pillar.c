/* SOZ floating pillars: ROM-selected shape/hazard and all seven motion forms. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r=(e);if(r!=S3K_OK)return r;}while(0)
S3kResult s3k_soz_pillar_motion(S3kMemory *m,uint32_t a,uint32_t code){
    if(!m)return S3K_BAD_ARGUMENT;
    if(code==0x4126eu)cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if(code==0x4126eu)return S3K_OK;
    unsigned offset;int subtract,scale=1,vertical=code>=0x412a8u;
    switch(code){case 0x41270:case 0x412a8:offset=10;subtract=32;break;case 0x4127c:case 0x412b4:offset=30;subtract=64;break;case 0x41288:case 0x412c0:offset=58;subtract=128;scale=2;break;default:return S3K_UNMAPPED;}
    if(scale==1)cpu_time(4,12,8,10);                                                /* TONGARA-EXTRAS: 68000 time: moveq, move.b, subi.w, bra.s */
    else cpu_time(4,12,4,8);                                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.b, add.w, subi.w */
    cpu_time(16,(*R(a+42u)&1u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(*R(a+42u)&1u)cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,12,16);                                                             /* TONGARA-EXTRAS: 68000 time: add.w, move.w, rts */
    int delta=*R(0xfffffe6eu+offset)*scale-subtract;if(*R(a+42u)&1u)delta=-delta;
    uint32_t origin=a+(vertical?70u:68u),position=a+(vertical?20u:16u);
    s3k_put16(R(position),(uint16_t)(s3k_be16(R(origin))+delta));return S3K_OK;
}
/* TONGARA-EXTRAS: SOZ PILLAR AND WALL. In act 1 a pillar floats right behind the top of a tall wall. The wall's
 * rounded lip moves a player going up it four pixels in for a frame, which is just enough to touch the pillar's side,
 * and that takes all their speed as walking into it would: they stop dead and slide back down. */
#if DCRSDK_FIX_SOZ_PILLAR
typedef struct{int climbing;uint16_t ground_speed;}Climb;
static Climb going_up_a_wall(S3kMemory *m,uint32_t player){
    const uint8_t *p=R(player);
    Climb climb={!(p[42]&2u)&&((p[38]+32u)&64u)&&(p[26]&128u),s3k_be16(p+28u)};    /* on the ground, on a wall, moving up */
    return climb;
}
static void keep_going_up(S3kMemory *m,uint32_t player,Climb climb){
    uint8_t *p=R(player);
    if(!climb.climbing||(p[42]&2u)||s3k_be16(p+28u))return;
    s3k_put16(p+28u,climb.ground_speed);p[42]&=(uint8_t)~32u;                       /* and not pushing it */
}
#endif
S3kResult s3k_soz_pillar_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=1;
    if(code==0x41176u){
        cpu_time(24,16,20,16,20,20,4,12,10,8,12,16,16,16,16,12,8,4,14,12,16,20);    /* TONGARA-EXTRAS: 68000 time: move.l to move.l */
        s3k_put32(R(a+12u),0x412e0);s3k_put16(R(a+10u),0x4001);*R(a+4u)|=4;s3k_put16(R(a+8u),0x280);s3k_put16(R(a+68u),s3k_be16(R(a+16u)));s3k_put16(R(a+70u),s3k_be16(R(a+20u)));
        unsigned subtype=*R(a+44u);const uint8_t *shape,*entry;
        TRY(s3k_rom_slice(&m->rom,0x4116au+((subtype>>2)&28u),4,&shape));*R(a+7u)=shape[0];*R(a+6u)=shape[1];*R(a+34u)=shape[2];*R(a+52u)=shape[3];
        TRY(s3k_rom_slice(&m->rom,0x41210u+(subtype&15u)*2u,2,&entry));s3k_put32(R(a+48u),0x41210u+(uint32_t)s3k_signed16(s3k_be16(entry)));s3k_put32(R(a),0x411d8);code=0x411d8;
    }
    if(code!=0x411d8u){*handled=0;return S3K_OK;}
    uint16_t previous_x=s3k_be16(R(a+16u));
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, movea.l, jsr */
    TRY(s3k_soz_pillar_motion(m,a,s3k_be32(R(a+48u))));
    cpu_time(8,4,12,8,4,12,4,4,20);                                                 /* TONGARA-EXTRAS: 68000 time: move.w to jsr SolidObjectFull */
#if DCRSDK_FIX_SOZ_PILLAR
    const int fixed=dcrsdk_feature(m,DCRSDK_FEATURE_FIX_SOZ_PILLAR);
    const Climb first_player=going_up_a_wall(m,S3K_RAM_PLAYER_1),second_player=going_up_a_wall(m,S3K_RAM_PLAYER_2);
#endif
    S3kSolidResult solid;TRY(s3k_solid_object_full(m,a,(uint16_t)(*R(a+7u)+11u),*R(a+6u),(uint16_t)(*R(a+6u)+1u),previous_x,0,bus,user,&solid));
#if DCRSDK_FIX_SOZ_PILLAR
    if(fixed){keep_going_up(m,S3K_RAM_PLAYER_1,first_player);keep_going_up(m,S3K_RAM_PLAYER_2,second_player);}
#endif
    unsigned contacts=(solid.d6>>16)&*R(a+52u);
    cpu_time(4,12,contacts?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: swap, and.b, bne.s */
    if(contacts){unsigned first=*R(a+34u)==1?16:4,second=*R(a+34u)==1?32:8;
        cpu_time(16,*R(a+34u)==1?8:10,4,8,(contacts&first)?8:10);                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s, move.b, andi.b, beq.s */
        if(contacts&first)cpu_time(8,20);                                           /* TONGARA-EXTRAS: 68000 time: lea, jsr sub_24280 */
        if(contacts&first)TRY(s3k_spikes_hurt(m,a,0xffffb000u,bus,user));
        cpu_time(8,(contacts&second)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: andi.b, beq.s */
        if(contacts&second)cpu_time(8,20);                                          /* TONGARA-EXTRAS: 68000 time: lea, jsr sub_24280 */
        if(contacts&second)TRY(s3k_spikes_hurt(m,a,0xffffb04au,bus,user));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
    }
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jmp Sprite_OnScreen_Test2 */
    return s3k_sprite_onscreen_test2(m,a,s3k_be16(R(a+68u)));
}
