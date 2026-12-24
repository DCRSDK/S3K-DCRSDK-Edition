/* Original SOZ1 end-room controller/masking door and moving door. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r=(e);if(r!=S3K_OK)return r;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
static S3kResult door_move(S3kMemory *m,uint32_t a,int direction){
    int step=(w(m,S3K_RAM_LEVEL_FRAME_COUNTER)&3u)?direction:direction*2;
    cpu_time(12,8,(w(m,S3K_RAM_LEVEL_FRAME_COUNTER)&3u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: sub_560A2: move.w, andi.w, bne.s */
    if(!(w(m,S3K_RAM_LEVEL_FRAME_COUNTER)&3u))cpu_time(4);                          /* TONGARA-EXTRAS: 68000 time: add.w */
    cpu_time(16,12,12,12,8,12,8,14,8,12,12,16);                                     /* TONGARA-EXTRAS: 68000 time: add.w, move.w, add.w, move.w, lea, move.w, andi.w, move.b, andi.w, add.w, move.w, rts */
    uint16_t offset=(uint16_t)(w(m,a+46u)+step);p(m,a+46u,offset);
    p(m,a+20u,(uint16_t)(w(m,a+26u)+offset));
    const uint8_t *shake;TRY(s3k_rom_slice(&m->rom,0x4f438u+(offset&63u),1,&shake));
    p(m,a+16u,(uint16_t)(w(m,a+24u)+(*shake&1u)));return S3K_OK;
}
S3kResult s3k_soz_room_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=1;
    if(code==0x55f48u){
        cpu_time(4,12,14,10);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, jmp, bra.w */
        switch(*R(a+5u)){
        case 0:
            cpu_time(12,w(m,0xffffeeccu)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_55F5E: tst.w, bne.s */
            if(w(m,0xffffeeccu))cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: rts */
            else cpu_time(16,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, addq.b */
            if(w(m,0xffffeeccu))return S3K_OK;
            p(m,a+46u,60);*R(a+5u)+=4;
            /* fall through */
        case 4:p(m,a+46u,(uint16_t)(w(m,a+46u)-1u));
            cpu_time(16,w(m,a+46u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_55F6E: subq.w, bne.s */
            if(w(m,a+46u))cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
            else cpu_time(16,16);                                                   /* TONGARA-EXTRAS: 68000 time: st, addq.b */
            if(w(m,a+46u))return S3K_OK;
            *R(0xffffeed4u)=0xff;*R(a+5u)+=4;
            /* fall through */
        case 8:{
            cpu_time(12,w(m,0xffffeed4u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_55F7C: tst.w, bne.s */
            if(w(m,0xffffeed4u))cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: rts */
            if(w(m,0xffffeed4u))return S3K_OK;
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
            uint32_t object;uint16_t counter;int found;TRY(s3k_allocate_object(m,&object,&counter,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found)cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: move.l */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_55F90: jmp Delete_Current_Sprite */
            if(found)s3k_put32(R(object),0x76a12u);
            return s3k_delete_sprite(m,a);
        }
        default:return S3K_UNMAPPED;
        }
    }
    if(code==0x55f98u)cpu_time(20,16,16,16,24,16);                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b, move.w, move.l, move.w */
    if(code==0x55f98u){s3k_put32(R(a),0x55fbe);*R(a+4u)=4;*R(a+7u)=0x24;p(m,a+8u,0x200);s3k_put32(R(a+12u),0x5611e);p(m,a+20u,0xa00);code=0x55fbe;}
    if(code==0x55fbeu||code==0x55fcau){
        if(code==0x55fbeu)cpu_time(12,*R(S3K_RAM_ZONE_ACT+1u)?8:10);                /* TONGARA-EXTRAS: 68000 time: loc_55FBE: tst.b, beq.s */
        if(code==0x55fbeu&&*R(S3K_RAM_ZONE_ACT+1u))cpu_time(12);                    /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        if(code==0x55fbeu&&*R(S3K_RAM_ZONE_ACT+1u))return s3k_delete_sprite(m,a);
        cpu_time(20,16,12);                                                         /* TONGARA-EXTRAS: 68000 time: loc_55FCA: move.w, st, jmp Draw_Sprite */
        p(m,a+16u,w(m,0xffffee78u));*R(0xffffef3au)=0xff;return s3k_draw_sprite(m,a);
    }
    if(code==0x55fdau)cpu_time(20,16,16,16,16,24,16,16,16);                         /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b, move.w, move.w, move.l, move.w, move.w, move.b */
    if(code==0x55fdau){s3k_put32(R(a),0x56012);*R(a+4u)=4;*R(a+7u)=0x24;p(m,a+8u,0x380);p(m,a+10u,0xc029);s3k_put32(R(a+12u),0x5611e);p(m,a+24u,0x439c);p(m,a+26u,0x9d4);*R(a+34u)=1;code=0x56012;}
    if(code==0x56012u){
        cpu_time(20,12,w(m,0xffffeed4u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_56012: bclr, tst.w, bne.s */
        if(!w(m,0xffffeed4u))cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
        *R(a+4u)&=0x7f;if(!w(m,0xffffeed4u))return S3K_OK;code=0x56020;}
    if(code==0x56020u)cpu_time(4,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_56020: moveq, jsr Play_SFX */
    if(code==0x56020u){TRY(s3k_play_sfx(m,0x8f,bus,user));
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.l */
        p(m,0xffffeed2u,0xf6);s3k_put32(R(a),0x56034);code=0x56034;}
    if(code==0x56034u){
        cpu_time(4,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_56034: moveq, bsr.s sub_560A2 */
        TRY(door_move(m,a,1));
        cpu_time(16,w(m,a+46u)>=0x58?8:10);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(w(m,a+46u)>=0x58)cpu_time(16,16,20);                                     /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, move.l */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_56050: jmp Draw_Sprite */
        if(w(m,a+46u)>=0x58){p(m,a+46u,0x58);p(m,0xffffeed4u,0);s3k_put32(R(a),0x56056);}return s3k_draw_sprite(m,a);}
    if(code==0x56056u){
        cpu_time(12,*R(S3K_RAM_ZONE_ACT+1u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: loc_56056: tst.b, beq.s */
        if(*R(S3K_RAM_ZONE_ACT+1u))cpu_time(12);                                    /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        if(*R(S3K_RAM_ZONE_ACT+1u))return s3k_delete_sprite(m,a);
        code=0x56062;}
    if(code==0x56062u){
        cpu_time(20,12,w(m,0xffffeed4u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_56062: bclr, tst.w, bne.s */
        if(!w(m,0xffffeed4u))cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
        *R(a+4u)&=0x7f;if(!w(m,0xffffeed4u))return S3K_OK;code=0x56070;}
    if(code==0x56070u){
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_56070: moveq, jsr Play_SFX */
        TRY(s3k_play_sfx(m,0x8f,bus,user));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(R(a),0x5607e);code=0x5607e;}
    if(code==0x5607eu){
        cpu_time(4,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_5607E: moveq, bsr.s sub_560A2 */
        TRY(door_move(m,a,-1));
        cpu_time(12,s3k_signed16(w(m,a+46u))<0?8:10);                               /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if(s3k_signed16(w(m,a+46u))<0)cpu_time(16,16,16,20);                        /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, clr.w, move.l */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_5609C: jmp Draw_Sprite */
        if(s3k_signed16(w(m,a+46u))<0){p(m,a+46u,0);p(m,0xffffeed2u,0xfd);p(m,0xffffeed4u,0);s3k_put32(R(a),0x56012);}return s3k_draw_sprite(m,a);}
    *handled=0;return S3K_OK;
}
