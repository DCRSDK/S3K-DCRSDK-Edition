#include "s3k.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(call) do { S3kResult e=(call);if (e!=S3K_OK) return e; } while (0)
static S3kResult word(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t h,l;TRY(s3k_read8(m,a,&h));TRY(s3k_read8(m,a+1,&l));*v=(uint16_t)((unsigned)h*256u+l);return S3K_OK;
}
static S3kResult put_word(S3kMemory *m,uint32_t a,uint16_t v) {
    TRY(s3k_write8(m,a,(uint8_t)(v>>8)));return s3k_write8(m,a+1,(uint8_t)v);
}
static S3kResult long_word(S3kMemory *m,uint32_t a,uint32_t *v) {
    uint16_t h,l;TRY(word(m,a,&h));TRY(word(m,a+2,&l));*v=(uint32_t)h*65536u+l;return S3K_OK;
}
static S3kResult put_long(S3kMemory *m,uint32_t a,uint32_t v) {
    TRY(put_word(m,a,(uint16_t)(v>>16)));return put_word(m,a+2,(uint16_t)v);
}
static uint32_t swap_words(uint32_t v) { return (v<<16)|(v>>16); }
S3kResult s3k_resize_max_y_from_x(S3kMemory *m,uint32_t table) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint16_t x=s3k_be16(RAM(m,S3K_RAM_CAMERA_X));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    for (;;) {
        uint16_t height,threshold;TRY(word(m,table,&height));TRY(word(m,table+2,&threshold));table+=4;
        cpu_time(12,4,x>threshold?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.l, cmp.w, bhi.s */
        if (x>threshold) continue;
        cpu_time(4,4,height&32768u?8:10);                                           /* TONGARA-EXTRAS: 68000 time: swap, tst.w, bpl.s */
        if (height&32768u) cpu_time(8,12);                                          /* TONGARA-EXTRAS: 68000 time: andi.w, move.w */
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        if (height&32768u) { height&=32767u;s3k_put16(RAM(m,S3K_RAM_CAMERA_MAX_Y),height); }
        s3k_put16(RAM(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS),height);return S3K_OK;
    }
}
static S3kResult camera_x(S3kMemory *m,const S3kCameraTracking *s,int competition,uint16_t *previous) {
    if (!m || !s) return S3K_BAD_ARGUMENT;
    uint16_t old,x,delay,index,limit;TRY(word(m,s->position,&old));if (previous) *previous=old;
    cpu_time(8,12,*RAM(m,S3K_RAM_TELEPORT_ACTIVE)?10:8);                            /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, bne.s */
    if (*RAM(m,S3K_RAM_TELEPORT_ACTIVE)) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,S3K_RAM_TELEPORT_ACTIVE)) return S3K_OK;
    TRY(word(m,s->frame_offset,&delay));
    cpu_time(8,delay?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if (!delay) cpu_time(12);                                                       /* TONGARA-EXTRAS: 68000 time: move.w */
    if (delay) {
        cpu_time(8,8,4,8,10,4,12,4,14,8,10);                                        /* TONGARA-EXTRAS: 68000 time: the frame delay: subi.w to andi.w, bra.s */
        delay=(uint16_t)(delay-256u);TRY(put_word(m,s->frame_offset,delay));
        uint8_t back=(uint8_t)(((delay>>8)<<2)+4u);
        TRY(word(m,s->frame_offset+2,&index));index=(uint16_t)((index&0xff00u)|(uint8_t)((uint8_t)index-back));
        TRY(word(m,s->history+(uint32_t)s3k_signed16(index),&x));x&=32767u;
    } else TRY(word(m,s->object+16,&x));
    uint16_t wrap=s3k_be16(RAM(m,S3K_RAM_X_WRAP));
    uint16_t relative=(uint16_t)(x-old);if (competition) relative&=wrap;
#if DCRSDK_CD_MOVES
    if (!competition) relative=(uint16_t)(relative+(unsigned)dcrsdk_cd_camera(m));  /* TONGARA-EXTRAS: SONIC CD CAMERA */
#endif
    uint16_t movement=(uint16_t)(relative-144u);
    if (competition) cpu_time(12,8,4);else cpu_time(8);                             /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, and.w; or sub.w */
    cpu_time(8,s3k_signed16(relative)<144?10:8);                                    /* TONGARA-EXTRAS: 68000 time: subi.w, blt.s */
    if (s3k_signed16(relative)>=144) cpu_time(8,s3k_signed16(movement)>=16?10:8);   /* TONGARA-EXTRAS: 68000 time: subi.w, bge.s */
    if (s3k_signed16(relative)>=144 && s3k_signed16(movement)<16) cpu_time(12,16);  /* TONGARA-EXTRAS: 68000 time: clr.w, rts */
    /* BLT/BGE compare signed operands even when SUB overflows its word. */
    if (s3k_signed16(relative)<144) {
        int maximum=competition?16:24;
        cpu_time(8,s3k_signed16(movement)<=-maximum?8:10);                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.s */
        if (s3k_signed16(movement)<=-maximum) cpu_time(8);                          /* TONGARA-EXTRAS: 68000 time: move.w */
        if (s3k_signed16(movement)<=-maximum) movement=(uint16_t)(0u-(unsigned)maximum);
        x=(uint16_t)(old+movement);
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: add.w */
        if (competition) cpu_time(10);                                              /* TONGARA-EXTRAS: 68000 time: bra.s */
        if (!competition) {
            cpu_time(8,s3k_signed16(x)<=s3k_signed16(s3k_be16(RAM(m,s->bounds)))?8:10);/* TONGARA-EXTRAS: 68000 time: cmp.w, bgt.s */
            if (s3k_signed16(x)<=s3k_signed16(s3k_be16(RAM(m,s->bounds)))) cpu_time(8,10);/* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
            TRY(word(m,s->bounds,&limit));if (s3k_signed16(x)<=s3k_signed16(limit)) x=limit;
        }
    } else if (s3k_signed16(movement)>=16) {
        movement=(uint16_t)(movement-16u);unsigned maximum=competition?16u:24u;
        cpu_time(8,movement>=maximum?8:10);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (movement>=maximum) cpu_time(8);                                         /* TONGARA-EXTRAS: 68000 time: move.w */
        if (movement>=maximum) movement=(uint16_t)maximum;
        x=(uint16_t)(old+movement);
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: add.w */
        if (!competition) {
            cpu_time(12,s3k_signed16(x)>=s3k_signed16(s3k_be16(RAM(m,s->bounds+2)))?8:10);/* TONGARA-EXTRAS: 68000 time: cmp.w, blt.s */
            if (s3k_signed16(x)>=s3k_signed16(s3k_be16(RAM(m,s->bounds+2)))) cpu_time(12);/* TONGARA-EXTRAS: 68000 time: move.w */
            TRY(word(m,s->bounds+2,&limit));if (s3k_signed16(x)>=s3k_signed16(limit)) x=limit;
        }
    } else return put_word(m,s->amount,0);
    uint16_t amount=(uint16_t)((uint16_t)(x-old)<<8);
    if (competition) x=(uint16_t)((x&wrap)+1024u);
    cpu_time(4,8,22);                                                               /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, asl.w */
    if (competition) cpu_time(4,8);                                                 /* TONGARA-EXTRAS: 68000 time: and.w, addi.w */
    cpu_time(8,8,16);                                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, rts */
    TRY(put_word(m,s->position,x));return put_word(m,s->amount,amount);
}
S3kResult s3k_move_camera_x(S3kMemory *m,const S3kCameraTracking *s,uint16_t *previous) {
    return camera_x(m,s,0,previous);
}
S3kResult s3k_move_camera_x_2p(S3kMemory *m,const S3kCameraTracking *s,uint16_t *previous) {
    return camera_x(m,s,1,previous);
}
S3kResult s3k_move_camera_y(S3kMemory *m,const S3kCameraTracking *s,uint16_t distance,uint16_t *previous) {
    if (!m || !s) return S3K_BAD_ARGUMENT;
    uint16_t y,old,velocity,min,max;uint32_t position;uint8_t status;
    TRY(word(m,s->object+20,&y));TRY(long_word(m,s->position,&position));old=(uint16_t)(position>>16);
    uint16_t delta=(uint16_t)(y-old),wrap=s3k_be16(RAM(m,S3K_RAM_Y_WRAP));
    if (s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u) delta&=wrap;
    TRY(s3k_read8(m,s->object+42,&status));if (status&4u) delta=(uint16_t)(delta-5u);
    int competition=s3k_be16(RAM(m,S3K_RAM_COMPETITION))!=0;
    uint16_t target=competition?(uint16_t)(distance>>1):distance,rate=0;
    cpu_time(4,12,8,16,s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u?8:10);        /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, cmpi.w, bne.s */
    if (s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u) cpu_time(12);               /* TONGARA-EXTRAS: 68000 time: and.w */
    cpu_time(16,status&4u?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (status&4u) cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: subq.w */
    cpu_time(4,12,competition?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, beq.s */
    if (competition) cpu_time(8);                                                   /* TONGARA-EXTRAS: 68000 time: lsr.w */
    cpu_time(16,status&2u?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (status&2u) {
        delta=(uint16_t)(delta+32u);int borrow=delta<target;delta=(uint16_t)(delta-target);
        cpu_time(8,4,borrow?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: addi.w, sub.w, bcs.s */
        if (!borrow) cpu_time(8,delta<64u?8:10);                                    /* TONGARA-EXTRAS: 68000 time: subi.w, bcc.s */
        if (borrow) rate=6144;
        else {borrow=delta<64u;delta=(uint16_t)(delta-64u);if (!borrow) rate=6144;}
        if (!rate) {
            cpu_time(12,*RAM(m,S3K_RAM_CAMERA_MAX_Y_CHANGING)?10:8);                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if (!*RAM(m,S3K_RAM_CAMERA_MAX_Y_CHANGING)) cpu_time(10,12,16);         /* TONGARA-EXTRAS: 68000 time: bra.s, clr.w, rts */
            if (!*RAM(m,S3K_RAM_CAMERA_MAX_Y_CHANGING)) return put_word(m,s->amount,0);
            cpu_time(4,12);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, move.b */
            *RAM(m,S3K_RAM_CAMERA_MAX_Y_CHANGING)=0;delta=0;
        }
    } else {
        delta=(uint16_t)(delta-target);
        cpu_time(4,delta?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: sub.w, bne.s */
        if (!delta) {
            cpu_time(12,*RAM(m,S3K_RAM_CAMERA_MAX_Y_CHANGING)?10:8);                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if (!*RAM(m,S3K_RAM_CAMERA_MAX_Y_CHANGING)) cpu_time(12,16);            /* TONGARA-EXTRAS: 68000 time: clr.w, rts */
            if (!*RAM(m,S3K_RAM_CAMERA_MAX_Y_CHANGING)) return put_word(m,s->amount,0);
            cpu_time(4,12);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, move.b */
            *RAM(m,S3K_RAM_CAMERA_MAX_Y_CHANGING)=0;
        } else {
            cpu_time(8,distance!=96u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
            if (distance!=96u) rate=512;
            else {
                cpu_time(12,*RAM(m,S3K_RAM_FAST_V_SCROLL_FLAG)?10:8);               /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
                if (*RAM(m,S3K_RAM_FAST_V_SCROLL_FLAG)) rate=6144;
                else {
                    TRY(word(m,s->object+28,&velocity));
                    cpu_time(12,velocity&32768u?8:10);                              /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
                    if (velocity&32768u) cpu_time(4);                               /* TONGARA-EXTRAS: 68000 time: neg.w */
                    if (velocity&32768u) velocity=(uint16_t)(0u-velocity);
                    cpu_time(8,velocity>=2048u?10:8);                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
                    rate=velocity>=2048u?6144u:1536u;
                }
            }
        }
    }
    int up=s3k_signed16(delta)<0;uint32_t candidate;
    int capped=rate && (s3k_signed16(delta)>(int)(rate>>8) || s3k_signed16(delta)<-(int)(rate>>8));
    if (rate) cpu_time(8,8,s3k_signed16(delta)>(int)(rate>>8)?10:8);                /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, bgt.s */
    if (rate && s3k_signed16(delta)<=(int)(rate>>8)) cpu_time(8,capped?10:8);       /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
    if (rate && !capped) cpu_time(10);                                              /* TONGARA-EXTRAS: 68000 time: bra.s */
    if (!capped) cpu_time(4,4,8,4,up?12:10);                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.w, add.w, tst.w, bpl.w */
    if (!capped && up) cpu_time(10);                                                /* TONGARA-EXTRAS: 68000 time: bra.w */
    if (capped) {
        if (up) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(4,24,14,4);                                                        /* TONGARA-EXTRAS: 68000 time: ext.l, asl.l, add.l, swap */
        uint16_t step=up?(uint16_t)(0u-rate):rate;
        candidate=swap_words(position+((uint32_t)s3k_signed16(step)<<8));
    } else candidate=(uint16_t)(old+delta);
    uint16_t integer=(uint16_t)candidate;
    if (up) {
        TRY(word(m,s->bounds+4,&min));
        cpu_time(12,s3k_signed16(integer)<=s3k_signed16(min)?8:10);                 /* TONGARA-EXTRAS: 68000 time: cmp.w, bgt.s */
        if (s3k_signed16(integer)<=s3k_signed16(min)) cpu_time(8,s3k_signed16(integer)<=-256?8:10,12,10);/* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.s, and.w or move.w, bra.s */
        if (s3k_signed16(integer)<=s3k_signed16(min)) {
            if (s3k_signed16(integer)<=-256) integer&=wrap;else integer=min;
        }
    } else {
        TRY(word(m,s->bounds+6,&max));
        cpu_time(12,s3k_signed16(integer)>=s3k_signed16(max)?8:10);                 /* TONGARA-EXTRAS: 68000 time: cmp.w, blt.s */
        if (s3k_signed16(integer)>=s3k_signed16(max)) {
            uint16_t period=(uint16_t)(wrap+1u),before=integer;integer=(uint16_t)(integer-period);
            cpu_time(12,4,4,before<period?10:8,12);                                 /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, sub.w, bcs.s, move.w or sub.w */
            if (before>=period) cpu_time(10);                                       /* TONGARA-EXTRAS: 68000 time: bra.s */
            if (before<period) integer=max;
            else {old=(uint16_t)(old-period);position=(position&65535u)|((uint32_t)old<<16);TRY(put_word(m,s->position,old));}
        }
    }
    candidate=(candidate&0xffff0000u)|integer;candidate=swap_words(candidate);
    if (previous) *previous=old;
    cpu_time(8,4,4,14,24,8,12,12,competition?8:10);                                 /* TONGARA-EXTRAS: 68000 time: move.w, swap, move.l, sub.l, ror.l, move.w, move.l, tst.w, beq.s */
    if (competition) cpu_time(4,12,8);                                              /* TONGARA-EXTRAS: 68000 time: swap, and.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    uint32_t difference=candidate-position;difference=(difference>>8)|(difference<<24);
    TRY(put_word(m,s->amount,(uint16_t)difference));TRY(put_long(m,s->position,candidate));
    if (competition) TRY(put_word(m,s->position,(uint16_t)(candidate>>16)&wrap));
    return S3K_OK;
}

/* Hydrocity and IceCap foreground resize state machines (original FixBugs=0). */
S3kResult s3k_hcz1_resize(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *state=RAM(m,S3K_RAM_DYNAMIC_RESIZE_ROUTINE);
    uint16_t x=s3k_be16(RAM(m,S3K_RAM_CAMERA_X)),y=s3k_be16(RAM(m,S3K_RAM_CAMERA_Y));
    int restore=0;
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jmp */
    if (*state==0) cpu_time(16,x>=0x360u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (*state==0 && x<0x360u) cpu_time(16,y<0x3e0u?10:8);                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (*state==0 && x<0x360u && y>=0x3e0u) cpu_time(8,12,12,12,16);                /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, move.w, addq.b */
    if (*state==2) cpu_time(16,x>=0x360u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (*state==2 && x<0x360u) cpu_time(16,y>=0x3e0u?10:8);                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (*state==2 && x<0x360u && y<0x3e0u) cpu_time(16,10);                         /* TONGARA-EXTRAS: 68000 time: subq.b, bra.s */
    if (*state==2 && x>=0x360u) cpu_time(16,y<0x500u?10:8);                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (*state==2 && x>=0x360u && y>=0x500u) cpu_time(16,x<0x900u?10:8);            /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (*state==2 && x>=0x900u && y>=0x500u) cpu_time(16);                          /* TONGARA-EXTRAS: 68000 time: addq.b */
    if (*state==2 && ((x<0x360u && y<0x3e0u) || (x>=0x900u && y>=0x500u))) cpu_time(8,12,12,12);/* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    switch (*state) {
    case 0:
        if (x<0x360u && y>=0x3e0u) {
            s3k_put16(RAM(m,S3K_RAM_NORMAL_PALETTE+0x70),0xb80);
            s3k_put16(RAM(m,S3K_RAM_NORMAL_PALETTE+0x72),0x240);
            s3k_put16(RAM(m,S3K_RAM_NORMAL_PALETTE+0x74),0x220);*state=2;
        } break;
    case 2:
        if (x<0x360u) { if (y<0x3e0u) { *state=0;restore=1; } }
        else if (y>=0x500u && x>=0x900u) { *state=4;restore=1; }
        if (restore) {
            s3k_put16(RAM(m,S3K_RAM_NORMAL_PALETTE+0x70),0xcee);
            s3k_put16(RAM(m,S3K_RAM_NORMAL_PALETTE+0x72),0xace);
            s3k_put16(RAM(m,S3K_RAM_NORMAL_PALETTE+0x74),0x8a);
        } break;
    case 4:break;
    default:return S3K_UNMAPPED;
    }
    return S3K_OK;
}
S3kResult s3k_hcz2_resize(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *state=RAM(m,S3K_RAM_DYNAMIC_RESIZE_ROUTINE);
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jmp */
    if (*state==0) cpu_time(16,s3k_be16(RAM(m,S3K_RAM_CAMERA_X))<0xc00u?10:8);      /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (*state==0 && s3k_be16(RAM(m,S3K_RAM_CAMERA_X))>=0xc00u) cpu_time(16,16);    /* TONGARA-EXTRAS: 68000 time: st, addq.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (*state==0) { if (s3k_be16(RAM(m,S3K_RAM_CAMERA_X))>=0xc00u) { *RAM(m,S3K_RAM_AIZ_FG_5)=255;*state=2; } }
    else if (*state!=2) return S3K_UNMAPPED;
    return S3K_OK;
}
S3kResult s3k_icz1_resize(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *state=RAM(m,S3K_RAM_DYNAMIC_RESIZE_ROUTINE);uint16_t x=s3k_be16(RAM(m,S3K_RAM_CAMERA_X));
    uint16_t y=s3k_be16(RAM(m,S3K_RAM_CAMERA_Y));                                   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jmp */
    if (*state==0) cpu_time(16,x<0x3700u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (*state==0 && x>=0x3700u) cpu_time(16,y<0x68cu?10:8);                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (*state==0 && x>=0x3700u && y>=0x68cu) cpu_time(16,16);                      /* TONGARA-EXTRAS: 68000 time: st, addq.b */
    if (*state==2) cpu_time(16,x<0x3940u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (*state==2 && x>=0x3940u) cpu_time(16,16);                                   /* TONGARA-EXTRAS: 68000 time: st, addq.b */
    if (*state<=4u) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (*state==0) {
        if (x>=0x3700u && s3k_be16(RAM(m,S3K_RAM_CAMERA_Y))>=0x68cu) { *RAM(m,S3K_RAM_AIZ_FG_5)=255;*state=2; }
    } else if (*state==2) { if (x>=0x3940u) { *RAM(m,S3K_RAM_AIZ_FG_5)=255;*state=4; } }
    else if (*state!=4) return S3K_UNMAPPED;
    return S3K_OK;
}
S3kResult s3k_icz2_resize(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *state=RAM(m,S3K_RAM_DYNAMIC_RESIZE_ROUTINE);
    uint16_t x=s3k_be16(RAM(m,S3K_RAM_CAMERA_X)),y=s3k_be16(RAM(m,S3K_RAM_CAMERA_Y));   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jmp */
    if (*state==0) cpu_time(16,x<0x740u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (*state==0 && x>=0x740u) cpu_time(16,y>=0x400u?10:8);                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (*state==0 && x>=0x740u && y<0x400u) cpu_time(16,16);                        /* TONGARA-EXTRAS: 68000 time: move.w, addq.b */
    if (*state<=2u) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (*state==0) {
        if (s3k_be16(RAM(m,S3K_RAM_CAMERA_X))>=0x740u && s3k_be16(RAM(m,S3K_RAM_CAMERA_Y))<0x400u) {
            s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_X),0x740);*state=2;
        }
    } else if (*state!=2) return S3K_UNMAPPED;
    return S3K_OK;
}

/* Original MGZ1 falls through to MGZ2 when FixBugs=0. */
S3kResult s3k_mgz_resize(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *state=RAM(m,S3K_RAM_DYNAMIC_RESIZE_ROUTINE);
    uint16_t x=s3k_be16(RAM(m,S3K_RAM_CAMERA_X)),y=s3k_be16(RAM(m,S3K_RAM_CAMERA_Y));
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jmp */
    switch (*state) {
    case 0:
        cpu_time(12,8,y<0x600u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blo.s */
        if (y>=0x600u) cpu_time(8,y>=0x700u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (y>=0x600u && y<0x700u) cpu_time(16,x<0x3a00u?10:8);                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (y>=0x600u && y<0x700u && x>=0x3a00u) cpu_time(8,12,12,12,12,8,12,12,16);/* TONGARA-EXTRAS: 68000 time: move.w to addq.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (y>=0x600u && y<0x700u && x>=0x3a00u) {
            s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_Y),0x6a0);
            s3k_put16(RAM(m,S3K_RAM_CAMERA_TARGET_MIN_Y_POS),0x6a0);
            s3k_put16(RAM(m,S3K_RAM_CAMERA_MAX_Y),0x6a0);
            s3k_put16(RAM(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS),0x6a0);
            s3k_put16(RAM(m,S3K_RAM_CAMERA_MAX_X),0x3c80);
            s3k_put16(RAM(m,S3K_RAM_CAMERA_TARGET_MAX_X_POS),0x3c80);*state=2;
        } break;
    case 2:
        cpu_time(16,x<0x3a00u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (x<0x3a00u) cpu_time(12,16,16,8,12,12,16,16);                            /* TONGARA-EXTRAS: 68000 time: move.l to subq.b, rts */
        else cpu_time(8,12,x<0x3c80u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhi.s */
        if (x>=0x3a00u && x<0x3c80u) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if (x<0x3a00u) {
            s3k_put32(RAM(m,S3K_RAM_CAMERA_MIN_Y),0x1000);
            s3k_put32(RAM(m,S3K_RAM_CAMERA_TARGET_MIN_Y_POS),0x1000);
            s3k_put16(RAM(m,S3K_RAM_CAMERA_MAX_X),0x6000);
            s3k_put16(RAM(m,S3K_RAM_CAMERA_TARGET_MAX_X_POS),0x6000);*state=0;
        } else if (x>=0x3c80u) {
            s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_X),0x3c80);
            s3k_put16(RAM(m,S3K_RAM_CAMERA_TARGET_MIN_X_POS),0x3c80);
            uint32_t object;uint16_t counter;int found;
            cpu_time(12,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr AllocateObject */
            TRY(s3k_allocate_object(m,&object,&counter,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if (found) cpu_time(20,16,16);                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
            cpu_time(16,16);                                                        /* TONGARA-EXTRAS: 68000 time: addq.b, rts */
            if (found) {
                s3k_put32(RAM(m,object),S3K_ROM_MGZ_END_BOSS);
                s3k_put16(RAM(m,object+16),0x3d20);s3k_put16(RAM(m,object+20),0x668);
            }
            *state=4;
        } break;
    case 4:
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        break;
    default:return S3K_UNMAPPED;
    }
    return S3K_OK;
}

S3kResult s3k_lbz2_resize(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *state=RAM(m,S3K_RAM_DYNAMIC_RESIZE_ROUTINE);
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jmp */
    if (*state==2) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if (*state==2) return S3K_OK;
    if (*state!=0) return S3K_UNMAPPED;
    int left=s3k_be16(RAM(m,S3K_RAM_CAMERA_X))<0x3bc0u,high=s3k_be16(RAM(m,S3K_RAM_CAMERA_Y))<0x500u;   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,left?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (!left) cpu_time(16,high?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (left || high) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (s3k_be16(RAM(m,S3K_RAM_CAMERA_X))<0x3bc0u || s3k_be16(RAM(m,S3K_RAM_CAMERA_Y))<0x500u) return S3K_OK;
    *state=2;
    cpu_time(16,12,8,20);                                                           /* TONGARA-EXTRAS: 68000 time: addq.b, lea, lea, jsr Queue_Kos */
    TRY(s3k_queue_kos(m,S3K_ROM_LBZ2_DEATH_EGG_BLOCKS,S3K_RAM_BLOCK_TABLE));
    cpu_time(12,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
    TRY(s3k_queue_kos(m,S3K_ROM_LBZ2_DEATH_EGG_CHUNKS,0xffff0000u));
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,S3K_ROM_LBZ2_DEATH_EGG_ART,0));
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,S3K_ROM_LBZ2_DEATH_EGG_ART2,S3K_TILE_EXPLOSION*32u));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

S3kResult s3k_do_resize_events(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint16_t stage=s3k_be16(RAM(m,S3K_RAM_ZONE_ACT));uint8_t act=(uint8_t)stage;
    uint16_t rotated=(uint16_t)((stage&0xff00u)|(act>>1)|(act<<7&255u));
    /* Original FixBugs=0 mask also aliases competition and bonus stage entries. */
    unsigned index=((rotated>>6)&0x3eu)/2u;
    cpu_time(4,12,8,18,8,14,22);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, move.w, ror.b, lsr.w, andi.w, move.w, jsr */
    switch (index) {
    case 0:TRY(s3k_aiz1_resize(m));break;
    case 1:TRY(s3k_aiz2_resize(m));break;
    case 2:TRY(s3k_hcz1_resize(m));break;
    case 3:TRY(s3k_hcz2_resize(m));break;
    case 4:case 5:TRY(s3k_mgz_resize(m));break;
    case 6:case 7:cpu_time(16);break;                                               /* TONGARA-EXTRAS: 68000 time: CNZ1_Resize and CNZ2_Resize: rts */
    case 10:TRY(s3k_icz1_resize(m));break;
    case 11:TRY(s3k_icz2_resize(m));break;
    case 12:cpu_time(16);break;                                                     /* TONGARA-EXTRAS: 68000 time: LBZ1_Resize: rts */
    case 13:TRY(s3k_lbz2_resize(m));break;
    case 8:case 9:cpu_time(16);break;                                               /* TONGARA-EXTRAS: 68000 time: FBZ1_Resize, FBZ2_Resize: rts */
    case 14:case 15:cpu_time(16);break;                                             /* TONGARA-EXTRAS: 68000 time: No_Resize (MHZ1 and MHZ2): rts */
    case 18:case 19:cpu_time(16);break;                                             /* TONGARA-EXTRAS: 68000 time: No_Resize (LRZ1 and LRZ2): rts */
    case 16:case 17:cpu_time(16);break;                                             /* TONGARA-EXTRAS: 68000 time: SOZ1 and SOZ2: No_Resize: rts */
    case 22:case 23:cpu_time(16);break;                                             /* TONGARA-EXTRAS: 68000 time: No_Resize (DEZ1 and DEZ2): rts */
    case 20:case 21:cpu_time(16);break;                                             /* TONGARA-EXTRAS: 68000 time: No_Resize (SSZ1 and SSZ2): rts */
    case 24:case 25:cpu_time(16);break;                                             /* TONGARA-EXTRAS: 68000 time: No_Resize (DDZ1 and DDZ2): rts */
    case 28:case 29:case 30:case 31:case 32:case 33:case 34:case 35:case 36:case 37:cpu_time(16);break;/* TONGARA-EXTRAS: 68000 time: No_Resize (the competition stages): rts */
    default:break; /* CNZ, FBZ, LBZ1 and No_Resize return without stage writes. */
    }
    uint16_t target=s3k_be16(RAM(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS));
    uint16_t maximum=s3k_be16(RAM(m,S3K_RAM_CAMERA_MAX_Y));
    uint16_t y=s3k_be16(RAM(m,S3K_RAM_CAMERA_Y));
    cpu_time(4,12,12,target==maximum?10:8);                                         /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, beq.s */
    if (target==maximum) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (target!=maximum) cpu_time(target>maximum?10:8);                             /* TONGARA-EXTRAS: 68000 time: bcc.s */
    if (target==maximum) return S3K_OK;
    if (target<maximum) {
        cpu_time(4,12,12,y>target?8:10);                                            /* TONGARA-EXTRAS: 68000 time: neg.w, move.w, cmp.w, bls.s */
        if (y>target) cpu_time(12,20);                                              /* TONGARA-EXTRAS: 68000 time: move.w, andi.w */
        if (y>target) maximum=y&0xfffeu;
        maximum=(uint16_t)(maximum-2u);
    } else {
        cpu_time(12,8,12,(uint16_t)(y+8u)>=maximum?8:10);                           /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blo.s */
        if ((uint16_t)(y+8u)>=maximum) cpu_time(16,*RAM(m,S3K_RAM_PLAYER_1+42)&2u?8:10);/* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if ((uint16_t)(y+8u)>=maximum && (*RAM(m,S3K_RAM_PLAYER_1+42)&2u)) cpu_time(4,4);/* TONGARA-EXTRAS: 68000 time: add.w, add.w */
        unsigned step=((uint16_t)(y+8u)>=maximum && (*RAM(m,S3K_RAM_PLAYER_1+42)&2u))?8u:2u;
        maximum=(uint16_t)(maximum+step);
    }
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: add.w, move.b, rts */
    s3k_put16(RAM(m,S3K_RAM_CAMERA_MAX_Y),maximum);*RAM(m,S3K_RAM_CAMERA_MAX_Y_CHANGING)=1;
    return S3K_OK;
}

S3kResult s3k_deform_bg_layer(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,*RAM(m,S3K_RAM_DEFORM_LOCK)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (*RAM(m,S3K_RAM_DEFORM_LOCK)) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,S3K_RAM_DEFORM_LOCK)) return S3K_OK;
    cpu_time(16,16,16,16,12,s3k_be16(RAM(m,S3K_RAM_COMPETITION))?10:12);            /* TONGARA-EXTRAS: 68000 time: clr.w four times, tst.w, bne.w */
    s3k_put16(RAM(m,S3K_RAM_CAMERA_RAM),0);s3k_put16(RAM(m,S3K_RAM_V_SCROLL_AMOUNT),0);
    s3k_put16(RAM(m,S3K_RAM_H_SCROLL_AMOUNT_P2),0);s3k_put16(RAM(m,S3K_RAM_V_SCROLL_AMOUNT_P2),0);
    int competition=s3k_be16(RAM(m,S3K_RAM_COMPETITION))!=0;
    S3kCameraTracking track={S3K_RAM_PLAYER_1,S3K_RAM_CAMERA_X,S3K_RAM_CAMERA_MIN_X,S3K_RAM_CAMERA_RAM,S3K_RAM_H_SCROLL_FRAME_OFFSET,S3K_RAM_POSITION_TABLE};
    cpu_time(12,*RAM(m,S3K_RAM_SCROLL_LOCK)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!*RAM(m,S3K_RAM_SCROLL_LOCK)) {
        if (!competition) cpu_time(8,12,*RAM(m,S3K_RAM_SCROLL_FORCE_POSITIONS)?8:10);/* TONGARA-EXTRAS: 68000 time: lea, tst.b, beq.s */
        if (!competition && *RAM(m,S3K_RAM_SCROLL_FORCE_POSITIONS)) cpu_time(16,16,8);/* TONGARA-EXTRAS: 68000 time: move.b, move.w, lea */
        if (!competition) cpu_time(8,8,8,8,8,18);else cpu_time(8,8,8,8,8,8,18);     /* TONGARA-EXTRAS: 68000 time: lea five or six times, bsr.w */
        if (!competition && *RAM(m,S3K_RAM_SCROLL_FORCE_POSITIONS)) {
            *RAM(m,S3K_RAM_SCROLL_FORCE_POSITIONS)=0;s3k_put16(RAM(m,S3K_RAM_H_SCROLL_FRAME_OFFSET),0);
            track.object=S3K_RAM_SCROLL_FORCED_X_POS-16u;
        }
        if (competition) TRY(s3k_move_camera_x_2p(m,&track,NULL));else TRY(s3k_move_camera_x(m,&track,NULL));
        track.position=S3K_RAM_CAMERA_Y;track.amount=S3K_RAM_V_SCROLL_AMOUNT;
        uint16_t distance=s3k_be16(RAM(m,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==2u?S3K_RAM_DISTANCE_FROM_TOP_P2:S3K_RAM_DISTANCE_FROM_TOP));
        cpu_time(8,8,8,12,16,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==2u?8:10);        /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, move.w, cmpi.w, bne.s */
        if (s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==2u) cpu_time(12);                 /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w */
        TRY(s3k_move_camera_y(m,&track,distance,NULL));
    }
    if (competition) cpu_time(12,*RAM(m,S3K_RAM_SCROLL_LOCK_P2)?10:8);              /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (competition && !*RAM(m,S3K_RAM_SCROLL_LOCK_P2)) {
        cpu_time(8,8,8,8,8,8,18);                                                   /* TONGARA-EXTRAS: 68000 time: lea six times, bsr.w */
        track=(S3kCameraTracking){S3K_RAM_PLAYER_2,S3K_RAM_CAMERA_X_POS_P2,S3K_RAM_CAMERA_MIN_X_POS_P2,S3K_RAM_H_SCROLL_AMOUNT_P2,S3K_RAM_H_SCROLL_FRAME_OFFSET_P2,S3K_RAM_STAT_TABLE};
        TRY(s3k_move_camera_x_2p(m,&track,NULL));track.position=S3K_RAM_CAMERA_Y_POS_P2;track.amount=S3K_RAM_V_SCROLL_AMOUNT_P2;
        cpu_time(8,8,8,12,18);                                                      /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, move.w, bsr.w */
        TRY(s3k_move_camera_y(m,&track,s3k_be16(RAM(m,S3K_RAM_DISTANCE_FROM_TOP_P2)),NULL));
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w */
    return s3k_do_resize_events(m);
}
