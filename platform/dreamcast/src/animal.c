#include "s3k.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#include <string.h>
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(call) do { S3kResult e=(call);if (e!=S3K_OK) return e; } while (0)
static S3kResult object(S3kMemory *m,uint32_t a,uint8_t **o) {
    if (!m) return S3K_BAD_ARGUMENT;
    a&=0xffffffu;if (a<0xff0000u || (a&65535u)>65536u-74u) return S3K_UNMAPPED;
    *o=RAM(m,a);return S3K_OK;
}
static S3kResult rom_word(S3kMemory *m,uint32_t a,uint16_t *v) {
    const uint8_t *p;TRY(s3k_rom_slice(&m->rom,a,2,&p));*v=s3k_be16(p);return S3K_OK;
}
static S3kResult rom_long(S3kMemory *m,uint32_t a,uint32_t *v) {
    const uint8_t *p;TRY(s3k_rom_slice(&m->rom,a,4,&p));*v=s3k_be32(p);return S3K_OK;
}
static void move(uint8_t *o,int gravity) {
    S3kObject copy;memcpy(copy.bytes,o,74);
    if (gravity) s3k_move_sprite(&copy);else s3k_move_sprite2(&copy);
    memcpy(o,copy.bytes,74);
    if (!gravity) s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)+24u));
}
static void reverse_x(uint8_t *o) { s3k_put16(o+24,(uint16_t)(0u-s3k_be16(o+24)));o[4]^=1u; }
static void animate(uint8_t *o) {
    int wrap=((uint8_t)(o[36]-1u)&128u)!=0;                                         /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,wrap?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if(wrap)cpu_time(16,16,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, andi.b */
    if (--o[36]&128u) { o[36]=1;o[34]=(uint8_t)((o[34]+1u)&1u); }
}
static S3kResult land(S3kMemory *m,uint32_t a,uint8_t *o,int style,int *landed) {
    int rising=(s3k_be16(o+26)&32768u)!=0;(void)rising;                             /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,rising?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
    *landed=0;if (s3k_be16(o+26)&32768u) return S3K_OK;
    if(style==0)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: move.b */
    if (style==0) o[34]=0;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
    int16_t distance;uint8_t angle;TRY(s3k_object_floor_distance(m,a,0,0,&distance,&angle));
    cpu_time(4,distance<0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (distance>=0) return S3K_OK;
    s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+distance));s3k_put16(o+26,s3k_be16(o+52));*landed=1;
    return S3K_OK;
}
static void face_player(S3kMemory *m,uint8_t *o) {
    int left=s3k_be16(o+16)<s3k_be16(RAM(m,S3K_RAM_PLAYER_1)+16);                   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(20,12,12,left?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: sub_2CCBA: bset, move.w, sub.w, bcc.s */
    if(left)cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: bclr */
    o[4]|=1u;if (s3k_be16(o+16)<s3k_be16(RAM(m,S3K_RAM_PLAYER_1)+16)) o[4]&=254u;
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
}
static S3kResult special_finish(S3kMemory *m,uint32_t a,uint8_t *o) {
    uint16_t x=s3k_be16(o+16),px=s3k_be16(RAM(m,S3K_RAM_PLAYER_1)+16);
    int left=x<px,inside=!left && s3k_signed16((uint16_t)(x-px-384u))<0,gone=inside && !(o[4]&128u);(void)gone;   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,left?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: loc_2CAE4: move.w, sub.w, bcs.s */
    if(!left)cpu_time(8,inside?8:10);                                               /* TONGARA-EXTRAS: 68000 time: subi.w, bpl.s */
    if(inside)cpu_time(12,gone?10:12);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite or Draw_Sprite */
    if (x>=px && s3k_signed16((uint16_t)(x-px-384u))<0 && !(o[4]&128u)) return s3k_delete_sprite(m,a);
    return s3k_draw_sprite(m,a);
}
static S3kResult finish(S3kMemory *m,uint32_t a,uint8_t *o) {
    cpu_time(12,o[44]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: loc_2CA68: tst.b, bne.s */
    int shown=(o[4]&128u)!=0;                                                       /* TONGARA-EXTRAS: 68000 time */
    if(!o[44])cpu_time(12,shown?12:10);                                             /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
    if(!o[44] && !shown)cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if(!o[44] && shown)cpu_time(12);                                                /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (o[44]) return special_finish(m,a,o);
    return (o[4]&128u)?s3k_draw_sprite(m,a):s3k_delete_sprite(m,a);
}
static S3kResult init(S3kMemory *m,uint32_t a,uint8_t *o) {
    cpu_time(12,o[44]?12:10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_2C8B8: tst.b, beq.w */
    if (o[44]) {
        cpu_time(4,12,4,12,8,22,4,30,8,22,22,22,22);                                /* TONGARA-EXTRAS: 68000 time: moveq, move.b, add.w, move.b, subi.w, move.w, add.w, move.l, lea, move.w, move.w, move.w, move.w */
        uint16_t offset=(uint16_t)(2u*o[44]-20u),value;uint32_t mapping;
        o[5]=(uint8_t)(2u*o[44]);
        TRY(rom_word(m,S3K_ROM_ANIMAL_SPECIAL_ART+(uint32_t)s3k_signed16(offset),&value));s3k_put16(o+10,value);
        offset=(uint16_t)(offset*2u);uint32_t delta=(uint32_t)s3k_signed16(offset);
        TRY(rom_long(m,S3K_ROM_ANIMAL_SPECIAL_MAPS+delta,&mapping));s3k_put32(o+12,mapping);
        TRY(rom_word(m,S3K_ROM_ANIMAL_SPECIAL_SPEEDS+delta,&value));s3k_put16(o+50,value);s3k_put16(o+24,value);
        TRY(rom_word(m,S3K_ROM_ANIMAL_SPECIAL_SPEEDS+delta+2,&value));s3k_put16(o+52,value);s3k_put16(o+26,value);
    } else {
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_2C924: addq.b, jsr Random_Number */
        o[5]+=2;uint32_t seed=s3k_be32(RAM(m,S3K_RAM_RNG_SEED)),random=s3k_random_number(&seed);
        s3k_put32(RAM(m,S3K_RAM_RNG_SEED),seed);unsigned choice=random&1u;
        cpu_time(16,8,choice?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, beq.s */
        if(choice)cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(4,12,4,4,8,14,12,12,8,8,16,16,24);                                 /* TONGARA-EXTRAS: 68000 time: loc_2C940: moveq, move.b, add.w, add.w, lea, move.b, move.b, lsl.w, lea, adda.w, move.w, move.w, move.l */
        s3k_put16(o+10,(uint16_t)(choice?S3K_TILE_ANIMALS_2:S3K_TILE_ANIMALS_1));
        const uint8_t *p;TRY(s3k_rom_slice(&m->rom,S3K_ROM_ANIMAL_ZONE_TYPES+2u*(*RAM(m,S3K_RAM_CURRENT_ZONE))+choice,1,&p));
        o[48]=*p;TRY(s3k_rom_slice(&m->rom,S3K_ROM_ANIMAL_PROPERTIES+8u*o[48],8,&p));
        s3k_put16(o+50,s3k_be16(p));s3k_put16(o+52,s3k_be16(p+2));s3k_put32(o+12,s3k_be32(p+4));
    }
    cpu_time(16,16,20,16,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bset, move.w, move.b, move.b */
    o[30]=12;o[4]=5;s3k_put16(o+8,0x300);o[7]=8;o[36]=7;
    if (!o[44]) {
        cpu_time(16,16,12,o[56]?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.w, tst.b, bne.s */
        o[34]=2;s3k_put16(o+26,0xfc00);
        if(o[56])cpu_time(16,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_2C9CA: move.b, clr.w */
        if (o[56]) { o[5]=28;s3k_put16(o+24,0); }
        else {
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
            uint32_t slot;uint16_t counter;int found;TRY(s3k_allocate_object(m,&slot,&counter,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if (found) {
                cpu_time(20,20,20,12,8,12);                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, lsr.w, move.b */
                uint8_t *score=RAM(m,slot);s3k_put32(score,S3K_ROM_ENEMY_SCORE_INIT);
                s3k_put16(score+16,s3k_be16(o+16));s3k_put16(score+20,s3k_be16(o+20));score[34]=(uint8_t)(s3k_be16(o+62)>>1);
            }
        }
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a);
}
S3kResult s3k_animal(S3kMemory *m,uint32_t a) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o;TRY(object(m,a,&o));unsigned routine=o[5];int landed=0;
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_Animal: moveq, move.b, move.w, jmp */
    switch (routine) {
    case 0:return init(m,a,o);
    case 2:
        cpu_time(12,(o[4]&128u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_2C9E0: tst.b, bpl.s */
        if(!(o[4]&128u))cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        if (!(o[4]&128u)) return s3k_delete_sprite(m,a);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        move(o,1);TRY(land(m,a,o,1,&landed));
        if(landed)cpu_time(16,20,20,16,12,4,4,12,12,o[56]?8:10);                    /* TONGARA-EXTRAS: 68000 time: add.w, move.w, move.w, move.b, move.b, add.b, addq.b, move.b, tst.b, beq.s */
        vints=RAM(m,S3K_RAM_VINT_COUNT)[3];                                         /* TONGARA-EXTRAS: 68000 time: the btst's read */
        if(landed && o[56])cpu_time(16,(vints&16u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(landed && o[56] && (vints&16u))cpu_time(16,20);                          /* TONGARA-EXTRAS: 68000 time: neg.w, bchg */
        if (landed) {
            s3k_put16(o+24,s3k_be16(o+50));o[34]=1;o[5]=(uint8_t)(2u*o[48]+4u);
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
            if (o[56] && (vints&16u)) reverse_x(o);                                 /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
            if (o[56] && (RAM(m,S3K_RAM_VINT_COUNT)[3]&16u)) reverse_x(o);
#endif
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_2CA36: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);
    case 28:
        cpu_time(12,(o[4]&128u)?12:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_2CB02: tst.b, bpl.w */
        if(!(o[4]&128u))cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        if (!(o[4]&128u)) return s3k_delete_sprite(m,a);
        cpu_time(16,s3k_be16(o+54)!=1u?10:12);                                      /* TONGARA-EXTRAS: 68000 time: subq.w, bne.w */
        s3k_put16(o+54,(uint16_t)(s3k_be16(o+54)-1u));
        if(!s3k_be16(o+54))cpu_time(16,16);                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
        if (!s3k_be16(o+54)) { o[5]=2;s3k_put16(o+8,128); }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_2CB1E: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);
    case 30:case 32: {
        uint16_t difference=(uint16_t)(s3k_be16(RAM(m,S3K_RAM_PLAYER_1)+16)-s3k_be16(o+16));
        cpu_time(18,12,12,8,16,difference>=184u?10:8);                              /* TONGARA-EXTRAS: 68000 time: loc_2CB24: bsr.w, sub_2CCD2: move.w, sub.w, subi.w, rts, bcc.s */
        if(difference>=184u)cpu_time(10);                                           /* TONGARA-EXTRAS: 68000 time: loc_2CB40: bra.w loc_2CAE4 */
        if (difference>=184u) return special_finish(m,a,o);
        cpu_time(20,20,16,10);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.b, bra.w loc_2CA7C */
        s3k_put16(o+24,s3k_be16(o+50));s3k_put16(o+26,s3k_be16(o+52));o[5]=14;routine=14;break;
    }
    case 34:case 36:case 38:case 40:case 42:case 44:case 46:case 48:
        cpu_time(18,12,12,8,16);                                                    /* TONGARA-EXTRAS: 68000 time: bsr.w, sub_2CCD2: move.w, sub.w, subi.w, rts */
        int away=s3k_signed16((uint16_t)(s3k_be16(RAM(m,S3K_RAM_PLAYER_1)+16)-s3k_be16(o+16)-184u))>=0;   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(away?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if(away)cpu_time(10);                                                       /* TONGARA-EXTRAS: 68000 time: bra.w loc_2CAE4 */
        if (s3k_signed16((uint16_t)(s3k_be16(RAM(m,S3K_RAM_PLAYER_1)+16)-s3k_be16(o+16)-184u))>=0)
            return special_finish(m,a,o);
        if(routine==36 && !away)cpu_time(20,20,16,10);                              /* TONGARA-EXTRAS: 68000 time: loc_2CB80: move.w, move.w, move.b, bra.w loc_2CA3C */
        if (routine==36) { s3k_put16(o+24,s3k_be16(o+50));s3k_put16(o+26,s3k_be16(o+52));o[5]=4;routine=4; }
        break;
    case 4:case 6:case 8:case 10:case 12:case 14:case 16:case 18:case 20:case 22:case 24:case 26:case 50:break;
    default:return S3K_BAD_STREAM;
    }
    int facing=routine==34 || routine==38 || routine==42 || routine==46;            /* TONGARA-EXTRAS: 68000 time */
    if(facing)cpu_time(16,16);                                                      /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w */
    if (routine==34 || routine==38 || routine==42 || routine==46) { s3k_put16(o+24,0);s3k_put16(o+50,0); }
    int flap=routine==6 || routine==14 || routine==18 || routine==34 || routine==48;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
    move(o,!flap);
    if(flap)cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: addi.w */
    if(facing)cpu_time(18);                                                         /* TONGARA-EXTRAS: 68000 time: bsr.w sub_2CC92 */
    if(!flap || routine==34)cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: move.b */
    if (!flap || routine==34) o[34]=1;
    TRY(land(m,a,o,flap && routine!=34?1:0,&landed));
    int kind_a=routine<=26 && !flap,kind_b=routine==6 || routine==14 || routine==18,wall=routine==40 || routine==44,hop=routine==48 || routine==50;   /* TONGARA-EXTRAS: 68000 time */
    if(landed && (facing || kind_a))cpu_time(16,20);                                /* TONGARA-EXTRAS: 68000 time: add.w, move.w */
    if(landed && kind_b)cpu_time(16,20,12,o[44]?8:10);                              /* TONGARA-EXTRAS: 68000 time: add.w, move.w, tst.b, beq.s */
    if(landed && kind_b && o[44])cpu_time(16,o[44]==10?10:8);                       /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if(landed && kind_b && o[44] && o[44]!=10)cpu_time(16,20);                      /* TONGARA-EXTRAS: 68000 time: neg.w, bchg */
    if(landed && wall)cpu_time(16,20,16,20);                                        /* TONGARA-EXTRAS: 68000 time: neg.w, bchg, add.w, move.w */
    if(landed && hop)cpu_time(16,(uint8_t)~o[45]?10:8);                             /* TONGARA-EXTRAS: 68000 time: not.b, bne.s */
    if(landed && hop && !(uint8_t)~o[45])cpu_time(16,20);                           /* TONGARA-EXTRAS: 68000 time: neg.w, bchg */
    if(landed && hop)cpu_time(16,20);                                               /* TONGARA-EXTRAS: 68000 time: add.w, move.w */
    if(facing)cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if(facing)cpu_time(18);                                                         /* TONGARA-EXTRAS: 68000 time: bsr.w sub_2CCBA */
    if (landed) {
        if ((routine==6 || routine==14 || routine==18) && o[44] && o[44]!=10) reverse_x(o);
        if (routine==40 || routine==44) reverse_x(o);
        if (routine==48 || routine==50) { o[45]=(uint8_t)~o[45];if (!o[45]) reverse_x(o); }
    }
    if (routine==34 || routine==38 || routine==42 || routine==46) face_player(m,o);
    if (flap) animate(o);
    if(routine>=34)cpu_time(10);                                                    /* TONGARA-EXTRAS: 68000 time: bra.w loc_2CAE4 */
    if (routine>=34) return special_finish(m,a,o);
    return finish(m,a,o);
}
S3kResult s3k_enemy_score_step(S3kMemory *m,uint32_t a) {
    uint8_t *o;TRY(object(m,a,&o));
    int rising=(s3k_be16(o+26)&32768u)!=0;                                          /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,rising?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_2CD0C: tst.w, bpl.w */
    if(!rising)cpu_time(12);                                                        /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if (!(s3k_be16(o+26)&32768u)) return s3k_delete_sprite(m,a);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move(o,0);
    cpu_time(20,12);                                                                /* TONGARA-EXTRAS: 68000 time: addi.w, jmp Draw_Sprite */
    return s3k_draw_sprite(m,a);
}
S3kResult s3k_enemy_score_init(S3kMemory *m,uint32_t a) {
    uint8_t *o;TRY(object(m,a,&o));
    cpu_time(24,16,16,16,16,16,20);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_EnemyScore: move.l to move.l */
    s3k_put32(o+12,S3K_ROM_ENEMY_SCORE_MAP);
    s3k_put16(o+10,(uint16_t)(S3K_TILE_STARPOST|0x8000u));o[4]=4;s3k_put16(o+8,128);o[7]=8;
    s3k_put16(o+26,0xfd00);s3k_put32(o,S3K_ROM_ENEMY_SCORE_MAIN);return s3k_enemy_score_step(m,a);
}
