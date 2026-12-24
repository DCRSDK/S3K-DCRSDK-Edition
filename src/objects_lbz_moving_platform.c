/* LBZ-specific diagonal lift and delayed/falling motion paths. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_platforms.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(const uint8_t *o,unsigned a){return s3k_be16(o+a);}
static void put(uint8_t *o,unsigned a,uint16_t v){s3k_put16(o+a,v);}
static void fall(S3kMemory *m,uint8_t *o){uint16_t velocity=w(o,26);s3k_put32(o+20,s3k_be32(o+20)+(uint32_t)(s3k_signed16(velocity)*256));put(o,26,(uint16_t)(velocity+0x38u));uint16_t limit=(uint16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_MAX_Y))+0x120u);
    cpu_time(16,12,4,24,8,16,20,12,8,12,limit>=w(o,20)?10:8);                       /* TONGARA-EXTRAS: 68000 time: move.l to bhs.s */
    if(limit<w(o,20)) cpu_time(16,16);                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    if(limit<w(o,20)){put(o,16,0x7f00);put(o,68,0x7f00);}}
S3kResult s3k_lbz_platform_motion(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);unsigned mode=o[44];
    if(mode==14){uint16_t distance=w(o,54),maximum=w(o,56);
        cpu_time(12,8,(o[42]&24u)?10:8,12,12);                                      /* TONGARA-EXTRAS: 68000 time: Platform_DiagonalLift: move.b, andi.b, bne.s, move.w, move.w */
        if(!(o[42]&24u)){                                                           /* TONGARA-EXTRAS: 68000 time */
            cpu_time(distance?8:10);                                                /* TONGARA-EXTRAS: 68000 time: beq.s */
            if(!distance){                                                          /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
            }else{                                                                  /* TONGARA-EXTRAS: 68000 time */
                cpu_time(4,distance>=4?10:8);                                       /* TONGARA-EXTRAS: 68000 time: subq.w, bcc.s */
                if(distance<4) cpu_time(4);                                         /* TONGARA-EXTRAS: 68000 time: moveq */
                cpu_time(12,10);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,4,(uint16_t)(distance+2u)<maximum?10:8);                     /* TONGARA-EXTRAS: 68000 time: addq.w, cmp.w, blo.s */
            if((uint16_t)(distance+2u)>=maximum) cpu_time(4);                       /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if((o[42]&24u) || distance) cpu_time(12,4,12,12,8,12,4,12,16);              /* TONGARA-EXTRAS: 68000 time: move.w to rts */
        if(!(o[42]&24u)){if(!distance)return S3K_OK;distance=distance<4?0:(uint16_t)(distance-4u);}else{distance=(uint16_t)(distance+2u);if(distance>=maximum)distance=maximum;}put(o,54,distance);uint16_t x=(uint16_t)(w(o,50)-distance);put(o,16,x);put(o,48,x);put(o,20,(uint16_t)(w(o,52)-(distance>>1)));return S3K_OK;}
    if(mode==26){uint16_t timer=w(o,58);
        cpu_time(12,timer?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: Platform_FallingDelayed: tst.w, bne.s */
        if(!timer){                                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,8,(o[42]&24u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
            if(o[42]&24u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: move.w */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,timer!=1u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(timer==1u) cpu_time(16,16);                                              /* TONGARA-EXTRAS: 68000 time: move.w, addq.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(!timer){if(o[42]&24u)put(o,58,30);}else{timer--;put(o,58,timer);if(!timer){put(o,58,32);o[44]=(uint8_t)(o[44]+2u);}}return S3K_OK;}
    if(mode==28){uint16_t timer=w(o,58);
        cpu_time(12,timer?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: Platform_Falling: tst.w, beq.s */
        if(timer) cpu_time(16,timer!=1u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
        if(timer){timer--;put(o,58,timer);if(!timer){for(unsigned i=0;i<2;i++){unsigned bit=8u<<i;
            cpu_time(20,(o[42]&bit)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
            if(o[42]&bit) cpu_time(8,18,20,20,16,20,16);                            /* TONGARA-EXTRAS: 68000 time: lea, bsr.s sub_25194, bset, bclr, move.b, move.w, rts */
            if(o[42]&bit){o[42]&=(uint8_t)~bit;uint8_t *p=RAM(m,i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);p[42]=(uint8_t)((p[42]&247u)|2u);p[5]=2;put(p,26,w(o,26));}}
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: move.l */
            s3k_put32(o,0x251ae);}}fall(m,o);
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;}
    return s3k_platform_shared_motion(m,object,bus,user);
}
static S3kResult draw_or_delete(S3kMemory *m,uint32_t object){
    uint8_t *o=RAM(m,object);uint16_t distance=(uint16_t)((w(o,68)&0xff80u)-s3k_be16(RAM(m,S3K_RAM_CAMERA_COARSE_BACK)));
    cpu_time(12,8,12,12,distance<=w(o,66)?12:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_24F1C: move.w, andi.w, sub.w, cmp.w, bhi.w */
    if(distance<=w(o,66)) cpu_time(12);                                             /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if(distance<=w(o,66))return s3k_draw_sprite(m,object);
    cpu_time(12,o[61]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(o[61]) cpu_time(12,20);                                                      /* TONGARA-EXTRAS: 68000 time: movea.w, jsr Delete_Referenced_Sprite */
    if(o[61])TRY(s3k_delete_referenced_sprite(m,(uint32_t)s3k_signed16(w(o,62))));
    uint16_t respawn=w(o,72);
    cpu_time(12,respawn?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if(respawn) cpu_time(4,16);                                                     /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if(respawn)RAM(m,respawn)[0]&=127;
    return s3k_delete_sprite(m,object);
}
S3kResult s3k_lbz_moving_platform_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x24e3c || code==0x24ef2 || code==0x251ae;if(!*handled)return S3K_OK;uint8_t *o=RAM(m,object);
    if(code==0x251ae){fall(m,o);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_24F1C */
        return draw_or_delete(m,object);}
    if(code==0x24e3c){
        cpu_time(24,16,16,16,4,12,(o[44]&128u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: move.l to bpl.s */
        if(o[44]&128u) cpu_time(8,14,12,4,12);                                      /* TONGARA-EXTRAS: 68000 time: andi.w, lsl.w, move.w, moveq, move.b */
        int low=(o[44]&128u) || (o[44]&15u)<8u;                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(10,8,12,16,16,16,20,20,20,20,16,20,4,12,8,4,low?10:8);             /* TONGARA-EXTRAS: 68000 time: lsr.w to bcs.s */
        if(!low){                                                                   /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,(o[44]&15u)>=12u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if((o[44]&15u)>=12u) cpu_time(16,20);                                   /* TONGARA-EXTRAS: 68000 time: move.w, addi.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        s3k_put32(o+12,0x25338);put(o,10,0x43c3);o[4]=4;put(o,8,0x180);uint16_t subtype=o[44];if(subtype&128u){put(o,56,(uint16_t)((subtype&127u)<<4));subtype=0x17;o[44]=0x17;}
        const uint8_t *dimensions;TRY(s3k_rom_slice(&m->rom,0x24e34u+((subtype>>2)&0x1cu),3,&dimensions));o[7]=dimensions[0];o[6]=dimensions[1];o[34]=dimensions[2];put(o,48,w(o,16));put(o,50,w(o,16));put(o,52,w(o,20));o[46]=o[42];put(o,66,0x280);put(o,68,w(o,16));unsigned mode=subtype&15u;
        int flip=mode>=8 && mode<12 && (s3k_be16(RAM(m,0xfffffe6eu+0x2cu+4u*(mode-8u)))&0x8000u); /* TONGARA-EXTRAS: 68000 time */
        if(mode>=8 && mode<12) cpu_time(10,8,12,8,flip?8:10);                       /* TONGARA-EXTRAS: 68000 time: lsl.w, lea, lea, tst.w, bpl.s */
        if(flip) cpu_time(20,10);                                                   /* TONGARA-EXTRAS: 68000 time: bchg, bra.s */
        cpu_time(12,8,4,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, add.b, move.b, move.l */
        if(mode>=8 && mode<12){if(s3k_be16(RAM(m,0xfffffe6eu+0x2cu+4u*(mode-8u)))&0x8000u)o[46]^=1;}
        else if(mode>=12){put(o,66,0x380);put(o,68,(uint16_t)(w(o,68)+0x100u));}
        o[44]=(uint8_t)(2u*mode);s3k_put32(o,0x24ef2);
    }
    cpu_time(16,4,12,14,22);                                                        /* TONGARA-EXTRAS: 68000 time: loc_24EF2: move.w, moveq, move.b, move.w, jsr */
    uint16_t previous_x=w(o,16);TRY(s3k_lbz_platform_motion(m,object,bus,user));
    cpu_time(8,12,(o[4]&128u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, bpl.s */
    if(o[4]&128u) cpu_time(4,12,8,20);                                              /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr SolidObjectTop */
    if(o[4]&128u)TRY(s3k_solid_object_top(m,object,o[7],9,previous_x,bus,user));
    return draw_or_delete(m,object);
}
