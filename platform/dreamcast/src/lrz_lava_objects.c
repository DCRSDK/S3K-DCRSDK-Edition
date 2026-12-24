/* LRZ sinking rocks, fireball launchers and timed lava falls. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static S3kResult allocate(S3kMemory *m,uint32_t a,uint32_t *child,int *found){uint16_t cursor;return s3k_allocate_object_after(m,a,child,&cursor,found);}
S3kResult s3k_lrz_lava_objects_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x4279eu||code==0x427e2u||code==0x42bb8u||code==0x42bf6u||code==0x42c80u||code==0x43698u||code==0x436a8u||code==0x4374cu||code==0x43764u;
    if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a);
    if(code==0x4279eu){
        cpu_time(24,16,20,16,16,16,20,12,*R(S3K_RAM_CURRENT_ZONE+1u)?8:10);         /* TONGARA-EXTRAS: 68000 time: Obj_LRZSinkingRock: move.l, move.w, ori.b, move.b, move.b, move.w, move.w, tst.b, beq.s */
        if(*R(S3K_RAM_CURRENT_ZONE+1u))cpu_time(16,16);                             /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_427DC: move.l */
        s3k_put32(o+12,0x42834u);s3k_put16(o+10,0x40d3);o[4]|=4;o[7]=16;o[6]=16;s3k_put16(o+8,0x280);s3k_put16(o+70,s3k_be16(o+20));
        if(*R(S3K_RAM_CURRENT_ZONE+1u)){o[34]=1;s3k_put16(o+10,0x4090);}
        s3k_put32(o,0x427e2u);code=0x427e2u;
    }
    if(code==0x427e2u){
        cpu_time(12,8,(o[42]&0x18u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_427E2: move.b, andi.b, bne.s */
        if(!(o[42]&0x18u)){                                                         /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,o[46]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
            if(o[46])cpu_time(16,10);                                               /* TONGARA-EXTRAS: 68000 time: subq.b, bra.s */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,o[46]==0x40?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_427F8: cmpi.b, beq.s */
            if(o[46]!=0x40)cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: addq.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_42804: move.b, jsr GetSineCosine */
        if(o[42]&0x18u){if(o[46]!=0x40)o[46]++;}else if(o[46])o[46]--;
        int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,o[46],&sine,&cosine));int32_t delta=sine>=0?sine/8:-((-sine+7)/8);
        cpu_time(12,12,12,8,8,8,12,20);                                             /* TONGARA-EXTRAS: 68000 time: asr.w, add.w, move.w, move.w, move.w, move.w, move.w, jsr SolidObjectFull */
        s3k_put16(o+20,(uint16_t)(s3k_be16(o+70)+delta));S3kSolidResult result;
        TRY(s3k_solid_object_full(m,a,0x1b,0x10,0x11,s3k_be16(o+16),0,bus,user,&result));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,a);
    }
    if(code==0x42bb8u){
        cpu_time(24,16,20,16,16,16,16,4,12,10,12,20);                               /* TONGARA-EXTRAS: 68000 time: Obj_LRZFireballLauncher: move.l, move.w, ori.b, move.b, move.b, move.w, move.b, moveq, move.b, lsl.w, move.w, move.l */
        s3k_put32(o+12,0x42cb2u);s3k_put16(o+10,0x63a1);o[4]|=4;o[7]=16;o[6]=4;s3k_put16(o+8,0x280);o[34]=2;s3k_put16(o+48,(uint16_t)(o[44]*4u));s3k_put32(o,0x42bf6u);code=0x42bf6u;
    }
    if(code==0x42bf6u){
        uint16_t timer=(uint16_t)(s3k_be16(o+46)-1u);s3k_put16(o+46,timer);
        cpu_time(16,(timer&0x8000u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_42BF6: subq.w, bpl.s */
        if(timer&0x8000u){                                                          /* TONGARA-EXTRAS: 68000 time */
            cpu_time(20,12,(o[4]&0x80u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, bpl.s */
            if(o[4]&0x80u)cpu_time(20);                                             /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(timer&0x8000u){
            s3k_put16(o+46,s3k_be16(o+48));
            if(o[4]&0x80u){uint32_t child;int found;TRY(allocate(m,a,&child,&found));
                cpu_time(found?12:10);                                              /* TONGARA-EXTRAS: 68000 time: bne.w */
                if(found){                                                          /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(20,20,20,20,20,28,16,16,16,16,16,20,16,16,(o[42]&1u)?8:10); /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, addi.w, move.b, move.l, move.w, move.w, move.b, move.b, move.b, bset, move.w, btst, beq.s */
                    if(o[42]&1u)cpu_time(16,20);                                    /* TONGARA-EXTRAS: 68000 time: neg.w, subi.w */
                    cpu_time(4,20);                                                 /* TONGARA-EXTRAS: 68000 time: loc_42C72: moveq, jsr Play_SFX */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
                if(found){
                uint8_t *q=R(child);s3k_put32(q,0x42c80u);s3k_put16(q+16,(uint16_t)(s3k_be16(o+16)+8u));s3k_put16(q+20,s3k_be16(o+20));q[4]=o[4];s3k_put32(q+12,s3k_be32(o+12));s3k_put16(q+10,0x03a1);s3k_put16(q+8,0x300);q[7]=12;q[6]=8;q[40]=0x9b;q[43]|=0x10;s3k_put16(q+24,0x200);
                if(o[42]&1u){s3k_put16(q+24,0xfe00);s3k_put16(q+16,(uint16_t)(s3k_be16(q+16)-16u));}
                TRY(s3k_play_sfx(m,0x67,bus,user));
            }}
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_42C7A: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,a);
    }
    if(code==0x42c80u){
        cpu_time(12,8,(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&3u)?10:8);                /* TONGARA-EXTRAS: 68000 time: loc_42C80: move.b, andi.b, bne.s */
        if(!(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&3u))cpu_time(16,20);                /* TONGARA-EXTRAS: 68000 time: addq.b, andi.b */
        cpu_time(12,(o[4]&0x80u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_42C94: tst.b, bpl.s */
        if(!(o[4]&0x80u))cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: loc_42CAC: jmp Delete_Current_Sprite */
        if(!(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&3u))o[34]=(uint8_t)((o[34]+1u)&1u);
        if(!(o[4]&0x80u))return s3k_delete_sprite(m,a);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)o);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
        TRY(s3k_add_sprite_to_collision_list(m,a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);
    }
    if(code==0x43698u){
        cpu_time(4,12,12,20);                                                       /* TONGARA-EXTRAS: 68000 time: Obj_LRZLavaFall: moveq, move.b, move.w, move.l */
        s3k_put16(o+48,o[44]);s3k_put32(o,0x436a8u);code=0x436a8u;}
    if(code==0x436a8u){
        int due=(s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))&255u)>=s3k_be16(o+48);    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,8,12,due?12:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_436A8: move.w, andi.w, cmp.w, blo.w */
        if(due){                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,((uint8_t)(o[36]-1u)&0x80u)?12:10);                         /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.w */
            if((uint8_t)(o[36]-1u)&0x80u)cpu_time(16,20);                           /* TONGARA-EXTRAS: 68000 time: move.b, jsr AllocateObjectAfterCurrent */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        (void)due;                                                                  /* TONGARA-EXTRAS: 68000 time */
        if((s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))&255u)>=s3k_be16(o+48)){
            o[36]--;if(o[36]&0x80u){o[36]=5;uint32_t child;int found;TRY(allocate(m,a,&child,&found));
                cpu_time(found?12:10);                                              /* TONGARA-EXTRAS: 68000 time: bne.w */
                if(found){                                                          /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(20,16,16,(uint8_t)(o[37]+1u)>=2u?8:10);                /* TONGARA-EXTRAS: 68000 time: move.l, addq.b, cmpi.b, blo.s */
                    if((uint8_t)(o[37]+1u)>=2u)cpu_time(16,20);                     /* TONGARA-EXTRAS: 68000 time: move.b, move.l */
                    cpu_time(20,20,24,16,20,16,16,16,16,20,16,16,16,(o[42]&1u)?8:10); /* TONGARA-EXTRAS: 68000 time: loc_436EE: move.w, move.w, move.l, move.w, ori.b, move.w, move.b, move.b, move.b, bset, move.w, move.w, btst, beq.s */
                    if(o[42]&1u)cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: move.w */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
                if(found){
                uint8_t *q=R(child);s3k_put32(q,0x43764u);o[37]++;if(o[37]>=2){o[37]=0;s3k_put32(q,0x4374cu);}
                s3k_put16(q+16,s3k_be16(o+16));s3k_put16(q+20,s3k_be16(o+20));s3k_put32(q+12,0x43782u);s3k_put16(q+10,0x40d3);q[4]|=0x84;s3k_put16(q+8,0x300);q[7]=0x20;q[6]=0x20;q[40]=0x99;q[43]|=0x10;s3k_put16(q+26,0x800);s3k_put16(q+46,o[42]&1u?0x24:0x1c);
            }}
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_43746: jmp Delete_Sprite_If_Not_In_Range */
        return s3k_delete_sprite_if_not_in_range(m,a);
    }
    if(code==0x4374cu){                                                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,(o[4]&0x80u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_4374C: tst.b, bpl.s */
        if(o[4]&0x80u){                                                             /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,8,(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&15u)?10:8);           /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
            if(!(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&15u))cpu_time(4,20);            /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(code==0x4374cu&&(o[4]&0x80u)&&!(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&15u))TRY(s3k_play_sfx(m,0xd5,bus,user));
    uint16_t timer=(uint16_t)(s3k_be16(o+46)-1u);s3k_put16(o+46,timer);
    cpu_time(16,(timer&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_43764: subq.w, bmi.s */
    if(timer&0x8000u)cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: loc_4377C: jmp Delete_Current_Sprite */
    if(timer&0x8000u)return s3k_delete_sprite(m,a);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    s3k_move_sprite2((S3kObject *)o);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a);
}
