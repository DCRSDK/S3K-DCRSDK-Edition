/* LRZ rotating spike ball and its original multisprite chain. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static S3kResult motion(S3kMemory *m,uint32_t a){
    uint8_t *o=R(a);uint32_t child=0xffff0000u|s3k_be16(o+0x3c);int in_rom=0;
#if S3K_TONGARA_EXTRAS
    /* TONGARA-EXTRAS: when AllocateObjectAfterCurrent found no free slot for the chain (many
     * objects loaded at once), $3C is still 0, and movea.w makes that address 0, in ROM. The
     * console then takes the count from the ROM word at $16 ($0200 in the vector table) and
     * its writes to the chain go nowhere; the port used to stop the game there. */
    in_rom=s3k_be16(o+0x3c)<0x8000u;
    if(in_rom)child=s3k_be16(o+0x3c);
    uint16_t count=!in_rom?s3k_be16(R(child+22u)):child+24u<=m->rom.size?s3k_be16(m->rom.bytes+child+22u):0;
#else
    uint16_t count=s3k_be16(R(child+22u));
#endif
    if(!count)return S3K_BAD_STREAM; /* A missing/corrupt chain must not be silently skipped. */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: sub_43604: move.b, jsr GetSineCosine */
    int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,o[0x34],&sine,&cosine));
    cpu_time(12,12,4,4,16,16,4,4,12,(o[44]&0x80u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w, swap, swap, asr.l, asr.l, move.l, move.l, tst.b, bpl.s */
    if(o[44]&0x80u)cpu_time(8,8);                                                   /* TONGARA-EXTRAS: 68000 time: add.l, add.l */
    cpu_time(8,12,4);                                                               /* TONGARA-EXTRAS: 68000 time: loc_4362C: lea, move.w, subq.w */
    uint32_t dy=(uint32_t)(sine*4096),dx=(uint32_t)(cosine*4096);
    uint32_t y=dy,x=dx;if(o[44]&0x80u){y+=dy;x+=dx;}
    for(unsigned i=0;i<count;i++){
        cpu_movem_l(2,8);                                                           /* TONGARA-EXTRAS: 68000 time: loc_43636: movem.l */
        cpu_time(4,4,4,4,8,8);                                                      /* TONGARA-EXTRAS: 68000 time: swap, swap, add.w, add.w, move.w, move.w */
        cpu_movem_l(2,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(8,8,8,i+1u<count?10:14);                                           /* TONGARA-EXTRAS: 68000 time: add.l, add.l, addq.w, dbf */
        if(!in_rom){
            s3k_put16(R(child+24u+6u*i),(uint16_t)(s3k_be16(o+68)+(uint16_t)(x>>16)));
            s3k_put16(R(child+26u+6u*i),(uint16_t)(s3k_be16(o+70)+(uint16_t)(y>>16)));
        }
        y+=dy;x+=dx;
    }
    cpu_time(4,4,4,4,12,12,16);                                                     /* TONGARA-EXTRAS: 68000 time: swap, swap, add.w, add.w, move.w, move.w, rts */
    s3k_put16(o+16,(uint16_t)(s3k_be16(o+68)+(uint16_t)(x>>16)));
    s3k_put16(o+20,(uint16_t)(s3k_be16(o+70)+(uint16_t)(y>>16)));
    return S3K_OK;
}
S3kResult s3k_lrz_swing_ball_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    (void)bus;(void)user;
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x43502u||code==0x435e0u||code==0x435feu;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a);
    if(code==0x435feu)cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_435FE: jmp Sprite_OnScreen_Test */
    if(code==0x435feu)return s3k_sprite_onscreen_test(m,a);
    if(code==0x43502u){
        cpu_time(24,16,16,16,16,16,20,20,16,12,*R(S3K_RAM_CURRENT_ZONE+1u)?8:10);   /* TONGARA-EXTRAS: 68000 time: Obj_LRZSwingingSpikeBall: move.l, move.w, move.b, move.b, move.b, move.w, move.w, move.w, move.b, tst.b, beq.s */
        if(*R(S3K_RAM_CURRENT_ZONE+1u))cpu_time(24,16);                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_4354E: jsr AllocateObjectAfterCurrent */
        s3k_put32(o+12,0x43666u);s3k_put16(o+10,0xa3a1);o[4]=4;o[7]=16;o[6]=16;s3k_put16(o+8,0x280);s3k_put16(o+68,s3k_be16(o+16));s3k_put16(o+70,s3k_be16(o+20));o[40]=0x9a;
        if(*R(S3K_RAM_CURRENT_ZONE+1u)){s3k_put32(o+12,0x4367eu);s3k_put16(o+10,0xa40d);}
        uint32_t child;uint16_t cursor;int found;TRY(s3k_allocate_object_after(m,a,&child,&cursor,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if(found){
            cpu_time(20,28,20,20,20,16,16,16,20,20,12,8,20,12,8,12,4);              /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, andi.w, move.b, move.b, move.b, move.w, move.w, move.w, move.b, andi.w, bset, move.w, lea, move.w, subq.w */
            uint8_t *q=R(child);s3k_put32(q,0x435feu);s3k_put32(q+12,s3k_be32(o+12));s3k_put16(q+10,(uint16_t)(s3k_be16(o+10)&0x9fffu));q[4]=(uint8_t)(o[4]|0x40u);q[7]=0x50;q[6]=0x50;s3k_put16(q+8,0x280);s3k_put16(q+16,s3k_be16(o+16));s3k_put16(q+20,s3k_be16(o+20));
            unsigned count=o[44]&15u;s3k_put16(q+22,(uint16_t)count);if(!count)return S3K_BAD_STREAM;
            for(unsigned i=0;i<count;i++){
                cpu_time(16,16,12,i+1u<count?10:14);                                /* TONGARA-EXTRAS: 68000 time: loc_435B0: move.w, move.w, move.w, dbf */
                s3k_put16(R(child+24u+6u*i),s3k_be16(o+16));s3k_put16(R(child+26u+6u*i),s3k_be16(o+20));s3k_put16(R(child+28u+6u*i),1);}
            cpu_time(16,12);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
            q[34]=1;s3k_put16(o+0x3c,(uint16_t)child);
        }
        cpu_time(4,16,(o[42]&1u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_435CA: moveq, btst, beq.s */
        if(o[42]&1u)cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_435D6: move.b, move.l */
        o[0x36]=o[42]&1u?0xfe:2;s3k_put32(o,0x435e0u);
    }
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_435E0: movea.w, bsr.w sub_43604 */
    TRY(motion(m,a));
    cpu_time(12,12,16,12,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.b, add.b, move.w, jmp loc_1B666 */
    o[0x34]=(uint8_t)(o[0x34]+o[0x36]);
    uint16_t range=(uint16_t)((s3k_be16(o+68)&0xff80u)-s3k_be16(R(S3K_RAM_CAMERA_COARSE_BACK)));
    cpu_time(8,12,8,range>0x280u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: loc_1B666: andi.w, sub.w, cmpi.w, bhi.w */
    if(range>0x280u){                                                               /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,s3k_be16(o+72)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_1B680: move.w, beq.s */
        if(s3k_be16(o+72))cpu_time(4,16);                                           /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_1B68C: bra.w Delete_Current_Sprite */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(range>0x280u){uint16_t respawn=s3k_be16(o+72);if(respawn)*R(respawn)&=0x7f;return s3k_delete_sprite(m,a);}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w Draw_Sprite */
    return s3k_draw_sprite(m,a);
}
