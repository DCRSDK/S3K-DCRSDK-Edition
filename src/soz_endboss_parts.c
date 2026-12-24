/* Original six chained foreground/background limb pieces. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r=(e);if(r!=S3K_OK)return r;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
static uint32_t parent(S3kMemory *m,uint32_t a,unsigned offset){return (uint32_t)(int32_t)(int16_t)w(m,a+offset);}
static S3kResult flicker(S3kMemory *m,uint32_t a){
    cpu_time(12,16,(*R(parent(m,a,70u)+42u)&128u)?10:8);                            /* TONGARA-EXTRAS: 68000 time: Child_Draw_Sprite_FlickerMove: movea.w, btst, bne.s */
    if(!(*R(parent(m,a,70u)+42u)&128u))cpu_time(12);                                /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return (*R(parent(m,a,70u)+42u)&128u)?s3k_flicker_move_start(m,a,0):s3k_draw_sprite(m,a);}
S3kResult s3k_soz_endboss_foot_hurt(S3kMemory *m,uint32_t a,uint32_t contact,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(12,16,(*R(parent(m,a,68u)+42u)&128u)?10:8);                            /* TONGARA-EXTRAS: 68000 time: sub_7815A: movea.w, btst, bne.s */
    if(*R(parent(m,a,68u)+42u)&128u)cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(*R(parent(m,a,68u)+42u)&128u)return S3K_OK;
    for(unsigned i=0;i<2;i++){
        uint32_t player=i?0xffffb04au:0xffffb000u;
        int touched=(contact&(1u<<(16u+i)))!=0;(void)touched;                       /* TONGARA-EXTRAS: 68000 time */
        if(!i)cpu_time(4,4,8,18);                                                   /* TONGARA-EXTRAS: 68000 time: swap, moveq, lea, bsr.w sub_78178 */
        if(i)cpu_time(4,8);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, lea */
        cpu_time(6,touched?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: sub_78178: btst, beq.s */
        if(touched){                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,*R(player+52u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if(!*R(player+52u))cpu_time(12,12,w(m,a+16u)<w(m,player+16u)?10:8);     /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, bcs.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!touched||*R(player+52u)||w(m,a+16u)<w(m,player+16u))cpu_time(16);       /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(contact&(1u<<(16u+i)))||*R(player+52u)||w(m,a+16u)<w(m,player+16u))continue;
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: andi.b, jsr sub_24280 */
        *R(a+42u)&=159u;TRY(s3k_spikes_hurt(m,a,player,bus,user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
    }
    return S3K_OK;
}
S3kResult s3k_soz_endboss_part(S3kMemory *m,uint32_t a,uint32_t code,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    if(code==0x77ab4u)cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: loc_77AB4: addq.b */
    if(code==0x77ab4u){*R(a+44u)=(uint8_t)(*R(a+44u)+6u);code=0x77ab8;}
    if(code==0x77ab8u){
        cpu_time(24,16,4,12,14,14);                                                 /* TONGARA-EXTRAS: 68000 time: loc_77AB8: move.l, move.w, moveq, move.b, move.w, jmp */
        s3k_put32(R(a+12u),0x7834e);p(m,a+10u,0xe3a4);
        static const uint32_t constructors[]={0x77ae0,0x77b6c,0x77c08,0x77af8,0x77b7e,0x77c1a};
        unsigned subtype=*R(a+44u);if((subtype&1u)||subtype>10u)return S3K_UNMAPPED;code=constructors[subtype/2u];
    }
    if(code==0x77ae0u||code==0x77af8u||code==0x77b6cu||code==0x77b7eu||code==0x77c08u||code==0x77c1au){
        uint32_t table=code==0x77ae0u?0x782ae:code==0x77af8u?0x782b4:code==0x77b6cu?0x782ba:code==0x77b7eu?0x782c0:code==0x77c08u?0x782c6:0x782cc;
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(s3k_set_up_obj_attributes(m,a,&table,3));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        if(code==0x77ae0u||code==0x77af8u)cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: move.b */
        if(code==0x77af8u||code==0x77b7eu||code==0x77c1au)cpu_time(20);             /* TONGARA-EXTRAS: 68000 time: bclr */
        if(code==0x77b7eu)cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: st */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        s3k_put32(R(a),code==0x77ae0u?0x77b16:code==0x77af8u?0x77b50:code==0x77b6cu?0x77b9a:code==0x77b7eu?0x77be0:code==0x77c08u?0x77c32:0x77c88);
        if(code==0x77ae0u||code==0x77af8u)*R(a+67u)=40;
        if(code==0x77af8u||code==0x77b7eu||code==0x77c1au)*R(a+10u)&=127u;
        if(code==0x77b7eu)*R(a+58u)=255;
        return S3K_OK;
    }
    if(code==0x77c7au){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_77C7A: jsr Displace_PlayerOffObject */
        s3k_displace_player_off_object(m,a);
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jmp loc_849D8 */
        return s3k_flicker_move_start(m,a,0);}
    uint16_t previous_x=w(m,a+16u);
    if(code==0x77b16u){
        cpu_time(12,12,10,12,16,20);                                                /* TONGARA-EXTRAS: 68000 time: loc_77B16: movea.w, move.b, asr.b, move.b, move.w, jsr Refresh_ChildPosition */
        int angle=(int8_t)*R(parent(m,a,70u)+60u);angle=angle>=0?angle/4:-((-angle+3)/4);*R(a+66u)=(uint8_t)angle;TRY(s3k_refresh_child_position(m,a));
        cpu_time(4,4,4,8,20);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, moveq, moveq, move.w, jsr SolidObjectFull */
        S3kSolidResult contact;TRY(s3k_solid_object_full(m,a,31,20,20,previous_x,0,bus,user,&contact));
        cpu_time(12,16,(*R(parent(m,a,70u)+56u)&16u)?10:12);                        /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.w */
        if(*R(parent(m,a,70u)+56u)&16u)return s3k_soz_endboss_part(m,a,0x77c7a,bus,user);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);
    }
    if(code==0x77b50u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_77B50: jsr Refresh_ChildPosition */
        TRY(s3k_refresh_child_position(m,a));
        cpu_time(12,16,(*R(parent(m,a,70u)+56u)&16u)?12:10);                        /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.w */
        cpu_time((*R(parent(m,a,70u)+56u)&16u)?4:16);                               /* TONGARA-EXTRAS: 68000 time: moveq or rts */
        if(*R(parent(m,a,70u)+56u)&16u)cpu_time(12);                                /* TONGARA-EXTRAS: 68000 time: jmp loc_849D8 */
        return (*R(parent(m,a,70u)+56u)&16u)?s3k_flicker_move_start(m,a,0):S3K_OK;}
    if(code==0x77b9au||code==0x77be0u||code==0x77c32u||code==0x77c88u){
        int solid=code==0x77b9au||code==0x77c32u;(void)solid;                       /* TONGARA-EXTRAS: 68000 time */
        if(solid)cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: move.w */
        if(code==0x77c32u)cpu_time(12,20);                                          /* TONGARA-EXTRAS: 68000 time: movea.w, move.b */
        if(code==0x77c88u)cpu_time(12,12,4,12);                                     /* TONGARA-EXTRAS: 68000 time: movea.w, move.b, neg.b, move.b */
        if(code==0x77b9au||code==0x77be0u){                                         /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,12,12,*R(a+58u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: movea.w, move.b, tst.b, beq.s */
            if(*R(a+58u))cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: neg.b */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr MoveSprite_AtAngleLookup */
        uint8_t angle=*R(parent(m,a,68u)+60u);
        if(code==0x77c88u||((code==0x77b9au||code==0x77be0u)&&*R(a+58u)))angle=(uint8_t)(0u-angle);
        *R(a+60u)=angle;TRY(s3k_move_sprite_at_angle_lookup(m,a,(code==0x77b9au||code==0x77be0u)?0x184e1c:0x184ddc));
        if(code==0x77c32u||code==0x77c88u)cpu_time(20,16);                          /* TONGARA-EXTRAS: 68000 time: subi.w, subq.w */
        if(code==0x77c32u||code==0x77c88u){p(m,a+16u,(uint16_t)(w(m,a+16u)-28u));p(m,a+20u,(uint16_t)(w(m,a+20u)-4u));}
        if(!solid)cpu_time(4,12);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, jmp Child_Draw_Sprite_FlickerMove */
        if(code==0x77be0u||code==0x77c88u)return flicker(m,a);
        cpu_time(4,4,4,8,20);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, moveq, moveq, move.w, jsr SolidObjectFull */
        S3kSolidResult contact;TRY(s3k_solid_object_full(m,a,code==0x77c32u?43:27,code==0x77c32u?20:16,code==0x77c32u?12:16,previous_x,0,bus,user,&contact));
        if(code==0x77c32u)cpu_time(18);                                             /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7815A */
        if(code==0x77c32u)TRY(s3k_soz_endboss_foot_hurt(m,a,contact.d6,bus,user));
        int dead=(*R(parent(m,a,70u)+42u)&128u)!=0;(void)dead;                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,16,code==0x77c32u?(dead?10:8):(dead?10:12));                    /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s or bne.w */
        if(*R(parent(m,a,70u)+42u)&128u)return s3k_soz_endboss_part(m,a,0x77c7a,bus,user);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);
    }
    return S3K_UNMAPPED;
}
S3kResult s3k_soz_endboss_parts_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x77ab4u||code==0x77ab8u||code==0x77b16u||code==0x77b50u||code==0x77b9au||code==0x77be0u||code==0x77c32u||code==0x77c88u;
    return *handled?s3k_soz_endboss_part(m,a,code,bus,user):S3K_OK;
}
