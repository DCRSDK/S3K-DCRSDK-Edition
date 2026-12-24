/* Original fixed-point automatic tunnel segment speed and word timer. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
static uint16_t word(S3kMemory*m,uint32_t a){return s3k_be16(RAM(m,a));}
static int64_t signedlong(uint32_t v){return v&0x80000000u?(int64_t)v-INT64_C(4294967296):(int64_t)v;}
#if S3K_TONGARA_EXTRAS
/* TONGARA-EXTRAS: on overflow divs.w sets V and leaves its destination unchanged, as the
 * original: the dividend is distance<<16, so the word used afterwards is 0. */
static S3kResult divide(uint16_t distance,uint16_t divisor,uint16_t*out){int d=s3k_signed16(divisor);if(!d)return S3K_UNMAPPED;int64_t q=signedlong((uint32_t)distance<<16)/d;if(q<-32768 || q>32767)q=0;*out=(uint16_t)q;return S3K_OK;}
#else
static S3kResult divide(uint16_t distance,uint16_t divisor,uint16_t*out){int d=s3k_signed16(divisor);if(!d)return S3K_UNMAPPED;int64_t q=signedlong((uint32_t)distance<<16)/d;if(q<-32768 || q>32767)return S3K_UNMAPPED;*out=(uint16_t)q;return S3K_OK;}
#endif
S3kResult s3k_automatic_tunnel_calc_speed(S3kMemory*m,uint32_t player,uint32_t state,uint16_t x,uint16_t y,uint16_t speed){
    if(!m)return S3K_BAD_ARGUMENT;
    int xneg=s3k_signed16(x)<s3k_signed16(word(m,player+16u)),yneg=s3k_signed16(y)<s3k_signed16(word(m,player+20u));(void)xneg;(void)yneg; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,4,4,12,xneg?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: AutoTunnel_CalcSpeed: moveq, move.w, move.w, sub.w, bge.s */
    if(xneg)cpu_time(4,4);                                                          /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
    cpu_time(4,4,12,yneg?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_29828: moveq, move.w, sub.w, bge.s */
    if(yneg)cpu_time(4,4);                                                          /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
    uint16_t dx=(uint16_t)(x-word(m,player+16u)),dy=(uint16_t)(y-word(m,player+20u)),ax=dx,ay=dy,vx=speed,vy=speed;if(s3k_signed16(x)<s3k_signed16(word(m,player+16u))){ax=(uint16_t)(0u-dx);vx=(uint16_t)(0u-speed);}if(s3k_signed16(y)<s3k_signed16(word(m,player+20u))){ay=(uint16_t)(0u-dy);vy=(uint16_t)(0u-speed);}uint16_t timer,other=0;S3kResult r;
    cpu_time(4,ay<ax?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: loc_29836: cmp.w, blo.s */
    if(ay>=ax){
        cpu_time(4,4,12,4);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, swap */
        cpu_divs((int32_t)((uint32_t)dy<<16),(int16_t)vy,0);                        /* TONGARA-EXTRAS: 68000 time: divs.w */
        r=divide(dy,vy,&timer);if(r!=S3K_OK)return r;
        cpu_time(4,4,12,dx?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, beq.s */
        if(dx)cpu_time(4);                                                          /* TONGARA-EXTRAS: 68000 time: swap */
        if(dx)cpu_divs((int32_t)((uint32_t)dx<<16),(int16_t)timer,0);               /* TONGARA-EXTRAS: 68000 time: divs.w */
        if(dx){r=divide(dx,timer,&other);if(r!=S3K_OK)return r;}s3k_put16(RAM(m,player+24u),other);s3k_put16(RAM(m,player+26u),vy);}
    else{
        cpu_time(4,4,12,4);                                                         /* TONGARA-EXTRAS: 68000 time: loc_29868: moveq, move.w, sub.w, swap */
        cpu_divs((int32_t)((uint32_t)dx<<16),(int16_t)vx,0);                        /* TONGARA-EXTRAS: 68000 time: divs.w */
        r=divide(dx,vx,&timer);if(r!=S3K_OK)return r;
        cpu_time(4,4,12,dy?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, beq.s */
        if(dy)cpu_time(4);                                                          /* TONGARA-EXTRAS: 68000 time: swap */
        if(dy)cpu_divs((int32_t)((uint32_t)dy<<16),(int16_t)timer,0);               /* TONGARA-EXTRAS: 68000 time: divs.w */
        if(dy){r=divide(dy,timer,&other);if(r!=S3K_OK)return r;}s3k_put16(RAM(m,player+26u),other);s3k_put16(RAM(m,player+24u),vx);}
    cpu_time(12,12,4,(timer&0x8000u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, tst.w, bpl.s */
    if(timer&0x8000u)cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    if(timer&0x8000u)timer=(uint16_t)(0u-timer);
    s3k_put16(RAM(m,state+2u),timer);return S3K_OK;
}

#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static S3kResult read16(S3kMemory*m,uint32_t a,uint16_t*v){uint8_t h,l;TRY(s3k_read8(m,a,&h));TRY(s3k_read8(m,a+1,&l));*v=(uint16_t)((unsigned)h*256u+l);return S3K_OK;}
static S3kResult path_speed(S3kMemory*m,uint32_t player,uint32_t state,uint32_t path){uint16_t x,y;TRY(read16(m,path,&x));TRY(read16(m,path+2,&y));return s3k_automatic_tunnel_calc_speed(m,player,state,x,y,0x1000);}
static S3kResult get_path(S3kMemory*m,uint32_t object,uint32_t player,uint32_t state){
    uint8_t subtype=*RAM(m,object+44u),index=subtype;
    int reverse=!!(subtype&128u);(void)reverse;                                     /* TONGARA-EXTRAS: 68000 time */
    int sixteen=!reverse&&subtype==16;                                              /* TONGARA-EXTRAS: 68000 time */
    int tails=sixteen&&word(m,0xffffff08u)==2;(void)tails;                          /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,reverse?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: AutoTunnel_GetPath: move.b, bpl.s */
    if(reverse)cpu_time(8,4,4,12,18,8,4,12,12,8,12,8,12,8,10);                      /* TONGARA-EXTRAS: 68000 time: andi.w, add.w, add.w, lea, movea.l, move.w, subq.w, move.w, lea, move.w, move.w, move.w, move.w, subq.w, bra.s */
    if(!reverse)cpu_time(8,sixteen?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_297D6: cmpi.b, bne.s */
    if(sixteen)cpu_time(16,tails?8:10);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if(tails)cpu_time(4);                                                           /* TONGARA-EXTRAS: 68000 time: moveq */
    if(!reverse)cpu_time(8,4,4,12,18,16,16,8,12,8,12);                              /* TONGARA-EXTRAS: 68000 time: loc_297E6: andi.w, add.w, add.w, lea, movea.l, move.w, subq.w, move.w, move.w, move.w, move.w */
    cpu_time(16,8,8,8);                                                             /* TONGARA-EXTRAS: 68000 time: loc_2980C: move.l, move.w, move.w, move.w */
    if(!(subtype&128u) && subtype==16 && word(m,0xffffff08u)==2)index=0;
    unsigned offset=(index&31u)*4u;uint16_t hi,lo,length,x,y;TRY(read16(m,0x1e3f18u+offset,&hi));TRY(read16(m,0x1e3f1au+offset,&lo));uint32_t path=((uint32_t)hi<<16)|lo;TRY(read16(m,path,&length));path+=2;length=(uint16_t)(length-4u);s3k_put16(RAM(m,state+4u),length);if(subtype&128u)path+=(uint32_t)s3k_signed16(length);TRY(read16(m,path,&x));TRY(read16(m,path+2,&y));s3k_put16(RAM(m,player+16u),x);s3k_put16(RAM(m,player+20u),y);path+=4;if(subtype&128u)path-=8;s3k_put32(RAM(m,state+6u),path);return path_speed(m,player,state,path);
}
static void move_player(S3kMemory*m,uint32_t player){
    cpu_time(16,16,12,4,24,8,12,4,24,8,16,16,16);                                   /* TONGARA-EXTRAS: 68000 time: loc_29768: move.l, move.l, move.w, ext.l, asl.l, add.l, move.w, ext.l, asl.l, add.l, move.l, move.l, rts */
    for(unsigned i=0;i<2;i++){uint32_t a=player+16u+4u*i;uint32_t v=s3k_be32(RAM(m,a));v+=(uint32_t)(int32_t)s3k_signed16(word(m,player+24u+2u*i))<<8;s3k_put32(RAM(m,a),v);}}
static S3kResult tunnel_player(S3kMemory*m,uint32_t object,uint32_t player,uint32_t state,S3kZ80Bus bus,void*user){
    uint8_t*o=RAM(m,object),*p=RAM(m,player),*s=RAM(m,state);
    cpu_time(4,8,14,14);                                                            /* TONGARA-EXTRAS: 68000 time: sub_2960E: moveq, move.b, move.w, jmp */
    if(!s[0]){
        cpu_time(12,word(m,0xfffffe08u)?10:12);                                     /* TONGARA-EXTRAS: 68000 time: Obj_AutoTunnelInit: tst.w, bne.w */
        if(word(m,0xfffffe08u))cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: locret_296D2: rts */
        if(word(m,0xfffffe08u))return S3K_OK;
        uint16_t dx=(uint16_t)(word(m,player+16u)-word(m,object+16u)+16u),dy=(uint16_t)(word(m,player+20u)-word(m,object+20u)+24u);
        cpu_time(12,12,8,8,dx>=32?10:12);                                           /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
        if(dx<32)cpu_time(12,12,8,8,dy>=40?10:12);                                  /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
        if(dx<32 && dy<40)cpu_time(12,p[46]?10:8);                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(dx>=32 || dy>=40 || p[46])cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: locret_296D2: rts */
        if(dx>=32 || dy>=40 || p[46])return S3K_OK;
        cpu_time(12,16,16,16,16,16,16,20,20,20,20,20,16,18);                        /* TONGARA-EXTRAS: 68000 time: addq.b, move.b, move.b, clr.b, move.w, move.w, move.w, bclr, bclr, bset, move.w, move.w, clr.b, bsr.w AutoTunnel_GetPath */
        s[0]=2;p[46]=0x81;p[32]=2;p[64]=0;s3k_put16(p+28,0x800);s3k_put16(p+24,0);s3k_put16(p+26,0);o[42]&=(uint8_t)~32u;p[42]=(uint8_t)((p[42]&~32u)|2u);s3k_put16(p+16,word(m,object+16u));s3k_put16(p+20,word(m,object+20u));s[1]=0;TRY(get_path(m,object,player,state));
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        TRY(s3k_play_sfx(m,0x3c,bus,user));
        int bit5=!!(o[44]&32u),act=bit5 && *RAM(m,S3K_RAM_CURRENT_ZONE+1u);(void)bit5;(void)act; /* TONGARA-EXTRAS: 68000 time */
        int fire=act && (p[43]&16u),lightning=act && (p[43]&32u);(void)fire;(void)lightning; /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,bit5?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(bit5)cpu_time(12,act?8:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if(act)cpu_time(20,fire?8:10);                                              /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
        if(fire)cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: bclr */
        if(act)cpu_time(20,lightning?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_296C4: bclr, beq.s */
        if(lightning)cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: bclr */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_296D2: rts */
        if((o[44]&32u) && *RAM(m,S3K_RAM_CURRENT_ZONE+1u)){if(p[43]&16u)p[43]&=(uint8_t)~17u;if(p[43]&32u)p[43]&=(uint8_t)~33u;}return S3K_OK;}
    if(s[0]==4){s[2]--;
        cpu_time(16,s[2]?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: Obj_AutoTunnelLastMove: subq.b, bne.s */
        if(!s[2])cpu_time(16,12);                                                   /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b */
        cpu_time(20,10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_2979A: addi.w, bra.s */
        if(!s[2]){p[46]=0;s[0]=0;}s3k_put16(p+26,(uint16_t)(word(m,player+26u)+56u));move_player(m,player);return S3K_OK;}
    if(s[0]!=2)return S3K_UNMAPPED;
    uint8_t old=s[2];s[2]--;
    cpu_time(16,old>1?10:12);                                                       /* TONGARA-EXTRAS: 68000 time: Obj_AutoTunnelRun: subq.b, bhi.w */
    if(old>1){move_player(m,player);return S3K_OK;}uint32_t path=s3k_be32(s+6);uint16_t x,y;TRY(read16(m,path,&x));TRY(read16(m,path+2,&y));s3k_put16(p+16,x);s3k_put16(p+20,y);path+=4;if(o[44]&128u)path-=8;s3k_put32(s+6,path);uint16_t remaining=(uint16_t)(s3k_be16(s+4)-4u);s3k_put16(s+4,remaining);
    cpu_time(16,8,12,8,12,12,(o[44]&128u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, move.w, move.w, move.w, tst.b, bpl.s */
    if(o[44]&128u)cpu_time(8);                                                      /* TONGARA-EXTRAS: 68000 time: subq.w */
    cpu_time(16,16,remaining?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_296F4: move.l, subq.w, beq.s */
    if(remaining)cpu_time(8,8,8,10);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, bra.w AutoTunnel_CalcSpeed */
    if(remaining)return path_speed(m,player,state,path);
    cpu_time(12,16,20,16,(o[44]&64u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_2970A: addq.b, move.b, andi.w, btst, bne.s */
    if(!(o[44]&64u))cpu_time(16,16);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_2972C: moveq, jsr Play_SFX */
    s[0]=4;s[2]=2;s3k_put16(p+20,(uint16_t)(word(m,player+20u)&0xfffu));if(!(o[44]&64u)){s3k_put16(p+24,0);s3k_put16(p+26,0);}TRY(s3k_play_sfx(m,0x81,bus,user));
    cpu_time(16,(o[44]&32u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(o[44]&32u){uint32_t child;uint16_t count;int found;
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: movea.l, jsr AllocateObjectAfterCurrent */
        TRY(s3k_allocate_object_after(m,object,&child,&count,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if(found)cpu_time(20,20,20,20,20);                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, move.w */
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: loc_29766: movea.l */
        if(found){uint8_t*c=RAM(m,child);s3k_put32(c,0x29896);const unsigned offsets[]={16,20,24,26};for(unsigned i=0;i<4;i++){s3k_put16(c+offsets[i],s3k_be16(p+offsets[i]));}}}move_player(m,player);return S3K_OK;
}
S3kResult s3k_automatic_tunnel_call(S3kMemory*m,uint32_t code,uint32_t object,S3kZ80Bus bus,void*user,int*handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x295c2u || code==0x295d0u || code==0x295e8u;if(!*handled)return S3K_OK;uint8_t*o=RAM(m,object);if(code==0x295c2u){o[36]--;
        cpu_time(16,(o[36]&128u)?10:8,16);                                          /* TONGARA-EXTRAS: 68000 time: Obj_AutomaticTunnelDelayed: subq.b, bmi.s, rts or move.b */
        if(!(o[36]&128u))return S3K_OK;
        o[36]=0;code=0x295d0;}
    if(code==0x295d0u)cpu_time(20,16,16,20);                                        /* TONGARA-EXTRAS: 68000 time: Obj_AutomaticTunnel: ori.b, move.b, move.w, move.l */
    if(code==0x295d0u){o[4]|=4u;o[7]=16;s3k_put16(o+8,0x280);s3k_put32(o,0x295e8);}
    cpu_time(8,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_295E8: lea, lea, bsr.s sub_2960E */
    TRY(tunnel_player(m,object,S3K_RAM_PLAYER_1,object+48u,bus,user));
    cpu_time(8,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, bsr.s sub_2960E */
    TRY(tunnel_player(m,object,S3K_RAM_PLAYER_2,object+58u,bus,user));
    cpu_time(12,12,(uint8_t)(o[48]+o[58])?8:10);                                    /* TONGARA-EXTRAS: 68000 time: move.b, add.b, beq.s */
    if((uint8_t)(o[48]+o[58]))cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if((uint8_t)(o[48]+o[58]))return S3K_OK;
    uint16_t distance=(uint16_t)((word(m,object+16u)&0xff80u)-word(m,S3K_RAM_CAMERA_COARSE_BACK));uint16_t respawn=word(m,object+72u);
    cpu_time(12,12,8,12,8,distance>0x280?10:12);                                    /* TONGARA-EXTRAS: 68000 time: loc_29608: jmp Delete_Sprite_If_Not_In_Range, move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if(distance<=0x280)cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    else { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,respawn?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_1B5EA: move.w, beq.s */
        if(respawn) cpu_time(4,16);                                                 /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_1B5F6: bra.w Delete_Current_Sprite */
    } /* TONGARA-EXTRAS: 68000 time */
    if(distance<=0x280)return S3K_OK;
    if(respawn)*RAM(m,(uint32_t)s3k_signed16(respawn))&=127u;
    return s3k_delete_sprite(m,object);
}
