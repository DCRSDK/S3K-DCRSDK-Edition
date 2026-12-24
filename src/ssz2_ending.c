/* Sky Sanctuary Knuckles ending camera companion, original loc59078. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_knux_zb.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));
}
static void put(S3kMemory *m,uint32_t a,uint16_t n){s3k_put16(R(a),n);
}
S3kResult s3k_ssz2_ending_call(S3kMemory *m,uint32_t code,uint32_t a,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;

    *handled=code==0x59078u||code==0x591d6u||code==0x59208u;
if(!*handled)return S3K_OK;

    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;

    uint8_t *o=R(a);
    if(code!=0x59078u){
        if(code==0x591d6u)cpu_time(20,16,16,16,24,16,16,16);                        /* TONGARA-EXTRAS: 68000 time: loc_591D6: move.l, move.b, move.b, move.w, move.l, move.w, move.w, move.w */
        if(code==0x591d6u){
            s3k_put32(o,0x59208);o[4]=0x40;o[6]=0x40;
            put(m,a+8u,0x380);s3k_put32(o+12,0x59270);
            put(m,a+16u,0x122);put(m,a+20u,0xf0);put(m,a+22u,8);
        }
        cpu_time(12,w(m,0xffffeec2u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_59208: tst.w, beq.s */
        if(w(m,0xffffeec2u)){                                                       /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,w(m,S3K_RAM_CAMERA_BG_Y_COPY)!=0x80u?10:8);                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
            cpu_time(w(m,S3K_RAM_CAMERA_BG_Y_COPY)!=0x80u?32:10);                   /* TONGARA-EXTRAS: 68000 time: subi.l or bra.s */
            cpu_time(12,8,4,8,12);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, neg.w, addi.w, move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,12,8,4);                                                         /* TONGARA-EXTRAS: 68000 time: lea, move.w, subi.w, moveq */
        for(unsigned i=0;i<2;++i){cpu_time(8,4);                                    /* TONGARA-EXTRAS: 68000 time: loc_59240: move.w, moveq */
            for(unsigned k=0;k<4;++k)cpu_time(8,8,8,8,k<3?10:14);                   /* TONGARA-EXTRAS: 68000 time: loc_59246: move.w, move.w, addq.w, addi.w, dbf */
            cpu_time(8,i?14:10);}                                                   /* TONGARA-EXTRAS: 68000 time: addi.w, dbf */
        cpu_time(16,w(m,0xffffeec0u)==24?8:10,12);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s, jmp Delete_Current_Sprite or Draw_Sprite */
        if(w(m,0xffffeec2u)){
            if(w(m,S3K_RAM_CAMERA_BG_Y_COPY)!=0x80u)
                s3k_put32(R(S3K_RAM_CAMERA_BG_Y_COPY),s3k_be32(R(S3K_RAM_CAMERA_BG_Y_COPY))-0x6000u);
            put(m,a+20u,(uint16_t)(0x2c0u-w(m,S3K_RAM_CAMERA_BG_Y_COPY)));
        }
        uint16_t y=(uint16_t)(w(m,a+20u)-0x40u);
        for(unsigned row=0;row<2;++row){
            for(unsigned col=0;col<4;++col){
                uint32_t at=a+24u+6u*(4u*row+col);
                put(m,at,(uint16_t)(0xa2u+0x40u*col));
                put(m,at+2u,y);
            }
            y=(uint16_t)(y+0x40u);
        }
        return w(m,0xffffeec0u)==24?s3k_delete_sprite(m,a):s3k_draw_sprite(m,a);
    }

