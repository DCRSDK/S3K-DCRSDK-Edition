/* Sky Sanctuary MTZ recreation: delayed paired laser projectiles. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void put(S3kMemory *m,uint32_t a,uint16_t n){s3k_put16(R(a),n);}
/* sub_7AEB0: nested signed-word sine products retain original truncation. */
S3kResult s3k_ssz_mtz_orb_formation(S3kMemory *m,uint32_t a,uint32_t parent,uint16_t incoming_scale){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=R(a),*p=R(parent);int32_t sine,cosine;
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: sub_7AEB0: move.b, jsr GetSineCosine */
    TRY(s3k_sine_cosine(&m->rom,o[47],&sine,&cosine));
    cpu_time(4,4,12);                                                               /* TONGARA-EXTRAS: 68000 time: move.w, moveq, move.b */
    cpu_muls((int16_t)p[56],0);                                                     /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(4,4,12,12,p[59]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.b, tst.b, beq.s */
    if(p[59])cpu_time(8);                                                           /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_muls((int16_t)sine,0);                                                      /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(12,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.b, jsr GetSineCosine */
    int16_t first=s3k_signed16((uint16_t)(sine*p[56]));uint16_t vertical=(uint16_t)(sine*s3k_signed16(p[59]?16u:(uint16_t)((incoming_scale&0xff00u)|p[58])));uint16_t centre=w(m,a+62u);
    TRY(s3k_sine_cosine(&m->rom,o[46],&sine,&cosine));
    cpu_muls((int16_t)sine,0);                                                      /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(4,4,12);                                                               /* TONGARA-EXTRAS: 68000 time: swap, add.w, move.w */
    cpu_muls((int16_t)cosine,0);                                                    /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(4,12,12,12,12,p[59]?8:10);                                             /* TONGARA-EXTRAS: 68000 time: swap, move.w, move.w, move.b, tst.b, beq.s */
    if(p[59])cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr GetSineCosine */
    uint32_t product=(uint32_t)((int32_t)first*sine);put(m,a+16u,(uint16_t)((product>>16)+centre));product=(uint32_t)((int32_t)first*cosine);put(m,a+58u,(uint16_t)(product>>16));
    TRY(s3k_sine_cosine(&m->rom,p[59]?o[66]:o[65],&sine,&cosine));
    cpu_muls((int16_t)sine,0);                                                      /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(4,4,12,16,12,p[59]?10:8);                                              /* TONGARA-EXTRAS: 68000 time: swap, add.w, move.w, addq.b, tst.b, bne.s */
    if(!p[59])cpu_time(16,16);                                                      /* TONGARA-EXTRAS: 68000 time: addq.b, rts */
    else cpu_time(16,p[59]==255?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_7AF2A: cmpi.b, beq.s */
    if(p[59]==255){                                                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,o[66]>=64?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_7AF4C: cmpi.b, bhs.s */
        if(o[66]<64)cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: addq.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(p[59]&&p[59]!=255)cpu_time(16,p[59]==128?8:10);                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if(p[59]==128){                                                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,(uint8_t)(o[66]-2u)&128u?8:10);                                 /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
        if((uint8_t)(o[66]-2u)&128u)cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: clr.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(p[59]&&p[59]!=255&&(p[59]!=128||((uint8_t)(o[66]-2u)&128u)))cpu_time(16);    /* TONGARA-EXTRAS: 68000 time: loc_7AF44: move.b */
    if(p[59])cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
    product=(uint32_t)((int32_t)s3k_signed16(vertical)*sine);put(m,a+20u,(uint16_t)((product>>16)+w(m,a+48u)));o[46]+=4;
    if(!p[59]){o[65]+=8;return S3K_OK;}
    if(p[59]==255){if(o[66]<64)o[66]+=2;return S3K_OK;}
    if(p[59]==128){o[66]-=2;if(!(o[66]&128u))return S3K_OK;o[66]=0;}
    p[59]=0;return S3K_OK;
}
/* sub_7AF5A: source depth frame and priority bands. */
S3kResult s3k_ssz_mtz_orb_depth(S3kMemory *m,uint32_t a){
    if(!m)return S3K_BAD_ARGUMENT;
    int16_t depth=s3k_signed16(w(m,a+58u));uint8_t frame;uint16_t priority;
    cpu_time(12,depth<0?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: sub_7AF5A: move.w, bmi.s */
    cpu_time(8,depth>=0?(depth<12?10:8):(depth<-12?10:8),16,16,16);                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s, move.b, move.w, rts */
    if(depth>=12){frame=0;priority=0x80;}else if(depth>=0){frame=1;priority=0x100;}else if(depth>=-12){frame=1;priority=0x300;}else{frame=2;priority=0x380;}
    *R(a+34u)=frame;put(m,a+8u,priority);return S3K_OK;
}
S3kResult s3k_ssz_mtz_laser_timer(S3kMemory *m,uint32_t a){
    if(!m)return S3K_BAD_ARGUMENT;
    put(m,0xfffffafcu,(uint16_t)(w(m,0xfffffafcu)-1u));
    cpu_time(20,w(m,0xfffffafcu)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: sub_7AB56: subi.w, bne.s */
    if(!w(m,0xfffffafcu))cpu_time(12,*R(a+49u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(w(m,0xfffffafcu)||!*R(a+49u))cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(!w(m,0xfffffafcu)&&*R(a+49u))cpu_time(16,16,16,8,20);                        /* TONGARA-EXTRAS: 68000 time: subq.b, move.b, move.w, lea, jsr CreateChild1_Normal */
    if(w(m,0xfffffafcu)||!*R(a+49u))return S3K_OK;
    --*R(a+49u);*R(a+51u)=16;put(m,0xfffffafcu,30);uint32_t table=0x7ab80;unsigned made;TRY(s3k_create_child1_normal(m,a,&table,&made));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static void boss_move(S3kMemory *m){
    cpu_time(18,16,16,12,4,24,8,12,4,24,8,16,16,16);                                /* TONGARA-EXTRAS: 68000 time: bsr.w Boss_MoveObject, move.l to rts */
    for(unsigned i=0;i<2;++i){uint32_t pos=0xfffffaf0u+4u*i;int32_t delta=s3k_signed16(w(m,0xfffffaf8u+2u*i))*256;s3k_put32(R(pos),s3k_be32(R(pos))+(uint32_t)delta);}}
/* Movement portion of the original parent states, before damage/draw leaves. */
S3kResult s3k_ssz_mtz_parent_motion(S3kMemory *m,uint32_t a){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=R(a);uint32_t x=0xfffffaf0u,y=0xfffffaf4u,vx=0xfffffaf8u,vy=0xfffffafau;int bob=1;
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: loc_7A7E2: moveq, move.b, move.w, jmp */
    switch(o[38]){
    case 0:boss_move(m);
        cpu_time(20,16,w(m,y)>=0x420?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_7A800: move.w, cmpi.w, blo.s */
        if(w(m,y)>=0x420){                                                          /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,16,16,20,20,12,12,w(m,0xffffb010u)>=w(m,x)?8:10);           /* TONGARA-EXTRAS: 68000 time: addq.b, move.w, move.w, bclr, bclr, move.w, cmp.w, blo.s */
            if(w(m,0xffffb010u)>=w(m,x))cpu_time(16,20,20);                         /* TONGARA-EXTRAS: 68000 time: move.w, bset, bset */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        put(m,a+20u,w(m,y));bob=0;if(w(m,y)>=0x420){o[38]+=2;put(m,vy,0);put(m,vx,0xff00);o[46]&=127;o[4]&=254;if(w(m,0xffffb010u)>=w(m,x)){put(m,vx,0x100);o[46]|=128;o[4]|=1;}}break;
    case 2:boss_move(m);
        int left=!(o[46]&128u),turn=left?w(m,x)<0x1680:w(m,x)>=0x1780,was=o[46]&64; /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,left?8:10,16);                                                  /* TONGARA-EXTRAS: 68000 time: loc_7A874: btst, bne.s, cmpi.w */
        if(left)cpu_time(w(m,x)>=0x1680?10:8);                                      /* TONGARA-EXTRAS: 68000 time: bhs.s */
        else cpu_time(w(m,x)<0x1780?10:8);                                          /* TONGARA-EXTRAS: 68000 time: blo.s */
        if(turn){                                                                   /* TONGARA-EXTRAS: 68000 time */
            cpu_time(20,16,20,20,was?8:10);                                         /* TONGARA-EXTRAS: 68000 time: bchg, move.w, bset or bclr, bset, beq.s */
            if(was){                                                                /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,16);                                                    /* TONGARA-EXTRAS: 68000 time: addq.b, move.w */
                if(left)cpu_time(10);                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if((!(o[46]&128u)&&w(m,x)<0x1680)||((o[46]&128u)&&w(m,x)>=0x1780)){int prior=o[46]&64;o[46]^=128;put(m,vx,(o[46]&128u)?0x100:0xff00);o[4]=(uint8_t)((o[4]&254u)|((o[46]&128u)?1u:0u));o[46]|=64;if(prior){o[38]+=2;put(m,vy,0xff00);}}break;
    case 4:boss_move(m);
        cpu_time(16,w(m,y)>=0x3f0?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_7A8F4: cmpi.w, bhs.s */
        if(w(m,y)<0x3f0)cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16,(o[46]&128u)?10:8,16);                                          /* TONGARA-EXTRAS: 68000 time: loc_7A906: btst, bne.s, cmpi.w */
        if(!(o[46]&128u)){                                                          /* TONGARA-EXTRAS: 68000 time */
            cpu_time(w(m,x)>=0x1700?10:8);                                          /* TONGARA-EXTRAS: 68000 time: bhs.s */
            if(w(m,x)<0x1700)cpu_time(16,10);                                       /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(w(m,x)<0x1700?10:8);                                           /* TONGARA-EXTRAS: 68000 time: blo.s */
            if(w(m,x)>=0x1700)cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(w(m,y)<0x3f0)put(m,vy,0);
        if((!(o[46]&128u)&&w(m,x)<0x1700)||((o[46]&128u)&&w(m,x)>=0x1700))put(m,vx,0);
        cpu_time(12,12,(w(m,vx)|w(m,vy))?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_7A92C: move.w, or.w, bne.s */
        if(!(w(m,vx)|w(m,vy)))cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: addq.b */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s loc_7A8DA */
        if(!(w(m,vx)|w(m,vy)))o[38]+=2;
        break;
    case 6:
        cpu_time(16,o[56]<0x68?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_7A93C: cmpi.b, bhs.s */
        if(o[56]<0x68){                                                             /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,16,10);                                                     /* TONGARA-EXTRAS: 68000 time: addq.b, addq.b, bra.s */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,o[58]==1u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
            if(o[58]==1u)cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: addq.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s loc_7A8DA */
        if(o[56]<0x68){++o[56];++o[58];}else{--o[58];if(!o[58])o[38]+=2;}break;
    case 8:
        cpu_time(16,o[56]>=0x27?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_7A95A: cmpi.b, blo.s */
        if(o[56]>=0x27){                                                            /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,10);                                                        /* TONGARA-EXTRAS: 68000 time: subq.b, bra.s */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,16,(uint8_t)(o[58]+1u)<0x27u?10:8);                         /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, blo.s */
            if((uint8_t)(o[58]+1u)>=0x27u)cpu_time(16,16,20);                       /* TONGARA-EXTRAS: 68000 time: move.w, move.b, bclr */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_7A8DA */
        if(o[56]>=0x27)--o[56];else{++o[58];if(o[58]>=0x27){put(m,vy,0x100);o[38]=0;o[46]&=191;}}break;
    case 10:
        cpu_time(12,o[58]?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_7A98A: tst.b, beq.s */
        if(o[58])cpu_time(16,10);                                                   /* TONGARA-EXTRAS: 68000 time: subq.b, bra.s */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16,o[56]>=0x27?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_7A99C: cmpi.b, blo.s */
        if(o[56]>=0x27)cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: subq.b */
        if(o[58])--o[58];else o[59]=255;if(o[56]>=0x27)--o[56];boss_move(m);
        cpu_time(16,w(m,y)>=0x3b0?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(w(m,y)<0x3b0)cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,o[48]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_7A9BA: tst.b, bne.s */
        if(!o[48]){                                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,o[59]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
            if(o[59])cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: addq.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_7A8DA */
        if(w(m,y)<0x3b0)put(m,vy,0);
        if(!o[48]){if(o[59])o[59]=128;o[38]+=2;}break;
    case 12:
        cpu_time(12,o[60]?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_7A9D4: tst.b, beq.s */
        if(o[60]){                                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,o[59]?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if(!o[59]){                                                             /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,o[58]>=0x27?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
                if(o[58]<0x27)cpu_time(16,10);                                      /* TONGARA-EXTRAS: 68000 time: addq.b, bra.s */
                else cpu_time(16,16,20,10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.b, bclr, bra.s */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,16,20,16,(o[46]&128u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_7AA02: move.w, move.w, bclr, btst, beq.s */
            if(o[46]&128u)cpu_time(16,20);                                          /* TONGARA-EXTRAS: 68000 time: move.w, bset */
            cpu_time(16,16,20,16);                                                  /* TONGARA-EXTRAS: 68000 time: loc_7AA28: move.b, move.b, bclr, move.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7AA40: bra.w loc_7A8DA */
        if(o[60]){if(!o[59]){if(o[58]<0x27)++o[58];else{put(m,vy,0x100);o[38]=0;o[46]&=191;}}}else{put(m,vy,0xfe80);put(m,vx,0xff00);o[4]&=254;if(o[46]&128u){put(m,vx,0x100);o[4]|=1;}o[38]=14;o[50]=0;o[46]&=191;o[51]=0;}break;
    case 14:
        cpu_time(12,o[51]?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_7AA44: tst.b, beq.s */
        if(o[51])cpu_time(16,10);                                                   /* TONGARA-EXTRAS: 68000 time: subq.b, bra.w loc_7A8E4 */
        if(o[51]){--o[51];bob=0;break;}
        cpu_time(4,12,14,14);                                                       /* TONGARA-EXTRAS: 68000 time: loc_7AA52: moveq, move.b, move.w, jmp */
        switch(o[50]){
        case 0:boss_move(m);
            cpu_time(16,w(m,y)>=0x3b0?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_7AA66: cmpi.w, bhs.s */
            if(w(m,y)<0x3b0)cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(16,(o[46]&128u)?10:8,16);                                      /* TONGARA-EXTRAS: 68000 time: loc_7AA78: btst, bne.s, cmpi.w */
            if(!(o[46]&128u)){                                                      /* TONGARA-EXTRAS: 68000 time */
                cpu_time(w(m,x)>=0x16a0?10:8);                                      /* TONGARA-EXTRAS: 68000 time: bhs.s */
                if(w(m,x)<0x16a0)cpu_time(16,16,16,16,20,10);                       /* TONGARA-EXTRAS: 68000 time: addq.b, move.w, move.b, move.w, bset, bra.s */
            }else{                                                                  /* TONGARA-EXTRAS: 68000 time */
                cpu_time(w(m,x)<0x1760?10:8);                                       /* TONGARA-EXTRAS: 68000 time: blo.s */
                if(w(m,x)>=0x1760)cpu_time(16,16,16,16,20);                         /* TONGARA-EXTRAS: 68000 time: addq.b, move.w, move.b, move.w, bclr */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: loc_7AACA: bra.w loc_7A8DA */
            if(w(m,y)<0x3b0)put(m,vy,0);
            if((!(o[46]&128u)&&w(m,x)<0x16a0)||((o[46]&128u)&&w(m,x)>=0x1760)){o[50]+=2;put(m,vy,0x180);o[49]=3;put(m,0xfffffafcu,30);o[4]=(uint8_t)((o[4]&254u)|((o[46]&128u)?0u:1u));}break;
        case 2:boss_move(m);
            cpu_time(16,w(m,y)>=0x420?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_7AACE: cmpi.w, blo.s */
            if(w(m,y)>=0x420){                                                      /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,16,20,10);                                              /* TONGARA-EXTRAS: 68000 time: move.w, addq.b, bchg, bra.s */
            }else{                                                                  /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,(o[46]&128u)?10:8,16);                                  /* TONGARA-EXTRAS: 68000 time: loc_7AAEC: btst, bne.s, cmpi.w */
                if(!(o[46]&128u)){                                                  /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(w(m,x)>=0x1680?10:8);                                  /* TONGARA-EXTRAS: 68000 time: bhs.s */
                    if(w(m,x)<0x1680)cpu_time(16,10);                               /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
                }else{                                                              /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(w(m,x)<0x1780?10:8);                                   /* TONGARA-EXTRAS: 68000 time: blo.s */
                    if(w(m,x)>=0x1780)cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: move.w */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if(w(m,y)>=0x420){put(m,vy,0xfe80);o[50]+=2;o[46]^=128;}else if((!(o[46]&128u)&&w(m,x)<0x1680)||((o[46]&128u)&&w(m,x)>=0x1780))put(m,vx,0);
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: loc_7AB12: bsr.w sub_7AB56 */
            TRY(s3k_ssz_mtz_laser_timer(m,a));
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.w loc_7A8DA */
            break;
        case 4:boss_move(m);
            cpu_time(16,w(m,y)>=0x3f0?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_7AB1A: cmpi.w, bhs.s */
            if(w(m,y)<0x3f0){                                                       /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,16,(o[46]&128u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: move.w, btst, bne.s */
                if(!(o[46]&128u))cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: move.w */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,w(m,y)>=0x3b0?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_7AB3A: cmpi.w, bhs.s */
            if(w(m,y)<0x3b0)cpu_time(16,16);                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.b */
            if(w(m,y)<0x3f0)put(m,vx,(o[46]&128u)?0x100:0xff00);
            if(w(m,y)<0x3b0){put(m,vy,0);o[50]=0;}
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: loc_7AB4E: bsr.w sub_7AB56 */
            TRY(s3k_ssz_mtz_laser_timer(m,a));
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.w loc_7A8DA */
            break;
        default:return S3K_UNMAPPED;
        }break;
    default:return S3K_UNMAPPED;
    }
    if(bob){
        cpu_time(20,18,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_7A8DA: move.w, bsr.w sub_7A85A, move.b, jsr GetSineCosine */
        put(m,a+16u,w(m,x));int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,o[29],&sine,&cosine));
        cpu_time(18,12,12,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: asr.w, add.w, move.w, addq.b, rts */
        int16_t offset=(int16_t)(sine>=0?sine/64:-((-sine+63)/64));put(m,a+20u,(uint16_t)(w(m,y)+offset));o[29]+=4;}return S3K_OK;
}
static void face_player(S3kMemory *m,uint32_t a){uint16_t dx=(uint16_t)(w(m,0xffffb010u)-w(m,a+16u));
    cpu_time(12,12,(dx&0x8000u)?8:10,20,16);                                        /* TONGARA-EXTRAS: 68000 time: sub_7B0A8: move.w, sub.w, bpl.s, bclr or bset, rts */
    *R(a+4u)=(uint8_t)((*R(a+4u)&254u)|((dx&0x8000u)?0u:1u));}
static S3kResult orb_contact(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user){
    uint8_t *o=R(a);unsigned contact=o[41];
    cpu_time(4,12,contact?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: sub_7B0C2: moveq, move.b, bne.s */
    if(!contact){                                                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,*R(0xfffffa88u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(!*R(0xfffffa88u))cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(!contact){if(!*R(0xfffffa88u))return S3K_OK;}
    else{o[41]=0;uint32_t p=(contact&2u)?0xffffb04au:0xffffb000u;
        cpu_time(16,8,4,14,12,*R(p+52u)?10:12);                                     /* TONGARA-EXTRAS: 68000 time: loc_7B0D2: clr.b, andi.b, add.w, movea.w, tst.b, bne.w */
        if(*R(p+52u))cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: jsr Check_PlayerAttack */
        if(*R(p+52u))return S3K_OK;
        int attack;TRY(s3k_check_player_attack(m,a,p,&attack));
        cpu_time(attack?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(!attack){                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr HurtCharacter_Directly */
            cpu_time(4,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: HurtCharacter_Directly: movea.l, movea.l, jsr HurtCharacter */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!attack)TRY(s3k_hurt_character(m,p,a,bus,user));
        if(!attack)cpu_time(4,16);                                                  /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
        }
    cpu_time(16,16,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_7B0F6: clr.b, move.b, move.b, move.b, rts */
    o[40]=0;o[34]=14;o[32]=6;o[5]=8;return S3K_OK;
}
/* Explicit incoming scale preserves the source byte-write dependency. */
S3kResult s3k_ssz_mtz_orb_step(S3kMemory *m,uint32_t a,uint16_t scale,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=R(a);uint32_t parent=s3k_be32(o+52);
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: loc_7AD8A: moveq, move.b, move.w, jmp */
    switch(o[5]){
    case 0:{const uint8_t *angles,*flags;TRY(s3k_rom_slice(&m->rom,0x7ae14,7,&angles));TRY(s3k_rom_slice(&m->rom,0x7ae1b,7,&flags));uint32_t target=a;
        cpu_time(4,4,4,10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_7ADA2: movea.l, moveq, moveq, bra.s */
        for(unsigned i=0;i<7;++i){
            if(i)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_7ADAA: jsr AllocateObject */
            if(i){uint16_t cursor;int found;TRY(s3k_allocate_object(m,&target,&cursor,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(!found)cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
            if(!found)return S3K_OK;}
            cpu_time(16,28,20,24,16,20,16,16,16,22,22,22,16,16,16,4,i<6u?10:14);    /* TONGARA-EXTRAS: 68000 time: loc_7ADB2: move.b to addq.w, dbf */
            if(i==6u)cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
           uint8_t *q=R(target);q[7]=32;s3k_put32(q+52,parent);s3k_put32(q,0x7ad8a);s3k_put32(q+12,0x186dac);put(m,target+10u,0x41f);q[4]|=4;put(m,target+8u,0x180);q[5]+=2;q[34]=0;q[46]=q[65]=angles[i];q[64]=flags[i];q[47]=64;q[40]=0x87;q[66]=0;}return S3K_OK;}
    case 2:{
        cpu_time(16,20,20,20,12,*R(parent+57u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_7AE22: movea.l, move.w, subi.w, move.w, tst.b, beq.s */
        if(*R(parent+57u)){uint16_t dx=(uint16_t)(w(m,0xffffb010u)-w(m,a+16u));
            cpu_time(16,20,16,16,16,16,8,12,12,(dx&0x8000u)?8:10);                  /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, addq.b, move.b, move.b, move.w, move.w, move.w, sub.w, bpl.s */
            if(dx&0x8000u)cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(16,w(m,a+16u)>=0x16a0?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if(w(m,a+16u)<0x16a0)cpu_time(8);                                       /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(16,w(m,a+16u)<0x1760?10:8);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
            if(w(m,a+16u)>=0x1760)cpu_time(8);                                      /* TONGARA-EXTRAS: 68000 time: move.w */
            (void)dx;}
        put(m,a+48u,(uint16_t)(w(m,parent+20u)-4u));put(m,a+62u,w(m,parent+16u));if(*R(parent+57u)){*R(parent+57u)=0;++*R(parent+48u);o[5]+=2;o[60]=60;o[32]=2;put(m,a+26u,0xfc00);uint16_t speed=((uint16_t)(w(m,0xffffb010u)-w(m,a+16u))&0x8000u)?0x80:0xff80;if(w(m,a+16u)<0x16a0)speed=0x80;if(w(m,a+16u)>=0x1760)speed=0xff80;o[4]=(uint8_t)((o[4]&254u)|((speed&0x8000u)?0u:1u));put(m,a+24u,speed);
            cpu_time(20,4,(speed&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: bclr, tst.w, bmi.s */
            if(!(speed&0x8000u))cpu_time(20);                                       /* TONGARA-EXTRAS: 68000 time: bset */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.w */
        }
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7AE9C: bsr.w sub_7AEB0 */
        TRY(s3k_ssz_mtz_orb_formation(m,a,parent,scale));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7AF5A */
        TRY(s3k_ssz_mtz_orb_depth(m,a));break;}
    case 4:
        cpu_time(12,(o[60]&128u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_7AFA4: tst.b, bmi.s */
        if(!(o[60]&128u)){                                                          /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,o[60]==0?8:10);                                             /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
            if(o[60]==0)cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7AFB6: jsr MoveSprite */
        if(!(o[60]&128u)){--o[60];if(o[60]&128u)o[40]=0xc6;}s3k_move_sprite((S3kObject *)(void *)o);put(m,a+26u,(uint16_t)(w(m,a+26u)-32u));
        cpu_time(20,16,s3k_signed16(w(m,a+26u))<0x180?10:8);                        /* TONGARA-EXTRAS: 68000 time: subi.w, cmpi.w, blt.s */
        if(s3k_signed16(w(m,a+26u))>=0x180)cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: move.w */
        if(s3k_signed16(w(m,a+26u))>=0x180)put(m,a+26u,0x180);
        cpu_time(12,(w(m,a+26u)&0x8000u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_7AFD0: tst.w, bmi.s */
        if(!(w(m,a+26u)&0x8000u)){                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,w(m,a+20u)<0x42c?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
            if(w(m,a+20u)>=0x42c)cpu_time(16,16,16,16,18);                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.b, addq.b, bsr.w sub_7B0A8 */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!(w(m,a+26u)&0x8000u)&&w(m,a+20u)>=0x42c){put(m,a+20u,0x42c);put(m,a+56u,0x42c);o[50]=1;o[5]+=2;face_player(m,a);}
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7AFF8: bsr.w sub_7B0C2 */
        TRY(orb_contact(m,a,bus,user));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7AFFC: lea, jsr Animate_Sprite */
        TRY(s3k_animate_sprite(&m->rom,(S3kObject *)(void *)o,0x7b21c,0));break;
    case 6:{
        cpu_time(12,(o[60]&128u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_7B02A: tst.b, bmi.s */
        if(!(o[60]&128u)){                                                          /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,o[60]==0?8:10);                                             /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
            if(o[60]==0)cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7B03C: bsr.w sub_7B0C2 */
        if(!(o[60]&128u)){--o[60];if(o[60]&128u)o[40]=0xda;}TRY(orb_contact(m,a,bus,user));
        cpu_time(16,o[34]!=8?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if(o[34]!=8)cpu_time(8,20);                                                 /* TONGARA-EXTRAS: 68000 time: loc_7AFFC: lea, jsr Animate_Sprite */
        if(o[34]!=8){TRY(s3k_animate_sprite(&m->rom,(S3kObject *)(void *)o,0x7b21c,0));break;}
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, jsr GetSineCosine */
        int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,o[50],&sine,&cosine));int n=-sine;int offset=n>=0?n/4:-((-n+3)/4);uint16_t y=(uint16_t)(w(m,a+56u)+offset);
        cpu_time(4,10,12,8,y<0x42c?8:10);                                           /* TONGARA-EXTRAS: 68000 time: neg.w, asr.w, add.w, cmpi.w, bhs.s */
        if(y<0x42c){                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,16,16,((uint8_t)(o[50]+1u)&1u)?8:10);                       /* TONGARA-EXTRAS: 68000 time: move.w, addq.b, btst, beq.s */
            if((uint8_t)(o[50]+1u)&1u){                                             /* TONGARA-EXTRAS: 68000 time */
                cpu_time(4,16,(o[4]&1u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: moveq, btst, beq.s */
                if(o[4]&1u)cpu_time(4);                                             /* TONGARA-EXTRAS: 68000 time: neg.w */
                cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: add.w */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,18);                                                        /* TONGARA-EXTRAS: 68000 time: loc_7B08C: move.w, bsr.w sub_7B0A8 */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(y<0x42c){put(m,a+20u,y);++o[50];if(o[50]&1u)put(m,a+16u,(uint16_t)(w(m,a+16u)+((o[4]&1u)?1:-1)));}else{put(m,a+20u,0x42c);face_player(m,a);
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: move.b */
            o[50]=1;}break;}
    case 8:
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7B116: moveq, jsr Play_SFX */
        TRY(s3k_play_sfx(m,0x77,bus,user));
        cpu_time(16,20,12);                                                         /* TONGARA-EXTRAS: 68000 time: movea.l, subi.b, jmp Delete_Current_Sprite */
        --*R(parent+48u);return s3k_delete_sprite(m,a);
    default:return S3K_UNMAPPED;
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a);
}
typedef struct {S3kZ80Bus bus;void *user;} MtzHost;
static S3kResult mtz_callback(void *user,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *count){(void)count;MtzHost *h=user;int handled;S3kResult r=s3k_ssz_mtz_boss_call(m,code,*a,h->bus,h->user,&handled);return r!=S3K_OK?r:handled?S3K_OK:S3K_UNMAPPED;}
static S3kResult child(S3kMemory *m,uint32_t a,uint32_t table){unsigned made;return s3k_create_child1_normal(m,a,&table,&made);}
static S3kResult mtz_damage(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user){
    uint8_t *o=R(a);
    cpu_time(18,16,o[38]>=16?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: sub_7AC06: bsr.w sub_7ACF2, cmpi.b, bhs.s */
    if(o[38]<16){                                                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,o[41]?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if(o[41])cpu_time(12,o[40]?10:8);                                           /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(o[38]>=16||(o[41]&&o[40]))cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if(o[38]<16){if(!o[41]){
        cpu_time(20,24,16,16,12,20);                                                /* TONGARA-EXTRAS: 68000 time: loc_7AD3A: move.l, move.l, st, clr.b, lea, jsr CreateChild1_Normal */
        s3k_put32(o,0x85668);s3k_put32(o+52,0x7ac7a);*R(0xfffffa88u)=255;o[56]=0;uint32_t last;uint16_t cursor;int found;
        cpu_uncounted(1);                                                           /* TONGARA-EXTRAS: the port finding a1; the 68000 makes no such call */
        S3kResult e=s3k_allocate_object_after(m,a,&last,&cursor,&found);
        cpu_uncounted(0);                                                           /* TONGARA-EXTRAS: counted again */
        TRY(e);
        TRY(child(m,a,0x83fee));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp BossDefeated */
        if(found)*R(last+44u)=4;
        TRY(s3k_boss_defeated(m,a,0,bus,user));}
        else if(!o[40]){
            cpu_time(12,o[28]?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if(!o[28])cpu_time(16,4,20);                                            /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
            if(!o[28]){o[28]=32;TRY(s3k_play_sfx(m,0x6e,bus,user));}
            cpu_time(4,16,(o[28]&1u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_7AD1A: moveq, btst, bne.s */
            if(!(o[28]&1u))cpu_time(8);                                             /* TONGARA-EXTRAS: 68000 time: addi.w */
            cpu_time(18,8,12,12);                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7AD6A, lea, lea, jmp CopyWordData_3 */
            TRY(s3k_copy_word_data(m,0x7ad78,0x7ad7eu+((o[28]&1u)?0u:4u),3));
            cpu_time(16,o[28]==1u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
            if(o[28]==1u)cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            --o[28];if(!o[28])o[40]=15;}}
    cpu_time(16,o[28]==31?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if(o[28]==31){                                                                  /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,8,20,20,12,o[60]?8:10);                                         /* TONGARA-EXTRAS: 68000 time: st, lea, andi.b, ori.b, tst.b, beq.s */
        if(o[60])cpu_time(16,16,16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.w, subq.b, move.w */
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_7AC42: move.w, rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(o[28]==31){o[57]=255;*R(0xfffffa84u)=(uint8_t)((*R(0xfffffa84u)&240u)|5u);if(o[60]){o[38]=10;put(m,0xfffffafau,0xfe80);--o[60];put(m,0xfffffaf8u,0);}put(m,0xfffffaf8u,0);return S3K_OK;}
    cpu_time(16,*R(0xffffb005u)==4?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_7AC4A: cmpi.b, beq.s */
    if(*R(0xffffb005u)!=4)cpu_time(16,*R(0xffffb04fu)==4?8:10);                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if(*R(0xffffb005u)==4||*R(0xffffb04fu)==4)cpu_time(8,12,8,8,(*R(0xfffffa84u)&15u)==4u?10:8);/* TONGARA-EXTRAS: 68000 time: loc_7AC5A: lea, move.b, andi.b, cmpi.b, beq.s */
    if((*R(0xffffb005u)==4||*R(0xffffb04fu)==4)&&(*R(0xfffffa84u)&15u)!=4u)cpu_time(20,20);/* TONGARA-EXTRAS: 68000 time: andi.b, ori.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(*R(0xffffb005u)==4||*R(0xffffb04fu)==4){*R(0xfffffa84u)=(uint8_t)((*R(0xfffffa84u)&240u)|4u);}return S3K_OK;
}
S3kResult s3k_ssz_mtz_boss_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    uint32_t continuation=s3k_be32(R(a+52u));
    *handled=((code==0x8488au||code==0x85668u)&&(continuation==0x7a712u||continuation==0x7ac7au))||code==0x7ad8au||code==0x7a6a6u||code==0x7a712u||code==0x7a71au||code==0x7ac7au||code==0x7ac92u||code==0x7ab8eu||code==0x7abc2u||code==0x7abeeu;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a);
    /* loc_7AD8A: sub_7AEB0 reads only the low byte of D2, so the upper byte is the previous object's register leftover; the source fixture and this port use zero. */
    if(code==0x7ad8au)return s3k_ssz_mtz_orb_step(m,a,0,bus,user);
    if(code==0x8488au){put(m,a+46u,(uint16_t)(w(m,a+46u)-1u));
        cpu_time(16,(w(m,a+46u)&0x8000u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: Obj_Wait: subq.w, bmi.s */
        if(!(w(m,a+46u)&0x8000u))cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,8);                                                        /* TONGARA-EXTRAS: 68000 time: movea.l, jmp */
        if(w(m,a+46u)&0x8000u){MtzHost h={bus,user};uint16_t count=0;return mtz_callback(&h,m,continuation,&a,&count);}return S3K_OK;}
    if(code==0x85668u){MtzHost h={bus,user};return s3k_wait_fade_to_level_music(m,&a,mtz_callback,&h);}
    if(code==0x7a6a6u){
        cpu_time(20,16,16,24,4,20);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_SSZMTZBoss: move.l, move.b, move.w, move.l, moveq, jsr Play_Music */
        s3k_put32(o,0x8488a);*R(0xfffff7aau)=1;put(m,a+46u,31);s3k_put32(o+52,0x7a712);TRY(s3k_play_music(m,0xe1,bus,user));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        uint32_t allocated;uint16_t cursor;int found;TRY(s3k_allocate_object(m,&allocated,&cursor,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_7A6DC: clr.w, moveq, jsr Load_PLC */
        if(found){s3k_put32(R(allocated),0x85b30);*R(allocated+44u)=0x19;}put(m,0xfffffa88u,0);TRY(s3k_load_plc(m,0x7b,0));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,0x17efa6,0x83e0));
        cpu_time(8,8,4);                                                            /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
        for(unsigned i=0;i<8u;i++)cpu_time(20,i<7u?10:14);                          /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp PalLoad_Line1 */
        for(unsigned i=0;i<32;++i)*R(0xfffffca0u+i)=*R(0xfffffc20u+i);
        uint32_t table=0x7b268;return s3k_pal_load_line1(m,&table);}
    if(code==0x7a712u){
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_7A712: move.l, rts */
        s3k_put32(o,0x7a71a);return S3K_OK;}
    if(code==0x7a71au){
        cpu_time(4,12,14,14);                                                       /* TONGARA-EXTRAS: 68000 time: loc_7A71A: moveq, move.b, move.w, jmp */
        if(o[5]==0)cpu_time(24,16,20,16,16,16,16,16,16,16,16,20,20,16,16,16,16,16,16,16,16,12,20);/* TONGARA-EXTRAS: 68000 time: loc_7A72C: move.l to jsr CreateChild1_Normal */
        if(o[5]==0){s3k_put32(o+12,0x6820c);put(m,a+10u,0x52e);o[4]|=4;put(m,a+8u,0x180);put(m,a+16u,0x1700);put(m,a+20u,0x300);o[34]=10;o[5]+=2;o[40]=17;o[41]=8;o[60]=7;put(m,0xfffffaf0u,w(m,a+16u));put(m,0xfffffaf4u,w(m,a+20u));put(m,0xfffffaf8u,0);put(m,0xfffffafau,0x100);o[7]=32;o[46]=o[48]=0;o[29]=64;o[56]=o[58]=39;TRY(child(m,a,0x681bc));
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
            uint32_t allocated;uint16_t cursor;int found;TRY(s3k_allocate_object(m,&allocated,&cursor,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found)cpu_time(20,16);                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.l */
            cpu_time(8,12,12,12,12,12,12,16);                                       /* TONGARA-EXTRAS: 68000 time: loc_7A7C4: lea, move.b, move.b, move.b, move.b, move.b, move.b, rts */
            if(found){s3k_put32(R(allocated),0x7ad8a);s3k_put32(R(allocated+52u),a);}static const uint8_t values[]={16,0,3,0,1,0};for(unsigned i=0;i<6;++i)*R(0xfffffa82u+i)=values[i];return S3K_OK;}
        if(o[5]!=2)return S3K_UNMAPPED;
        TRY(s3k_ssz_mtz_parent_motion(m,a));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7AC06 */
        TRY(mtz_damage(m,a,bus,user));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
        TRY(s3k_add_sprite_to_collision_list(m,a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);
    }
    if(code==0x7ac7au)cpu_time(20,20,16,16,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_7AC7A: move.l, bset, move.w, clr.w, rts */
    if(code==0x7ac7au){s3k_put32(o,0x7ac92);o[4]|=1;put(m,a+24u,0x400);put(m,a+26u,0);return S3K_OK;}
    if(code==0x7ac92u){put(m,a+46u,(uint16_t)(w(m,a+46u)-1u));
        cpu_time(16,(w(m,a+46u)&0x8000u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_7AC92: subq.w, bmi.s */
        if(!(w(m,a+46u)&0x8000u))cpu_time(20);                                      /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        if(!(w(m,a+46u)&0x8000u)){s3k_move_sprite2((S3kObject *)(void *)o);
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
            return s3k_draw_sprite(m,a);}
        cpu_time(16,20,16,16,8,8,4);                                                /* TONGARA-EXTRAS: 68000 time: loc_7ACA4: clr.b, bset, st, st, lea, lea, moveq */
        for(unsigned i=0;i<8u;i++)cpu_time(20,i<7u?10:14);                          /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
        *R(0xfffff7aau)=0;o[56]|=16;*R(0xfffffa89u)=255;*R(0xffffeed4u)=255;for(unsigned i=0;i<32;++i)*R(0xfffffc20u+i)=*R(0xfffffca0u+i);
        TRY(s3k_load_plc(m,0x32,0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
        return s3k_go_delete_sprite(m,a);}
    if(code==0x7ab8eu){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7AB8E: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x7abfa;TRY(s3k_set_up_obj_attributes(m,a,&table,1));
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: movea.w, jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,a));
        cpu_time(4,12,o[44]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: moveq, tst.b, beq.s */
        if(o[44])cpu_time(4,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_7ABB8: move.w, move.l */
        uint16_t delay=0;if(o[44]){delay=8;o[34]=12;put(m,a+8u,0x100);}put(m,a+46u,delay);s3k_put32(o,0x7abc2);code=0x7abc2;}
    if(code==0x7abc2u){put(m,a+46u,(uint16_t)(w(m,a+46u)-1u));
        cpu_time(16,(w(m,a+46u)&0x8000u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_7ABC2: subq.w, bmi.s */
        if(!(w(m,a+46u)&0x8000u)){                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(20,8,16,(o[4]&1u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_7ABCE: move.l, move.w, btst, beq.s */
            if(o[4]&1u)cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(12,4,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, moveq, jsr Play_SFX */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!(w(m,a+46u)&0x8000u))return s3k_child_draw_sprite(m,a);
        s3k_put32(o,0x7abee);put(m,a+24u,(o[4]&1u)?0x400:0xfc00);TRY(s3k_play_sfx(m,0x5e,bus,user));}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7ABEE: jsr MoveSprite2 */
    s3k_move_sprite2((S3kObject *)(void *)o);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
    return s3k_sprite_check_delete(m,a,0,1,0);
}
