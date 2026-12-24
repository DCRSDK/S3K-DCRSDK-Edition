/* Tunnel exit smoke, water trickles and continuous waterfall emitters. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t word(const uint8_t *p,unsigned a){return s3k_be16(p+a);}
static void attributes(uint8_t *p,uint16_t priority){s3k_put32(p+12,0x29c8a);s3k_put16(p+10,0x42ea);p[7]=16;p[6]=16;s3k_put16(p+8,priority);}
static S3kResult allocate(S3kMemory *m,uint32_t object,uint8_t **child){uint32_t address;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,object,&address,&counter,&found));*child=found?RAM(m,address):NULL;return S3K_OK;}
S3kResult s3k_tunnel_exhaust_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    (void)bus;(void)user;if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x29896 || code==0x2990a || code==0x299c6 || code==0x299f4 || code==0x29a24 || code==0x29a54 || code==0x29abe || code==0x29af8;if(!*handled)return S3K_OK;
    uint8_t *o=RAM(m,object);uint8_t frame=*RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER+1);
    if(code==0x29896){
        cpu_time(24,16,16,16,20,16,12,o[44]?8:10);                                  /* TONGARA-EXTRAS: 68000 time: Obj_TunnelExhaustControl: move.l, move.w, move.b, move.b, ori.b, move.w, tst.b, beq.s */
        if(o[44])cpu_time(20,10);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, bra.w Obj_TunnelExContinuous */
        attributes(o,0x180);o[4]|=4u;
        if(o[44]){s3k_put32(o,0x29a54);code=0x29a54;}
        else{uint16_t vy=word(o,26);
            cpu_time(16,12,vy?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_298CC: move.w, tst.w, beq.s */
            if(vy)cpu_time((vy&0x8000u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: bmi.s */
            if(vy && !(vy&0x8000u))cpu_time(16,10);                                 /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
            if(!vy)cpu_time(16,12,(word(o,24)&0x8000u)?10:8);                       /* TONGARA-EXTRAS: 68000 time: loc_298E2: move.w, tst.w, bmi.s */
            if(!vy && !(word(o,24)&0x8000u))cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(12,*RAM(m,S3K_LEVEL_CURRENT_ACT)?10:8,20);                     /* TONGARA-EXTRAS: 68000 time: loc_298F4: tst.b, bne.s, move.l */
            if(!*RAM(m,S3K_LEVEL_CURRENT_ACT))cpu_time(10);                         /* TONGARA-EXTRAS: 68000 time: bra.w Obj_TunnelExSmoke */
            s3k_put16(o+48,60);if(vy){if(!(vy&0x8000u))s3k_put16(o+38,6);}else s3k_put16(o+38,(word(o,24)&0x8000u)?12:18);code=*RAM(m,S3K_LEVEL_CURRENT_ACT)?0x2990a:0x29af8;s3k_put32(o,code);}
    }
    if(code==0x29a54){
        cpu_time(12,8,(frame&3u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: Obj_TunnelExContinuous: move.b, andi.b, bne.s */
        if(!(frame&3u)){uint8_t *p;
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
            TRY(allocate(m,object,&p));
            cpu_time(p?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
            if(p)cpu_time(20,20,20,24,16,16,16,16,16,16,16,16,16);                  /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.l, move.w, move.b, move.b, move.w, move.w, move.w, move.b, move.b, move.w */
            if(p){s3k_put32(p,0x29abe);s3k_put16(p+16,word(o,16));s3k_put16(p+20,word(o,20));attributes(p,0x380);s3k_put16(p+24,0);s3k_put16(p+26,0x400);p[4]=0x84;p[34]=1;s3k_put16(p+46,11);}}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_29AB8: jmp Delete_Sprite_If_Not_In_Range */
        return s3k_delete_sprite_if_not_in_range(m,object);
    }
    if(code==0x29af8){
        cpu_time(12,8,(frame&3u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: Obj_TunnelExSmoke: move.b, andi.b, bne.s */
        if(!(frame&3u)){uint8_t *p;
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
            TRY(allocate(m,object,&p));
            cpu_time(p?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
            if(p)cpu_time(20,20,20,20,20);                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, move.w */
            if(p){s3k_put32(p,0x1e68e);s3k_put16(p+16,word(o,16));s3k_put16(p+20,word(o,20));s3k_put16(p+24,word(o,24));s3k_put16(p+26,word(o,26));}}
    }else if(code==0x2990a){
        uint16_t timer=(uint16_t)(word(o,46)-1u);s3k_put16(o+46,timer);
        cpu_time(16,(timer&0x8000u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: Obj_TunnelExhaustControlMain: subq.w, bpl.s */
        if(timer&0x8000u){s3k_put16(o+46,3);uint8_t *p;
            cpu_time(16,20);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, jsr AllocateObjectAfterCurrent */
            TRY(allocate(m,object,&p));
            cpu_time(p?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
            if(p){                                                                  /* TONGARA-EXTRAS: 68000 time */
                cpu_time(20,20,20,24,16,16,16,16,12,8,word(o,38)==6?8:10);          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.l, move.w, move.b, move.b, move.w, move.w, cmpi.w, bne.s */
                if(word(o,38)==6)cpu_time(20);                                      /* TONGARA-EXTRAS: 68000 time: move.l */
                cpu_time(12,16,16,16,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_29962: lea, move.w, move.w, move.b, move.b */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if(p){s3k_put32(p,word(o,38)==6?0x299f4:0x299c6);s3k_put16(p+16,word(o,16));s3k_put16(p+20,word(o,20));attributes(p,0x380);const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x29992u+word(o,38),6,&data));s3k_put16(p+24,s3k_be16(data));s3k_put16(p+26,s3k_be16(data+2));p[4]=data[4];p[34]=data[5];
            cpu_time(p[34]?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(!p[34]){                                                             /* TONGARA-EXTRAS: 68000 time */
                cpu_time(20,18);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, bsr.s sub_299AA */
                cpu_time(4,12,8,4,14,12,(word(p,24)&0x8000u)?10:8);                 /* TONGARA-EXTRAS: 68000 time: sub_299AA: moveq, move.w, subi.w, neg.w, lsl.w, tst.w, bmi.s */
                if(!(word(p,24)&0x8000u))cpu_time(4);                               /* TONGARA-EXTRAS: 68000 time: neg.w */
                cpu_time(16,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_299C0: add.w, rts */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
                if(!p[34]){s3k_put32(p,0x29a24);uint16_t change=(uint16_t)((uint16_t)(60u-word(o,48))<<4);if(!(word(p,24)&0x8000u))change=(uint16_t)(0u-change);s3k_put16(p+24,(uint16_t)(word(p,24)+change));}}}
    }else{
        if(code==0x29abe){uint16_t timer=(uint16_t)(word(o,46)-1u);s3k_put16(o+46,timer);
            cpu_time(16,(timer&0x8000u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: Obj_TunnelExhaustTimed: subq.w, bpl.s */
            if(timer&0x8000u)cpu_time(16,16);                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
            if(timer&0x8000u){s3k_put16(o+46,11);s3k_put16(o+16,0x7ff0);}}
        cpu_time(12,8,(frame&1u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
        if(!(frame&1u))cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: bchg */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        if(!(frame&1u))o[4]^=code==0x29a24?2u:1u;
        s3k_move_sprite((S3kObject *)(void *)o);
        cpu_time(12,(o[4]&128u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
        if(!(o[4]&128u)){
            uint16_t vy=word(o,26);int discard=code==0x29abe || (code==0x299c6 && !(vy&0x8000u)) || (code==0x299f4 && (int16_t)vy>=0xc00) || (code==0x29a24 && (int16_t)vy>=0x600);
            if(code==0x299c6)cpu_time(12,discard?8:10);                             /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
            if(code==0x299f4 || code==0x29a24)cpu_time(16,discard?8:10);            /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
            if(discard)cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: move.w */
            if(discard)s3k_put16(o+16,0x7ff0);
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,object);
    }
    uint16_t life=(uint16_t)(word(o,48)-1u);s3k_put16(o+48,life);
    cpu_time(16,(life&0x8000u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_29980: subq.w, bpl.s */
    if(life&0x8000u)cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2998C: jmp Delete_Sprite_If_Not_In_Range */
    if(life&0x8000u)s3k_put16(o+16,0x7ff0);
    return s3k_delete_sprite_if_not_in_range(m,object);
}
