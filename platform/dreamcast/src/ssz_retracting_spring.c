/* Original SSZ retracting spring, source slope and per-player launch states. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void put(S3kMemory *m,uint32_t a,uint16_t n){s3k_put16(R(a),n);}
static int nearby(S3kMemory *m,uint32_t a,uint32_t p){uint16_t x=w(m,a+16u),y=w(m,a+20u),left=(uint16_t)(x-96u),right=x;if(*R(a+42u)&1u){left=x;right=(uint16_t)(x+96u);}
    int c1=!*R(p+46u),c2=c1&&w(m,p+20u)>=(uint16_t)(y-80u),c3=c2&&w(m,p+20u)<=(uint16_t)(y+16u),c4=c3&&w(m,p+16u)>=left,c5=c4&&w(m,p+16u)<=right; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,c1?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: sub_46514: tst.b, bne.s */
    if(c1)cpu_time(12,c2?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
    if(c2)cpu_time(12,c3?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
    if(c3)cpu_time(12,c4?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
    if(c4)cpu_time(12,c5?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
    if(c5)cpu_time(4);                                                              /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_46534: rts */
    (void)c5;                                                                       /* TONGARA-EXTRAS: 68000 time */
    return !*R(p+46u)&&w(m,p+20u)>=(uint16_t)(y-80u)&&w(m,p+20u)<=(uint16_t)(y+16u)&&w(m,p+16u)>=left&&w(m,p+16u)<=right;}
static S3kResult player(S3kMemory *m,uint32_t a,uint32_t p,uint32_t state,uint16_t contacts,S3kZ80Bus bus,void *user){
    uint8_t flag=*R(state);
    cpu_time(8,flag?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: sub_46536: move.b, bne.s */
    if(flag)cpu_time(4,flag!=1?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_4656E: subq.b, bne.s */
    if(flag>1)cpu_time(4,flag!=2?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_465B2: subq.b, bne.s */
    if(!flag){
        cpu_time(8,(contacts&1u)?12:10);                                            /* TONGARA-EXTRAS: 68000 time: lsr.w, bcc.w */
        if(!(contacts&1u))cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_465D4: rts */
        if(!(contacts&1u))return S3K_OK;
        int negative=(uint16_t)(w(m,p+16u)-w(m,a+16u))>=0x8000u;
        cpu_time(4,12,12,negative?10:8);                                            /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, bmi.s */
        cpu_time(16,(*R(a+42u)&1u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if(!negative&&!(*R(a+42u)&1u))cpu_time(10,16);                              /* TONGARA-EXTRAS: 68000 time: bra.s, rts */
        if(negative&&!(*R(a+42u)&1u))cpu_time(4);                                   /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(negative==!!(*R(a+42u)&1u))cpu_time(16,16,12,10,16);                     /* TONGARA-EXTRAS: 68000 time: loc_46560: sub.w, move.b, addq.b, bra.s, rts */
        if(negative&&(*R(a+42u)&1u))cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: locret_465D4: rts */
        if(negative==!!(*R(a+42u)&1u))return S3K_OK;
        put(m,p+16u,(uint16_t)(w(m,p+16u)+(negative?8:-8)));*R(a+34u)=4;*R(state)=1;return S3K_OK;}
    if(flag==1){uint8_t facing=(uint8_t)((*R(a+42u)&1u)^1u);
        cpu_time(8,12,8,8,facing?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.b, andi.w, eori.w, beq.s */
        if(facing)cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,12,20,16,20,16,16,12,4,12);                                     /* TONGARA-EXTRAS: 68000 time: loc_46586: move.w to jmp Play_SFX */
        uint16_t speed=facing?0xf400:0xc00;put(m,p+28u,speed);put(m,p+24u,speed);*R(p+42u)=(uint8_t)((*R(p+42u)&254u)|facing);*R(p+4u)=(uint8_t)((*R(p+4u)&254u)|facing);*R(a+34u)=3;*R(state)=2;return s3k_play_sfx(m,0xb1,bus,user);}
    if(flag==2)cpu_time(16,16,12,10,16);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b, addq.b, bra.s, rts */
    if(flag==2){*R(a+34u)=5;*R(state+1u)=8;*R(state)=3;return S3K_OK;}
    cpu_time(16,*R(state+1u)!=1?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_465C6: subq.b, bne.s */
    if(*R(state+1u)==1)cpu_time(16,12);                                             /* TONGARA-EXTRAS: 68000 time: move.b, clr.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_465D4: rts */
    --*R(state+1u);if(!*R(state+1u)){*R(a+34u)=3;put(m,state,0);}return S3K_OK;
}
S3kResult s3k_ssz_retracting_spring_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x46426u||code==0x46452u;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a);
    if(code==0x46426u)cpu_time(20,20,16,16,16,16,24);                               /* TONGARA-EXTRAS: 68000 time: Obj_SSZRetractingSpring: move.l to move.l */
    if(code==0x46426u){s3k_put32(o,0x46452);o[4]|=4;o[6]=16;o[7]=24;put(m,a+8u,0x180);put(m,a+10u,0x3a2);s3k_put32(o+12,0x46d20);}
    cpu_time(16,(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&1u)?8:10);                      /* TONGARA-EXTRAS: 68000 time: loc_46452: btst, beq.s */
    if(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&1u){uint8_t frame=o[34];
        cpu_time(4,12,8,4,8,12,4,8,16,(o[42]&1u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: moveq to btst, beq.s */
        if(o[42]&1u)cpu_time(8,6);                                                  /* TONGARA-EXTRAS: 68000 time: addi.w, exg */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_46482: lea, jsr sub_46514 */
        int near1=nearby(m,a,S3K_RAM_PLAYER_1);
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr sub_46514 */
        int near2=nearby(m,a,S3K_RAM_PLAYER_2);
        cpu_time(12,4,(near1||near2)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.b, tst.w, bne.s */
        if(!near1 && !near2) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,frame?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
            if(frame) cpu_time(24,4,8,frame-1u<3u?10:8);                            /* TONGARA-EXTRAS: 68000 time: clr.l, subq.b, cmpi.b, blo.s */
            if(frame-1u>=3u) cpu_time(4,10);                                        /* TONGARA-EXTRAS: 68000 time: moveq, bra.s */
        } /* TONGARA-EXTRAS: 68000 time */
        if(near1||near2)cpu_time(8,frame>=3?10:8);                                  /* TONGARA-EXTRAS: 68000 time: loc_464AE: cmpi.b, bhs.s */
        if((near1||near2)&&frame<3)cpu_time(4,frame?10:8);                          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if((near1||near2)&&!frame)cpu_time(4,20);                                   /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if(!near1&&!near2){if(frame){s3k_put32(o+46,0);--frame;if(frame>=3)frame=2;}}else if(frame<3){if(!frame)TRY(s3k_play_sfx(m,0x9a,bus,user));
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: loc_464C0: addq.b */
            ++frame;}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_464C2: move.b */
        o[34]=frame;}
    cpu_time(20,16,o[34]>=2?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_464C6: move.w, cmpi.b, bhs.s */
    if(o[34]<2)cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(4,4,8,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_464DA: moveq, moveq, lea, move.w, jsr sub_1DD0E */
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: sub_1DD0E: lea, moveq */
    cpu_movem_l(4,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s sub_1DD24 */
    uint16_t x=w(m,a+16u);put(m,a+18u,x);if(o[34]<2)put(m,a+16u,0x7fff);uint16_t collision_x=w(m,a+16u);S3kSolidResult solid;TRY(s3k_solid_object_sloped_1p(m,a,S3K_RAM_PLAYER_1,35,16,collision_x,0x468dc,3,bus,user,&solid));
    cpu_movem_l(4,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, addq.b */
    uint32_t d6=(solid.d6&0xffffff00u)|((solid.d6+1u)&255u);TRY(s3k_solid_object_sloped_1p(m,a,S3K_RAM_PLAYER_2,35,16,collision_x,0x468dc,d6,bus,user,&solid));
    cpu_time(20,4,8,8,8,18);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, swap, move.w, lea, lea, bsr.s sub_46536 */
    put(m,a+16u,w(m,a+18u));uint16_t contact=(uint16_t)(solid.d6>>16);TRY(player(m,a,S3K_RAM_PLAYER_1,a+46u,contact,bus,user));
    cpu_time(8,8,8,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, lsr.w, lea, lea, bsr.s sub_46536 */
    TRY(player(m,a,S3K_RAM_PLAYER_2,a+48u,(uint16_t)(contact>>1),bus,user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a);
}
