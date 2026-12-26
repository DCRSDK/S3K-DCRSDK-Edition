/* Sky Sanctuary foreground startup and roaming-cloud screen positions. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_knux_zb.h"
#include "s3k_endsign.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t asr(uint16_t v,unsigned n){return (uint16_t)((v>>n)|((v&0x8000u)?(uint16_t)(0xffffu<<(16u-n)):0u));}
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void put(S3kMemory *m,uint32_t a,uint16_t value){s3k_put16(R(a),value);}
static uint32_t asrl(uint32_t v,unsigned n){return (v>>n)|((v&0x80000000u)?(0xffffffffu<<(32u-n)):0u);}
S3kResult s3k_ssz_background_position(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    int far=w(m,S3K_RAM_CAMERA_X)>=0x1800u;
    int changed=(w(m,0xffffeee2u)!=0)!=far;
    int set=w(m,0xffffeee2u)!=0;(void)set;                                          /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,set?10:8,16,set==far?10:8);                                         /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s, cmpi.w, blo.s or bhs.s */
    if(changed)cpu_time(16,18,12,set?8:10,16,10);                                   /* TONGARA-EXTRAS: 68000 time: clr.w or st, bsr.s, tst.w, bne.s, cmpi.w, blo.s or bhs.s */
    if(far)cpu_time(12,8,12,20,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, move.w, move.w, rts */
    else cpu_time(12,8,12,12,12,8,12,16);                                           /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, add.w, move.w, move.w, addi.w, move.w, rts */
    if(changed)cpu_time(12,8,12,16);                                                /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, move.w, rts */
    if(changed)put(m,0xffffeee2u,far?0xff00u:0);
    put(m,S3K_RAM_CAMERA_BG_Y_COPY,(uint16_t)(w(m,S3K_RAM_CAMERA_Y_COPY)+(far?0x180u:0x160u+w(m,0xffffee9cu))));
    uint16_t x=(uint16_t)(w(m,S3K_RAM_CAMERA_COPY)+(far?0u:0x28u));put(m,S3K_RAM_CAMERA_BG_X_COPY,x);
    if(changed)put(m,S3K_RAM_CAMERA_BG_X_ROUNDED,(uint16_t)(x&0xfff0u));
    return S3K_OK;
}
S3kResult s3k_ssz_background_parallax(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(12,12,8,4,12,8,8,8,12,8,16,32,12,4,4,18,4,10,8,4);                     /* TONGARA-EXTRAS: 68000 time: move.w to swap */
    cpu_time(8,12,12,12,4,8,8,4,12,12,4,8,4,12,12,12,12,12,4,8,4,12,12,12,12);      /* TONGARA-EXTRAS: 68000 time: move.w to move.w */
    cpu_time(4,8,4,12,12,4,8,4,12,12,4,8,4,12,12,4,8,4,12,12,4,8,4,12,12);          /* TONGARA-EXTRAS: 68000 time: swap to move.w */
    cpu_time(4,8,8,4,12,12,4,4,10,8,8,8,4,12,12,4,8,8,8,4,12,16);                   /* TONGARA-EXTRAS: 68000 time: swap to rts */
    uint16_t y=(uint16_t)(w(m,S3K_RAM_CAMERA_Y_COPY)+asr(w(m,0xffffee9cu),1));y=(uint16_t)((y&w(m,0xffffeeaau))-0x800u);put(m,S3K_RAM_CAMERA_BG_Y_COPY,(uint16_t)(asr(y,1)+0xa0u));
    uint32_t base=s3k_be32(R(S3K_RAM_HSCROLL_TABLE));s3k_put32(R(S3K_RAM_HSCROLL_TABLE),base+0x500u);
    uint32_t step=asrl((uint32_t)w(m,S3K_RAM_CAMERA_COPY)<<16,5),value=asrl(step,1)+base;step+=base;
    static const uint8_t offsets[][6]={{0,6,10,20,255,255},{8,14,255,255,255,255},{4,12,18,22,58,255},{2,16,24,56,255,255},{26,54,255,255,255,255},{28,52,255,255,255,255},{30,50,255,255,255,255},{32,48,255,255,255,255},{34,46,255,255,255,255},{36,44,255,255,255,255},{38,42,255,255,255,255},{40,255,255,255,255,255}};
    for(unsigned i=0;i<12;i++){if(i)value+=i>=10?2u*step+asrl(step,1):i==9?2u*step:step;for(unsigned j=0;j<6&&offsets[i][j]!=255;j++)put(m,S3K_RAM_HSCROLL_TABLE+4u+offsets[i][j],(uint16_t)(value>>16));}
    return S3K_OK;
}
S3kResult s3k_ssz1_background_init(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;put(m,0xffffeee2u,0);uint32_t a;uint16_t counter;int found;
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: clr.w, jsr AllocateObject */
    TRY(s3k_allocate_object(m,&a,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found)cpu_time(20,8,8);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, lea, move.w */
    if(found){s3k_put32(R(a),0x57b6au);const uint8_t *table;TRY(s3k_rom_slice(&m->rom,0x5853eu,2,&table));unsigned count=(unsigned)s3k_be16(table)+1u;
        for(unsigned i=0;i<count;i++){
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr CreateNewSprite4 */
            TRY(s3k_create_new_sprite4(m,&a,&counter,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found)cpu_time(20,8,12,16,16,16,16,24,i+1u<count?10:14);             /* TONGARA-EXTRAS: 68000 time: move.l to dbf */
            if(!found)break;
            TRY(s3k_rom_slice(&m->rom,0x58540u+12u*i,12,&table));s3k_put32(R(a),0x57b8eu);*R(a+4u)=table[1];*R(a+6u)=0x80;put(m,a+16u,s3k_be16(table+2));put(m,a+26u,s3k_be16(table+4));put(m,a+46u,s3k_be16(table+6));s3k_put32(R(a+48u),s3k_be32(table+8));}}
    uint16_t y=(uint16_t)(w(m,S3K_RAM_CAMERA_Y)&w(m,0xffffeeaau)),x;
    cpu_time(12,12,8,y<0x800u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.w, and.w, cmpi.w, blo.s */
    if(y>=0x800u)cpu_time(8,y<0xf00u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if(y<0x800u||y>=0xf00u){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_579F0 */
        TRY(s3k_ssz_background_position(m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
        TRY(s3k_reset_tile_position_eff(m,&x,&y));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_PlaneFull */
        TRY(s3k_refresh_plane_full(v,draw,x,y));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
        return s3k_plain_deformation(m);}
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr sub_57A60 */
    put(m,S3K_RAM_EVENTS_BG,8);TRY(s3k_ssz_background_parallax(m));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, jsr Refresh_PlaneFull */
    TRY(s3k_refresh_plane_full(v,draw,0x1c00u,y));
    cpu_time(8,8,12);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp ApplyDeformation */
    S3kDeformation d={0x58502u,S3K_RAM_HSCROLL_TABLE+4u,0,0,0,0};return s3k_apply_deformation(m,&d);
}
static S3kResult background_bands(S3kMemory *m){
    cpu_time(8,8,12);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp ApplyDeformation */
    S3kDeformation d={0x58502u,S3K_RAM_HSCROLL_TABLE+4u,0,0,0,0};return s3k_apply_deformation(m,&d);}
static S3kResult background_plain(S3kMemory *m,S3kTileDraw *draw,int *skip){
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr DrawBGAsYouMove */
    TRY(s3k_draw_bg_as_you_move(m,draw));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr PlainDeformation */
    TRY(s3k_plain_deformation(m));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr ShakeScreen_Setup */
    TRY(s3k_shake_screen_setup(m));
    cpu_time(12,w(m,0xffffee98u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(!w(m,0xffffee98u))cpu_time(8,8,12);                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp Apply_FGVScroll */
    if(!w(m,0xffffee98u))return s3k_apply_fg_vscroll(m,0x577b2u,S3K_RAM_HSCROLL_TABLE+0xbeu);
    uint16_t destination=w(m,0xffffeefau);
    cpu_time(12,destination?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if(destination){                                                                /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,8,12,4);                                                        /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, move.w, moveq */
        for(unsigned i=0;i<32;i++)cpu_time(12,i<31u?10:14);                         /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: clr.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(20,20,8,16);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, rts */
    if(destination){put(m,0xffffeefau,0);put(m,draw->buffer,destination);put(m,draw->buffer+2u,7);for(unsigned i=0;i<32;i++)put(m,draw->buffer+4u+2u*i,0x6061);draw->buffer+=68u;put(m,draw->buffer,0);}
    *skip=1;put(m,0xfffff616u,w(m,0xffffeeeeu));put(m,0xfffff618u,w(m,S3K_RAM_CAMERA_BG_Y_COPY));return S3K_OK;
}
static S3kResult background_delayed(S3kMemory *m){uint16_t x,y;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(8,12,12,16,16,10);                                                     /* TONGARA-EXTRAS: 68000 time: addi.w, and.w, move.w, move.w, addq.w, bra.s */
    put(m,S3K_RAM_DRAW_DELAYED_POSITION,(uint16_t)((y+0xe0u)&w(m,S3K_RAM_CAMERA_Y_MASK)));put(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT,15);put(m,S3K_RAM_EVENTS_BG,(uint16_t)(w(m,S3K_RAM_EVENTS_BG)+4u));return S3K_OK;}
S3kResult s3k_ssz1_background_event(S3kMemory *m,S3kTileDraw *draw,int *skip){
    if(!m||!draw||!skip)return S3K_BAD_ARGUMENT;
    *skip=0;
    uint16_t state=w(m,S3K_RAM_EVENTS_BG),y=(uint16_t)(w(m,S3K_RAM_CAMERA_Y)&w(m,0xffffeeaau));int middle=y>=0x800u&&y<0xf00u;
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    if(state==0||state==8)cpu_time(12,12,8,y<0x800u?10:8);                          /* TONGARA-EXTRAS: 68000 time: move.w, and.w, cmpi.w, blo.s */
    if(state==0&&y>=0x800u)cpu_time(8,y>=0xf00u?10:8);                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if(state==8&&y>=0x800u)cpu_time(8,y<0xf00u?10:8);                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if(state==0&&middle)cpu_time(20,20);                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_579F0 or sub_57A60 */
    if(state==0){if(!middle){TRY(s3k_ssz_background_position(m));return background_plain(m,draw,skip);}put(m,0xffffeedeu,w(m,S3K_RAM_CAMERA_BG_X_COPY));put(m,0xffffeee0u,w(m,S3K_RAM_CAMERA_BG_Y_COPY));TRY(s3k_ssz_background_parallax(m));TRY(background_delayed(m));state=4;}
    else if(state==4)TRY(s3k_ssz_background_parallax(m));
    else if(state==8){if(middle)TRY(s3k_ssz_background_parallax(m));else{TRY(s3k_ssz_background_position(m));TRY(background_delayed(m));state=12;}}
    else if(state==12)TRY(s3k_ssz_background_position(m));else return S3K_UNMAPPED;
    uint16_t remaining;
    if(state==12){
        cpu_time(12,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr Draw_PlaneVertSingleBottomUp */
        TRY(s3k_draw_plane_vert_single_bottom_up(m,draw,w(m,S3K_RAM_CAMERA_BG_X_COPY),w(m,S3K_RAM_CAMERA_BG_Y_COPY),&remaining));
        cpu_time(remaining&0x8000u?12:10);                                          /* TONGARA-EXTRAS: 68000 time: bpl.w */
        if(remaining&0x8000u)cpu_time(16,10);                                       /* TONGARA-EXTRAS: 68000 time: clr.w, bra.w */
        if(remaining&0x8000u)put(m,S3K_RAM_EVENTS_BG,0);
        return background_plain(m,draw,skip);}
    if(state==4){
        cpu_time(8,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr Draw_PlaneVertBottomUp */
        TRY(s3k_draw_plane_vert_bottom_up(m,draw,0x1c00,w(m,S3K_RAM_CAMERA_BG_Y_COPY),&remaining));
        cpu_time(remaining&0x8000u?8:10);                                           /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if(remaining&0x8000u)cpu_time(16,16,10);                                    /* TONGARA-EXTRAS: 68000 time: clr.w, addq.w, bra.s */
        if(remaining&0x8000u){put(m,0xffffeedeu,0);put(m,S3K_RAM_EVENTS_BG,(uint16_t)(w(m,S3K_RAM_EVENTS_BG)+4u));}}
    cpu_time(8,8,8,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, moveq, jsr Draw_TileRow */
    TRY(s3k_draw_tile_row(m,draw,S3K_RAM_CAMERA_BG_Y_COPY,S3K_RAM_CAMERA_BG_Y_ROUNDED,0x1c00,32));
    cpu_time(12,w(m,0xffffeedeu)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if(w(m,0xffffeedeu))cpu_time(12,20,12);                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jmp PlainDeformation */
    if(w(m,0xffffeedeu)){put(m,S3K_RAM_CAMERA_BG_X_COPY,w(m,0xffffeedeu));put(m,S3K_RAM_CAMERA_BG_Y_COPY,w(m,0xffffeee0u));return s3k_plain_deformation(m);}return background_bands(m);
}
S3kResult s3k_ssz_cloud_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x57b6au||code==0x57b76u||code==0x57b8eu||code==0x57bb2u||code==0x57bf6u;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    if(code==0x57b6au)cpu_time(20,16);                                              /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    if(code==0x57b6au){s3k_put32(R(a),0x57b76u);put(m,a+48u,0x8000);code=0x57b76u;}
    if(code==0x57b76u)cpu_time(12,12,20);                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.l, jsr Gradual_SwingOffset */
    if(code==0x57b76u){put(m,0xffffee9cu,s3k_knux_zb_gradual_swing_offset(m,a,0x8000u,0x100u));
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        return S3K_OK;}
    if(code==0x57b8eu)cpu_time(20,12,12,12,12,16,12,12);                            /* TONGARA-EXTRAS: 68000 time: bset to jmp SolidObjectTopSloped2 */
    if(code==0x57b8eu){*R(a+42u)|=128;put(m,a+20u,(uint16_t)(w(m,a+26u)-w(m,0xffffee9cu)));return s3k_solid_object_top_sloped2(m,a,w(m,a+46u),s3k_be32(R(a+48u)),w(m,a+16u),bus,user);}
    if(code==0x57bb2u)cpu_time(20,16,16,16,16,16,24,20,20);                         /* TONGARA-EXTRAS: 68000 time: move.l to jsr Random_Number */
    if(code==0x57bb2u){s3k_put32(R(a),0x57bf6u);*R(a+4u)=64;*R(a+6u)=16;*R(a+7u)=48;put(m,a+8u,0);put(m,a+10u,0xe310);s3k_put32(R(a+12u),0x58780);put(m,a+26u,w(m,a+56u));uint32_t seed=s3k_be32(R(S3K_RAM_RNG_SEED)),value=s3k_random_number(&seed);s3k_put32(R(S3K_RAM_RNG_SEED),seed);put(m,a+48u,(uint16_t)((value&0xfffu)+0xc00u));
        cpu_time(8,8,12);                                                           /* TONGARA-EXTRAS: 68000 time: andi.w, addi.w, move.w */
    }
    cpu_time(12,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.l, jsr Gradual_SwingOffset */
    uint16_t offset=s3k_knux_zb_gradual_swing_offset(m,a,0x1c00u,0x80u);
    cpu_time(12,12,16,24,12);                                                       /* TONGARA-EXTRAS: 68000 time: add.w, move.w, move.l, sub.l, jmp Draw_Sprite */
    put(m,a+56u,(uint16_t)(offset+w(m,a+26u)));s3k_put32(R(a+58u),s3k_be32(R(a+58u))-s3k_be32(R(a+62u)));return s3k_draw_sprite(m,a);
}
S3kResult s3k_ssz_cloud_positions(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(12,12,4,4,10,4,12,4,10,4,8,4,4,12,4,10,4,8,4);                         /* TONGARA-EXTRAS: 68000 time: move.w to moveq */
    uint16_t shake=s3k_be16(R(S3K_SETUP_SCREEN_SHAKE_OFFSET)),y=(uint16_t)(s3k_be16(R(S3K_RAM_CAMERA_Y_COPY))-shake);y=(uint16_t)(y+asr(y,2));uint16_t drift=s3k_be16(R(0xffffee9cu));drift=(uint16_t)(drift+asr(drift,2));y=(uint16_t)(y+asr(drift,1)+shake);uint16_t x=s3k_be16(R(S3K_RAM_CAMERA_COPY));x=(uint16_t)(x+asr(x,2));
    for(unsigned i=0;i<5;i++){uint16_t slot=s3k_be16(R(S3K_RAM_HSCROLL_TABLE+0x1f6u+2u*i));
        cpu_time(8,slot?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if(slot)cpu_time(4,12,4,8,8,12,12,4,8,8,12);                                /* TONGARA-EXTRAS: 68000 time: movea.w to move.w */
        cpu_time(i<4u?10:14);                                                       /* TONGARA-EXTRAS: 68000 time: dbf */
        if(!slot)continue;
        uint32_t a=(uint32_t)(int32_t)s3k_signed16(slot);s3k_put16(R(a+20u),(uint16_t)(((s3k_be16(R(a+56u))-y)&255u)+0x70u));s3k_put16(R(a+16u),(uint16_t)(((s3k_be16(R(a+58u))-x)&511u)+0x50u));}
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* sub_575EA: source camera bounds and the two recreated boss triggers. */
S3kResult s3k_ssz_camera_events(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(12,*R(0xffffeed8u)?10:12);                                             /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if(*R(0xffffeed8u))cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    if(*R(0xffffeed8u))return S3K_OK;
    uint16_t y=w(m,S3K_RAM_PLAYER_1+20u);
    int right=w(m,S3K_RAM_CAMERA_X)>=0x19a0u;                                       /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,right?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if(right){                                                                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,y<0x680u?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(y<0x680u)cpu_time(16,8,12,12,16,10,16);                                  /* TONGARA-EXTRAS: 68000 time: move.w to bra.w, rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(w(m,S3K_RAM_CAMERA_X)>=0x19a0u&&y<0x680u){put(m,S3K_RAM_CAMERA_MIN_X,0x19a0);put(m,S3K_RAM_CAMERA_MIN_Y,0x5c0);put(m,0xffffee12u,0x5c0);*R(0xffffeed8u)=255;return S3K_OK;}
    cpu_time(12,*R(0xffffeed7u)?10:12);                                             /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if(*R(0xffffeed7u))cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    if(*R(0xffffeed7u))return S3K_OK;
    cpu_time(12,12,(*R(0xffffeed3u)|*R(0xffffeed5u))?10:8);                         /* TONGARA-EXTRAS: 68000 time: move.b, or.b, bne.s */
    if(!(*R(0xffffeed3u)|*R(0xffffeed5u))){uint16_t cy=w(m,S3K_RAM_CAMERA_Y);
        cpu_time(12,8,cy<0x100u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blo.s */
        if(cy>=0x100u)cpu_time(8,cy>=0xe00u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(cy<0x100u||cy>=0xe00u)cpu_time(16,8,12,12);                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w */
        else cpu_time(8,12);                                                        /* TONGARA-EXTRAS: 68000 time: lea, move.w */
        if(cy<0x100u||cy>=0xe00u){put(m,S3K_RAM_CAMERA_MIN_Y,0xff00);put(m,S3K_RAM_CAMERA_MAX_Y,0x1000);put(m,0xffffee12u,0x1000);}
        else {uint16_t x=w(m,S3K_RAM_PLAYER_1+16u),bound=0;const uint8_t *data;
            for(unsigned i=0;i<4;i++){TRY(s3k_rom_slice(&m->rom,0x5778au+4u*i,4,&data));
                cpu_time(8,x<s3k_be16(data)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
                if(x>=s3k_be16(data))cpu_time(8,10);                                /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
                if(x<s3k_be16(data)){bound=s3k_be16(data+2);break;}}
            cpu_time(8,4,bound>cy?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhi.s */
            if(bound<=cy)cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(8);                                                            /* TONGARA-EXTRAS: 68000 time: lea */
            if(bound<=cy)put(m,S3K_RAM_CAMERA_MIN_Y,bound);
            for(unsigned i=0;i<6;i++){TRY(s3k_rom_slice(&m->rom,0x5779au+4u*i,4,&data));
                cpu_time(8,x<s3k_be16(data)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
                if(x>=s3k_be16(data))cpu_time(8,10);                                /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
                if(x<s3k_be16(data)){bound=s3k_be16(data+2);break;}}
            cpu_time(8,4,bound<cy?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.s */
            if(bound>=cy)cpu_time(12,12,10);                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bra.s */
            if(bound>=cy){put(m,S3K_RAM_CAMERA_MAX_Y,bound);put(m,0xffffee12u,bound);}}
    }
    cpu_time(12,8,y<0x440u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blo.s */
    if(y>=0x440u)cpu_time(8,y>=0x880u?10:12);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w */
    if(y>=0x880u)cpu_time(16,16,16);                                                /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, rts */
    if(y>=0x880u){put(m,S3K_RAM_CAMERA_MIN_X,0);put(m,S3K_RAM_CAMERA_MAX_X,0x19a0);return S3K_OK;}
    uint32_t state=y<0x440u?0xffffeed4u:0xffffeed2u;
    int upper=y<0x440u;uint8_t flag=*R(state);                                      /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,flag&128u?10:upper?8:12);                                           /* TONGARA-EXTRAS: 68000 time: tst.b, bmi */
    if(flag&128u)cpu_time(16,16,16);                                                /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, rts */
    else cpu_time(flag?10:upper?8:12);                                              /* TONGARA-EXTRAS: 68000 time: bne */
    if(flag&&!(flag&128u))cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
    if(*R(state)&128u){put(m,S3K_RAM_CAMERA_MIN_X,0);put(m,S3K_RAM_CAMERA_MAX_X,0x19a0);return S3K_OK;}if(*R(state))return S3K_OK;
    uint16_t lock_x=y<0x440u?0x1660u:0x160u,lock_y=y<0x440u?0x380u:0x7c0u;
    cpu_time(12,*R(state+1u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(!*R(state+1u)){
        if(upper)cpu_time(16,4,12,w(m,0xffffeed2u)?10:8);                           /* TONGARA-EXTRAS: 68000 time: move.w, moveq, tst.w, bne.s */
        if(upper&&!w(m,0xffffeed2u))cpu_time(8);                                    /* TONGARA-EXTRAS: 68000 time: move.w */
        if(upper)cpu_time(12,8,y<0x420u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blo.s */
        else cpu_time(16,16,8,y<0x7c0u?10:12);                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, cmpi.w, blo.w */
        if(y<0x420u||(!upper&&y<0x7c0u))cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(y<0x440u){put(m,S3K_RAM_CAMERA_MAX_X,0x1660);put(m,S3K_RAM_CAMERA_MIN_X,w(m,0xffffeed2u)?0:0x160);if(y<0x420u)return S3K_OK;}
        else {put(m,S3K_RAM_CAMERA_MIN_X,0x160);put(m,S3K_RAM_CAMERA_MAX_X,0x19a0);if(y<0x7c0u)return S3K_OK;}
        int moved=w(m,S3K_RAM_CAMERA_X)!=lock_x,air=(*R(S3K_RAM_PLAYER_1+42u)&2u)!=0; /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,moved?10:upper?8:12);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne */
        if(!moved)cpu_time(16,air?10:upper?8:12);                                   /* TONGARA-EXTRAS: 68000 time: btst, bne */
        if(moved||air)cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,8,12,12,16);                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, st */
        if(w(m,S3K_RAM_CAMERA_X)!=lock_x||(*R(S3K_RAM_PLAYER_1+42u)&2u))return S3K_OK;
        put(m,y<0x440u?S3K_RAM_CAMERA_MIN_X:S3K_RAM_CAMERA_MAX_X,lock_x);put(m,S3K_RAM_CAMERA_MIN_Y,lock_y);put(m,0xffffee12u,lock_y);*R(state+1u)=255;
    }
    int arrived=w(m,S3K_RAM_CAMERA_Y)==lock_y;                                      /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,arrived?upper?8:12:10);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne */
    if(!arrived)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
    if(arrived)cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    if(w(m,S3K_RAM_CAMERA_Y)==lock_y){uint32_t a;uint16_t counter;int found;TRY(s3k_allocate_object(m,&a,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20,16,16);                                                /* TONGARA-EXTRAS: 68000 time: move.l, st, move.w */
        cpu_time(10,16);                                                            /* TONGARA-EXTRAS: 68000 time: bra.s, rts */
        if(found){s3k_put32(R(a),y<0x440u?0x7a6a6u:0x7a20eu);*R(0xffffeed7u)=255;put(m,state,0x7f00);}}
    return S3K_OK;
}
S3kResult s3k_ssz_collapse_scroll(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    unsigned moving=10;uint32_t h=S3K_RAM_HSCROLL_TABLE;
    cpu_time(8,8,12,4,4);                                                           /* TONGARA-EXTRAS: 68000 time: sub_5750C: lea, lea, move.w, moveq, moveq */
    for(unsigned i=0;i<10;i++){
        uint32_t timer=h+0xe0u+2u*i,velocity=h+0x100u+4u*i,offset=h+0x140u+4u*i;uint16_t t=w(m,timer);
        cpu_time(8,t?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_5751C: tst.w, beq.s */
        if(t){                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time((t&0x8000u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: bmi.s */
            if(!(t&0x8000u))cpu_time(12,10);                                        /* TONGARA-EXTRAS: 68000 time: subq.w, bra.s */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,32,24);                                                     /* TONGARA-EXTRAS: 68000 time: loc_57526: move.l, addi.l, sub.l */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!t){uint32_t speed=s3k_be32(R(velocity));s3k_put32(R(velocity),speed+0x800u);s3k_put32(R(offset),s3k_be32(R(offset))-speed);}else if(!(t&0x8000u))put(m,timer,(uint16_t)(t-1u));
        uint16_t y=(uint16_t)(w(m,offset)+w(m,S3K_RAM_CAMERA_Y_COPY));
        cpu_time(12,4,8,y<0x580u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_57536: move.w, add.w, cmpi.w, bhs.s */
        if(y<0x580u)cpu_time(24,8,4);                                               /* TONGARA-EXTRAS: 68000 time: clr.l, move.w, subq.w */
        cpu_time(8,12,8,8,i<9u?10:14);                                              /* TONGARA-EXTRAS: 68000 time: loc_5754C: move.w, move.w, addq.w, addq.w, dbf */
        if(y<0x580u){s3k_put32(R(velocity),0);y=0x580;moving--;}
        put(m,h+0x80u+4u*i,y);put(m,h+0xc0u+2u*i,y);
    }
    uint32_t actor=(uint32_t)(int32_t)s3k_signed16(w(m,0xfffffaa4u));uint16_t index=(uint16_t)(((uint16_t)(w(m,actor+16u)-0x19a0u)>>3)&0xfffcu);put(m,actor+20u,(uint16_t)(0x660u-w(m,h+0x140u+index)));
    cpu_time(12,12,8,12,8,8,8,14,12,4,moving?10:8);                                 /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, subi.w, lsr.w, andi.w, lea, move.w, sub.w, move.w, tst.w, bne.s */
    if(!moving)cpu_time(16,20);                                                     /* TONGARA-EXTRAS: 68000 time: st, move.l */
    if(!moving){*R(S3K_RAM_EVENTS_FG_4+1u)=255;s3k_put32(R(actor),0x1abb6u);}return s3k_ssz_cloud_positions(m);
}
S3kResult s3k_ssz_final_scroll(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    put(m,0xffffeeeau,w(m,S3K_RAM_CAMERA_COPY));put(m,0xffffeeeeu,asr((uint16_t)(w(m,S3K_RAM_CAMERA_Y)-0x110u),2));
    cpu_time(20,12,8,10,12,16,w(m,S3K_RAM_CAMERA_Y)!=0x110u?10:12);                 /* TONGARA-EXTRAS: 68000 time: sub_574DC: move.w, move.w, subi.w, asr.w, move.w, cmpi.w, bne.w */
    if(w(m,S3K_RAM_CAMERA_Y)==0x110u)cpu_time(32,12,16,10);                         /* TONGARA-EXTRAS: 68000 time: addi.l, move.w, add.w, bra.s */
    if(w(m,S3K_RAM_CAMERA_Y)==0x110u){s3k_put32(R(0xffffeef6u),s3k_be32(R(0xffffeef6u))+0x6000u);put(m,0xffffeeeeu,(uint16_t)(w(m,0xffffeeeeu)+w(m,0xffffeef6u)));}return s3k_ssz_cloud_positions(m);
}
S3kResult s3k_ssz1_screen_event(S3kMemory *m,S3kTileDraw *draw){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    put(m,S3K_RAM_CAMERA_Y_COPY,(uint16_t)(w(m,S3K_RAM_CAMERA_Y_COPY)+w(m,S3K_SETUP_SCREEN_SHAKE_OFFSET)));uint16_t state=w(m,0xffffeec0u);
    cpu_time(12,16,12,14,10);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, jmp, bra.w */
    if(state==0)cpu_time(12,*R(S3K_RAM_END_OF_LEVEL)?10:8);                         /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(state==0){if(!*R(S3K_RAM_END_OF_LEVEL)){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_575EA */
        TRY(s3k_ssz_camera_events(m));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_5758A */
        TRY(s3k_ssz_cloud_positions(m));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp DrawTilesAsYouMove */
        return s3k_draw_tiles_as_you_move(m,draw);}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_572CE: jsr AllocateObject */
        uint32_t a;uint16_t counter;int found;TRY(s3k_allocate_object(m,&a,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        cpu_time(8,8,4);                                                            /* TONGARA-EXTRAS: 68000 time: loc_572E2: lea, lea, moveq */
        for(unsigned i=0;i<10;i++)cpu_time(12,20,24,i<9u?10:14);                    /* TONGARA-EXTRAS: 68000 time: loc_572EC: move.w, clr.l, clr.l, dbf */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_5750C */
        if(found){s3k_put32(R(a),0x57e96u);put(m,a+46u,0x1e);}
        for(unsigned i=0;i<10;i++){put(m,S3K_RAM_HSCROLL_TABLE+0xe0u+2u*i,0xffff);s3k_put32(R(S3K_RAM_HSCROLL_TABLE+0x100u+4u*i),0);s3k_put32(R(S3K_RAM_HSCROLL_TABLE+0x140u+4u*i),0);}
        TRY(s3k_ssz_collapse_scroll(m));
        cpu_time(8,12,4);                                                           /* TONGARA-EXTRAS: 68000 time: lea, move.w, moveq */
        for(unsigned i=0;i<10;i++)cpu_time(12,12,i<9u?10:14);                       /* TONGARA-EXTRAS: 68000 time: loc_57308: move.w, and.w, dbf */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Restore_PlayerControl */
        for(unsigned i=0;i<10;i++)put(m,S3K_RAM_HSCROLL_TABLE+0x82u+4u*i,(uint16_t)(w(m,S3K_RAM_HSCROLL_TABLE+0x80u+4u*i)&w(m,S3K_RAM_CAMERA_Y_MASK)));
        s3k_restore_player_control(m,S3K_RAM_PLAYER_1);
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Restore_PlayerControl2 */
        s3k_restore_player_control(m,S3K_RAM_PLAYER_2);
        cpu_time(16,16,16,16,16,16,16,16,10);                                       /* TONGARA-EXTRAS: 68000 time: st, st, clr.w, clr.w, st, st, move.w, addq.w, bra.s */
        *R(0xfffff7cau)=255;*R(0xfffff7cbu)=255;put(m,0xfffff602u,0);put(m,0xfffff66au,0);*R(S3K_RAM_SCROLL_LOCK)=255;*R(0xffffeeccu)=255;put(m,0xffffeea6u,4);put(m,0xffffeec0u,4);state=0xffff;
    }
    if(state==4){                                                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,w(m,S3K_RAM_EVENTS_FG_4)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: loc_57344: tst.w, bne.s */
        if(!w(m,S3K_RAM_EVENTS_FG_4))cpu_time(18);                                  /* TONGARA-EXTRAS: 68000 time: jsr sub_5750C */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(state==0xffffu||(state==4&&!w(m,S3K_RAM_EVENTS_FG_4))){if(state==4)TRY(s3k_ssz_collapse_scroll(m));
        cpu_time(8,8,4,4,12);                                                       /* TONGARA-EXTRAS: 68000 time: loc_5734E: lea, lea, moveq, moveq, jmp DrawTilesVDeform */
        return s3k_draw_tiles_vdeform(m,draw,0x577b2u,S3K_RAM_HSCROLL_TABLE+0x80u,15,10,0);}
    if(state==8)cpu_time(18);                                                       /* TONGARA-EXTRAS: 68000 time: loc_574B0: jsr sub_574DC */
    if(state==8){TRY(s3k_ssz_final_scroll(m));
        cpu_time(8,8,12,4,20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, moveq, jsr Draw_TileColumn */
        TRY(s3k_draw_tile_column(m,draw,0xffffeeeau,0xffffeef2u,w(m,0xffffeeeeu),15));
        cpu_time(8,8,12,4,12);                                                      /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, moveq, jmp Draw_TileRow */
        return s3k_draw_tile_row(m,draw,0xffffeeeeu,0xffffeef4u,w(m,0xffffeeeau),21);}
    if(state!=4)return S3K_UNMAPPED;
    cpu_movem_l(4,8);                                                               /* TONGARA-EXTRAS: 68000 time: loc_57360: movem.l */
    cpu_time(12,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
    TRY(s3k_queue_kos(m,0x1cefe4u,0xffff0180u));
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
    TRY(s3k_queue_kos(m,0x1ce312u,S3K_RAM_BLOCK_TABLE+0xb8u));
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,0x1ce832u,0xe60));
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,0x1541b0u,0x6900));
    cpu_movem_l(4,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(12,4,8,18,18,18,12,18,18,18);                                          /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, movea.w, move.b, move.b, move.b, movea.w, move.b, move.b, move.b */
    cpu_time(8,8,4);                                                                /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    for(unsigned i=0;i<8u;i++)cpu_time(20,i<7u?10:14);                              /* TONGARA-EXTRAS: 68000 time: loc_573E4: move.l, dbf */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_574DC */
    uint16_t column=(uint16_t)(w(m,draw->layout-8u)-3u);for(unsigned row=0;row<2;row++){uint32_t p=(uint32_t)(int32_t)s3k_signed16(w(m,draw->layout+4u*row));for(unsigned i=0;i<3;i++)*R(p+column+i)=(uint8_t)(4u+3u*row+i);}
    const uint8_t *palette;TRY(s3k_rom_slice(&m->rom,0x577dau,32,&palette));for(unsigned i=0;i<32;i++)*R(0xfffffc20u+i)=palette[i];
    TRY(s3k_ssz_final_scroll(m));put(m,0xffffeef2u,(uint16_t)(w(m,0xffffeeeau)&0xfff0u));put(m,0xffffeef4u,(uint16_t)(w(m,0xffffeeeeu)&w(m,S3K_RAM_CAMERA_Y_MASK)));*R(0xffffee98u)=255;s3k_put32(R(0xffffeef6u),0);put(m,0xffffeefau,0);
    cpu_time(12,4,8,12,12,12,12,16,24,16,20);                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, andi.w, move.w, move.w, and.w, move.w, st, clr.l, clr.w, jsr AllocateObject */
    uint32_t a;uint16_t counter;int found;TRY(s3k_allocate_object(m,&a,&counter,&found));uint16_t y1=0x5a8,y2=0x58c,y3=0x554;
    cpu_time(found?12:10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.w */
    if(found)cpu_time(8,8,8,4);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, moveq */
    if(found)for(unsigned i=0;i<10;i++){
        cpu_time(20,16,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_5742C: move.l, move.w, move.w, jsr CreateNewSprite4 */
        s3k_put32(R(a),0x58234u);put(m,a+16u,0x1a38);put(m,a+20u,y1);TRY(s3k_create_new_sprite4(m,&a,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found){                                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(20,16,12,4,i==9u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, tst.w, beq.s */
            if(i!=9u)cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: jsr CreateNewSprite4 */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!found)break;
        s3k_put32(R(a),0x58360u);put(m,a+16u,0x1a80);put(m,a+20u,y2);if(i==9)break;TRY(s3k_create_new_sprite4(m,&a,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20,16,12,20,20);                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, subi.w, jsr CreateNewSprite4 */
        if(!found)break;
        s3k_put32(R(a),0x582acu);put(m,a+16u,0x1a48);put(m,a+20u,(uint16_t)(y1-0x38u));TRY(s3k_create_new_sprite4(m,&a,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20,16,12,4,4,4,4,20);                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, moveq, sub.w, sub.w, sub.w, jsr CreateNewSprite4 */
        if(!found)break;
        s3k_put32(R(a),0x581f2u);put(m,a+16u,0x19f8);put(m,a+20u,y3);y1=(uint16_t)(y1-0x70u);y2=(uint16_t)(y2-0x70u);y3=(uint16_t)(y3-0x70u);TRY(s3k_create_new_sprite4(m,&a,&counter,&found));
        cpu_time(found?10:12);                                                      /* TONGARA-EXTRAS: 68000 time: dbne */
        if(!found)break;
    }
    cpu_time(16,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: loc_574A0: st, move.w, addq.w, rts */
    *R(S3K_RAM_EVENTS_FG_4)=255;put(m,0xffffeea6u,12);put(m,0xffffeec0u,8);return S3K_OK;
}
S3kResult s3k_ssz1_screen_init(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint32_t a;uint16_t counter;int found;
    int restart=*R(S3K_RAM_LAST_STAR_POST)!=0;                                      /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,restart?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(!restart)cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    if(!*R(S3K_RAM_LAST_STAR_POST)){TRY(s3k_allocate_object(m,&a,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20,16,16,16,16,8,12,12,4,12,12,8,12,12,16);               /* TONGARA-EXTRAS: 68000 time: move.l to st */
        if(found){s3k_put32(R(a),0x57c1e);s3k_put16(R(a+16u),0x100);*R(a+45u)=0x6c;*R(0xffffeed7u)=255;s3k_put16(R(S3K_RAM_CAMERA_MAX_X),0x200);s3k_put16(R(S3K_RAM_CAMERA_MAX_Y),0xbc0);s3k_put16(R(0xffffee12u),0xbc0);s3k_put16(R(S3K_RAM_CAMERA_X),0x60);s3k_put16(R(S3K_RAM_CAMERA_COPY),0x60);s3k_put16(R(S3K_RAM_CAMERA_Y),0xf49);s3k_put16(R(S3K_RAM_CAMERA_Y_COPY),0xf49);*R(S3K_RAM_SCROLL_LOCK)=255;}}
    cpu_time(16,16,8,4,4);                                                          /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, lea, lea, moveq */
    for(unsigned i=0;i<5;i++)cpu_time(12,i<4u?10:14);                               /* TONGARA-EXTRAS: 68000 time: clr.w, dbf */
    s3k_put16(R(0xffffee98u),0);s3k_put16(R(0xffffee9cu),0);for(unsigned i=0;i<5;i++)s3k_put16(R(S3K_RAM_HSCROLL_TABLE+0x1f6u+2u*i),0);
    cpu_time(8,4,20);                                                               /* TONGARA-EXTRAS: 68000 time: lea, moveq, jsr AllocateObject */
    TRY(s3k_allocate_object(m,&a,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found)for(unsigned i=0;i<5;i++){
        cpu_time(8,20,16,16,16,8,12,20);                                            /* TONGARA-EXTRAS: 68000 time: move.w to jsr CreateNewSprite4 */
        const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x58758u+8u*i,8,&data));s3k_put16(R(S3K_RAM_HSCROLL_TABLE+0x1f6u+2u*i),(uint16_t)a);s3k_put32(R(a),0x57bb2);s3k_put16(R(a+56u),s3k_be16(data));s3k_put16(R(a+58u),s3k_be16(data+2));s3k_put16(R(a+64u),s3k_be16(data+4));*R(a+34u)=(uint8_t)s3k_be16(data+6);TRY(s3k_create_new_sprite4(m,&a,&counter,&found));
        cpu_time(!found?12:i<4u?10:14);                                             /* TONGARA-EXTRAS: 68000 time: dbne */
        if(!found)break;}
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_5758A */
    TRY(s3k_ssz_cloud_positions(m));uint16_t x,y;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionActual */
    TRY(s3k_reset_tile_position_actual(m,&x,&y));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);
}




/* Original Knuckles finale foreground arrival setup. */
S3kResult s3k_ssz2_screen_init(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;*R(0xfffff650u)=255;uint32_t a;uint16_t counter;int found;
#if S3K_TONGARA_EXTRAS
    if(dcrsdk_knuckles_scene()){                                                    /* TONGARA-EXTRAS: the level select's ENDING and CREDITS as Knuckles */
        TRY(dcrsdk_knuckles_scene_start(m));
        uint16_t scene_x,scene_y;TRY(s3k_reset_tile_position_actual(m,&scene_x,&scene_y));
        return s3k_refresh_plane_full(v,draw,0,scene_y);
    }
#endif
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: st, jsr AllocateObject */
    TRY(s3k_allocate_object(m,&a,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found)cpu_time(20,16,16,4,12,12,8,12,12,16,20);                              /* TONGARA-EXTRAS: 68000 time: move.l to jsr CreateNewSprite4 */
    if(found){s3k_put32(R(a),0x57c1e);put(m,a+16u,0xa0);*R(a+45u)=0x44;put(m,S3K_RAM_CAMERA_COPY,0);put(m,S3K_RAM_CAMERA_X,0);put(m,S3K_RAM_CAMERA_Y_COPY,0x649);put(m,S3K_RAM_CAMERA_Y,0x649);*R(S3K_RAM_SCROLL_LOCK)=255;TRY(s3k_create_new_sprite4(m,&a,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        if(found){s3k_put32(R(a),0x59078);put(m,a+48u,1);}}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionActual */
    uint16_t x,y;TRY(s3k_reset_tile_position_actual(m,&x,&y));
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,0,y);
}
