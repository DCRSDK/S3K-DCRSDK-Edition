/* Original automatic tunnel paths and fixed-point segment speeds. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t word(const uint8_t *p,unsigned offset){return s3k_be16(p+offset);}
/* DIVS leaves its dividend unchanged on quotient overflow. Only the low
 * quotient word is subsequently used here; all dividends have low word zero. */
static S3kResult quotient(int16_t delta,int16_t divisor,uint16_t *value){
    if(!divisor)return S3K_UNMAPPED;
    int64_t dividend=(int64_t)delta*65536,q=dividend/divisor;*value=(q<-32768 || q>32767)?0:(uint16_t)q;return S3K_OK;
}
S3kResult s3k_auto_tunnel_speed_state(S3kMemory *m,uint32_t player,uint32_t state_address,uint16_t target_x,uint16_t target_y,uint16_t speed){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *p=RAM(m,player),*state=RAM(m,state_address);uint16_t x=word(p,16),y=word(p,20),dx=(uint16_t)(target_x-x),dy=(uint16_t)(target_y-y),vx=speed,vy=speed,timer,minor=0;
    int xneg=(int16_t)target_x<(int16_t)x,yneg=(int16_t)target_y<(int16_t)y;(void)xneg;(void)yneg; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,4,4,12,xneg?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: AutoTunnel_CalcSpeed: moveq, move.w, move.w, sub.w, bge.s */
    if(xneg)cpu_time(4,4);                                                          /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
    cpu_time(4,4,12,yneg?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_29828: moveq, move.w, sub.w, bge.s */
    if(yneg)cpu_time(4,4);                                                          /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
    if((int16_t)target_x<(int16_t)x){dx=(uint16_t)(0u-dx);vx=(uint16_t)(0u-vx);}
    if((int16_t)target_y<(int16_t)y){dy=(uint16_t)(0u-dy);vy=(uint16_t)(0u-vy);}
    cpu_time(4,dy<dx?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: loc_29836: cmp.w, blo.s */
    if(dy>=dx){
        cpu_time(4,4,12,4);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, swap */
        cpu_divs((int32_t)((uint32_t)(uint16_t)(target_y-y)<<16),(int16_t)vy,0);    /* TONGARA-EXTRAS: 68000 time: divs.w */
        TRY(quotient((int16_t)(uint16_t)(target_y-y),(int16_t)vy,&timer));uint16_t delta=(uint16_t)(target_x-x);
        cpu_time(4,4,12,delta?8:10);                                                /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, beq.s */
        if(delta){                                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: swap */
            cpu_divs((int32_t)((uint32_t)delta<<16),(int16_t)timer,0);              /* TONGARA-EXTRAS: 68000 time: divs.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(delta)TRY(quotient((int16_t)delta,(int16_t)timer,&minor));
        s3k_put16(p+24,minor);s3k_put16(p+26,vy);}
    else{
        cpu_time(4,4,12,4);                                                         /* TONGARA-EXTRAS: 68000 time: loc_29868: moveq, move.w, sub.w, swap */
        cpu_divs((int32_t)((uint32_t)(uint16_t)(target_x-x)<<16),(int16_t)vx,0);    /* TONGARA-EXTRAS: 68000 time: divs.w */
        TRY(quotient((int16_t)(uint16_t)(target_x-x),(int16_t)vx,&timer));uint16_t delta=(uint16_t)(target_y-y);
        cpu_time(4,4,12,delta?8:10);                                                /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, beq.s */
        if(delta){                                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: swap */
            cpu_divs((int32_t)((uint32_t)delta<<16),(int16_t)timer,0);              /* TONGARA-EXTRAS: 68000 time: divs.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(delta)TRY(quotient((int16_t)delta,(int16_t)timer,&minor));
        s3k_put16(p+26,minor);s3k_put16(p+24,vx);}
    cpu_time(12,12,4,(timer&0x8000u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, tst.w, bpl.s */
    if(timer&0x8000u)cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    if(timer&0x8000u)timer=(uint16_t)(0u-timer);
    s3k_put16(state+2,timer);return S3K_OK;
}
S3kResult s3k_auto_tunnel_path_state(S3kMemory *m,uint32_t object,uint32_t player,uint32_t state_address){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object),*p=RAM(m,player),*state=RAM(m,state_address);unsigned subtype=o[44],path=subtype;
    int reverse=!!(subtype&128u);(void)reverse;                                     /* TONGARA-EXTRAS: 68000 time */
    int sixteen=!reverse&&subtype==16u;                                             /* TONGARA-EXTRAS: 68000 time */
    int tails=sixteen&&s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==2;(void)tails;         /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,reverse?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: AutoTunnel_GetPath: move.b, bpl.s */
    if(reverse)cpu_time(8,4,4,12,18,8,4,12,12,8,12,8,12,8,10);                      /* TONGARA-EXTRAS: 68000 time: andi.w, add.w, add.w, lea, movea.l, move.w, subq.w, move.w, lea, move.w, move.w, move.w, move.w, subq.w, bra.s */
    else cpu_time(8,sixteen?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_297D6: cmpi.b, bne.s */
    if(sixteen)cpu_time(16,tails?8:10);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if(tails)cpu_time(4);                                                           /* TONGARA-EXTRAS: 68000 time: moveq */
    if(!reverse)cpu_time(8,4,4,12,18,16,16,8,12,8,12);                              /* TONGARA-EXTRAS: 68000 time: loc_297E6: andi.w, add.w, add.w, lea, movea.l, move.w, subq.w, move.w, move.w, move.w, move.w */
    cpu_time(16,8,8,8);                                                             /* TONGARA-EXTRAS: 68000 time: loc_2980C: move.l, move.w, move.w, move.w */
    if(!(subtype&128u) && subtype==16u && s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==2)path=0;
    const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x1e3f18u+4u*(path&31u),4,&data));uint32_t pointer=s3k_be32(data);TRY(s3k_rom_slice(&m->rom,pointer,2,&data));uint16_t remaining=(uint16_t)(s3k_be16(data)-4u);s3k_put16(state+4,remaining);pointer+=2u;
    if(subtype&128u)pointer+=(uint32_t)(int32_t)(int16_t)remaining;
    TRY(s3k_rom_slice(&m->rom,pointer,4,&data));s3k_put16(p+16,s3k_be16(data));s3k_put16(p+20,s3k_be16(data+2));pointer+=4u;if(subtype&128u)pointer-=8u;s3k_put32(state+6,pointer);
    TRY(s3k_rom_slice(&m->rom,pointer,4,&data));return s3k_auto_tunnel_speed_state(m,player,state_address,s3k_be16(data),s3k_be16(data+2),0x1000);
}
/* Automatic tunnels have two rider blocks; tubes pass their own block at 46. */
S3kResult s3k_auto_tunnel_speed(S3kMemory *m,uint32_t object,uint32_t player,unsigned slot,uint16_t target_x,uint16_t target_y,uint16_t speed){
    if(!m || slot>1)return S3K_BAD_ARGUMENT;
    return s3k_auto_tunnel_speed_state(m,player,object+48u+10u*slot,target_x,target_y,speed);
}
S3kResult s3k_auto_tunnel_path(S3kMemory *m,uint32_t object,uint32_t player,unsigned slot){
    if(!m || slot>1)return S3K_BAD_ARGUMENT;
    return s3k_auto_tunnel_path_state(m,object,player,object+48u+10u*slot);
}
static void tunnel_move(uint8_t *p){
    cpu_time(16,16,12,4,24,8,12,4,24,8,16,16,16);                                   /* TONGARA-EXTRAS: 68000 time: loc_29768: move.l, move.l, move.w, ext.l, asl.l, add.l, move.w, ext.l, asl.l, add.l, move.l, move.l, rts */
    s3k_put32(p+16,s3k_be32(p+16)+(uint32_t)((int32_t)(int16_t)word(p,24)*256));s3k_put32(p+20,s3k_be32(p+20)+(uint32_t)((int32_t)(int16_t)word(p,26)*256));}
static S3kResult tunnel_player(S3kMemory *m,uint32_t object,uint32_t player,unsigned slot,S3kZ80Bus bus,void *user){
    uint8_t *o=RAM(m,object),*p=RAM(m,player),*state=o+48+10u*slot;
    cpu_time(4,8,14,14);                                                            /* TONGARA-EXTRAS: 68000 time: sub_2960E: moveq, move.b, move.w, jmp */
    switch(state[0]){
    case 0:{
        cpu_time(12,s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))?10:12);                /* TONGARA-EXTRAS: 68000 time: Obj_AutoTunnelInit: tst.w, bne.w */
        if(s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT)))cpu_time(16);                   /* TONGARA-EXTRAS: 68000 time: locret_296D2: rts */
        if(s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT)))return S3K_OK;
        uint16_t dx=(uint16_t)(word(p,16)-word(o,16)+16u),dy=(uint16_t)(word(p,20)-word(o,20)+24u);
        cpu_time(12,12,8,8,dx>=32u?10:12);                                          /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
        if(dx<32u){                                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,12,8,8,dy>=40u?10:12);                                      /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
            if(dy<40u)cpu_time(12,p[46]?10:8);                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(dx>=32u || dy>=40u || p[46])cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: locret_296D2: rts */
        if(dx>=32u || dy>=40u || p[46])return S3K_OK;
        cpu_time(12,16,16,16,16,16,16,20,20,20,20,20,16,18);                        /* TONGARA-EXTRAS: 68000 time: addq.b, move.b, move.b, clr.b, move.w, move.w, move.w, bclr, bclr, bset, move.w, move.w, clr.b, bsr.w AutoTunnel_GetPath */
        state[0]=2;p[46]=0x81;p[32]=2;p[64]=0;s3k_put16(p+28,0x800);s3k_put16(p+24,0);s3k_put16(p+26,0);o[42]&=223u;p[42]=(uint8_t)((p[42]&~32u)|2u);s3k_put16(p+16,word(o,16));s3k_put16(p+20,word(o,20));state[1]=0;TRY(s3k_auto_tunnel_path(m,object,player,slot));
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        TRY(s3k_play_sfx(m,0x3c,bus,user));
        int bit5=!!(o[44]&32u),act=bit5 && *RAM(m,S3K_LEVEL_CURRENT_ACT);(void)bit5;(void)act; /* TONGARA-EXTRAS: 68000 time */
        int fire=act && (p[43]&16u),lightning=act && (p[43]&32u);(void)fire;(void)lightning; /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,bit5?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(bit5)cpu_time(12,act?8:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if(act)cpu_time(20,fire?8:10);                                              /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
        if(fire)cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: bclr */
        if(act)cpu_time(20,lightning?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_296C4: bclr, beq.s */
        if(lightning)cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: bclr */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_296D2: rts */
        if((o[44]&32u) && *RAM(m,S3K_LEVEL_CURRENT_ACT)){if(p[43]&16u)p[43]&=(uint8_t)~17u;if(p[43]&32u)p[43]&=(uint8_t)~33u;}return S3K_OK;
    }
    case 2:{
        uint8_t previous=state[2];state[2]--;
        cpu_time(16,previous>1?10:12);                                              /* TONGARA-EXTRAS: 68000 time: Obj_AutoTunnelRun: subq.b, bhi.w */
        if(previous>1){tunnel_move(p);return S3K_OK;}
        uint32_t pointer=s3k_be32(state+6);const uint8_t *data;TRY(s3k_rom_slice(&m->rom,pointer,4,&data));s3k_put16(p+16,s3k_be16(data));s3k_put16(p+20,s3k_be16(data+2));pointer+=4u;if(o[44]&128u)pointer-=8u;s3k_put32(state+6,pointer);uint16_t remaining=(uint16_t)(word(state,4)-4u);s3k_put16(state+4,remaining);
        cpu_time(16,8,12,8,12,12,(o[44]&128u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, move.w, move.w, move.w, tst.b, bpl.s */
        if(o[44]&128u)cpu_time(8);                                                  /* TONGARA-EXTRAS: 68000 time: subq.w */
        cpu_time(16,16,remaining?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_296F4: move.l, subq.w, beq.s */
        if(remaining)cpu_time(8,8,8,10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, bra.w AutoTunnel_CalcSpeed */
        if(remaining){TRY(s3k_rom_slice(&m->rom,pointer,4,&data));return s3k_auto_tunnel_speed(m,object,player,slot,s3k_be16(data),s3k_be16(data+2),0x1000);}
        state[0]=4;state[2]=2;s3k_put16(p+20,(uint16_t)(word(p,20)&0xfffu));if(!(o[44]&64u)){s3k_put16(p+24,0);s3k_put16(p+26,0);}
        cpu_time(12,16,20,16,(o[44]&64u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_2970A: addq.b, move.b, andi.w, btst, bne.s */
        if(!(o[44]&64u))cpu_time(16,16);                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_2972C: moveq, jsr Play_SFX */
        TRY(s3k_play_sfx(m,0x81,bus,user));
        cpu_time(16,(o[44]&32u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(o[44]&32u){uint32_t child;uint16_t counter;int found;
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: movea.l, jsr AllocateObjectAfterCurrent */
            TRY(s3k_allocate_object_after(m,object,&child,&counter,&found));
            cpu_time(found?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: bne.w */
            if(found)cpu_time(20,20,20,20,20);                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, move.w */
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: loc_29766: movea.l */
            if(found){uint8_t *q=RAM(m,child);s3k_put32(q,0x29896);s3k_put16(q+16,word(p,16));s3k_put16(q+20,word(p,20));s3k_put16(q+24,word(p,24));s3k_put16(q+26,word(p,26));}}
        tunnel_move(p);return S3K_OK;
    }
    case 4:state[2]--;
        cpu_time(16,state[2]?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_AutoTunnelLastMove: subq.b, bne.s */
        if(!state[2])cpu_time(16,12);                                               /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b */
        cpu_time(20,10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_2979A: addi.w, bra.s */
        if(!state[2]){p[46]=0;state[0]=0;}s3k_put16(p+26,(uint16_t)(word(p,26)+56u));tunnel_move(p);return S3K_OK;
    default:return S3K_UNMAPPED;
    }
}
S3kResult s3k_auto_tunnel_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x295d0 || code==0x295e8;if(!*handled)return S3K_OK;uint8_t *o=RAM(m,object);
    if(code==0x295d0)cpu_time(20,16,16,20);                                         /* TONGARA-EXTRAS: 68000 time: Obj_AutomaticTunnel: ori.b, move.b, move.w, move.l */
    if(code==0x295d0){o[4]|=4u;o[7]=16;s3k_put16(o+8,0x280);s3k_put32(o,0x295e8);}
    cpu_time(8,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_295E8: lea, lea, bsr.s sub_2960E */
    TRY(tunnel_player(m,object,S3K_RAM_PLAYER_1,0,bus,user));
    cpu_time(8,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, bsr.s sub_2960E */
    TRY(tunnel_player(m,object,S3K_RAM_PLAYER_2,1,bus,user));
    cpu_time(12,12,(uint8_t)(o[48]+o[58])?8:10);                                    /* TONGARA-EXTRAS: 68000 time: move.b, add.b, beq.s */
    cpu_time((uint8_t)(o[48]+o[58])?16:12);                                         /* TONGARA-EXTRAS: 68000 time: rts or loc_29608: jmp Delete_Sprite_If_Not_In_Range */
    if((uint8_t)(o[48]+o[58]))return S3K_OK;
    return s3k_delete_sprite_if_not_in_range(m,object);
}
