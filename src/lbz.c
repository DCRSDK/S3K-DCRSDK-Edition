/* Original Launch Base entry dependencies for the IceCap handover. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(RAM(m,a));}
static void put(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
static uint32_t asr(uint32_t v,unsigned n){return (v>>n)|((v&0x80000000u)?(~0u<<(32u-n)):0u);}
S3kResult s3k_lbz2_adjust_layout(S3kMemory *m,uint32_t layout){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(12,12,20,16,18);                                                       /* TONGARA-EXTRAS: 68000 time: Adjust_LBZ2Layout: movea.w, movea.w, move.b, move.b, jsr LBZ1_RotateChunks */
    uint16_t from=w(m,layout+0x48u),to=w(m,layout+0x4cu);*RAM(m,(uint32_t)s3k_signed16(to)+5u)=*RAM(m,(uint32_t)s3k_signed16(from)+5u);*RAM(m,(uint32_t)s3k_signed16(from)+5u)=0xdb;TRY(s3k_lbz1_rotate_chunks(m));
    cpu_time(12,12,12,8,8,8,8,12,16,12,16,16);                                      /* TONGARA-EXTRAS: 68000 time: movea.w to rts */
    uint8_t value=*RAM(m,(uint32_t)s3k_signed16(w(m,layout+0x4cu))+4u);uint32_t target=(uint32_t)s3k_signed16(w(m,layout+0x50u))+4u;for(unsigned i=0;i<3;i++)*RAM(m,target+i)=value;*RAM(m,(uint32_t)s3k_signed16(w(m,layout+0x1cu))+0x8au)=0x58;*RAM(m,(uint32_t)s3k_signed16(w(m,layout+0x20u))+0x8au)=0x55;return S3K_OK;
}
S3kResult s3k_lbz1_animate_tiles(S3kMemory *m,uint32_t scripts){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *cache=RAM(m,S3K_RAM_ANIM_COUNTERS);int queued;uint8_t previous=cache[0];cache[0]--;
    cpu_time(8,12,previous?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: lea, subq.b, bcc.s */
    if(!previous){
        cpu_time(12,4,12,16,20,20,12,8,8,8,20);                                     /* TONGARA-EXTRAS: 68000 time: move.b to jsr Add_To_DMA_Queue */
        cache[0]=3;unsigned frame=cache[1];cache[1]=(uint8_t)((cache[1]+1u)&15u);uint16_t offset=(uint16_t)((frame<<9)|(frame>>7));TRY(s3k_dma_queue_add(m,0x2bc340u+offset,0x2c00,0x100,&queued));}
    unsigned shift=(w(m,0xffffeee2u)-w(m,S3K_RAM_CAMERA_BG_X_COPY))&31u;
    cpu_time(8,4,12,12,8,12,cache[3]==shift?10:8);                                  /* TONGARA-EXTRAS: 68000 time: addq.w, moveq, move.w, sub.w, andi.w, cmp.b, beq.s */
    if(cache[3]!=shift){
        cpu_time(12,4,4,8,4,20,4,10,4,4,8,4,10,4,10,4,8,12,12,8,8,4,8,4,4,20);      /* TONGARA-EXTRAS: 68000 time: move.b to jsr Add_To_DMA_Queue */
        cache[3]=(uint8_t)shift;unsigned small=shift&7u,base=small*640u,phase=shift&24u;const uint8_t *lengths;TRY(s3k_rom_slice(&m->rom,0x27ee0u+(phase>>1),4,&lengths));uint16_t first=s3k_be16(lengths),second=s3k_be16(lengths+2),destination=0x6a00;TRY(s3k_dma_queue_add(m,0x2ba240u+base+phase*20u,destination,first,&queued));destination=(uint16_t)(destination+2u*first);
        cpu_time(4,8,4,8,second?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.l, add.l, move.w, move.w, beq.s */
        if(second) cpu_time(4,4,20);                                                /* TONGARA-EXTRAS: 68000 time: add.w, add.w, jsr Add_To_DMA_Queue */
        if(second){TRY(s3k_dma_queue_add(m,0x2ba240u+base,destination,second,&queued));destination=(uint16_t)(destination+2u*second);}
        cpu_time(4,16,12,8,4,8,20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, lsl.w, lea, add.l, move.w, move.w, jsr Add_To_DMA_Queue */
        TRY(s3k_dma_queue_add(m,0x2bb640u+small*32u,destination,16,&queued));}
    cpu_time(8,8,s3k_be16(cache+4)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: addq.w, tst.w, bne.s */
    if(!s3k_be16(cache+4)) cpu_time(16,cache[7]==1u?10:8);                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if(!s3k_be16(cache+4) && cache[7]!=1u) cpu_time(12);                            /* TONGARA-EXTRAS: 68000 time: move.w */
    if(s3k_be16(cache+4) || cache[7]!=1u) cpu_time(18);                             /* TONGARA-EXTRAS: 68000 time: bsr.w loc_286E8 */
    if(s3k_be16(cache+4) || cache[7]!=1u){if(!s3k_be16(cache+4))s3k_put16(cache+6,0);TRY(s3k_animate_tiles_scripts(m,scripts,S3K_RAM_ANIM_COUNTERS+6u));}
    cpu_time(8,12,10);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, bra.w loc_286E8 */
    return s3k_animate_tiles_scripts(m,0x289b0,S3K_RAM_ANIM_COUNTERS+12u);
}
S3kResult s3k_lbz1_deform(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(12,12,4,14,4,12);                                                      /* TONGARA-EXTRAS: 68000 time: move.w to move.w Camera_Y_pos_BG_copy */
    cpu_time(12,4,4,16,4,10,4,12,4,4,12,12,12,4,8,8,8,12,4);                        /* TONGARA-EXTRAS: 68000 time: move.w Camera_X_pos_copy to moveq */
    uint16_t shake=w(m,S3K_SETUP_SCREEN_SHAKE_OFFSET),y=(uint16_t)(w(m,S3K_RAM_CAMERA_Y_COPY)-shake);
    y=(uint16_t)asr((uint32_t)(int32_t)s3k_signed16(y),4);put(m,S3K_RAM_CAMERA_BG_Y_COPY,(uint16_t)(y+shake));
    uint32_t base=asr((uint32_t)w(m,S3K_RAM_CAMERA_COPY)<<16,4),half=asr(base,1),bands=base+half+half,step=asr(half,2),table=S3K_RAM_HSCROLL_TABLE;
    put(m,0xffffeee2u,(uint16_t)((half>>16)+10u));
    put(m,S3K_RAM_CAMERA_BG_X_COPY,(uint16_t)((base>>16)+10u));put(m,table,(uint16_t)((base>>16)+10u));put(m,table+8u,(uint16_t)((base>>16)+10u));
    for(unsigned i=0;i<4;i++){
        cpu_time(4,8,4,8,i<3u?10:14);                                               /* TONGARA-EXTRAS: 68000 time: swap, move.w, swap, add.l, dbf */
        put(m,table+10u+2u*i,(uint16_t)(bands>>16));bands+=step;}
    cpu_time(4,16,16,16,16,8,12,12,12,16);                                          /* TONGARA-EXTRAS: 68000 time: moveq, four add.w, lea, addq.w, subq.w, addq.w, rts */
    put(m,table+10u,(uint16_t)(w(m,table+10u)+4u));put(m,table+12u,(uint16_t)(w(m,table+12u)-2u));put(m,table+14u,(uint16_t)(w(m,table+14u)+7u));return S3K_OK;
}
S3kResult s3k_lbz1_rotate_chunks(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
    for(unsigned iteration=0;iteration<24;iteration++){
        cpu_time(12,8,8,4);                                                         /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, moveq */
        uint16_t last=w(m,0xffff6dfeu);for(unsigned i=0;i<63;i++){
            cpu_time(14,i<62u?10:14);                                               /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
            put(m,0xffff6dfeu-2u*i,w(m,0xffff6dfcu-2u*i));}
        cpu_time(8,iteration<23u?10:14);                                            /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
        put(m,0xffff6d80u,last);}
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_lbz1_mod_ending_layout(S3kMemory *m,uint32_t layout){
    if(!m)return S3K_BAD_ARGUMENT;
    uint32_t first=(uint32_t)s3k_signed16(w(m,layout)),destination=first+0x74u;
    cpu_time(8,8,12,4,4);                                                           /* TONGARA-EXTRAS: 68000 time: movea.w, lea, move.w, subq.w, moveq */
    uint16_t stride=(uint16_t)(w(m,layout-8u)-4u);
    for(unsigned row=0;row<12;row++){
        cpu_time(20,8,row<11u?10:14);                                               /* TONGARA-EXTRAS: 68000 time: clr.l, adda.w, dbf */
        s3k_put32(RAM(m,destination),0);destination+=4u+(uint32_t)s3k_signed16(stride);}
    cpu_time(8,8,12,8,12,4,4);                                                      /* TONGARA-EXTRAS: 68000 time: movea.w, lea, movea.w, lea, move.w, subq.w, moveq */
    uint32_t source=first+0x98u;destination=(uint32_t)s3k_signed16(w(m,layout+0x24u))+0x74u;
    stride=(uint16_t)(w(m,layout-8u)-4u);
    for(unsigned row=0;row<3;row++){
        cpu_time(20,8,8,row<2u?10:14);                                              /* TONGARA-EXTRAS: 68000 time: move.l, adda.w, adda.w, dbf */
        uint32_t value=s3k_be32(RAM(m,source));s3k_put32(RAM(m,destination),value);source+=4u+(uint32_t)s3k_signed16(stride);destination+=4u+(uint32_t)s3k_signed16(stride);}
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: st, rts */
    RAM(m,0xffffeed4u)[0]=255;return S3K_OK;
}
S3kResult s3k_lbz1_do_layout_mod(S3kMemory *m,uint32_t layout,uint32_t source,unsigned mode){
    if(!m || mode<1 || mode>4)return S3K_BAD_ARGUMENT;
    unsigned width=mode==1?8u:mode==2?10u:mode==3?4u:6u,rows=mode==1?9u:mode==2?14u:mode==3?12u:6u;
    uint32_t destination=(uint32_t)s3k_signed16(w(m,layout+(mode==1?8u:0u)))+(mode==1?0x26u:mode==2?0x42u:mode==3?0x74u:0x7au);
    if(mode==1) cpu_time(12,8,12,4,4);                                              /* TONGARA-EXTRAS: 68000 time: LBZ1_DoMod1: movea.w, lea, move.w, subq.w, moveq */
    if(mode==2) cpu_time(8,8,12,8,4);                                               /* TONGARA-EXTRAS: 68000 time: LBZ1_DoMod2: movea.w, lea, move.w, subi.w, moveq */
    if(mode>2) cpu_time(8,8,12,4,4);                                                /* TONGARA-EXTRAS: 68000 time: LBZ1_DoMod3 and 4: movea.w, lea, move.w, subq.w, moveq */
    uint16_t stride=(uint16_t)(w(m,layout-8u)-width);
    for(unsigned row=0;row<rows;row++){
        unsigned dbf=row+1u<rows?10:14;(void)dbf;                                   /* TONGARA-EXTRAS: 68000 time */
        if(mode==1) cpu_time(20,20,8,8,dbf);                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.l, adda.w, adda.w, dbf */
        if(mode==2) cpu_time(20,20,12,8,8,dbf);                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, adda.w, adda.w, dbf */
        if(mode==3) cpu_time(20,8,8,dbf);                                           /* TONGARA-EXTRAS: 68000 time: move.l, adda.w, adda.w, dbf */
        if(mode==4) cpu_time(20,12,8,8,dbf);                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.w, adda.w, adda.w, dbf */
        for(unsigned offset=0;offset<width;){unsigned size=width-offset>=4u?4u:2u;if(size==4u){uint32_t value=s3k_be32(RAM(m,source));s3k_put32(RAM(m,destination),value);}else put(m,destination,w(m,source));source+=size;destination+=size;offset+=size;}
        source+=(uint32_t)s3k_signed16(stride);destination+=(uint32_t)s3k_signed16(stride);
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_lbz1_check_layout_mod(S3kMemory *m,uint32_t layout,uint16_t x,uint16_t y,uint16_t *remaining){
    if(!m || !remaining)return S3K_BAD_ARGUMENT;
    const uint8_t *operand,*ranges;S3kResult result=s3k_rom_slice(&m->rom,0x23e45au,2,&operand);if(result!=S3K_OK)return result;
    uint32_t table=0x23e45au+(uint32_t)s3k_signed16(s3k_be16(operand));result=s3k_rom_slice(&m->rom,table,32,&ranges);if(result!=S3K_OK)return result;
    *remaining=0xffff;
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    for(unsigned i=0;i<4;i++){
        const uint8_t *r=ranges+8u*i;
        int xl=x<s3k_be16(r),xh=!xl && x>s3k_be16(r+2),yl=!xl && !xh && y<s3k_be16(r+4);   /* TONGARA-EXTRAS: 68000 time */
        int yh=!xl && !xh && !yl && y>s3k_be16(r+6),inside=!xl && !xh && !yl && !yh;   /* TONGARA-EXTRAS: 68000 time */
        int corner=inside && !i && x>=0x1580 && y>=0x400;                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,8,xl?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: lea, cmp.w, bcs.s */
        if(!xl) cpu_time(8,xh?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
        if(!xl && !xh) cpu_time(8,yl?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmp.w, bcs.s */
        if(!xl && !xh && !yl) cpu_time(8,yh?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
        if(inside) cpu_time(4,i?10:8);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if(inside && !i) cpu_time(8,x<0x1580?10:8);                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bcs.s */
        if(inside && !i && x>=0x1580) cpu_time(8,y<0x400?10:8);                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bcs.s */
        if(!inside || corner) cpu_time(8,4,i<3u?10:14);                             /* TONGARA-EXTRAS: 68000 time: addq.w, addq.w, dbf */
        if(x<s3k_be16(r) || x>s3k_be16(r+2) || y<s3k_be16(r+4) || y>s3k_be16(r+6))continue;
        if(!i && x>=0x1580 && y>=0x400)continue;
        cpu_time(4,12,8,14,10);                                                     /* TONGARA-EXTRAS: 68000 time: addq.w, move.w, lsr.w, jmp, bra.s */
        if(i==0) cpu_time(8,8,10);                                                  /* TONGARA-EXTRAS: 68000 time: LBZ1_LayoutMod1: movea.w, lea, bra.w */
        if(i==1) cpu_time(12,8,10);                                                 /* TONGARA-EXTRAS: 68000 time: LBZ1_LayoutMod2: movea.w, lea, bra.s */
        if(i==2) cpu_time(12,w(m,0xffffeed4u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: LBZ1_LayoutMod3: tst.w, beq.s */
        if(i==2 && w(m,0xffffeed4u)) cpu_time(16,4,16);                             /* TONGARA-EXTRAS: 68000 time: clr.w, moveq, rts */
        if(i==2 && !w(m,0xffffeed4u)) cpu_time(8,8,10);                             /* TONGARA-EXTRAS: 68000 time: movea.w, lea, bra.s */
        if(i==3) cpu_time(12,8);                                                    /* TONGARA-EXTRAS: 68000 time: LBZ1_LayoutMod4: movea.w, lea */
        put(m,0xffffeed2u,(uint16_t)(4u*(i+1u)));*remaining=(uint16_t)(3u-i);
        if(i==2 && w(m,0xffffeed4u)){put(m,0xffffeed2u,0);*remaining=0xffff;return S3K_OK;}
        uint32_t source=(uint32_t)s3k_signed16(w(m,layout+(i==1?0x24u:i==3?0x30u:0u)))+(i<2?0x80u:0x94u);
        return s3k_lbz1_do_layout_mod(m,layout,source,i+1u);
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_lbz1_event_vscroll(S3kMemory *m,uint32_t layout,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    uint32_t table=S3K_RAM_HSCROLL_TABLE;uint16_t state=w(m,0xffffeec4u);
    cpu_time(12,state?12:10);                                                       /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
    if(state){
        cpu_time(state&0x8000u?8:10);                                               /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if(state&0x8000u){
            cpu_time(16,16,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr AllocateObject */
            put(m,0xffffeec4u,1);put(m,0xffffeea6u,4);uint32_t object;uint16_t counter;int found;TRY(s3k_allocate_object(m,&object,&counter,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
            if(found)s3k_put32(RAM(m,object),0x54164);}
        cpu_time(8,12,16,32,12,16,18,4,4);                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, move.l, addi.l, move.w, addq.w, asr.w, moveq, moveq */
        uint32_t progress=s3k_be32(RAM(m,table+0x178u));s3k_put32(RAM(m,table+0x178u),progress+0x100u);
        uint16_t counter=w(m,table+0x17cu);put(m,table+0x17cu,(uint16_t)(counter+1u));counter=(uint16_t)asr((uint32_t)(int32_t)s3k_signed16(counter),6);unsigned remaining=10;
        for(unsigned i=0;i<10;i++){
            counter=(uint16_t)((counter+2u)&14u);const uint8_t *speed;TRY(s3k_rom_slice(&m->rom,0x23e5e0u+counter,2,&speed));uint32_t delta=(uint32_t)(int32_t)s3k_signed16(s3k_be16(speed))<<4;
            uint32_t position=s3k_be32(RAM(m,table+0x14cu+4u*i))-delta-progress;
            int low=s3k_signed16((uint16_t)(position>>16))<=-0x300;                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,8,14,4,16,12,8,8,4,8,low?8:10);                              /* TONGARA-EXTRAS: 68000 time: addq.w to bgt.s */
            if(low) cpu_time(8,4);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, subq.w */
            cpu_time(4,12,i<9u?10:14);                                              /* TONGARA-EXTRAS: 68000 time: swap, move.l, dbf */
            if(s3k_signed16((uint16_t)(position>>16))<=-0x300){position=(position&0xffffu)|0xfd000000u;remaining--;}
            s3k_put32(RAM(m,table+0x14cu+4u*i),position);
        }
        int tick=((uint16_t)(w(m,S3K_RAM_LEVEL_FRAME_COUNTER)-1u)&15u)==0;          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,4,8,tick?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, andi.w, bne.s */
        if(tick) cpu_time(4,remaining?8:10);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if(tick && remaining) cpu_time(4,20);                                       /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if(((uint16_t)(w(m,S3K_RAM_LEVEL_FRAME_COUNTER)-1u)&15u)==0 && remaining)TRY(s3k_play_sfx(m,0xcc,bus,user));
        cpu_time(4,remaining?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if(!remaining) cpu_time(16,16,16,18);                                       /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, move.w, jsr LBZ1_ModEndingLayout */
        if(!remaining){put(m,S3K_RAM_SCREEN_SHAKE_FLAG,0);put(m,0xffffeec4u,0);put(m,0xffffeea6u,12);TRY(s3k_lbz1_mod_ending_layout(m,layout));
            cpu_time(8,4);                                                          /* TONGARA-EXTRAS: 68000 time: lea, moveq */
            for(unsigned i=0;i<14;i++){
                cpu_time(20,i<13u?10:14);                                           /* TONGARA-EXTRAS: 68000 time: clr.l, dbf */
                s3k_put32(RAM(m,table+0x148u+4u*i),0);}
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
            TRY(s3k_play_sfx(m,0x5f,bus,user));}
    }
    cpu_time(8,8,8,12,4);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, move.w, moveq */
    uint16_t camera_y=w(m,S3K_RAM_CAMERA_Y_COPY);
    for(unsigned i=0;i<12;i++){
        cpu_time(8,4,8,8,8,8,i<11u?10:14);                                          /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, move.w, addq.w, addq.w, dbf */
        uint16_t value=(uint16_t)(w(m,table+0x148u+4u*i)+camera_y);put(m,table+0x100u+4u*i,value);put(m,table+0x130u+2u*i,value);}
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static S3kResult alarm_spawn(S3kMemory *m,uint32_t object){
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_2949C: jsr AllocateObjectAfterCurrent */
    uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,object,&child,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(!found) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: locret_294D4: rts */
    if(!found)return S3K_OK;
    cpu_time(20,8,20,20,12,4,4,8,18,16,4,16,16);                                    /* TONGARA-EXTRAS: 68000 time: move.l Obj_Flybot767 to add.w, rts */
    const uint8_t *offset;TRY(s3k_rom_slice(&m->rom,0x29508u+4u*(RAM(m,object)[44]&3u),4,&offset));uint8_t *o=RAM(m,child);s3k_put32(o,0x8c966);
    s3k_put16(o+16,(uint16_t)(w(m,S3K_RAM_PLAYER_1+16u)+s3k_be16(offset)));s3k_put16(o+20,(uint16_t)(w(m,S3K_RAM_PLAYER_1+20u)+s3k_be16(offset+2)));return S3K_OK;
}
static S3kResult alarm(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user){
    uint8_t *o=RAM(m,object);if(code==0x2949c)return alarm_spawn(m,object);
    if(code==0x29446) cpu_time(16,16,16,16,16,20);                                  /* TONGARA-EXTRAS: 68000 time: Obj_LBZAlarm: move.b to move.l */
    if(code==0x29446){o[4]=4;o[7]=16;o[6]=16;s3k_put16(o+8,0x280);o[40]=0xd7;s3k_put32(o,0x2946a);}
    uint16_t timer=s3k_be16(o+48);
    cpu_time(12,timer?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_2946A: tst.w, beq.s */
    if(timer){
        cpu_time(16,timer!=1u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
        timer--;s3k_put16(o+48,timer);if(timer){
            cpu_time(16,(o[44]&1u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_294D6: btst, beq.s */
            if(o[44]&1u) cpu_time(16,timer==0x41?8:10);                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
            if((o[44]&1u) && timer==0x41) cpu_time(18);                             /* TONGARA-EXTRAS: 68000 time: bsr.s sub_2949C */
            if((o[44]&1u) && timer==0x41)TRY(alarm_spawn(m,object));
            cpu_time(12,8,(timer&31u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, andi.b, bne.s */
            if(!(timer&31u)) cpu_time(4,20);                                        /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
            if(!(timer&31u))TRY(s3k_play_sfx(m,0x86,bus,user));
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_294FA: rts */
            return S3K_OK;}
        cpu_time(16,10);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
        put(m,S3K_RAM_ANIM_COUNTERS+4u,0);}
    else{
        cpu_time(12,o[41]?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_2947E: tst.b, beq.s */
        if(o[41]){
            cpu_time(16,16,16,16,(o[44]&1u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: clr.b, move.w, move.w, btst, bne.s */
            if(o[44]&1u) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: locret_294D4: rts */
            o[41]=0;s3k_put16(o+48,0x81);put(m,S3K_RAM_ANIM_COUNTERS+4u,1);return (o[44]&1u)?S3K_OK:alarm_spawn(m,object);}}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_294FC: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,object);
}
S3kResult s3k_lbz_objects_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x54164 || code==0x29446 || code==0x2946a || code==0x2949c;if(!*handled)return S3K_OK;
    if(code!=0x54164)return alarm(m,code,object,bus,user);
    cpu_time(16,w(m,S3K_RAM_CAMERA_X)<0x3d80u?10:8);                                /* TONGARA-EXTRAS: 68000 time: Obj_LBZ1InvisibleBarrier: cmpi.w, blo.s */
    if(w(m,S3K_RAM_CAMERA_X)>=0x3d80) cpu_time(12);                                 /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if(w(m,S3K_RAM_CAMERA_X)>=0x3d80)return s3k_delete_sprite(m,object);
    cpu_time(8,12,16,16,20,4,8,8,12);                                               /* TONGARA-EXTRAS: 68000 time: move.w to jmp SolidObjectFull2 */
    uint8_t *o=RAM(m,object);s3k_put16(o+16,0x3bc0);s3k_put16(o+20,0x100);o[7]=0x40;o[42]|=128;S3kSolidResult result;
    return s3k_solid_object_full(m,object,0x4b,0x100,0x100,0x3bc0,1,bus,user,&result);
}
S3kResult s3k_lbz1_screen_init(S3kVdp *v,const S3kTileDraw *draw,S3kZ80Bus bus,void *user){
    if(!v || !v->memory || !draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint32_t layout=draw->layout;uint16_t row=(uint16_t)(w(m,layout+4u)-0x76u);
    cpu_time(12,8,12,12,12,12,12,12,20,16,18);                                      /* TONGARA-EXTRAS: 68000 time: move.w to move.b, jsr LBZ1_RotateChunks */
    for(unsigned i=0;i<4;i++)put(m,layout+0x70u+4u*i,row);
    uint32_t source=(uint32_t)s3k_signed16(w(m,layout+0x48u)),destination=(uint32_t)s3k_signed16(w(m,layout+0x4cu));RAM(m,destination+0x79u)[0]=RAM(m,source+0x79u)[0];RAM(m,source+0x79u)[0]=0xdb;
    TRY(s3k_lbz1_rotate_chunks(m));
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    for(unsigned i=0;i<14;i++){
        cpu_time(20,i<13u?10:14);                                                   /* TONGARA-EXTRAS: 68000 time: clr.l, dbf */
        s3k_put32(RAM(m,S3K_RAM_HSCROLL_TABLE+0x148u+4u*i),0);}
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr LBZ1_EventVScroll */
    TRY(s3k_lbz1_event_vscroll(m,layout,bus,user));
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    for(unsigned i=0;i<12;i++){
        cpu_time(8,12,8,i<11u?10:14);                                               /* TONGARA-EXTRAS: 68000 time: move.w, and.w, move.w, dbf */
        put(m,S3K_RAM_HSCROLL_TABLE+0x102u+4u*i,(uint16_t)(w(m,S3K_RAM_HSCROLL_TABLE+0x100u+4u*i)&w(m,S3K_RAM_CAMERA_Y_MASK)));}
    int knuckles=w(m,S3K_RAM_PLAYER_MODE)==3,ending=w(m,S3K_RAM_CAMERA_X)>=0x3b60;(void)ending;   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,knuckles?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
    if(!knuckles) cpu_time(16,ending?8:10);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if(w(m,S3K_RAM_PLAYER_MODE)==3 || w(m,S3K_RAM_CAMERA_X)>=0x3b60){
        if(w(m,S3K_RAM_PLAYER_MODE)!=3){
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
            uint32_t object;uint16_t counter;int found;TRY(s3k_allocate_object(m,&object,&counter,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
            if(found)s3k_put32(RAM(m,object),0x54164);}
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr LBZ1_ModEndingLayout */
        TRY(s3k_lbz1_mod_ending_layout(m,layout));
    }
    cpu_time(12,12,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, jsr LBZ1_CheckLayoutMod */
    uint16_t remaining;TRY(s3k_lbz1_check_layout_mod(m,layout,w(m,S3K_RAM_PLAYER_1+16u),w(m,S3K_RAM_PLAYER_1+20u),&remaining));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionActual */
    uint16_t x,y;TRY(s3k_reset_tile_position_actual(m,&x,&y));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);
}
S3kResult s3k_lbz1_background_init(S3kVdp *v,const S3kTileDraw *draw){
    if(!v || !v->memory || !draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    cpu_time(16,w(m,S3K_RAM_PLAYER_MODE)==3?8:10);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if(w(m,S3K_RAM_PLAYER_MODE)==3) cpu_time(8,8,12,12,12,12,8,12,12,12);           /* TONGARA-EXTRAS: 68000 time: movea.w to move.b */
    if(w(m,S3K_RAM_PLAYER_MODE)==3){
        for(unsigned row=0;row<2;row++){uint32_t address=(uint32_t)s3k_signed16(w(m,draw->layout+4u*row))+2u;RAM(m,address)[0]=(uint8_t)(row?0xec:0xe4);RAM(m,address+1u)[0]=(uint8_t)(row?0xee:0xe6);RAM(m,address+2u)[0]=(uint8_t)(row?0xe8:0xe0);}
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr LBZ1_Deform */
    TRY(s3k_lbz1_deform(m));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    uint16_t x,y;TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(12,24,8,8,18);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, clr.l, lea, lea, jsr Refresh_PlaneTileDeform */
    put(m,S3K_RAM_HSCROLL_TABLE+2u,(uint16_t)(x&0xfff0u));s3k_put32(RAM(m,S3K_RAM_HSCROLL_TABLE+4u),0);
    S3kPlaneDeformation plane={0x5433au,S3K_RAM_HSCROLL_TABLE,y};TRY(s3k_refresh_plane_tile_deform(v,draw,&plane));
    cpu_time(8,8,10);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp ApplyDeformation */
    S3kDeformation deformation={0x5433eu,S3K_RAM_HSCROLL_TABLE+8u,0,0,0,0};return s3k_apply_deformation(m,&deformation);
}
static S3kResult refresh_screen(S3kVdp *v,const S3kTileDraw *draw){
    uint16_t x=w(v->memory,S3K_RAM_CAMERA_COPY),y=w(v->memory,S3K_RAM_CAMERA_Y_COPY);
    cpu_time(4,12,12,16);                                                           /* TONGARA-EXTRAS: 68000 time: Refresh_PlaneScreenDirect: moveq, move.w, move.w, move #$2700,sr */
    cpu_mask(1);                                                                    /* TONGARA-EXTRAS: interrupts masked */
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
    for(unsigned row=0;row<15;row++){
        cpu_movem_l(5,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Setup_TileRowDraw */
        S3kTileDraw current=*draw;TRY(s3k_setup_tile_row_draw(v->memory,&current,x,y,21));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr VInt_DrawLevel */
        TRY(s3k_vint_draw_level(v));y=(uint16_t)(y+16u);
        cpu_movem_l(5,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(8,row<14u?10:14);                                                  /* TONGARA-EXTRAS: 68000 time: addi.w, dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move #$2300,sr */
    cpu_mask(0);                                                                    /* TONGARA-EXTRAS: interrupts unmasked */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_lbz1_screen_event(S3kVdp *v,S3kTileDraw *draw,S3kZ80Bus bus,void *user){
    if(!v || !v->memory || !draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint32_t layout=draw->layout;uint16_t x=w(m,S3K_RAM_PLAYER_1+16u),y=w(m,S3K_RAM_PLAYER_1+20u);
    cpu_time(12,16,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, add.w, jsr LBZ1_KnuxLevelSizeAdjust */
    put(m,S3K_RAM_CAMERA_Y_COPY,(uint16_t)(w(m,S3K_RAM_CAMERA_Y_COPY)+w(m,S3K_SETUP_SCREEN_SHAKE_OFFSET)));
    int knuckles=w(m,S3K_RAM_PLAYER_MODE)==3,xl=x<0x37c0,xh=!xl && x>0x3800,yl=!xl && !xh && y<0x600;   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,knuckles?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: LBZ1_KnuxLevelSizeAdjust: cmpi.w, bne.s */
    if(knuckles) cpu_time(12,8,xl?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blo.s */
    if(knuckles && !xl) cpu_time(8,xh?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhi.s */
    if(knuckles && !xl && !xh) cpu_time(12,8,yl?10:8);                              /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blo.s */
    if(knuckles && !xl && !xh && !yl) cpu_time(8,y>0x680?10:8);                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhi.s */
    if(knuckles && !xl && !xh && !yl && y<=0x680) cpu_time(4,8,y>=0x640?10:8);      /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, bhs.s */
    if(knuckles && !xl && !xh && !yl && y<0x640) cpu_time(8);                       /* TONGARA-EXTRAS: 68000 time: move.w */
    if(knuckles && !xl && !xh && !yl && y<=0x680) cpu_time(12);                     /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16,16,w(m,0xffffeec4u)==0x55?8:10);                                    /* TONGARA-EXTRAS: 68000 time: rts, cmpi.w, bne.s */
    if(w(m,S3K_RAM_PLAYER_MODE)==3 && x>=0x37c0 && x<=0x3800 && y>=0x600 && y<=0x680)put(m,S3K_RAM_CAMERA_MIN_Y,y<0x640?0x40c:0);
    if(w(m,0xffffeec4u)==0x55){
        cpu_time(16,16,knuckles?10:8);                                              /* TONGARA-EXTRAS: 68000 time: clr.w, cmpi.w, beq.s */
        if(!knuckles) cpu_time(12,16,10);                                           /* TONGARA-EXTRAS: 68000 time: movea.w, move.b, jmp Refresh_PlaneScreenDirect */
        if(knuckles) cpu_time(12,12,12,8,8,8,8,10);                                 /* TONGARA-EXTRAS: 68000 time: movea.w to move.b, jmp Refresh_PlaneScreenDirect */
        put(m,0xffffeec4u,0);
        if(w(m,S3K_RAM_PLAYER_MODE)!=3){uint32_t row=(uint32_t)s3k_signed16(w(m,layout+8u));RAM(m,row+0x7du)[0]=0xda;}
        else{uint32_t source=(uint32_t)s3k_signed16(w(m,layout+0x4cu)),target=(uint32_t)s3k_signed16(w(m,layout+0x50u));uint8_t value=RAM(m,source+0x78u)[0];for(unsigned i=0;i<3;i++)RAM(m,target+0x78u+i)[0]=value;}
        return refresh_screen(v,draw);
    }
    uint16_t mode=w(m,0xffffeed2u);
    cpu_time(12,12,12,mode?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, bne.s */
    if(!mode){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr LBZ1_CheckLayoutMod */
        uint16_t remaining;TRY(s3k_lbz1_check_layout_mod(m,layout,x,y,&remaining));
        cpu_time(4,(remaining&0x8000u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(!(remaining&0x8000u)) cpu_time(10);                                      /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneScreenDirect */
        if(!(remaining&0x8000u))return refresh_screen(v,draw);}
    else{
        if(mode>16 || (mode&3u))return S3K_UNMAPPED;
        const uint8_t *range;TRY(s3k_rom_slice(&m->rom,0x23e5d0u-4u+mode,4,&range));
        int xl=x<s3k_be16(range),xh=!xl && x>s3k_be16(range+2);                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,8,8,xl?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: lea, adda.w, cmp.w, blo.s */
        if(!xl) cpu_time(8,xh?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
        if(!xl && !xh) cpu_time(10);                                                /* TONGARA-EXTRAS: 68000 time: bra.s */
        if(x<s3k_be16(range) || x>s3k_be16(range+2)){
            cpu_time(16,8,22,10);                                                   /* TONGARA-EXTRAS: 68000 time: clr.w, lsr.w, jsr, bra.s */
            if(mode==4 || mode==12) cpu_time(8,8,12);                               /* TONGARA-EXTRAS: 68000 time: LBZ1_LayoutExitMod1 or 3: movea.w, lea, jmp */
            if(mode==8 || mode==16) cpu_time(12,8,12);                              /* TONGARA-EXTRAS: 68000 time: LBZ1_LayoutExitMod2 or 4: movea.w, lea, jmp */
            put(m,0xffffeed2u,0);unsigned index=mode/4u;uint32_t source=(uint32_t)s3k_signed16(w(m,layout+(index==2?0x24u:index==4?0x30u:0u)))+(index==1?0x88u:index==2?0x8au:index==3?0x98u:0x9au);
            TRY(s3k_lbz1_do_layout_mod(m,layout,source,index));
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneScreenDirect */
            return refresh_screen(v,draw);
        }
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr LBZ1_EventVScroll */
    TRY(s3k_lbz1_event_vscroll(m,layout,bus,user));
    cpu_time(12,8,4,4,10);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jmp DrawTilesVDeform */
    return s3k_draw_tiles_vdeform(m,draw,0x23e598u,S3K_RAM_HSCROLL_TABLE+0x100u,15,12,0);
}
S3kResult s3k_lbz1_background_normal(S3kMemory *m,S3kTileDraw *draw){
    if(!m || !draw)return S3K_BAD_ARGUMENT;
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: LBZ1_BackgroundEvent: move.w, jmp, bra.w */
    cpu_time(12,w(m,0xffffeec6u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: LBZ1BGE_Normal: tst.w, beq.s */
    if(w(m,0xffffeec6u)){
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: clr.w */
        cpu_movem_l(4,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(12,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
        put(m,0xffffeec6u,0);TRY(s3k_queue_kos(m,0x3eaf04u,0xffff0000u));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
        TRY(s3k_queue_kos(m,0x3e5f70u,S3K_RAM_BLOCK_TABLE+0x6b8u));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,0x3e77d0u,0x33a0));
        cpu_movem_l(4,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: addq.w */
        put(m,0xffffeec2u,(uint16_t)(w(m,0xffffeec2u)+4u));
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr LBZ1_Deform */
    TRY(s3k_lbz1_deform(m));
    cpu_time(8,8,4,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jsr Draw_BG */
    TRY(s3k_draw_bg(m,draw,0x5433au,S3K_RAM_HSCROLL_TABLE,32,2));
    cpu_time(8,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr ApplyDeformation */
    S3kDeformation deformation={0x5433eu,S3K_RAM_HSCROLL_TABLE+8u,0,0,0,0};TRY(s3k_apply_deformation(m,&deformation));
    cpu_time(12,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Apply_FGVScroll */
    TRY(s3k_apply_fg_vscroll(m,0x23e598u,S3K_RAM_HSCROLL_TABLE+0x12eu));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp ShakeScreen_Setup */
    return s3k_shake_screen_setup(m);
}

S3kResult s3k_lbz1_background_transition(S3kVdp *v){
    if(!v || !v->memory)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    if(!*RAM(m,0xffffff60u)){
        put(m,S3K_RAM_CURRENT_ZONE,0x601);
        const uint32_t flags[]={0xffffee33u,0xfffff76cu,0xfffff710u,0xfffff7aau,0xffffff97u};
        for(unsigned i=0;i<5;i++)*RAM(m,flags[i])=0;
        TRY(s3k_clear_switches(m));
#if S3K_TONGARA_EXTRAS
        /* TONGARA-EXTRAS: Load_Level alone, as the original: the Kos queue has already loaded */
        /* TONGARA-EXTRAS: the LBZ2 blocks and chunks, and the act 2 title card loads PLC 25 (misc art). */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Load_Level */
        TRY(s3k_load_level_layout(m));
#else
        TRY(s3k_load_level_data(m));
#endif
        TRY(s3k_load_solids(m));TRY(s3k_check_level_for_water(m));TRY(s3k_vdp_control_write(v,0x8014));TRY(s3k_load_palette(m,0x17,1));TRY(s3k_lbz2_adjust_layout(m,S3K_RAM_LAYOUT_MAIN+2u));
        put(m,S3K_RAM_PLAYER_1+16u,(uint16_t)(w(m,S3K_RAM_PLAYER_1+16u)-0x3a00u));put(m,S3K_RAM_PLAYER_2+16u,(uint16_t)(w(m,S3K_RAM_PLAYER_2+16u)-0x3a00u));TRY(s3k_offset_objects_during_transition(m,0x3a00,0));
        const uint32_t cameras[]={S3K_RAM_CAMERA_X,S3K_RAM_CAMERA_COPY,S3K_RAM_CAMERA_MIN_X,S3K_RAM_CAMERA_MAX_X};for(unsigned i=0;i<4;i++)put(m,cameras[i],(uint16_t)(w(m,cameras[i])-0x3a00u));
        uint16_t x,y;TRY(s3k_reset_tile_position_actual(m,&x,&y));s3k_put32(RAM(m,0xffffeed2u),0);s3k_put32(RAM(m,0xffffeee6u),0);put(m,0xffffeea0u,0);put(m,0xffffef40u,0);put(m,0xffffeebeu,0);put(m,0xffffeee2u,w(m,S3K_RAM_CAMERA_Y)<0x540u?0x40:0xffc0);TRY(s3k_lbz2_animation_init(m));put(m,0xffffeec2u,0);
    }
    S3kDeformation deformation={0x5433eu,S3K_RAM_HSCROLL_TABLE+8u,0,0,0,0};return s3k_apply_deformation(m,&deformation);
}

S3kResult s3k_lbz2_layout_mod(S3kMemory *m,uint32_t layout){
    if(!m)return S3K_BAD_ARGUMENT;
    uint32_t row=(uint32_t)s3k_signed16(w(m,layout)),source=row+0x94u,target=row+6u;uint16_t stride=(uint16_t)(w(m,layout-8u)-6u);
    cpu_time(8,8,8,8,12,4,4);                                                       /* TONGARA-EXTRAS: 68000 time: LBZ2_LayoutMod: movea.w, lea, movea.w, addq.w, move.w, subq.w, moveq */
    for(unsigned i=0;i<6;i++){
        cpu_time(20,12,8,8,i<5u?10:14);                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, adda.w, adda.w, dbf */
        s3k_put32(RAM(m,target),s3k_be32(RAM(m,source)));put(m,target+4u,w(m,source+4u));source+=6u+(uint32_t)s3k_signed16(stride);target+=6u+(uint32_t)s3k_signed16(stride);}
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_lbz2_screen_init(S3kVdp *v,const S3kTileDraw *draw){
    if(!v || !v->memory || !draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Adjust_LBZ2Layout */
    TRY(s3k_lbz2_adjust_layout(m,draw->layout));
    cpu_time(16,24,16,16,16,18);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, clr.l, clr.w, clr.w, clr.w, bsr.s LBZ2_LayoutMod */
    put(m,0xffffeec0u,4);s3k_put32(RAM(m,0xffffeee6u),0);put(m,0xffffeea0u,0);put(m,0xffffef40u,0);put(m,0xffffeebeu,0);TRY(s3k_lbz2_layout_mod(m,draw->layout));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionActual */
    uint16_t x,y;TRY(s3k_reset_tile_position_actual(m,&x,&y));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);
}
S3kResult s3k_lbz2_screen_event(S3kVdp *v,S3kTileDraw *draw){
    if(!v || !v->memory || !draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;put(m,S3K_RAM_CAMERA_Y_COPY,(uint16_t)(w(m,S3K_RAM_CAMERA_Y_COPY)+w(m,S3K_SETUP_SCREEN_SHAKE_OFFSET)));uint16_t phase=w(m,0xffffeec0u);if(phase>4)return S3K_UNMAPPED;
    int knuckles=w(m,S3K_RAM_PLAYER_MODE)==3,past=w(m,S3K_RAM_PLAYER_1+16u)>=0x60au;   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,16,12,14,10);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, jmp, bra.w */
    if(!phase) cpu_time(16,knuckles?10:8);                                          /* TONGARA-EXTRAS: 68000 time: LBZ2SE_FromTransition: cmpi.w, beq.s */
    if(!phase && !knuckles) cpu_time(16,past?8:10);                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if(!phase && (knuckles || past)) cpu_time(18);                                  /* TONGARA-EXTRAS: 68000 time: bsr.s LBZ2_LayoutMod */
    if(!phase && (w(m,S3K_RAM_PLAYER_MODE)==3 || w(m,S3K_RAM_PLAYER_1+16u)>=0x60au)){TRY(s3k_lbz2_layout_mod(m,draw->layout));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: addq.w */
        if(!knuckles) cpu_time(10);                                                 /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneScreenDirect */
        put(m,0xffffeec0u,4);if(w(m,S3K_RAM_PLAYER_MODE)!=3)return refresh_screen(v,draw);}
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp DrawTilesAsYouMove */
    return s3k_draw_tiles_as_you_move(m,draw);
}
