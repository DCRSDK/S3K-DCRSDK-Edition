/* Original SOZ2 boss-room deformation: nine animated wall strips, delayed
 * recovery and twelve-strip exit, all retaining 16.16 arithmetic. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r=(e);if(r!=S3K_OK)return r;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
static void final_scroll(S3kMemory *m){
    cpu_time(12,8,8,8,8,12,4);                                                      /* TONGARA-EXTRAS: 68000 time: loc_56936: move.l, lea, lea, lea, lea, move.w, moveq */
    for(unsigned i=0;i<13;i++){
        cpu_time(8,8,4,8,8,8,8,i<12u?10:14);                                        /* TONGARA-EXTRAS: 68000 time: move.w, add.w, add.w, move.w, move.w, addq.w, addq.w, dbf */
        uint16_t x=(uint16_t)(w(m,0xffffa920u+2u*i)+w(m,0xffffa940u+4u*i)+w(m,0xffffee8cu));
        p(m,0xffffa800u+4u*i,x);p(m,0xffffa900u+2u*i,x);
    }
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
}
S3kResult s3k_soz2_boss_scroll(S3kMemory *m,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(12,8,8,12,4,12,12,8,8,12,4,12);                                        /* TONGARA-EXTRAS: 68000 time: sub_56706: move.w to move.w */
    cpu_time(16,*R(0xffffb005u)>=6u?10:12);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    p(m,0xffffee90u,(uint16_t)(w(m,0xffffee84u)-0x250u+0x6d8u-w(m,0xffffeee0u)));
    p(m,0xffffee8cu,(uint16_t)(w(m,0xffffee80u)-0x4010u+0x5250u-w(m,0xffffeedeu)));
    if(*R(0xffffb005u)>=6u){final_scroll(m);return S3K_OK;}
    unsigned state=w(m,0xffffeedau);
    if(state>20u||(state&3u))return S3K_UNMAPPED;
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    /* loc_568DE unwinds its caller on exit, entering state20 directly. */
    if(state<=16u&&w(m,0xffffeec6u)){
        cpu_time(18,12,10,8,4,4);                                                   /* TONGARA-EXTRAS: 68000 time: jsr loc_568DE: tst.w, bne.s, lea, moveq, moveq */
        for(unsigned i=0;i<12;i++)cpu_time(8,4,i<11u?10:14);                        /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, dbf */
        cpu_time(16,16,8);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w */
        for(unsigned i=0;i<12;i++)p(m,0xffffa9c2u+2u*i,(uint16_t)(5u*i));
        p(m,0xffffee16u,0x5140);p(m,0xffffeedau,20);state=20;
    }
    if(state==0u){
        cpu_time(18,12,8,16);                                                       /* TONGARA-EXTRAS: 68000 time: jsr loc_568DE: tst.w, bne.s, rts */
        cpu_time(12,w(m,0xffffeedcu)?12:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_5675C: tst.w, beq.w */
        if(!w(m,0xffffeedcu))goto done;
        cpu_time(8,4,4);                                                            /* TONGARA-EXTRAS: 68000 time: lea, moveq, moveq */
        for(unsigned i=0;i<9;i++)cpu_time(8,4,i<8u?10:14);                          /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, dbf */
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        for(unsigned i=0;i<9;i++)p(m,0xffffa932u-2u*i,(uint16_t)(0u-1u-i));
        TRY(s3k_play_sfx(m,0x6e,bus,user));
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, addq.w */p(m,0xffffeed8u,3);p(m,0xffffeedau,4);state=4;
    }
    if(state==4u){
        cpu_time(18,12,8,16);                                                       /* TONGARA-EXTRAS: 68000 time: jsr loc_568DE: tst.w, bne.s, rts */
        uint16_t timer=(uint16_t)(w(m,0xffffeed8u)-1u);p(m,0xffffeed8u,timer);
        cpu_time(16,!(timer&32768u)?10:12);                                         /* TONGARA-EXTRAS: 68000 time: loc_5678A: subq.w, bpl.w */
        if(!(timer&32768u))goto done;
        cpu_time(8,4,4);                                                            /* TONGARA-EXTRAS: 68000 time: lea, moveq, moveq */
        for(unsigned i=0;i<9;i++)cpu_time(8,4,i<8u?10:14);                          /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, dbf */
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, addq.w */
        for(unsigned i=0;i<9;i++)p(m,0xffffa932u-2u*i,(uint16_t)(0u-1u-2u*i));
        p(m,0xffffeed8u,8);p(m,0xffffeedau,8);state=8;
    }
    if(state==8u){
        cpu_time(18,12,8,16);                                                       /* TONGARA-EXTRAS: 68000 time: jsr loc_568DE: tst.w, bne.s, rts */
        uint16_t timer=(uint16_t)(w(m,0xffffeed8u)-1u);p(m,0xffffeed8u,timer);
        cpu_time(16,!(timer&32768u)?10:12);                                         /* TONGARA-EXTRAS: 68000 time: loc_567B0: subq.w, bpl.w */
        if(!(timer&32768u))goto done;
        uint16_t relative=(uint16_t)(w(m,0xffffeedcu)-w(m,0xffffee84u)+w(m,0xffffee90u));
        unsigned offset=relative<0x440u?0u:(uint16_t)(relative-0x440u);offset=(offset>>3)&0xfffeu;
        cpu_time(8,8,8,12,12,12,8,relative<0x440u?8:10);                            /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, move.w, sub.w, add.w, subi.w, bcc.s */
        if(relative<0x440u)cpu_time(4);                                             /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(12,8,8,offset>16u?8:10);                                           /* TONGARA-EXTRAS: 68000 time: lsr.w, andi.w, cmpi.w, bls.s */
        if(offset>16u)cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(8,4);                                                              /* TONGARA-EXTRAS: 68000 time: suba.w, moveq */
        for(unsigned i=0;i<9;i++)cpu_time(20,12,i<8u?10:14);                        /* TONGARA-EXTRAS: 68000 time: move.l, move.w, dbf */
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: clr.w, moveq, jsr Play_SFX */
        if(offset>16u)offset=16;
        const uint8_t *delays;TRY(s3k_rom_slice(&m->rom,0x56ae2u-offset,18,&delays));
        for(unsigned i=0;i<9;i++){s3k_put32(R(0xffffa984u+4u*i),0x80000);p(m,0xffffa9c2u+2u*i,s3k_be16(delays+2u*i));}
        p(m,0xffffeed2u,0);TRY(s3k_play_sfx(m,0x59,bus,user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: addq.w */
        p(m,0xffffeedau,12);state=12;
    }
    if(state==12u){
        cpu_time(18,12,8,16);                                                       /* TONGARA-EXTRAS: 68000 time: jsr loc_568DE: tst.w, bne.s, rts */
        cpu_time(8,8,8,4,4);                                                        /* TONGARA-EXTRAS: 68000 time: loc_5680A: lea, lea, lea, moveq, moveq */
        unsigned active=9;
        for(unsigned i=0;i<9;i++){
            uint32_t delay=0xffffa9c2u+2u*i,pos=0xffffa944u+4u*i,velocity=0xffffa984u+4u*i;
            uint8_t value=*R(delay);
            cpu_time(8,value?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
            if(value)cpu_time((value&128u)?8:10,(value&128u)?4:12,10);              /* TONGARA-EXTRAS: 68000 time: bpl.s, subq.w or subq.b, bra.s */
            if(value){if(value&128u)active--;else *R(delay)=(uint8_t)(value-1u);}
            else{
                uint32_t speed=s3k_be32(R(velocity));s3k_put32(R(pos),s3k_be32(R(pos))-speed);
                speed-=0x2800u;s3k_put32(R(velocity),speed);
                cpu_time(12,20,28,(speed&0x80000000u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: loc_5682C: move.l, sub.l, subi.l, bpl.s */
                if(speed&0x80000000u)cpu_time(12);                                  /* TONGARA-EXTRAS: 68000 time: st */
                if(speed&0x80000000u)*R(delay)=255;
            }
            cpu_time(8,8,8,i<8u?10:14);                                             /* TONGARA-EXTRAS: 68000 time: loc_5683A: addq.w, addq.w, addq.w, dbf */
        }
        cpu_time(4,active?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if(active)cpu_time(8,active==9u?10:12);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.w */
        if(active && active!=9u)cpu_time(12,w(m,0xffffeed2u)?10:12);                /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
        if(active && active!=9u && !w(m,0xffffeed2u))cpu_time(4,20);                /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if(active){if(active!=9u&&!w(m,0xffffeed2u)){TRY(s3k_play_sfx(m,0x93,bus,user));
            cpu_time(16,10);                                                        /* TONGARA-EXTRAS: 68000 time: st, bra.w */
            *R(0xffffeed2u)=255;}goto done;}
        cpu_time(8,4);                                                              /* TONGARA-EXTRAS: 68000 time: loc_56868: lea, moveq */
        for(unsigned i=0;i<9;i++)cpu_time(12,i<8u?10:14);                           /* TONGARA-EXTRAS: 68000 time: clr.w, dbf */
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: clr.w, addq.w */
        for(unsigned i=0;i<9;i++)p(m,0xffffa922u+2u*i,0);
        p(m,0xffffeed8u,0);p(m,0xffffeedau,16);state=16;
    }
    if(state==16u){
        cpu_time(18,12,8,16);                                                       /* TONGARA-EXTRAS: 68000 time: jsr loc_568DE: tst.w, bne.s, rts */
        uint16_t timer=w(m,0xffffeed8u);
        cpu_time(12,timer?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_5687C: tst.w, beq.s */
        if(timer)cpu_time(16,timer!=1u?10:12);                                      /* TONGARA-EXTRAS: 68000 time: subq.w, bne.w */
        if(timer==1u)cpu_time(16,16,10);                                            /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, bra.w */
        if(timer){timer=(uint16_t)(timer-1u);p(m,0xffffeed8u,timer);if(!timer){p(m,0xffffeedcu,0);p(m,0xffffeedau,0);}goto done;}
        cpu_time(8,8,8,4,4);                                                        /* TONGARA-EXTRAS: 68000 time: loc_5689A: lea, lea, lea, moveq, moveq */
        unsigned active=9;
        for(unsigned i=0;i<9;i++){
            uint32_t delay=0xffffa9c3u+2u*i,pos=0xffffa944u+4u*i,velocity=0xffffa984u+4u*i;uint8_t value=*R(delay);
            cpu_time(8,value?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
            if(value)cpu_time((value&128u)?8:10,(value&128u)?4:12,10);              /* TONGARA-EXTRAS: 68000 time: bpl.s, subq.w or subq.b, bra.s */
            if(value){if(value&128u)active--;else *R(delay)=(uint8_t)(value-1u);}
            else{
                uint32_t speed=s3k_be32(R(velocity));s3k_put32(R(velocity),speed-0x2800u);
                uint32_t position=s3k_be32(R(pos))-speed;s3k_put32(R(pos),position);
                cpu_time(12,28,20,(position&0x80000000u)?10:8);                     /* TONGARA-EXTRAS: 68000 time: loc_568B8: move.l, subi.l, sub.l, bmi.s */
                if(!(position&0x80000000u))cpu_time(20,12);                         /* TONGARA-EXTRAS: 68000 time: clr.l, st */
                if(!(position&0x80000000u)){s3k_put32(R(pos),0);*R(delay)=255;}
            }
            cpu_time(8,8,8,i<8u?10:14);                                             /* TONGARA-EXTRAS: 68000 time: loc_568C8: addq.w, addq.w, addq.w, dbf */
        }
        cpu_time(4,active?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if(!active)cpu_time(16,10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
        if(!active)p(m,0xffffeed8u,15);
        goto done;
    }
    if(state==20u){
        cpu_time(8,8,4,4);                                                          /* TONGARA-EXTRAS: 68000 time: loc_56904: lea, lea, moveq, moveq */
        unsigned active=12;
        for(unsigned i=0;i<12;i++){
            uint32_t delay=0xffffa9c2u+2u*i,pos=0xffffa944u+4u*i;uint16_t value=w(m,delay);
            cpu_time(8,value?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
            if(value)cpu_time(12,10);                                               /* TONGARA-EXTRAS: 68000 time: subq.w, bra.s */
            if(value)p(m,delay,(uint16_t)(value-1u));
            else{value=(uint16_t)(w(m,pos)-5u);p(m,pos,value);
                cpu_time(12,12,s3k_signed16(value)<=-256?8:10);                     /* TONGARA-EXTRAS: 68000 time: loc_56918: subq.w, cmpi.w, bgt.s */
                if(s3k_signed16(value)<=-256)cpu_time(12,4);                        /* TONGARA-EXTRAS: 68000 time: move.w, subq.w */
                if(s3k_signed16(value)<=-256){p(m,pos,0xff00);active--;}}
            cpu_time(8,8,i<11u?10:14);                                              /* TONGARA-EXTRAS: 68000 time: loc_56926: addq.w, addq.w, dbf */
        }
        cpu_time(4,active?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if(!active)cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: st */
        if(!active)*R(0xffffeec6u)=255;
    }
done:
    final_scroll(m);return S3K_OK;
}
