/* Original LBZ2 effective scrolling, waterline remap, clouds and wave bands. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory*m,uint32_t a){return s3k_be16(RAM(m,a));}
static void put(S3kMemory*m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
static uint32_t sar(uint32_t v,unsigned n){return (v>>n)|((v&0x80000000u)?(~0u<<(32-n)):0);}
S3kResult s3k_lbz2_deform(S3kMemory*m){
    if(!m)return S3K_BAD_ARGUMENT;
    uint16_t shake=w(m,S3K_SETUP_SCREEN_SHAKE_OFFSET),y=(uint16_t)(w(m,S3K_RAM_CAMERA_Y_COPY)-shake-0x5f0u);uint32_t vy=sar((uint32_t)y<<16,1),part=sar(vy,3);vy-=part;vy-=sar(part,2);uint16_t effective=(uint16_t)(vy>>16),phase=(uint16_t)(effective-y);put(m,S3K_RAM_CAMERA_BG_Y_COPY,(uint16_t)(effective+0x2c0u+shake));put(m,0xffffeee2u,phase);
    cpu_time(12,12,4,8,4,4,4,10,4,14,8,12,8,4,4,8,4,12,4,12);                       /* TONGARA-EXTRAS: 68000 time: move.w to move.w Events_bg+$10 */
    cpu_time(12,4,4,4,phase?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, swap, clr.w, tst.w, beq.w */
    uint32_t x=(uint32_t)w(m,S3K_RAM_CAMERA_COPY)<<16,table=S3K_RAM_HSCROLL_TABLE;int signedphase=s3k_signed16(phase);
    if(phase){
        cpu_time(4,4,20,4,14,8,4,8,signedphase>-64?10:8,8);                         /* TONGARA-EXTRAS: 68000 time: move.l to bgt.s, lea */
        uint32_t v=x,step=sar(x,6);step-=sar(step,3);uint32_t target=table+(signedphase<=-64?0x1e:0x11e);
        for(unsigned i=0;i<64;i++){
            if(!(i&1u)) cpu_time(4,8,4,8,4,8,4,8,i<62u?10:14);                      /* TONGARA-EXTRAS: 68000 time: (swap, move.w, swap, sub.l) twice, dbf */
            if(signedphase>-64)target-=2;
            put(m,target,(uint16_t)(v>>16));if(signedphase<=-64)target+=2;v-=step;}
        if(signedphase<=-64){                                                       /* TONGARA-EXTRAS: 68000 time */
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.w */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,signedphase>=64?10:8);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
            if(signedphase<64) cpu_time(8,4,12,4,signedphase<0?10:8);               /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, move.w, bmi.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        int odd=signedphase&1,reload=signedphase>-64 && signedphase<64;(void)odd;(void)reload; /* TONGARA-EXTRAS: 68000 time */
        if(reload && signedphase>0) cpu_time(4,4,8,18,8,4,4,8,odd?10:8);              /* TONGARA-EXTRAS: 68000 time: move.w to bcc.s */
        if(reload && signedphase<0) cpu_time(4,8,18,8,4,4,4,8,odd?10:8);              /* TONGARA-EXTRAS: 68000 time: move.w to bcc.s */
        if(signedphase>-64 && signedphase<64){const uint8_t*indices;unsigned row=(unsigned)(signedphase<0?signedphase+64:64-signedphase);unsigned count=(unsigned)(signedphase<0?-signedphase:signedphase);TRY(s3k_rom_slice(&m->rom,0x26f460u+row*64u,count,&indices));target=table+0x9e;for(unsigned i=0;i<count;i++){
                if((count-i)&1u) cpu_time(8,4,18,i+1u<count?10:14);                 /* TONGARA-EXTRAS: 68000 time: move.b, add.w, move.w, dbf */
                else cpu_time(8,4,18);                                              /* TONGARA-EXTRAS: 68000 time: move.b, add.w, move.w */
                if(signedphase<0)target-=2;
                put(m,target,w(m,table+0x9eu+2u*indices[i]));if(signedphase>=0)target+=2;}}
        if(signedphase>0 && signedphase<64) cpu_time(10);                           /* TONGARA-EXTRAS: 68000 time: bra.s */
    }
    cpu_time(8,4,10,4,14,4,12,8,4,8,4,12,8,4,12,8,4);                               /* TONGARA-EXTRAS: 68000 time: lea to moveq */
    uint32_t target=table+0x1e2,v=sar(x,1),step=sar(v,3);put(m,S3K_RAM_CAMERA_BG_X_COPY,(uint16_t)(v>>16));target-=2;put(m,target,(uint16_t)(v>>16));v-=step;put(m,0xffffeee4u,(uint16_t)(v>>16));target-=2;put(m,target,(uint16_t)(v>>16));v-=step;
    const uint8_t*ranges;TRY(s3k_rom_slice(&m->rom,0x23ef4eu,10,&ranges));for(unsigned band=0;band<5;band++){
        cpu_time(8,4,8);                                                            /* TONGARA-EXTRAS: 68000 time: sub.l, swap, move.w */
        v-=step;unsigned count=4u*(s3k_be16(ranges+2u*band)+1u);for(unsigned i=0;i<count;i++){
            if(!(i&3u)) cpu_time(8,8,8,8,i+4u<count?10:14);                         /* TONGARA-EXTRAS: 68000 time: four move.w, dbf */
            target-=2;put(m,target,(uint16_t)(v>>16));}
        cpu_time(4,band<4u?10:14);                                                  /* TONGARA-EXTRAS: 68000 time: swap, dbf */
    }
    cpu_time(4,4,signedphase<0?10:8);                                               /* TONGARA-EXTRAS: 68000 time: moveq, tst.w, bmi.s */
    if(signedphase>=0) cpu_time(4,phase>63?10:8);                                   /* TONGARA-EXTRAS: 68000 time: sub.w, bcs.s */
    unsigned fill=signedphase<0?64u:64u-phase;(void)fill;                           /* TONGARA-EXTRAS: 68000 time */
    if(signedphase<0 || phase<=63) cpu_time(4,8,fill&1u?10:8);                      /* TONGARA-EXTRAS: 68000 time: swap, lsr.w, bcc.s */
    if(signedphase<0 || phase<=63){unsigned count=signedphase<0?64u:64u-phase;for(unsigned i=0;i<count;i++){
        if((count-i)&1u) cpu_time(8,i+1u<count?10:14);                              /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
        else cpu_time(8);                                                           /* TONGARA-EXTRAS: 68000 time: move.w */
        target-=2;put(m,target,(uint16_t)(v>>16));}}
    cpu_time(8,12,4,20,4,16,32,4);                                                  /* TONGARA-EXTRAS: 68000 time: lea, lea, move.l, asr.l, move.l, move.l, addi.l, moveq */
    const uint8_t*cloud;TRY(s3k_rom_slice(&m->rom,0x23ef34u,26,&cloud));v=sar(x,6);step=v;uint32_t motion=s3k_be32(RAM(m,table+0x1e2));s3k_put32(RAM(m,table+0x1e2),motion+0xe00);for(unsigned i=0;i<13;i++){
        cpu_time(8,8,4,14,4,8,i<12u?10:14);                                         /* TONGARA-EXTRAS: 68000 time: move.w, add.l, swap, move.w, swap, add.l, dbf */
        v+=motion;put(m,table+(uint32_t)s3k_signed16(s3k_be16(cloud+2u*i)),(uint16_t)(v>>16));v+=step;}
    cpu_time(4,16,4,10,8,4,8,4,8,4,8,4,signedphase>=0?10:8);                        /* TONGARA-EXTRAS: 68000 time: move.l to tst.w, bpl.s */
    if(signedphase<0){                                                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,4,63+signedphase<0?10:8);                                        /* TONGARA-EXTRAS: 68000 time: moveq, add.w, bmi.s */
        if(63+signedphase>=0) cpu_time(8,63+signedphase<48?10:8);                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(63+signedphase>=48) cpu_time(8,10);                                      /* TONGARA-EXTRAS: 68000 time: subi.w, bra.s */
    }else{                                                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: moveq */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    int remaining=15;if(signedphase<0){remaining=63+signedphase;if(remaining>=48){remaining-=48;}else if(remaining>=0){
        cpu_time(8,(remaining+1)&1?10:8);                                           /* TONGARA-EXTRAS: 68000 time: lsr.w, bcc.s */
        for(int i=0;i<=remaining;i++){
            if((remaining+1-i)&1) cpu_time(8,i<remaining?10:14);                    /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
            else cpu_time(8);                                                       /* TONGARA-EXTRAS: 68000 time: move.w */
            put(m,target,(uint16_t)(v>>16));target+=2;}remaining=-1;}}
    if(remaining>=0) cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: moveq */
    if(remaining>=0){for(unsigned i=0;i<48;i++){
        if(!(i&1u)) cpu_time(8,8,i<46u?10:14);                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, dbf */
        put(m,target,(uint16_t)(v>>16));target+=2;}
        cpu_time(4,8,4,8,(remaining+1)&1?10:8);                                     /* TONGARA-EXTRAS: 68000 time: swap, add.l, swap, lsr.w, bcc.s */
        v+=step;for(int i=0;i<=remaining;i++){
            if((remaining+1-i)&1) cpu_time(8,i<remaining?10:14);                    /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
            else cpu_time(8);                                                       /* TONGARA-EXTRAS: 68000 time: move.w */
            put(m,target,(uint16_t)(v>>16));target+=2;}}
    uint16_t waves=(uint16_t)(63u-phase);
    cpu_time(4,4,waves&0x8000u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: moveq, sub.w, bmi.s */
    if(!(waves&0x8000u)){                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,8,waves+0x60u<0xe0u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: addi.w, cmpi.w, blo.s */
        if(waves+0x60u>=0xe0u) cpu_time(8);                                         /* TONGARA-EXTRAS: 68000 time: move.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(!(waves&0x8000u)){waves=(uint16_t)(waves+0x60u);if(waves>=0xe0)waves=0xdf;
        cpu_time(8,8,12,8,8,8,8,(waves+1u)&1u?10:8);                                /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, asr.w, andi.w, adda.w, lsr.w, bcc.s */
        uint32_t source=0x4f878u+((w(m,S3K_RAM_LEVEL_FRAME_COUNTER)>>1)&0x7eu);target=table+0x1de;for(unsigned i=0;i<=(unsigned)waves;i++){
            if((waves+1u-i)&1u) cpu_time(10,14,i<waves?10:14);                      /* TONGARA-EXTRAS: 68000 time: move.w, add.w, dbf */
            else cpu_time(10,14);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, add.w */
            const uint8_t*p;source-=2;target-=2;TRY(s3k_rom_slice(&m->rom,source,2,&p));put(m,target,(uint16_t)(w(m,target)+s3k_be16(p)));}}
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

S3kResult s3k_lbz2_background_init(S3kVdp*v,const S3kTileDraw*draw){
    if(!v || !v->memory || !draw)return S3K_BAD_ARGUMENT;
    S3kMemory*m=v->memory;
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr LBZ2_Deform */
    put(m,0xffffeec2u,8);TRY(s3k_lbz2_deform(m));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    uint16_t x,y;TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Refresh_PlaneFull */
    TRY(s3k_refresh_plane_full(v,draw,0,y));int phase=s3k_signed16(w(m,0xffffeee2u));
    cpu_time(4,12,phase>64?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, cmp.w, blt.s */
    if(phase<=64) cpu_time(4,12,phase<-64?10:8);                                    /* TONGARA-EXTRAS: 68000 time: neg.w, cmp.w, bgt.s */
    if(phase>=-64) cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,8,10);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp ApplyDeformation */
    if(phase>64)put(m,0xffffeee2u,64);else if(phase>=-64)put(m,0xffffeee2u,0xffc0);S3kDeformation d={0x23eee0u,S3K_RAM_HSCROLL_TABLE,0,0,0,0};return s3k_apply_deformation(m,&d);
}
S3kResult s3k_lbz2_background_event(S3kMemory*m,S3kTileDraw*draw){
    if(!m || !draw)return S3K_BAD_ARGUMENT;
    uint16_t phase=w(m,0xffffeec2u);if(phase>8 || (phase==8 && w(m,0xffffeec6u)))return S3K_UNMAPPED;
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: LBZ2_BackgroundEvent: move.w, jmp, bra.w */
    if(phase==8) cpu_time(12,8);                                                    /* TONGARA-EXTRAS: 68000 time: LBZ2BGE_Normal: tst.w, bne.s */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr LBZ2_Deform */
    TRY(s3k_lbz2_deform(m));
    if(!phase) cpu_time(18);                                                        /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    if(!phase){uint16_t x,y;TRY(s3k_reset_tile_position_eff(m,&x,&y));
        cpu_time(8,12,12,16,16,10);                                                 /* TONGARA-EXTRAS: 68000 time: addi.w, and.w, move.w, move.w, addq.w, bra.s */
        put(m,S3K_RAM_DRAW_DELAYED_POSITION,(uint16_t)((y+0xe0u)&w(m,S3K_RAM_CAMERA_Y_MASK)));put(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT,15);put(m,0xffffeec2u,4);}
    if(phase<8){
        cpu_time(4,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: moveq, move.w, jsr Draw_PlaneVertBottomUp */
        uint16_t remaining;TRY(s3k_draw_plane_vert_bottom_up(m,draw,0,w(m,S3K_RAM_CAMERA_BG_Y_COPY),&remaining));
        cpu_time((remaining&0x8000u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if(remaining&0x8000u) cpu_time(16,10);                                      /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
        if(remaining&0x8000u)put(m,0xffffeec2u,(uint16_t)(w(m,0xffffeec2u)+4u));}
    cpu_time(8,8,4,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jsr Draw_TileRow */
    TRY(s3k_draw_tile_row(m,draw,S3K_RAM_CAMERA_BG_Y_COPY,S3K_RAM_CAMERA_BG_Y_ROUNDED,0,32));
    cpu_time(12,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr ApplyDeformation */
    S3kDeformation d={0x23eee0u,S3K_RAM_HSCROLL_TABLE,0,0,0,0};TRY(s3k_apply_deformation(m,&d));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp ShakeScreen_Setup */
    return s3k_shake_screen_setup(m);
}

S3kResult s3k_lbz2_death_egg_deform(S3kMemory*m){
    if(!m)return S3K_BAD_ARGUMENT;
    uint16_t shake=w(m,S3K_SETUP_SCREEN_SHAKE_OFFSET),y=(uint16_t)(w(m,S3K_RAM_CAMERA_Y_COPY)-shake-0x5f0u-w(m,0xffffeed4u)-w(m,0xffffeed8u));uint32_t vy=sar((uint32_t)y<<16,1),part=sar(vy,3);vy-=part;vy-=sar(part,2);uint16_t effective=(uint16_t)(vy>>16),bg=(uint16_t)(effective+0x2c0u-w(m,0xffffeebeu)+shake);
    cpu_time(12,12,4,8,12,12,4,4,4,10,4,14,8,12,8,4,4,8,12,4,(bg&0x8000u)?8:10);    /* TONGARA-EXTRAS: 68000 time: move.w Camera_Y_pos_copy to add.w, bpl.s */
    if(bg&0x8000u){
        cpu_time(4,4);                                                              /* TONGARA-EXTRAS: 68000 time: moveq, move.w */
        uint16_t offset=0,test=bg;do{offset=(uint16_t)(offset+0x100u);test=(uint16_t)(test+0x100u);
            cpu_time(8,8,(test&0x8000u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_54848: addi.w, addi.w, bmi.s */
            }while(test&0x8000u);
        cpu_time(12,offset<w(m,0xffffeea0u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
        if(offset>=w(m,0xffffeea0u)) cpu_time(12);                                  /* TONGARA-EXTRAS: 68000 time: move.w */
        if(offset>=w(m,0xffffeea0u))put(m,0xffffeea0u,offset);}
    cpu_time(12,w(m,0xffffeebeu)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_5485C: tst.w, bne.s */
    if(!w(m,0xffffeebeu)){                                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,bg!=0x100?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if(bg==0x100) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: move.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(!w(m,0xffffeebeu) && bg==0x100)put(m,0xffffeebeu,bg);
    cpu_time(12,12,12,w(m,0xffffeea0u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_5486C: add.w, move.w, tst.w, beq.s */
    bg=(uint16_t)(bg+w(m,0xffffeea0u));put(m,S3K_RAM_CAMERA_BG_Y_COPY,w(m,0xffffeea0u)?(uint16_t)(bg&255u):bg);
    if(w(m,0xffffeea0u)){                                                           /* TONGARA-EXTRAS: 68000 time */
        for(unsigned k=0;k<(unsigned)(bg>>8);k++)                                   /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,8,8,10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_5487A: cmpi.w, blo.s, subi.w, bra.s */
        cpu_time(8,10,12);                                                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s, loc_54886: move.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,(w(m,0xffffee9cu)&0x8000u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_5488A: tst.w, bmi.s */
    uint16_t phase=(uint16_t)(effective-y);
    if(!(w(m,0xffffee9cu)&0x8000u)) cpu_time(4,(phase&0x8000u)?8:10);               /* TONGARA-EXTRAS: 68000 time: sub.w, bpl.s */
    if((w(m,0xffffee9cu)&0x8000u) || (phase&0x8000u)) cpu_time(8);                  /* TONGARA-EXTRAS: 68000 time: loc_54894: move.w */
    if((w(m,0xffffee9cu)&0x8000u) || (phase&0x8000u))phase=0x7fff;
    put(m,0xffffeee2u,phase);
    cpu_time(12,12,4,4,4,4,20,4,14,8,4,8);                                          /* TONGARA-EXTRAS: 68000 time: loc_54898: move.w to lea */
    uint32_t table=S3K_RAM_HSCROLL_TABLE,x=(uint32_t)w(m,S3K_RAM_CAMERA_COPY)<<16,v=x,step=sar(x,6);step-=sar(step,3);uint32_t target=table+0xac;for(unsigned i=0;i<64;i++){
        if(!(i&1u)) cpu_time(4,8,4,8,4,8,4,8,i<62u?10:14);                          /* TONGARA-EXTRAS: 68000 time: loc_548B6: swap to sub.l, dbf */
        target-=2;put(m,target,(uint16_t)(v>>16));v-=step;}
    cpu_time(8,phase<64?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
    if(phase<64){
        cpu_time(8,4,12,4,4,4,8,18,8,4,4,8,((uint16_t)(phase-1u)&1u)?8:10);         /* TONGARA-EXTRAS: 68000 time: lea to lsr.w, bcc.s */
        const uint8_t*indices;unsigned count=phase?phase:65536u;TRY(s3k_rom_slice(&m->rom,0x26f460u+(64u-phase)*64u,count,&indices));target=table+0x2c;uint16_t index=0;for(unsigned i=0;i<count;i++){
            cpu_time(8,4,18);                                                       /* TONGARA-EXTRAS: 68000 time: loc_548F2 or loc_548FA: move.b, add.w, move.w */
            if(!((count-1u-i)&1u)) cpu_time(i+1u<count?10:14);                      /* TONGARA-EXTRAS: 68000 time: dbf */
            index=(uint16_t)(((index&0xff00u)|indices[i])*2u);uint32_t address=table+0x2cu+(uint32_t)s3k_signed16(index);uint8_t hi,lo;TRY(s3k_read8(m,address,&hi));TRY(s3k_read8(m,address+1u,&lo));uint16_t value=(uint16_t)((unsigned)hi*256u+lo);if((target&0xffffffu)>=0xff0000u)put(m,target,value);target+=2;}}
    cpu_time(8,4,10,4,14,4);                                                        /* TONGARA-EXTRAS: 68000 time: loc_54906: lea, move.l, asr.l, move.l, asr.l, moveq */
    target=table+0xec;v=sar(x,1);step=sar(v,3);for(unsigned i=0;i<7;i++){
        cpu_time(8,i<6u?10:14);                                                     /* TONGARA-EXTRAS: 68000 time: loc_54914: sub.l, dbf */
        v-=step;}
    cpu_time(4,4,phase>95?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, sub.w, bcs.s */
    if(phase<=95) cpu_time(4,8,((95u-phase)&1u)?8:10);                              /* TONGARA-EXTRAS: 68000 time: swap, lsr.w, bcc.s */
    if(phase<=95){for(unsigned i=0;i<96u-phase;i++){
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: loc_54926 or loc_54928: move.w */
        if(!((95u-phase-i)&1u)) cpu_time(i+1u<96u-phase?10:14);                     /* TONGARA-EXTRAS: 68000 time: dbf */
        target-=2;put(m,target,(uint16_t)(v>>16));}}
    cpu_time(8,12,4,20,4,16,32,4);                                                  /* TONGARA-EXTRAS: 68000 time: loc_5492E: lea to moveq */
    const uint8_t*cloud;TRY(s3k_rom_slice(&m->rom,0x23ef34u,26,&cloud));v=sar(x,6);step=v;uint32_t motion=s3k_be32(RAM(m,table+0x1e2));s3k_put32(RAM(m,table+0x1e2),motion+0xe00);for(unsigned i=0;i<13;i++){
        cpu_time(8,8,4,14,4,8,i<12u?10:14);                                         /* TONGARA-EXTRAS: 68000 time: loc_5494C: move.w, add.l, swap, move.w, swap, add.l, dbf */
        v+=motion;put(m,table+12u+(uint32_t)s3k_signed16(s3k_be16(cloud+2u*i)),(uint16_t)(v>>16));v+=step;}
    cpu_time(8,8,4);                                                                /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    for(unsigned i=0;i<4;i++){
        cpu_time(20,i<3u?10:14);                                                    /* TONGARA-EXTRAS: 68000 time: loc_54968: move.l, dbf */
        s3k_put32(RAM(m,table+4u*i),s3k_be32(RAM(m,table+16u+4u*i)));}
    cpu_time(4,16,4,10,8);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, asr.l, move.l, asr.l, lea */
    v=sar(x,4);step=sar(v,1);for(unsigned i=0;i<3;i++){
        if(i<2u) cpu_time(4,8,4,8);                                                 /* TONGARA-EXTRAS: 68000 time: swap, move.w, swap, add.l */
        if(i==2u) cpu_time(4,8);                                                    /* TONGARA-EXTRAS: 68000 time: swap, move.w */
        put(m,table+0x26u+2u*i,(uint16_t)(v>>16));v+=step;}
    uint16_t waves=(uint16_t)(95u-phase);
    cpu_time(4,4,8,8,waves<96?10:8);                                                /* TONGARA-EXTRAS: 68000 time: moveq, sub.w, addi.w, cmpi.w, blo.s */
    if(waves>=96) cpu_time(8);                                                      /* TONGARA-EXTRAS: 68000 time: move.w */
    if(waves>=96)waves=95;
    cpu_time(8,8,12,8,8,8,8,(waves&1u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_549A0: lea to lsr.w, bcc.s */
    uint32_t source=0x4f778u+((w(m,S3K_RAM_LEVEL_FRAME_COUNTER)>>1)&0x7eu);target=table+0xec;for(unsigned i=0;i<=(unsigned)waves;i++){
        cpu_time(10,14);                                                            /* TONGARA-EXTRAS: 68000 time: loc_549B8 or loc_549BC: move.w, add.w */
        if(!(((unsigned)waves-i)&1u)) cpu_time(i<(unsigned)waves?10:14);            /* TONGARA-EXTRAS: 68000 time: dbf */
        const uint8_t*p;source-=2;target-=2;TRY(s3k_rom_slice(&m->rom,source,2,&p));put(m,target,(uint16_t)(w(m,target)+s3k_be16(p)));}
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
