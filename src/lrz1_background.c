/* Lava Reef Act1 background events ($56BBA-$56F66). ROM owns all tables. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void put(S3kMemory *m,uint32_t a,uint16_t n){s3k_put16(R(a),n);}
static void room_scroll(S3kMemory *m){
    cpu_time(12,8,12,12,12,8,12,16);                                                /* TONGARA-EXTRAS: 68000 time: sub_56DAC: move.w to rts */
    put(m,S3K_RAM_CAMERA_BG_Y_COPY,(uint16_t)(w(m,S3K_RAM_CAMERA_Y_COPY)-0x788u+w(m,0xffffee9cu)));
    put(m,S3K_RAM_CAMERA_BG_X_COPY,(uint16_t)(w(m,S3K_RAM_CAMERA_COPY)-0x1500u));
}
/* sub_56DCA: three source rectangles select different crossing axes/directions.
   The nonlocal source jumps return an explicit draw-path choice to the caller. */
static S3kResult room_trigger(S3kMemory *m,int *path){
    *path=0;uint16_t x=w(m,S3K_RAM_PLAYER_1+16u),y=w(m,S3K_RAM_PLAYER_1+20u);
    cpu_time(8,12,12,4,8);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, moveq, move.w */
    const uint8_t *table;TRY(s3k_rom_slice(&m->rom,0x56f88u,30,&table));
    for(unsigned i=0;i<3;i++){
        const uint8_t *p=table+10u*i;
        uint16_t left=s3k_be16(p),right=s3k_be16(p+2),top=s3k_be16(p+4),bottom=s3k_be16(p+6); /* TONGARA-EXTRAS: 68000 time */
        int hit=x>=left && x<=right && y>=top && y<bottom;                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,8,x<left?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: lea, cmp.w, blo.s */
        if(x>=left){                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,x>right?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
            if(x<=right){                                                           /* TONGARA-EXTRAS: 68000 time */
                cpu_time(8,y<top?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
                if(y>=top)cpu_time(8,y<bottom?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!hit){                                                                   /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,4,i<2u?10:14);                                              /* TONGARA-EXTRAS: 68000 time: adda.w, addq.w, dbf */
            if(i==2u)cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(x<s3k_be16(p)||x>s3k_be16(p+2)||y<s3k_be16(p+4)||y>=s3k_be16(p+6))continue;
        uint16_t edge=s3k_be16(p+8);int active=w(m,0xffffeed2u)!=0;
        int inside=i==0?x>=edge:i==1?x<edge:y>=edge;
        cpu_time(14,10,12,active?10:8,8,inside!=active?10:8);                       /* TONGARA-EXTRAS: 68000 time: jmp, bra.w, tst.w, bne.s, cmp.w, bhs.s or blo.s */
        if(inside==active)cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
        if(inside==active)return S3K_OK;
        uint16_t cx,cy;
        if(inside){
            cpu_time(16,20);                                                        /* TONGARA-EXTRAS: 68000 time: st, jsr AllocateObject */
            *R(0xffffeed2u)=0xff;uint32_t object;uint16_t count;int found;
            TRY(s3k_allocate_object(m,&object,&count,&found));if(found)s3k_put32(R(object),0x56ea0u);
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found)cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: move.l */
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr sub_56DAC */
            room_scroll(m);
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
            TRY(s3k_reset_tile_position_eff(m,&cx,&cy));*path=1;
            cpu_time(16,8,10);                                                      /* TONGARA-EXTRAS: 68000 time: addq.w, addq.w, jmp loc_56C76 */
        }else{
            cpu_time(16,20,20,18);                                                  /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, move.w, jsr LRZ1_Deform */
            put(m,0xffffeed2u,0);put(m,0xffffeed4u,w(m,S3K_RAM_CAMERA_BG_X_COPY));put(m,0xffffeed6u,w(m,S3K_RAM_CAMERA_BG_Y_COPY));
            TRY(s3k_lrz1_deform(m));
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
            TRY(s3k_reset_tile_position_eff(m,&cx,&cy));
            cpu_time(12,8,12,12,16,16,8,10);                                        /* TONGARA-EXTRAS: 68000 time: move.w to jmp loc_56C8C */
            put(m,S3K_RAM_HSCROLL_TABLE+6u,(uint16_t)(cx&0xfff0u));
            put(m,S3K_RAM_DRAW_DELAYED_POSITION,(uint16_t)((cy+0xe0u)&w(m,S3K_RAM_CAMERA_Y_MASK)));
            put(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT,15);*path=2;
        }
        put(m,0xffffeec2u,(uint16_t)(w(m,0xffffeec2u)+4u));return S3K_OK;
    }
    return S3K_OK;
}
static S3kResult draw_bands(S3kMemory *m,S3kTileDraw *draw,int saved){
    cpu_time(8,8,4,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jsr Draw_BG */
    TRY(s3k_draw_bg(m,draw,0x56f68u,S3K_RAM_HSCROLL_TABLE,0x20,3));
    int restore=saved&&s3k_be32(R(0xffffeed4u));                                    /* TONGARA-EXTRAS: 68000 time */
    if(saved)cpu_time(16,restore?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.l, beq.s */
    if(restore)cpu_time(12,4,12,20);                                                /* TONGARA-EXTRAS: 68000 time: move.w, swap, move.w, jsr PlainDeformation */
    else cpu_time(8,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr ApplyDeformation */
    if(saved&&s3k_be32(R(0xffffeed4u))){
        put(m,S3K_RAM_CAMERA_BG_X_COPY,w(m,0xffffeed4u));put(m,S3K_RAM_CAMERA_BG_Y_COPY,w(m,0xffffeed6u));
        TRY(s3k_plain_deformation(m));
    }else{
        S3kDeformation state={0x56f6eu,S3K_RAM_HSCROLL_TABLE+12u,0,0,0,0};TRY(s3k_apply_deformation(m,&state));
    }
    if(restore)cpu_time(10);                                                        /* TONGARA-EXTRAS: 68000 time: bra.s */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp ShakeScreen_Setup */
    return s3k_shake_screen_setup(m);
}
static S3kResult draw_room(S3kMemory *m,S3kTileDraw *draw){
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr DrawBGAsYouMove */
    TRY(s3k_draw_bg_as_you_move(m,draw));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr PlainDeformation */
    TRY(s3k_plain_deformation(m));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp ShakeScreen_Setup */
    return s3k_shake_screen_setup(m);
}
static S3kResult draw_exit(S3kMemory *m,S3kTileDraw *draw){
    cpu_time(8,8,12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, jsr Draw_PlaneVertBottomUpComplex */
    uint16_t remaining;TRY(s3k_draw_plane_vert_bottom_up_complex(m,draw,0x56f68u,S3K_RAM_HSCROLL_TABLE-4u,w(m,S3K_RAM_CAMERA_BG_Y_COPY),&remaining));
    cpu_time(remaining&0x8000u?8:10);                                               /* TONGARA-EXTRAS: 68000 time: bpl.s */
    if(remaining&0x8000u)cpu_time(24,16,10);                                        /* TONGARA-EXTRAS: 68000 time: clr.l, clr.w, bra.s */
    if(remaining&0x8000u){s3k_put32(R(0xffffeed4u),0);put(m,0xffffeec2u,0);}
    return draw_bands(m,draw,1);
}
S3kResult s3k_lrz1_background_event(S3kMemory *m,S3kTileDraw *draw){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    uint16_t state=w(m,0xffffeec2u);int path;
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    switch(state){
    case 0:
        cpu_time(12,w(m,0xffffeec6u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if(w(m,0xffffeec6u)){
            cpu_time(16);cpu_movem_l(4,8);cpu_time(12,12,20);                       /* TONGARA-EXTRAS: 68000 time: clr.w, movem.l, lea, lea, jsr Queue_Kos */
            put(m,0xffffeec6u,0);TRY(s3k_queue_kos(m,0x1bc738u,0xffff0180u));
            cpu_time(12,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
            TRY(s3k_queue_kos(m,0x1b8a96u,0xffff9128u));
            cpu_time(12,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
            TRY(s3k_queue_kos_module(m,0x1b97d6u,0x1200));
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
            TRY(s3k_load_plc(m,0x30,0));
            cpu_movem_l(4,12);cpu_time(16,10,18);                                   /* TONGARA-EXTRAS: 68000 time: movem.l, move.w, bra.w, jsr LRZ1_Deform */
            put(m,0xffffeec2u,12);TRY(s3k_lrz1_deform(m));return draw_bands(m,draw,0);
        }
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_56DCA */
        TRY(room_trigger(m,&path));
        if(path==1)return draw_room(m,draw);
        if(path==2)return draw_exit(m,draw);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr LRZ1_Deform */
        TRY(s3k_lrz1_deform(m));return draw_bands(m,draw,1);
    case 4:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_56DCA */
        TRY(room_trigger(m,&path));
        if(path==1)return draw_room(m,draw);
        if(path==2)return draw_exit(m,draw);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_56DAC */
        room_scroll(m);return draw_room(m,draw);
    case 8:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr LRZ1_Deform */
        TRY(s3k_lrz1_deform(m));return draw_exit(m,draw);
    case 12:
        cpu_time(12,*R(0xffffff60u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(!*R(0xffffff60u)){
            cpu_time(16,16,16,16,16,16,20);                                         /* TONGARA-EXTRAS: 68000 time: move.w, clr.b five times, jsr Clear_Switches */
            put(m,S3K_RAM_ZONE_ACT,0x901);*R(S3K_RAM_DYNAMIC_RESIZE_ROUTINE)=0;
            *R(0xfffff76cu)=0;*R(0xfffff710u)=0;*R(S3K_RAM_BOSS_FLAG)=0;*R(0xffffff97u)=0;
            TRY(s3k_clear_switches(m));*R(0xfffffe65u)=0;
            cpu_time(16);cpu_movem_l(4,8);cpu_time(20);                             /* TONGARA-EXTRAS: 68000 time: clr.b, movem.l, jsr Load_Level */
            TRY(s3k_load_level_data(m));
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr LoadSolids */
            TRY(s3k_load_solids(m));
            cpu_movem_l(4,12);cpu_time(8,4,16,16,20);                               /* TONGARA-EXTRAS: 68000 time: movem.l, move.w, moveq, sub.w, sub.w, jsr Offset_ObjectsDuringTransition */
            put(m,S3K_RAM_PLAYER_1+16u,(uint16_t)(w(m,S3K_RAM_PLAYER_1+16u)-0x2c00u));
            put(m,S3K_RAM_PLAYER_2+16u,(uint16_t)(w(m,S3K_RAM_PLAYER_2+16u)-0x2c00u));
            TRY(s3k_offset_objects_during_transition(m,0x2c00,0));
            const uint32_t addresses[]={S3K_RAM_CAMERA_X,S3K_RAM_CAMERA_COPY,0xffffee14u,0xffffee16u};
            for(unsigned i=0;i<4;i++)put(m,addresses[i],(uint16_t)(w(m,addresses[i])-0x2c00u));
            cpu_time(16,16,16,16,20);                                               /* TONGARA-EXTRAS: 68000 time: sub.w four times, jsr Reset_TileOffsetPositionActual */
            uint16_t x,y;TRY(s3k_reset_tile_position_actual(m,&x,&y));put(m,0xffffeec2u,0);
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: clr.w */
        }
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr LRZ1_Deform */
        TRY(s3k_lrz1_deform(m));return draw_bands(m,draw,0);
    default:return S3K_UNMAPPED;
    }
}
S3kResult s3k_lrz1_lava_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x56ea0u||code==0x56ec2u;if(!*handled)return S3K_OK;
    if((object&0xffffffu)<0xff0000u||(object&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(object);
    if(code==0x56ea0u)cpu_time(20,16,16,20,16,16);                                  /* TONGARA-EXTRAS: 68000 time: Obj_56EA0: move.l, move.b, move.w, bset, move.w, clr.w */
    if(code==0x56ea0u){s3k_put32(o,0x56ec2u);o[6]=0x80;s3k_put16(o+16,0x1e80);o[42]|=0x80;s3k_put16(o+0x34,0xc000);put(m,0xffffee9cu,0);}
    cpu_time(12,w(m,0xffffeed2u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(!w(m,0xffffeed2u))cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if(!w(m,0xffffeed2u))return s3k_delete_sprite(m,object);
    uint32_t position=s3k_be32(o+0x2e),velocity=s3k_be32(o+0x32);position+=velocity;
    cpu_time(16,16,12,12,o[0x36]?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.l, tst.b, beq.s */
    if(o[0x36]){                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(6,8,(position&0x80000000u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: neg.l, add.l, bmi.s */
    }else{                                                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,position?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: add.l, beq.s */
        if(position)cpu_time((position&0x80000000u)?8:10);                          /* TONGARA-EXTRAS: 68000 time: bpl.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    int reset=o[0x36]?!(position&0x80000000u):(!position||(position&0x80000000u));(void)reset; /* TONGARA-EXTRAS: 68000 time */
    if(reset)cpu_time(4,12,16,10);                                                  /* TONGARA-EXTRAS: 68000 time: moveq, move.l, clr.b or st, bra.s */
    else cpu_time(8);                                                               /* TONGARA-EXTRAS: 68000 time: add.l */
    if(o[0x36]){
        if(!(position&0x80000000u)){position=0;velocity=0xc000;o[0x36]=0;}
        else velocity+=0x100u;
    }else{
        if(!position||(position&0x80000000u)){position=0;velocity=0xffff4000u;o[0x36]=0xff;}
        else velocity-=0x100u;
    }
    cpu_time(16,16,4,12,4,8,12,8,8,8,12,20);                                        /* TONGARA-EXTRAS: 68000 time: move.l to jsr SolidObjectTop */
    s3k_put32(o+0x32,velocity);s3k_put32(o+0x2e,position);uint16_t displacement=(uint16_t)(position>>16);
    put(m,0xffffee9cu,displacement);s3k_put16(o+20,(uint16_t)(0x988u-displacement));
    TRY(s3k_solid_object_top(m,object,0x280,0x6c,s3k_be16(o+16),bus,user));
    cpu_time(16,(o[42]&8u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(o[42]&8u){                                                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,16,(*R(S3K_RAM_PLAYER_1+0x2bu)&0x10u)?10:8);                     /* TONGARA-EXTRAS: 68000 time: lea, btst, bne.s */
        if(!(*R(S3K_RAM_PLAYER_1+0x2bu)&0x10u))cpu_time(20);                        /* TONGARA-EXTRAS: 68000 time: jsr sub_24280 */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if((o[42]&8u)&&!(*R(S3K_RAM_PLAYER_1+0x2bu)&0x10u))TRY(s3k_spikes_hurt(m,object,S3K_RAM_PLAYER_1,bus,user));
    cpu_time(16,(o[42]&0x10u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(o[42]&0x10u)cpu_time(8,20);                                                  /* TONGARA-EXTRAS: 68000 time: lea, jsr sub_24280 */
    if(o[42]&0x10u)TRY(s3k_spikes_hurt(m,object,S3K_RAM_PLAYER_2,bus,user));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
