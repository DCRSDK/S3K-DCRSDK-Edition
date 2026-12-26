/* Original Knuckles finale background scroll-table producer. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
#define R(a) (m->ram+((a)&65535u))
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void put(S3kMemory *m,uint32_t a,uint16_t n){s3k_put16(R(a),n);}
static uint32_t asr32(uint32_t n,unsigned shift){return (n>>shift)|((n&0x80000000u)?(~0u<<(32u-shift)):0u);}
static void mirrored(S3kMemory *m,uint32_t centre,unsigned count,unsigned shift){uint16_t raw=w(m,0xffffeed2u);int negative=raw&0x8000u;uint16_t magnitude=negative?(uint16_t)(0u-raw):raw;uint32_t step=asr32((uint32_t)magnitude<<16,shift),acc=0;for(unsigned i=0;i<count;++i){acc+=step;uint16_t n=(uint16_t)(acc>>16);put(m,centre-2u*(i+1u),negative?(uint16_t)(0u-n):n);put(m,centre+2u*i,negative?n:(uint16_t)(0u-n));}}
S3kResult s3k_ssz2_background_scroll(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    uint32_t base=S3K_RAM_HSCROLL_TABLE;uint16_t fg=w(m,0xffffeec0u);
    cpu_time(12,w(m,0xffffeec2u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(w(m,0xffffeec2u)){                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,12,28,8,12,4,4,14,4);                                            /* TONGARA-EXTRAS: 68000 time: lea to moveq */
        for(unsigned i=0;i<8;i++)cpu_time(4,8,4,8,i<7u?10:14);                      /* TONGARA-EXTRAS: 68000 time: swap, move.w, swap, sub.l, dbf */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(!w(m,0xffffeec2u))cpu_time(16,fg>=24?10:12);                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w */
    if(!w(m,0xffffeec2u)&&fg>=24){                                                  /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,12,28,8,4,4,18,4);                                               /* TONGARA-EXTRAS: 68000 time: lea to moveq */
        for(unsigned i=0;i<32;i++)cpu_time(4,8,8,8,8,4,8,i<31u?10:14);              /* TONGARA-EXTRAS: 68000 time: swap, move.w four times, swap, sub.l, dbf */
        cpu_time(8,4,12,12,12,4,12,12,4,12,12,4,12,12,4,12,12,4,12,16);             /* TONGARA-EXTRAS: 68000 time: move.w to rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(!w(m,0xffffeec2u)&&fg<24)cpu_time(16,fg>=12?10:12);                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w */
    if(!w(m,0xffffeec2u)&&fg>=12&&fg<24)cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: rts */
    if(w(m,0xffffeec2u)){uint32_t old=s3k_be32(R(base));s3k_put32(R(base),old+0x8000u);put(m,base+0x18u,0x5e);uint32_t value=old&0xffff0000u,step=asr32(value,3);for(unsigned i=0;i<8;++i){put(m,base+0x16u-2u*i,(uint16_t)(value>>16));value-=step;}return S3K_OK;}
    if(fg>=24){uint32_t old=s3k_be32(R(base));s3k_put32(R(base),old-0x10000u);uint32_t value=old&0xffff0000u,step=asr32(value,5),address=base+0x114u;for(unsigned i=0;i<32;++i){for(unsigned j=0;j<4;++j){address-=2;put(m,address,(uint16_t)(value>>16));}value-=step;}static const unsigned source[]={0,0,8,16,24,32,40},dest[]={4,12,8,2,14,10,6};for(unsigned i=0;i<7;++i)put(m,address-dest[i],(uint16_t)(0u-w(m,address+source[i])));return S3K_OK;}
    if(fg>=12)return S3K_OK;
    cpu_time(8,12,28,12,12,4,4,18,4,10,8,4,8,12,12,12,12,12,12,12);                 /* TONGARA-EXTRAS: 68000 time: lea to move.w */
    cpu_time(4,8,8,4,12,12,12,12,12,12,12,4,8,4,12,12,12,12,12,12,4,8,4,12,4,8,4);  /* TONGARA-EXTRAS: 68000 time: swap to moveq */
    for(unsigned i=0;i<9;i++)cpu_time(4,8,4,8,i<8u?10:14);                          /* TONGARA-EXTRAS: 68000 time: swap, move.w, swap, add.l, dbf */
    cpu_time(16,fg>4?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhi.s */
    if(fg<=4){                                                                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,12,4);                                                           /* TONGARA-EXTRAS: 68000 time: lea, move.w, moveq */
        for(unsigned i=0;i<9;i++)cpu_time(8,i<8u?10:14);                            /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    else cpu_time(8,20,12,12,12,20,20,20,20,20);                                    /* TONGARA-EXTRAS: 68000 time: lea to move.w */
    uint16_t special=w(m,0xffffeea6u);                                              /* TONGARA-EXTRAS: 68000 time: for the costs */
    int sign1=(w(m,0xffffeed2u)&0x8000u)!=0;                                        /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(12,8,12,12,4,special==4?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, sub.w, move.w, subq.w, beq.s */
    if(special!=4)cpu_time(4,special==8?10:8);                                      /* TONGARA-EXTRAS: 68000 time: subq.w, beq.s */
    if(special!=4&&special!=8)cpu_time(4);                                          /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(12,16,8,4,12,sign1?6:4,sign1?8:10);                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, lea, lea, move.w, smi, bpl.s */
    if(sign1)cpu_time(4);                                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(4,4,22,4,4,4,4,4,4,sign1?10:8);                                        /* TONGARA-EXTRAS: 68000 time: swap to bne.s */
    for(unsigned i=0;i<64;i++)cpu_time(4,4,8,4,4,8,i<63u?10:14);                    /* TONGARA-EXTRAS: 68000 time: add.w, addx.w, move.w, move.w, neg.w, move.w, dbf */
    if(!sign1)cpu_time(10);                                                         /* TONGARA-EXTRAS: 68000 time: bra.s */
    cpu_time(8,4,12,sign1?6:4,sign1?8:10);                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, smi, bpl.s */
    if(sign1)cpu_time(4);                                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(4,4,14,4,4,4,4,4,4,sign1?10:8);                                        /* TONGARA-EXTRAS: 68000 time: swap to bne.s */
    for(unsigned i=0;i<8;i++)cpu_time(4,4,8,4,4,8,i<7u?10:14);                      /* TONGARA-EXTRAS: 68000 time: add.w, addx.w, move.w, move.w, neg.w, move.w, dbf */
    if(!sign1)cpu_time(10);                                                         /* TONGARA-EXTRAS: 68000 time: bra.s */
    cpu_time(8,8,12,4,8,8,8,12,8,8,12,4,4);                                         /* TONGARA-EXTRAS: 68000 time: lea to moveq, Camera_X_pos_BG_copy is always $5E here */
    for(unsigned i=0;i<20;i++)cpu_time(8,4,8,i<19u?10:14);                          /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    uint32_t old=s3k_be32(R(base));s3k_put32(R(base),old+0x1000u);put(m,base+4u,0);uint32_t x=asr32((uint32_t)w(m,S3K_RAM_CAMERA_COPY)<<16,5);uint32_t value=asr32(x,1)+old,step=x+old;uint32_t a=base+6u;
    static const unsigned first[]={0,4,8,16,54,58,62,70},second[]={6,10,14,20,60,64,68},third[]={2,12,22,52,56,66};
    for(unsigned i=0;i<8;++i){put(m,a+first[i],(uint16_t)(value>>16));}value+=step;for(unsigned i=0;i<7;++i){put(m,a+second[i],(uint16_t)(value>>16));}value+=step;for(unsigned i=0;i<6;++i){put(m,a+third[i],(uint16_t)(value>>16));}value+=step;put(m,a+18u,(uint16_t)(value>>16));
    for(unsigned i=0;i<9;++i){put(m,a+24u+2u*i,(uint16_t)(value>>16));value+=step;}
    if(fg<=4){for(unsigned i=0;i<9;++i)put(m,base+0x2au+2u*i,w(m,S3K_RAM_CAMERA_COPY));}
    else{a=base+4u;put(m,a+0x2cu,w(m,a+0x2au));uint16_t n=w(m,a+0x28u);put(m,a+0x2au,n);put(m,a+0x2eu,n);put(m,a+0x28u,w(m,a+0x26u));put(m,a+0x26u,w(m,a+0x24u));put(m,a+0x30u,w(m,a+0x22u));put(m,a+0x32u,w(m,a+0x1eu));put(m,a+0x34u,w(m,a+0x1au));}
    uint16_t y=(uint16_t)(w(m,S3K_RAM_CAMERA_Y_COPY)-0x320u-w(m,0xffffee9cu)),vint=w(m,0xffffeea6u);if(vint!=4&&vint!=8)y=(uint16_t)(y+8u);put(m,0xffffee90u,y);put(m,0xffffee8cu,0x5e);
    mirrored(m,base+0xd0u,64,7);mirrored(m,base+0x160u,8,3);uint32_t input=base+0x14cu;for(unsigned i=0;i<20;++i){uint16_t n=(uint16_t)(w(m,input+2u*i)+w(m,0xffffee90u)+8u);put(m,base+0x170u+2u*i,n);}return S3K_OK;
}

S3kResult s3k_ssz2_background_deform(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    S3kDeformation d={0,S3K_RAM_HSCROLL_TABLE+4u,0,0,0,0};
    cpu_time(12,w(m,0xffffeec2u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(w(m,0xffffeec2u))cpu_time(8,8,12);                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp ApplyDeformation */
    if(w(m,0xffffeec2u)){d.descriptors=0x58cde;return s3k_apply_deformation(m,&d);}uint16_t fg=w(m,0xffffeec0u);
    cpu_time(16,fg>=24?10:12);                                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w */
    if(fg>=24)cpu_time(8,8,12);                                                     /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp ApplyFGDeformation */
    else cpu_time(16,fg>=12?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w */
    if(fg>=12&&fg<24)cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
    if(fg<12)cpu_time(8,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr ApplyFGDeformation */
    if(fg>=24){d.descriptors=0x58cca;return s3k_apply_foreground_deformation(m,&d);}if(fg>=12)return s3k_plain_deformation(m);
    d.descriptors=0x58c80;TRY(s3k_apply_foreground_deformation(m,&d));uint32_t output=S3K_RAM_H_SCROLL+2u,values=S3K_RAM_HSCROLL_TABLE+0x50u;uint16_t n=(uint16_t)(w(m,S3K_RAM_CAMERA_BG_Y_COPY)-0x100u),count=0;
    uint16_t up=(uint16_t)(0u-n);                                                   /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(8,8,12,8,n&0x8000u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, subi.w, bmi.s */
    if(n&0x8000u)cpu_time(4,8,up>=0xe0u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: neg.w, cmpi.w, bhs.s */
    if((n&0x8000u)&&up<0xe0u)cpu_time(4,8,4,8,(uint16_t)(0xe0u-up)<0x80u?10:8);     /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, neg.w, cmpi.w, blo.s */
    if((n&0x8000u)&&up<0xe0u&&(uint16_t)(0xe0u-up)>=0x80u)cpu_time(8);              /* TONGARA-EXTRAS: 68000 time: move.w */
    if((n&0x8000u)&&up<0xe0u)cpu_time(10,8);                                        /* TONGARA-EXTRAS: 68000 time: lsl.w, adda.w */
    if(!(n&0x8000u))cpu_time(8,(n-0x80u)&0x8000u?8:10);                             /* TONGARA-EXTRAS: 68000 time: subi.w, bpl.s */
    if(!(n&0x8000u)&&((n-0x80u)&0x8000u))cpu_time(4,4,8,4,8,10);                    /* TONGARA-EXTRAS: 68000 time: move.w, neg.w, addi.w, add.w, adda.w, bra.s */
    if(n&0x8000u){n=(uint16_t)(0u-n);if(n<0xe0u){output+=4u*n;count=(uint16_t)(0xe0u-n);if(count>=0x80)count=0x80;}}
    else{uint16_t offset=(uint16_t)(n-0x80u);if(offset&0x8000u){values+=2u*n;count=(uint16_t)(0u-offset);}}
    if(count)cpu_time(4,12,4);                                                      /* TONGARA-EXTRAS: 68000 time: subq.w, move.w, neg.w */
    for(unsigned i=0;i<count;++i)cpu_time(8,4,8,8,i+1u<count?10:14);                /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, addq.w, dbf */
    cpu_time(8,8,12,4,4);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, swap, moveq */
    for(unsigned i=0;i<20;i++)cpu_time(8,12,i<19u?10:14);                           /* TONGARA-EXTRAS: 68000 time: move.w, move.l, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    for(unsigned i=0;i<count;++i)put(m,output+4u*i,(uint16_t)(w(m,values+2u*i)-w(m,S3K_RAM_CAMERA_BG_X_COPY)));
    uint16_t y=w(m,S3K_RAM_CAMERA_Y_COPY);for(unsigned i=0;i<20;++i){put(m,S3K_RAM_VSCROLL_BUFFER+4u*i,y);put(m,S3K_RAM_VSCROLL_BUFFER+4u*i+2u,w(m,S3K_RAM_HSCROLL_TABLE+0x170u+2u*i));}return S3K_OK;
}
S3kResult s3k_ssz2_background_init(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;s3k_put32(R(0xffffee9cu),0);
#if S3K_TONGARA_EXTRAS
    s3k_put32(R(0xffffee9cu),dcrsdk_knuckles_scene_island(m));                       /* TONGARA-EXTRAS: the level select's CREDITS as Knuckles */
#endif
    cpu_time(24,18);                                                                /* TONGARA-EXTRAS: 68000 time: clr.l, jsr sub_58D3E */
    TRY(s3k_ssz2_background_scroll(m));uint16_t x,y;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Refresh_PlaneFull */
    TRY(s3k_refresh_plane_full(v,draw,0,y));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp sub_58FBC */
    return s3k_ssz2_background_deform(m);
}
S3kResult s3k_ssz2_background_event(S3kMemory *m,S3kTileDraw *draw){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    uint16_t state=w(m,0xffffeec2u);if(state!=0&&state!=4)return S3K_UNMAPPED;if(state==4)draw->layout=S3K_RAM_LAYOUT_MAIN;
    cpu_time(12,14,state?8:10,18);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w or lea, jsr sub_58D3E */
    TRY(s3k_ssz2_background_scroll(m));
    cpu_time(8,8,4,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jsr Draw_TileRow */
    TRY(s3k_draw_tile_row(m,draw,S3K_RAM_CAMERA_BG_Y_COPY,S3K_RAM_CAMERA_BG_Y_ROUNDED,0,32));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_58FBC */
    TRY(s3k_ssz2_background_deform(m));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp ShakeScreen_Setup */
    return s3k_shake_screen_setup(m);
}

/* Source ending water/emerald palette cycles; selected by foreground events. */
S3kResult s3k_ssz2_ending_palette(S3kMemory *m,int emeralds){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(12,*R(0xfffff650u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(*R(0xfffff650u))cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    if(*R(0xfffff650u))return S3K_OK;
    uint16_t timer=(uint16_t)(w(m,0xfffff634u)-1u);put(m,0xfffff634u,timer);
    cpu_time(16,timer&0x8000u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if(!(timer&0x8000u))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
    if(!(timer&0x8000u))return S3K_OK;
    put(m,0xfffff634u,emeralds?3:7);uint16_t offset=(uint16_t)(w(m,0xfffff632u)+(emeralds?4u:6u));
    int wrap=offset>=(emeralds?0x38u:0x30u);                                        /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(16,12,4,8,wrap?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, cmpi.w, blo.s */
    if(wrap)cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: moveq */
    if(emeralds)cpu_time(12,30,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.l, rts */
    else cpu_time(12,30,22,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.w, rts */
    if(offset>=(emeralds?0x38u:0x30u))offset=0;
    put(m,0xfffff632u,offset);
    const uint8_t *data;unsigned size=emeralds?4u:6u;TRY(s3k_rom_slice(&m->rom,(emeralds?0x5931au:0x592beu)+offset,size,&data));uint32_t dest=emeralds?0xfffffc76u:0xfffffc7au;for(unsigned i=0;i<size;++i)*R(dest+i)=data[i];return S3K_OK;
}
