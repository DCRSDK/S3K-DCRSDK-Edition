/* SOZ spawning sand blocks: original emitter gate, falling/sliding/decay actors. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r=(e);if(r!=S3K_OK)return r;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t n){s3k_put16(R(a),n);}
S3kResult s3k_soz_spawnblock_emit(S3kMemory *m,uint32_t a){
    if(!m)return S3K_BAD_ARGUMENT;
    uint16_t timer=(uint16_t)(w(m,a+54u)-1u);p(m,a+54u,timer);
    cpu_time(16,(timer&0x8000u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: sub_40302: subq.w, bpl.s */
    if(!(timer&0x8000u))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_4036C: rts */
    if(!(timer&0x8000u))return S3K_OK;
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr AllocateObject */
    p(m,a+54u,127);uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object(m,&child,&counter,&found));
    cpu_time(found?12:10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.w */
    if(found)cpu_time(20,20,20,20,28,20,16,16,16,4,12,14,12,20,20);                 /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b, move.l, move.w, move.w, move.b, move.b, moveq, move.b, lsl.w, move.w, move.w, move.w */
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_40366: move.w, rts */
    if(found){s3k_put32(R(child),0x4036e);p(m,child+16u,w(m,a+16u));p(m,child+20u,w(m,a+20u));*R(child+4u)=*R(a+4u);s3k_put32(R(child+12u),s3k_be32(R(a+12u)));p(m,child+10u,w(m,a+10u));p(m,child+8u,0x280);*R(child+7u)=24;*R(child+6u)=12;p(m,child+52u,(uint16_t)(*R(a+44u)*16u));p(m,child+48u,w(m,a+48u));p(m,child+50u,w(m,a+50u));}
    p(m,a+52u,1);return S3K_OK;
}
static S3kResult lifetime(S3kMemory *m,uint32_t a){
    uint16_t distance=(uint16_t)((w(m,a+48u)&0xff80u)-w(m,S3K_RAM_CAMERA_X_COARSE_BACK));
    cpu_time(12,8,12,12,distance>w(m,a+50u)?10:12);                                 /* TONGARA-EXTRAS: 68000 time: loc_403B0: move.w, andi.w, sub.w, cmp.w, bhi.w */
    if(distance<=w(m,a+50u))cpu_time(12);                                           /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if(distance<=w(m,a+50u))return s3k_draw_sprite(m,a);
    uint16_t respawn=w(m,a+72u);
    cpu_time(12,respawn?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_403CA: move.w, beq.s */
    if(respawn)cpu_time(4,16);                                                      /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_403D6: jmp Delete_Current_Sprite */
    if(respawn)*R((uint32_t)(int32_t)s3k_signed16(respawn))&=0x7f;
    return s3k_delete_sprite(m,a);
}
static S3kResult floor_probe(S3kMemory *m,uint32_t a,int16_t *distance){uint8_t angle;return s3k_object_floor_distance(m,a,0,0,distance,&angle);}
S3kResult s3k_soz_spawnblock_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=1;
    if(code==0x40276u)cpu_time(24,16,20,16,16,16,4,12,12,16,20,20,20,8,8,12,20);    /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ori.b, move.b, move.b, move.w, moveq, move.b, lsl.w, add.w, move.w, move.w, move.w, andi.w, addi.w, move.w, move.l */
    if(code==0x40276u){s3k_put32(R(a+12u),0x4043a);p(m,a+10u,0x43c0);*R(a+4u)|=4;*R(a+7u)=16;*R(a+6u)=12;p(m,a+8u,0x200);unsigned shift=*R(a+44u)*8u;p(m,a+16u,(uint16_t)(w(m,a+16u)+shift));p(m,a+68u,w(m,a+16u));p(m,a+70u,w(m,a+20u));p(m,a+48u,w(m,a+68u));p(m,a+50u,(uint16_t)((shift&0xff80u)+0x300u));s3k_put32(R(a),0x402cc);code=0x402cc;}
    if(code==0x402ccu){
        uint16_t pause=w(m,a+52u);
        cpu_time(12,pause?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_402CC: tst.w, beq.s */
        if(pause){pause--;p(m,a+52u,pause);
            cpu_time(16,pause?10:12);                                               /* TONGARA-EXTRAS: 68000 time: subq.w, bne.w */
            if(pause)cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_4036C: rts */
            if(pause)return S3K_OK;
            cpu_time(12,*R(0xfffffe84u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
            if(*R(0xfffffe84u))cpu_time(16,16,10,16);                               /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, bra.w, rts */
            if(*R(0xfffffe84u)){p(m,a+52u,1);p(m,a+54u,(uint16_t)(w(m,a+54u)-1u));return S3K_OK;}}
        cpu_time(4,12,12,12,18);                                                    /* TONGARA-EXTRAS: 68000 time: loc_402EE: moveq, move.b, add.w, move.w, bsr.s sub_40302 */
        p(m,a+20u,(uint16_t)(*R(0xfffffe84u)+w(m,a+70u)));TRY(s3k_soz_spawnblock_emit(m,a));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_403B0 */
        return lifetime(m,a);
    }
    uint16_t previous_x=w(m,a+16u);
    if(code==0x4036eu){
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_4036E: move.w, jsr MoveSprite */
        s3k_move_sprite((S3kObject *)(void*)R(a));
        cpu_time(16,s3k_signed16(w(m,a+26u))>=0x200?8:10);                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
        if(s3k_signed16(w(m,a+26u))>=0x200){
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
            int16_t distance;TRY(floor_probe(m,a,&distance));
            cpu_time(4,distance<0?8:10);                                            /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
            if(distance<0)cpu_time(16,20,16,16);                                    /* TONGARA-EXTRAS: 68000 time: add.w, move.l, move.w, move.w */
            if(distance<0){p(m,a+20u,(uint16_t)(w(m,a+20u)+distance));s3k_put32(R(a),0x403dc);p(m,a+24u,0xff00);p(m,a+26u,0);}}
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: loc_403A0: move.w */
    }else if(code==0x403dcu){
        uint16_t timer=(uint16_t)(w(m,a+52u)-1u);p(m,a+52u,timer);
        cpu_time(16,timer?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_403DC: subq.w, bne.s */
        if(!timer)cpu_time(20,16,20);                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.l */
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_403F4: move.w, jsr MoveSprite2 */
        if(!timer){p(m,a+70u,w(m,a+20u));p(m,a+24u,0);s3k_put32(R(a),0x4040c);}
        s3k_move_sprite2((S3kObject *)(void*)R(a));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        int16_t distance;TRY(floor_probe(m,a,&distance));p(m,a+20u,(uint16_t)(w(m,a+20u)+distance));
        cpu_time(16,8,10);                                                          /* TONGARA-EXTRAS: 68000 time: add.w, move.w, bra.s loc_403A2 */
    }else if(code==0x4040cu){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_4040C: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void*)R(a));p(m,a+26u,(uint16_t)(w(m,a+26u)+8u));
        int sink=(uint16_t)(w(m,a+70u)+18u)<w(m,a+20u);                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20,12,8,12,sink?8:10);                                             /* TONGARA-EXTRAS: 68000 time: addi.w, move.w, addi.w, cmp.w, bhs.s */
        if(sink)cpu_time(16,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
        cpu_time(12,10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_40432: move.w, bra.w loc_403A2 */
        if((uint16_t)(w(m,a+70u)+18u)<w(m,a+20u)){p(m,a+16u,0x7f00);p(m,a+48u,0x7f00);}previous_x=w(m,a+16u);
    }else{*handled=0;return S3K_OK;}
    cpu_time(8,8,20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_403A2: move.w, move.w, jsr SolidObjectTop */
    TRY(s3k_solid_object_top(m,a,24,13,previous_x,bus,user));return lifetime(m,a);
}
