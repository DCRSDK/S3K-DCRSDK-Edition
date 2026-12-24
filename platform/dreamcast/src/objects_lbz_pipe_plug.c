/* Original pipe-plug breakup; preserve byte priority copy and missing height. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static S3kResult readword(S3kMemory*m,uint32_t a,uint16_t*out){uint8_t h,l;TRY(s3k_read8(m,a,&h));TRY(s3k_read8(m,a+1,&l));*out=(uint16_t)((unsigned)h*256u+l);return S3K_OK;}
static void attributes(uint8_t*child,const uint8_t*parent,uint32_t code,uint32_t map,uint8_t render){s3k_put32(child,code);s3k_put32(child+12,map);child[4]=render;s3k_put16(child+10,s3k_be16(parent+10));child[8]=parent[8];child[7]=parent[7];}
S3kResult s3k_lbz_pipe_plug_smash(S3kMemory*m,uint32_t object,uint32_t velocities,S3kZ80Bus bus,void*user){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(12,4,12,4,16,8,18,12,12,4);                                            /* TONGARA-EXTRAS: 68000 time: PipePlugSmashObject: lea to moveq */
    uint8_t*o=RAM(m,object);uint32_t map=s3k_be32(o+12);uint16_t offset;TRY(readword(m,map+2u*o[34],&offset));uint32_t pieces=map+0x1au+(uint32_t)s3k_signed16(offset);uint8_t render=o[4];
    for(unsigned i=0;i<12;i++){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_27618: jsr AllocateObjectAfterCurrent */
        uint32_t child;uint16_t count;int found;TRY(s3k_allocate_object_after(m,object,&child,&count,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if(!found) cpu_time(4,12);                                                  /* TONGARA-EXTRAS: 68000 time: loc_276D0: moveq, jmp Play_SFX */
        if(!found)return s3k_play_sfx(m,0x59,bus,user);
        cpu_time(12,16,12,20,20,20,16,16,16,20,8,8,4,12,12,8,12,12,i<11u?10:14);    /* TONGARA-EXTRAS: 68000 time: move.l to move.w, dbf */
        uint8_t*c=RAM(m,child);attributes(c,o,0x275b2,map,render);uint16_t vx,vy,dx;uint8_t dy,frame;TRY(readword(m,velocities,&vx));TRY(readword(m,velocities+2,&vy));velocities+=4;s3k_put16(c+24,vx);s3k_put16(c+26,vy);TRY(s3k_read8(m,0x275e6u+i,&frame));c[34]=frame;c[35]=frame;TRY(s3k_read8(m,pieces,&dy));pieces+=4;TRY(readword(m,pieces,&dx));pieces+=2;s3k_put16(c+20,(uint16_t)(s3k_be16(o+20)+(dy&128u?dy-256u:dy)));s3k_put16(c+16,(uint16_t)(s3k_be16(o+16)+dx));}
    cpu_time(4,12,4,16,18,8,4,4,20,12,12,4,10);                                     /* TONGARA-EXTRAS: 68000 time: moveq to bra.s */
    TRY(readword(m,map+2u*o[34],&offset));uint32_t mapping=map+(uint32_t)s3k_signed16(offset)+2u;o[4]|=32u;render=o[4];uint32_t code=s3k_be32(o),child=object;
    for(unsigned i=0;i<4;i++){if(i){
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_27692: jsr AllocateObjectAfterCurrent */
            uint16_t count;int found;TRY(s3k_allocate_object_after(m,object,&child,&count,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(!found)break;
            cpu_time(8);                                                            /* TONGARA-EXTRAS: 68000 time: addq.w */
            mapping+=6;}
        cpu_time(12,16,12,20,20,20,20,20,16,16,i<3u?10:14);                         /* TONGARA-EXTRAS: 68000 time: loc_2769C: move.l to move.w, dbf */
        uint8_t*c=RAM(m,child);attributes(c,o,code,mapping,render);s3k_put16(c+16,s3k_be16(o+16));s3k_put16(c+20,s3k_be16(o+20));uint16_t vx,vy;TRY(readword(m,velocities,&vx));TRY(readword(m,velocities+2,&vy));velocities+=4;s3k_put16(c+24,vx);s3k_put16(c+26,vy);}
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_276D0: moveq, jmp Play_SFX */
    return s3k_play_sfx(m,0x59,bus,user);
}
S3kResult s3k_lbz_pipe_fragment_call(S3kMemory*m,uint32_t code,uint32_t object,int*handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x27592u || code==0x275b2u;if(!*handled)return S3K_OK;uint8_t*o=RAM(m,object);
    if(code==0x275b2u){                                                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,20,16,16,o[35]+1u<6u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_275B2: moveq, move.b, addq.b, cmpi.b, blo.s */
        if(o[35]+1u>=6u) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(code==0x275b2u){o[34]=o[35];o[35]++;if(o[35]>=6)o[35]=0;}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    s3k_move_sprite2((S3kObject*)(void*)o);
    cpu_time(20,12,(o[4]&128u)?12:10,12);                                           /* TONGARA-EXTRAS: 68000 time: addi.w, tst.b, bpl.w, jmp Draw_Sprite or Delete_Current_Sprite */
    s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)+24u));return (o[4]&128u)?s3k_draw_sprite(m,object):s3k_delete_sprite(m,object);
}

static S3kResult on_screen(S3kMemory*m,uint32_t object){uint8_t*o=RAM(m,object);uint16_t delta=(uint16_t)((s3k_be16(o+16)&0xff80u)-s3k_be16(RAM(m,S3K_RAM_CAMERA_COARSE_BACK)));
    cpu_time(12,8,12,8,delta>0x280?10:12);                                          /* TONGARA-EXTRAS: 68000 time: Sprite_OnScreen_Test: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if(delta<=0x280){                                                               /* TONGARA-EXTRAS: 68000 time */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w Draw_Sprite */
    }else{                                                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,s3k_be16(o+72)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_1B5A0: move.w, beq.s */
        if(s3k_be16(o+72)) cpu_time(4,16);                                          /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_1B5AC: bra.w Delete_Current_Sprite */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(delta<=0x280)return s3k_draw_sprite(m,object);
    uint16_t respawn=s3k_be16(o+72);if(respawn)*RAM(m,(uint32_t)s3k_signed16(respawn))&=127u;return s3k_delete_sprite(m,object);}
S3kResult s3k_lbz_pipe_plug_call(S3kMemory*m,uint32_t code,uint32_t object,S3kZ80Bus bus,void*user,int*handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x273e4u || code==0x27424u;if(!*handled)return S3K_OK;uint8_t*o=RAM(m,object);
    if(code==0x273e4u) cpu_time(16,24,16,16,16,24,16,16,16,20);                     /* TONGARA-EXTRAS: 68000 time: Obj_LBZPipePlug: move.b to move.l */
    if(code==0x273e4u){o[30]=16;s3k_put32(o+12,0x226854);s3k_put16(o+10,0x42e6);o[7]=16;o[6]=32;s3k_put32(o+60,0x276d8);o[4]=4;s3k_put16(o+8,0x200);o[34]=7;s3k_put32(o,0x27424);}
    uint8_t*p1=RAM(m,S3K_RAM_PLAYER_1),*p2=RAM(m,S3K_RAM_PLAYER_2);
    cpu_time(20,20,8,8,8,12,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_27424: move.w to jsr SolidObjectFull */
    s3k_put16(o+48,s3k_be16(p1+24));s3k_put16(o+50,s3k_be16(p2+24));S3kSolidResult solid;TRY(s3k_solid_object_full(m,object,27,32,33,s3k_be16(o+16),0,bus,user,&solid));
    cpu_time(12,8,(o[42]&0x60u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if(!(o[42]&0x60u)) cpu_time(12);                                                /* TONGARA-EXTRAS: 68000 time: loc_27450: jmp Sprite_OnScreen_Test */
    if(!(o[42]&0x60u))return on_screen(m,object);
    uint8_t*player=p1;uint16_t speed=s3k_be16(o+48),absolute=(speed&0x8000u)?(uint16_t)(0u-speed):speed;int first=(o[42]&32u) && p1[32]==2 && absolute>=0x480;
    cpu_time(8,12,16,(o[42]&32u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_27456: lea, move.w, btst, beq.s */
    if(o[42]&32u){                                                                  /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,p1[32]==2?8:10);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if(p1[32]==2){                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,(speed&0x8000u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
            if(speed&0x8000u) cpu_time(4);                                          /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(8,absolute<0x480?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_27474: cmpi.w, blo.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(first){                                                                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20,(o[42]&64u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
        if(o[42]&64u){                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,20,16,p2[32]==2?8:10);                                       /* TONGARA-EXTRAS: 68000 time: lea, bclr, cmpi.b, bne.s */
            if(p2[32]==2) cpu_time(20,20,10);                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bra.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(first){if(o[42]&64u){o[42]&=(uint8_t)~64u;p2[42]&=(uint8_t)~32u;if(p2[32]==2){s3k_put16(p2+24,s3k_be16(o+50));s3k_put16(p2+28,s3k_be16(p2+24));}}}
    else{player=p2;speed=s3k_be16(o+50);absolute=(speed&0x8000u)?(uint16_t)(0u-speed):speed;
        cpu_time(8,12,16,(o[42]&64u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_274A2: lea, move.w, btst, beq.s */
        if(o[42]&64u){                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,p2[32]==2?8:10);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
            if(p2[32]==2){                                                          /* TONGARA-EXTRAS: 68000 time */
                cpu_time(4,(speed&0x8000u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
                if(speed&0x8000u) cpu_time(4);                                      /* TONGARA-EXTRAS: 68000 time: neg.w */
                cpu_time(8,absolute<0x480?10:12);                                   /* TONGARA-EXTRAS: 68000 time: loc_274C0: cmpi.w, blo.w */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!(o[42]&64u) || p2[32]!=2 || absolute<0x480) cpu_time(12);               /* TONGARA-EXTRAS: 68000 time: loc_27450: jmp Sprite_OnScreen_Test */
        if(!(o[42]&64u) || p2[32]!=2 || absolute<0x480)return on_screen(m,object);
        cpu_time(20,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: bclr, beq.s, bclr */
        o[42]&=(uint8_t)~64u;p2[42]&=(uint8_t)~32u;}
    cpu_time(20,(o[42]&32u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_274D6: bclr, beq.s */
    if(o[42]&32u) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: bclr */
    if(o[42]&32u){o[42]&=(uint8_t)~32u;p1[42]&=(uint8_t)~32u;}s3k_put16(player+24,speed);uint16_t x=(uint16_t)(s3k_be16(player+16)+4u);uint32_t velocities=0x276d8u;
    cpu_time(12,16,12,12,12,s3k_be16(o+16)<x?10:8);                                 /* TONGARA-EXTRAS: 68000 time: loc_274E4: move.w, addq.w, lea, move.w, cmp.w, blo.s */
    if(s3k_be16(o+16)>=x) cpu_time(20,12);                                          /* TONGARA-EXTRAS: 68000 time: subi.w, lea */
    if(s3k_be16(o+16)>=x){x=(uint16_t)(x-8u);velocities=0x27718u;}s3k_put16(player+16,x);s3k_put16(player+28,speed);
    uint8_t subtype=o[44];
    cpu_time(20,12,subtype?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_27508: move.w, move.b, beq.s */
    if(subtype){int exhaust=1;
        cpu_time(8,subtype!=31?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if(subtype==31){
            cpu_time(16,16,12,*RAM(m,0xfffffe19u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: move.b, move.w, tst.b, beq.s */
            if(*RAM(m,0xfffffe19u)) cpu_time(16,10);                                /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
            *RAM(m,0xfffff7c2u)=1;s3k_put16(RAM(m,S3K_RAM_TARGET_WATER_LEVEL),0x660);if(*RAM(m,0xfffffe19u))*RAM(m,0xfffff64cu)=2;}else{
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_27534: jsr AllocateObjectAfterCurrent */
            uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,object,&child,&counter,&found));
            cpu_time(found?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: bne.w */
            if(found) cpu_time(20,20,20,16,16,12);                                  /* TONGARA-EXTRAS: 68000 time: move.l to move.b */
            if(!found)exhaust=0;else{uint8_t*c=RAM(m,child);s3k_put32(c,0x295c2);s3k_put16(c+16,s3k_be16(o+16));s3k_put16(c+20,(uint16_t)(s3k_be16(o+20)+2u));c[36]=7;c[44]=subtype;}}
        if(exhaust){
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_2755E: jsr AllocateObjectAfterCurrent */
            uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,object,&child,&counter,&found));
            cpu_time(found?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: bne.w */
            if(found) cpu_time(20,20,20,20,16,12);                                  /* TONGARA-EXTRAS: 68000 time: move.l to move.b */
            if(found){uint8_t*c=RAM(m,child);s3k_put32(c,0x29896);s3k_put16(c+16,s3k_be16(o+16));s3k_put16(c+20,(uint16_t)(s3k_be16(o+20)-32u));s3k_put16(c+26,1);c[44]=subtype;}}}
    cpu_time(20,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_2758A: move.l, bsr.s PipePlugSmashObject */
    s3k_put32(o,0x27592);TRY(s3k_lbz_pipe_plug_smash(m,object,velocities,bus,user));int fragment;return s3k_lbz_pipe_fragment_call(m,0x27592,object,&fragment);
}