unsigned state=o[5];
if(state!=0&&state!=4&&state!=8)return S3K_UNMAPPED;

    cpu_time(4,12,14,10);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, jmp, bra.w */
    if(!state){                                                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,w(m,0xffffeea6u)?12:10);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
        if(!w(m,0xffffeea6u))cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if(w(m,0xffffeea6u))cpu_time(32,12,12,20);                                  /* TONGARA-EXTRAS: 68000 time: addi.l, move.l, move.l, jsr Gradual_SwingOffset */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(!state){if(!w(m,0xffffeea6u))return S3K_OK;
s3k_put32(R(0xffffee9cu),s3k_be32(R(0xffffee9cu))+0x11bu);
uint16_t n=s3k_knux_zb_gradual_swing_offset(m,a,0x2000,0x4a);
    cpu_time(12,n==w(m,0xffffeed2u)?10:12);                                         /* TONGARA-EXTRAS: 68000 time: cmp.w, beq.w */
    if(n==w(m,0xffffeed2u))cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(12,n?10:12);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, bne.w */
    if(n!=w(m,0xffffeed2u) && !n)cpu_time(12,w(m,0xffffeec4u)&0x8000u?12:10);       /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.w */
    if(n!=w(m,0xffffeed2u) && (n||!(w(m,0xffffeec4u)&0x8000u)))cpu_time(16);        /* TONGARA-EXTRAS: 68000 time: rts */
    if(n!=w(m,0xffffeed2u) && !n && (w(m,0xffffeec4u)&0x8000u)){                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,o[56]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        cpu_time(16,o[56]?16:10,16);                                                /* TONGARA-EXTRAS: 68000 time: st, bra.w, rts or clr.w, move.w, addq.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
if(n==w(m,0xffffeed2u))return S3K_OK;
put(m,0xffffeed2u,n);
if(n||!(w(m,0xffffeec4u)&0x8000u))return S3K_OK;
if(!o[56]){o[56]=255;
return S3K_OK;
}put(m,0xffffeec4u,0);
put(m,0xffffeea6u,12);
o[5]+=4;
state=4;
}
    if(state==4){int emeralds=*R(0xffffffb1u)>=7||*R(0xffffffb0u)>=7;
    cpu_time(16,*R(0xffffffb1u)>=7?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_590E4: cmpi.b, bhs.s */
    if(*R(0xffffffb1u)<7)cpu_time(16,emeralds?8:10);                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    cpu_time(16,w(m,a+60u)>=0x8000u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if(w(m,a+60u)<0x8000u)cpu_time(20);                                             /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(16,24,12,8,12,8);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, sub.l or add.l, move.w, subi.w, sub.w, cmpi.w */
if(w(m,a+60u)<0x8000u)put(m,a+60u,(uint16_t)(w(m,a+60u)+0x20u));
uint32_t speed=s3k_be32(o+58),offset=s3k_be32(R(0xffffee9cu));
s3k_put32(R(0xffffee9cu),emeralds?offset-speed:offset+speed);
uint16_t delta=(uint16_t)(w(m,S3K_RAM_CAMERA_Y)-0x318u-w(m,0xffffee9cu));
    cpu_time(delta==0xd0u?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: beq.s */
    if(delta!=0xd0u)cpu_time((emeralds?delta<0xd0u:delta>0xd0u)?10:8);              /* TONGARA-EXTRAS: 68000 time: bcs.s or bcc.s */
    if(emeralds?delta>0xd0u:delta<0xd0u)cpu_time(16,10);                            /* TONGARA-EXTRAS: 68000 time: subq.w or addq.w, bra.s */
    if(delta==0xd0u){                                                               /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,o[57]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(!o[57])cpu_time(16,16);                                                  /* TONGARA-EXTRAS: 68000 time: st, st */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
if(delta==0xd0u){if(!o[57]){o[57]=255;
*R(0xfffffaa9u)=255;
}}else if(emeralds?delta>0xd0u:delta<0xd0u)put(m,S3K_RAM_CAMERA_Y,(uint16_t)(w(m,S3K_RAM_CAMERA_Y)+(emeralds?-1:1)));

        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: cmpi.w */
        if(w(m,S3K_RAM_CAMERA_Y)!=(emeralds?0x2a0u:0x600u))cpu_time(10,16);         /* TONGARA-EXTRAS: 68000 time: bne.w or bne.s, rts */
        else cpu_time(emeralds?12:8,16,emeralds?12:16);                             /* TONGARA-EXTRAS: 68000 time: bne, st, jmp Delete_Current_Sprite or addq.b */
        if(w(m,S3K_RAM_CAMERA_Y)!=(emeralds?0x2a0u:0x600u))return S3K_OK;
*R(0xffffeec5u)=255;
if(emeralds)return s3k_delete_sprite(m,a);
o[5]+=4;

    }
    cpu_time(16,w(m,0xffffeec0u)<24?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_59194: cmpi.w, blo.s */
    if(w(m,0xffffeec0u)<24)cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
    if(w(m,0xffffeec0u)<24)return S3K_OK;
s3k_put32(R(S3K_RAM_CAMERA_Y),s3k_be32(R(S3K_RAM_CAMERA_Y))+s3k_be32(o+58));
    cpu_time(16,24,12,8,w(m,S3K_RAM_CAMERA_Y)<0x7d0u?10:8);                         /* TONGARA-EXTRAS: 68000 time: move.l, add.l, move.w, cmpi.w, blo.s */
    if(w(m,S3K_RAM_CAMERA_Y)<0x7d0u)cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: rts */
if(w(m,S3K_RAM_CAMERA_Y)<0x7d0u)return S3K_OK;
uint32_t speed=s3k_be32(o+58)-0x98u;
s3k_put32(o+58,speed);
    cpu_time(32,speed&0x80000000u?8:10);                                           /* TONGARA-EXTRAS: 68000 time: subi.l, bpl.s */
    if(speed&0x80000000u)cpu_time(16,w(m,S3K_RAM_CAMERA_Y)!=0x804u?10:8);           /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if(!(speed&0x80000000u)||w(m,S3K_RAM_CAMERA_Y)!=0x804u)cpu_time(16);            /* TONGARA-EXTRAS: 68000 time: rts */
    if((speed&0x80000000u)&&w(m,S3K_RAM_CAMERA_Y)==0x804u)cpu_time(20);             /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
if(!(speed&0x80000000u)||w(m,S3K_RAM_CAMERA_Y)!=0x804u)return S3K_OK;
uint32_t child;
uint16_t counter;
int found;
TRY(s3k_allocate_object(m,&child,&counter,&found));
if(found)s3k_put32(R(child),0x5ef68);
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found)cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
return s3k_delete_sprite(m,a);

}
