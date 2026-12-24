/* LRZ2 horizontal/vertical flamethrowers and expanding flame actors. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static S3kResult state(S3kMemory *m,uint32_t a,uint32_t code,S3kZ80Bus bus,void *user){
    uint8_t *o=R(a);
    int upright=(o[44]&128u)!=0;                                                    /* TONGARA-EXTRAS: 68000 time */
    if(code==0x43d68u){                                                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(24,16,20,16,16,16,4,12,upright?8:10);                              /* TONGARA-EXTRAS: 68000 time: move.l to move.b, bpl.s */
        if(upright){                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,10,12,16,16,16,(o[42]&1u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: andi.w to btst, beq.s */
            if(o[42]&1u)cpu_time(20);                                               /* TONGARA-EXTRAS: 68000 time: bset */
            cpu_time(20,10);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, bra.w */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(10,12,16,16,20);                                               /* TONGARA-EXTRAS: 68000 time: lsl.w, move.w, move.w, move.b, move.l */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(code==0x43d68u){s3k_put32(o+12,0x4408au);s3k_put16(o+10,0x2090);o[4]|=4;o[7]=24;o[6]=16;s3k_put16(o+8,0x280);s3k_put16(o+50,(uint16_t)((o[44]&127u)*4u));s3k_put16(o+48,120);int vertical=(o[44]&128u)!=0;o[34]=(uint8_t)(vertical?7:6);if(vertical&&(o[42]&1u))o[4]|=2;code=vertical?0x43f12u:0x43ddcu;s3k_put32(o,code);}
    if(code==0x43ddcu||code==0x43f12u){
        int vertical=code==0x43f12u,fire=0;uint16_t timer=(uint16_t)(s3k_be16(o+48)-1u);s3k_put16(o+48,timer);
        int armed=o[47]!=0,late=(timer&0x8000u)!=0;                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,armed?10:8,16);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, subq.w */
        if(!armed){                                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(late?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: bpl.s */
            if(late)cpu_time(20,16,10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.b, bra.w */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(late?12:10);                                                   /* TONGARA-EXTRAS: 68000 time: bpl.w */
            if(late)cpu_time(16,16,4,20);                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.b, moveq, jsr Play_SFX */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!o[47]){if(timer&0x8000u){s3k_put16(o+48,s3k_be16(o+50));o[47]=1;}else fire=1;}
        else if(timer&0x8000u){s3k_put16(o+48,120);o[47]=0;TRY(s3k_play_sfx(m,0xc2,bus,user));fire=1;}
        int expired=fire && ((uint8_t)(o[36]-1u)&128u);uint8_t tick=*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u); /* TONGARA-EXTRAS: 68000 time */
        if(fire)cpu_time(16,expired?8:10);                                          /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
        if(expired)cpu_time(16,16,20);                                              /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, andi.b */
        if(fire){                                                                   /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,4,8,(tick&3u)?10:12);                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.b, andi.b, bne.w */
            if(!(tick&3u))cpu_time(8,(tick&15u)?10:8);                              /* TONGARA-EXTRAS: 68000 time: andi.b, bne.s */
            if(!(tick&15u)){                                                        /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,s3k_be16(o+48)<30u?10:8);                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
                if(s3k_be16(o+48)>=30u)cpu_time(4,20);                              /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(fire){o[36]--;if(o[36]&128u){o[36]=2;o[37]=(uint8_t)((o[37]+1u)&1u);}
            uint8_t frame=*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u);if(!(frame&3u)){
                if(!(frame&15u)&&s3k_be16(o+48)>=30u)TRY(s3k_play_sfx(m,0xc2,bus,user));
                cpu_time(12,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, jsr GetSineCosine */
                int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,o[38],&sine,&cosine));int32_t angle=sine>=0?sine/16:-((-sine+15)/16);o[46]=(uint8_t)angle;o[38]=(uint8_t)(o[38]+8u);
                cpu_time(14,12,16,12,(o[4]&128u)?12:10);                            /* TONGARA-EXTRAS: 68000 time: asr.w, move.b, addq.b, tst.b, bpl.w */
                if(o[4]&128u)cpu_time(20);                                          /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
                if(o[4]&128u){uint32_t child;uint16_t cursor;int found;TRY(s3k_allocate_object_after(m,a,&child,&cursor,&found));
                cpu_time(found?12:10);                                              /* TONGARA-EXTRAS: 68000 time: bne.w */
                if(found)cpu_time(20,20,20,20,20,28,16,16,16,16,16,20,12,20);       /* TONGARA-EXTRAS: 68000 time: move.l to jsr GetSineCosine */
                if(found){
                    uint8_t *q=R(child);s3k_put32(q,0x44048u);s3k_put16(q+16,s3k_be16(o+16));s3k_put16(q+20,s3k_be16(o+20));unsigned position=vertical?20u:16u;s3k_put16(q+position,(uint16_t)(s3k_be16(q+position)+16u));q[4]=o[4];s3k_put32(q+12,s3k_be32(o+12));s3k_put16(q+10,0x240d);s3k_put16(q+8,0x300);q[7]=q[6]=12;q[40]=0x98;q[43]|=16;
                    TRY(s3k_sine_cosine(&m->rom,o[46],&sine,&cosine));uint16_t straight=(uint16_t)(cosine*4),spread=(uint16_t)(sine*4);if(o[42]&1u){straight=(uint16_t)(0u-straight);s3k_put16(q+position,(uint16_t)(s3k_be16(q+position)-32u));}s3k_put16(q+(vertical?26u:24u),straight);s3k_put16(q+(vertical?24u:26u),spread);q[34]=o[37];q[37]=o[36];q[36]=8;
                    cpu_time(10,10,12,12,16,(o[42]&1u)?8:10);                       /* TONGARA-EXTRAS: 68000 time: asl.w, asl.w, move.w, move.w, btst, beq.s */
                    if(o[42]&1u)cpu_time(16,20);                                    /* TONGARA-EXTRAS: 68000 time: neg.w, subi.w */
                    cpu_time(20,20,16);                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b */
                }}
            }
        }
        cpu_time(8,8,8,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, jsr SolidObjectFull */
        S3kSolidResult result;TRY(s3k_solid_object_full(m,a,vertical?0x1b:0x23,16,17,s3k_be16(o+16),0,bus,user,&result));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,a);
    }
    if(code==0x44048u){
        int first=((uint8_t)(o[36]-1u)&128u)!=0;                                    /* TONGARA-EXTRAS: 68000 time */
        int gone=first && (uint8_t)(o[34]+2u)>=6u,second=((uint8_t)(o[37]-1u)&128u)!=0; /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,first?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
        if(first)cpu_time(16,16,16,gone?10:8);                                      /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, bhs.s */
        if(gone){                                                                   /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,second?8:10);                                               /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
            if(second)cpu_time(16,20);                                              /* TONGARA-EXTRAS: 68000 time: move.b, bchg */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }
    if(code==0x44048u){o[36]--;if(o[36]&128u){o[36]=7;o[34]=(uint8_t)(o[34]+2u);if(o[34]>=6)return s3k_delete_sprite(m,a);}o[37]--;if(o[37]&128u){o[37]=2;o[34]^=1;}s3k_move_sprite2((S3kObject *)o);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
        TRY(s3k_add_sprite_to_collision_list(m,a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    return S3K_UNMAPPED;
}
S3kResult s3k_lrz_flame_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x43d68u||code==0x43ddcu||code==0x43f12u||code==0x44048u;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    return state(m,a,code,bus,user);
}
