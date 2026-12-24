/* Original snowboard rider animation, speed gates and scripted slope poses. */
#include "s3k_icz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(const uint8_t *p,unsigned at){return s3k_be16(p+at);}
static void put(uint8_t *p,unsigned at,uint16_t value){s3k_put16(p+at,value);}
static S3kResult animate(S3kMemory *m,uint8_t *o){
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
    return s3k_animate_sprite(&m->rom,(S3kObject *)(void *)o,0x39476u,0);
}
static S3kResult draw(S3kMemory *m,uint32_t object){
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_3968E */
    TRY(s3k_icz_snowboard_art(m,object,1));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,object);
}
static S3kResult make_dust(S3kMemory *m,uint32_t object){
    cpu_time(18,20);                                                                /* TONGARA-EXTRAS: 68000 time: bsr.s sub_39924 (every call), jsr AllocateObjectAfterCurrent */
    uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,object,&child,&counter,&found));
    cpu_time(found?12:10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.w */
    if(!found)cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if(!found)return S3K_OK;
    cpu_time(20,16,24,16,16,16,16,16,20,20,20,20);                                  /* TONGARA-EXTRAS: 68000 time: move.l to addi.w, jsr Random_Number */
    uint8_t *o=RAM(m,child),*p=RAM(m,S3K_RAM_PLAYER_1);s3k_put32(o,0x399a6u);put(o,10,0x6b8);s3k_put32(o+12,0x399d8u);put(o,8,0x100);o[7]=4;o[6]=4;o[4]=0x84;put(o,32,1);put(o,16,w(p,16));put(o,20,(uint16_t)(w(p,20)+20u));
    uint32_t seed=s3k_be32(RAM(m,S3K_RAM_RNG_SEED)),value=s3k_random_number(&seed);s3k_put32(RAM(m,S3K_RAM_RNG_SEED),seed);
    cpu_time(4,8,4,20,12,16,4,8,16,4,8,16,16);                                      /* TONGARA-EXTRAS: 68000 time: move.l to sub.w, rts */
    put(o,26,(uint16_t)(0u-(value&0x1ffu)));put(o,24,0xff00);put(o,16,(uint16_t)(w(o,16)-(value&15u)));put(o,20,(uint16_t)(w(o,20)-((value>>16)&15u)));return S3K_OK;
}
static S3kResult dust_call(S3kMemory *m,uint32_t code,uint32_t object,int *handled){
    uint8_t *o=RAM(m,object),*p=RAM(m,S3K_RAM_PLAYER_1);
    if(code==0x398e0u)cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
    if(code==0x398e0u){s3k_put32(o,0x398e6u);code=0x398e6u;}
    if(code==0x398e6u){
        cpu_time(12,8,12,p[46]?10:8);                                               /* TONGARA-EXTRAS: 68000 time: movea.w, lea, tst.b, bne.s */
        if(!p[46])cpu_time(12);                                                     /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        else cpu_time(16,(p[42]&2u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if(p[46] && (p[42]&2u))cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: rts */
        if(!p[46])return s3k_delete_sprite(m,object);
        if(p[42]&2u)return S3K_OK;
        TRY(make_dust(m,object));TRY(make_dust(m,object));uint8_t *parent=RAM(m,(uint32_t)s3k_signed16(w(o,48)));
        cpu_time(16,parent[34]==7?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if(parent[34]!=7)cpu_time(16,parent[34]==8?8:10);                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if(parent[34]==7 || parent[34]==8){for(unsigned i=0;i<6;i++)TRY(make_dust(m,object));}
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    }
    if(code==0x399a6u){
        cpu_time(12,(o[4]&128u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if(!(o[4]&128u))cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        if(!(o[4]&128u))return s3k_delete_sprite(m,object);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
        TRY(s3k_animate_sprite(&m->rom,(S3kObject *)(void *)o,0x399d0u,0));
        cpu_time(12,o[5]?10:8,12);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, jmp Delete_Current_Sprite or Draw_Sprite */
        if(o[5])return s3k_delete_sprite(m,object);
        return s3k_draw_sprite(m,object);}
    *handled=0;return S3K_OK;
}
S3kResult s3k_icz_snowboard_rider_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object),*p=RAM(m,S3K_RAM_PLAYER_1);*handled=1;
    switch(code){
    case 0x393eeu:{put(o,10,0x680);s3k_put32(o+12,0x347e30u);put(o,8,0x100);o[7]=32;o[6]=32;o[4]=4;o[34]=6;put(o,32,1);
        cpu_time(16,24,16,16,16,16,16,16,20);                                       /* TONGARA-EXTRAS: 68000 time: move.w to jsr AllocateObjectAfterCurrent */
        uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,object,&child,&counter,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if(found)cpu_time(20,12);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        if(found){uint8_t *c=RAM(m,child);s3k_put32(c,0x398e0u);put(c,48,(uint16_t)object);}s3k_put32(o,0x3943au);code=0x3943au;break;}
    case 0x3943au:case 0x394a0u:case 0x395feu:case 0x39676u:break;
    default:return dust_call(m,code,object,handled);
    }
    if(code==0x39676u)cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if(code==0x39676u)return s3k_delete_sprite(m,object);
    if(code==0x395feu){
        cpu_time(8,12,16,12,16,o[54]==1?10:8);                                      /* TONGARA-EXTRAS: 68000 time: lea, move.w, addq.w, lea, cmpi.b, beq.s */
        if(o[54]!=1)cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: lea */
        uint16_t offset=w(o,52);put(o,52,(uint16_t)(offset+6u));uint32_t table=(o[54]==1?0x344e80u:0x344f48u)+(uint32_t)s3k_signed16(offset);const uint8_t *data;TRY(s3k_rom_slice(&m->rom,table,8,&data));
        put(o,16,s3k_be16(data));put(p,16,s3k_be16(data));put(o,20,s3k_be16(data+2));put(p,20,s3k_be16(data+2));o[34]=(uint8_t)s3k_be16(data+4);
        cpu_time(12,8,12,12,8,12,12,8,12,8,(s3k_be16(data+6)&0x8000u)?8:10);        /* TONGARA-EXTRAS: 68000 time: lea to tst.w, bpl.s */
        if(s3k_be16(data+6)&0x8000u)cpu_time(16,16,16,20);                          /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.l */
        if(s3k_be16(data+6)&0x8000u){p[70]=14;p[71]=15;p[46]=2;s3k_put32(o,0x394a0u);}
        cpu_time(12,12,o[34]!=o[50]?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.b, cmp.b, beq.s */
        if(o[34]!=o[50])cpu_time(4,20);                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if(o[34]!=o[50]){TRY(s3k_play_sfx(m,0x7e,bus,user));}
        return draw(m,object);
    }
    if(code==0x3943au)cpu_time(8,20,20,16,(p[42]&2u)?10:8);                         /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, btst, bne.s */
    if(code==0x3943au && !(p[42]&2u))cpu_time(16,20);                               /* TONGARA-EXTRAS: 68000 time: move.b, move.l */
    if(code==0x394a0u)cpu_time(8,20,20,4,12,4,14,22,16,(p[42]&2u)?8:10);            /* TONGARA-EXTRAS: 68000 time: lea to btst, beq.s */
    put(o,16,w(p,16));put(o,20,w(p,20));
    if(code==0x3943au){if(!(p[42]&2u)){o[32]=1;s3k_put32(o,0x394a0u);}TRY(animate(m,o));return draw(m,object);}
    const uint8_t *data;unsigned index=(uint8_t)(p[38]+5u)>>4;TRY(s3k_rom_slice(&m->rom,0x394f2u+index,1,&data));o[32]=*data;
    if(p[42]&2u)cpu_time(16,12,w(p,24)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, tst.w, beq.s */
    if((p[42]&2u) && w(p,24))cpu_time(16,s3k_signed16(w(p,24))<0x1000?10:8);        /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
    if((p[42]&2u) && w(p,24) && s3k_signed16(w(p,24))>=0x1000)cpu_time(16);         /* TONGARA-EXTRAS: 68000 time: move.w */
    if(p[42]&2u)cpu_time(16,s3k_signed16(w(p,26))>=-0x200?10:8);                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
    if((p[42]&2u) && s3k_signed16(w(p,26))<-0x200)cpu_time(16,10);                  /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
    if(p[42]&2u){o[32]=0;if(w(p,24) && s3k_signed16(w(p,24))>=0x1000)put(p,24,0x1000);if(s3k_signed16(w(p,26))<-0x200)put(p,26,0xfe00);}
    else{
        cpu_time(12,8,(s3k_be16(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER))&15u)?10:8);     /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
        if(!(s3k_be16(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER))&15u))cpu_time(4,20);      /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if(!(s3k_be16(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER))&15u))TRY(s3k_play_sfx(m,0xc8,bus,user));
        uint16_t x=w(p,16);unsigned slope=(x>=0x1310u && x<0x1330u)?1u:(x>=0x2210u && x<0x2230u)?2u:0u;
        cpu_time(16,x<0x1310u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(x>=0x1310u)cpu_time(4,16,x<0x1330u?10:8);                                /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, blo.s */
        if(x>=0x1330u)cpu_time(16,x<0x2210u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(x>=0x2210u)cpu_time(16,x>=0x2230u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(x>=0x2210u && x<0x2230u)cpu_time(4);                                     /* TONGARA-EXTRAS: 68000 time: moveq */
        if(slope)cpu_time(12,slope==o[54]?10:8);                                    /* TONGARA-EXTRAS: 68000 time: cmp.b, beq.s */
        if(slope && slope!=o[54])cpu_time(12,16,20,16);                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.l, move.w */
        if(slope && slope!=o[54]){o[54]=(uint8_t)slope;p[46]=3;s3k_put32(o,0x395feu);put(o,52,0);}
    }
    TRY(animate(m,o));
    int fast=s3k_signed16(w(p,28))>=0x1000,crash=w(p,16)>=0x3880u && !w(p,24);      /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(16,o[34]!=8?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if(o[34]==8)cpu_time(16,fast?8:10);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
    if(o[34]==8 && fast)cpu_time(20,10);                                            /* TONGARA-EXTRAS: 68000 time: subi.w, bra.s */
    if(o[34]!=8 || !fast)cpu_time(16,fast?10:8);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
    if(!fast)cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16,w(p,16)<0x3880u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if(w(p,16)>=0x3880u)cpu_time(12,w(p,24)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(crash)cpu_time(20,20,16,16,16,16,16,4,20);                                   /* TONGARA-EXTRAS: 68000 time: move.l to moveq, jsr Play_SFX */
    if(o[34]==8 && s3k_signed16(w(p,28))>=0x1000)put(p,28,(uint16_t)(w(p,28)-8u));
    else if(s3k_signed16(w(p,28))<0x1000)put(p,28,0x1000);
    if(w(p,16)>=0x3880u && !w(p,24)){s3k_put32(o,0x39676u);p[42]|=2u;put(p,24,0xfe00);put(p,26,0xfc00);p[32]=0x19;p[46]=0;s3k_put16(RAM(m,S3K_RAM_SCREEN_SHAKE_FLAG),20);TRY(s3k_play_sfx(m,0x5f,bus,user));s3k_put16(RAM(m,0xfffff708u),2);}
    if(crash)cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16,(p[42]&2u)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if(!(p[42]&2u))cpu_time(12,12,o[34]==o[50]?10:8);                               /* TONGARA-EXTRAS: 68000 time: move.b, cmp.b, beq.s */
    if(!(p[42]&2u) && o[34]!=o[50])cpu_time(8,o[34]==7?10:8);                       /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if(!(p[42]&2u) && o[34]!=o[50] && o[34]!=7)cpu_time(8,o[34]!=8?10:8);           /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if(!(p[42]&2u) && o[34]!=o[50] && (o[34]==7 || o[34]==8))cpu_time(4,20);        /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if(!(p[42]&2u) && o[34]!=o[50] && (o[34]==7 || o[34]==8))TRY(s3k_play_sfx(m,0x7e,bus,user));
    return draw(m,object);
}
