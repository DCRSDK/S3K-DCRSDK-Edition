/* LRZ large spike ball: stationary/orbit/rolling forms and rock debris. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static S3kResult floor_dist(S3kMemory *m,uint32_t a,int16_t *distance){uint8_t angle;return s3k_object_floor_distance(m,a,0,0,distance,&angle);}
static S3kResult left_dist(S3kMemory *m,uint32_t a,int16_t *distance){uint8_t angle;return s3k_object_wall_distance(m,a,(uint16_t)(s3k_be16(R(a+16u))-32u),1,1,distance,&angle);}
static S3kResult range_touch(S3kMemory *m,uint32_t a){
    uint8_t *o=R(a);uint16_t distance=(uint16_t)((s3k_be16(o+68)&0xff80u)-s3k_be16(R(S3K_RAM_CAMERA_COARSE_BACK)));
    cpu_time(8,12,8,distance>0x280u?10:12);                                         /* TONGARA-EXTRAS: 68000 time: loc_1B666: andi.w, sub.w, cmpi.w, bhi.w */
    if(distance>0x280u){                                                            /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,s3k_be16(o+72)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_1B680: move.w, beq.s */
        if(s3k_be16(o+72))cpu_time(4,16);                                           /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_1B68C: bra.w Delete_Current_Sprite */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(distance>0x280u){uint16_t respawn=s3k_be16(o+72);if(respawn)*R(respawn)&=0x7f;return s3k_delete_sprite(m,a);}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w Draw_Sprite */
    return s3k_draw_sprite(m,a);
}
static void animate(uint8_t *o){
    cpu_time(16,((uint8_t)(o[36]-1u)&0x80u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: loc_43948: subq.b, bpl.s */
    if((uint8_t)(o[36]-1u)&0x80u){                                                  /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,16,(uint8_t)(o[34]+1u)<3u?10:8);                             /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, blo.s */
        if((uint8_t)(o[34]+1u)>=3u)cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: move.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    o[36]--;if(o[36]&0x80u){o[36]=3;o[34]++;if(o[34]>=3)o[34]=0;}}
static S3kResult debris(S3kMemory *m,uint32_t a){
    uint8_t *o=R(a);
    cpu_time(12,8,(s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))&3u)?10:8);              /* TONGARA-EXTRAS: 68000 time: sub_439EC: move.w, andi.w, bne.s */
    if(!(s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))&3u))cpu_time(12,(o[4]&0x80u)?8:10);/* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
    if((s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))&3u)||!(o[4]&0x80u))cpu_time(16);   /* TONGARA-EXTRAS: 68000 time: locret_43A6A: rts */
    if((s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))&3u)||!(o[4]&0x80u))return S3K_OK;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
    uint32_t child;uint16_t cursor;int found;TRY(s3k_allocate_object_after(m,a,&child,&cursor,&found));
    cpu_time(found?12:10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.w */
    if(!found)cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: locret_43A6A: rts */
    if(!found)return S3K_OK;
    cpu_time(20,20,20,20,24,16,20,16,16,16,20);                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, addi.w, move.l, move.w, ori.b, move.w, move.b, move.b, jsr Random_Number */
    uint8_t *q=R(child);s3k_put32(q,0x43a6cu);s3k_put16(q+16,s3k_be16(o+16));s3k_put16(q+20,(uint16_t)(s3k_be16(o+20)+32u));s3k_put32(q+12,0x43b12u);s3k_put16(q+10,0xc0d3);q[4]|=0x84;s3k_put16(q+8,0);q[7]=4;q[6]=4;
    uint32_t seed=s3k_be32(R(S3K_RAM_RNG_SEED)),random=s3k_random_number(&seed);s3k_put32(R(S3K_RAM_RNG_SEED),seed);
    cpu_time(8,8,12,14,16,4,8,8,12,16);                                             /* TONGARA-EXTRAS: 68000 time: andi.w, subi.w, move.w, asr.w, add.w, swap, andi.w, addi.w, move.w, rts */
    int32_t speed=(int32_t)(random&0x1ffu)-0x100;s3k_put16(q+24,(uint16_t)speed);int32_t shift=speed>=0?speed/16:-((-speed+15)/16);
    s3k_put16(q+16,(uint16_t)(s3k_be16(q+16)+shift));s3k_put16(q+26,(uint16_t)(((random>>16)&0x1ffu)-0x400u));return S3K_OK;
}
S3kResult s3k_lrz_spike_ball_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x4379eu||code==0x437feu||code==0x4389eu||code==0x4397eu||code==0x43a6cu;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a);
    if(code==0x43a6cu){
        cpu_time(12,(o[4]&0x80u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_43A6C: tst.b, bpl.s */
        if(!(o[4]&0x80u))cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: loc_43A88: jmp Delete_Current_Sprite */
        if(!(o[4]&0x80u))return s3k_delete_sprite(m,a);
        cpu_time(16,20,20);                                                         /* TONGARA-EXTRAS: 68000 time: addq.b, andi.b, jsr MoveSprite */
        o[34]=(uint8_t)((o[34]+1u)&3u);s3k_move_sprite((S3kObject *)o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    if(code==0x4379eu){
        cpu_time(24,16,16,16,16,16,16,16,20,20,12,o[44]?10:8);                      /* TONGARA-EXTRAS: 68000 time: Obj_LRZSpikeBall: move.l, move.w, move.b, move.b, move.b, move.w, move.b, move.b, move.w, move.w, tst.b, bne.s */
        if(!o[44])cpu_time(20,16,20,10);                                            /* TONGARA-EXTRAS: 68000 time: ori.w, move.b, move.l, bra.w loc_4397E */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_437F8: move.l */
        s3k_put32(o+12,0x43a8eu);s3k_put16(o+10,0x2442);o[4]=4;o[7]=32;o[6]=32;s3k_put16(o+8,0x280);o[31]=32;o[30]=32;s3k_put16(o+68,s3k_be16(o+16));s3k_put16(o+70,s3k_be16(o+20));
        if(!o[44]){s3k_put16(o+10,(uint16_t)(s3k_be16(o+10)|0x8000u));o[40]=0x8f;s3k_put32(o,0x4397eu);code=0x4397eu;}
        else{s3k_put32(o,0x437feu);code=0x437feu;}
    }
    if(code==0x437feu||code==0x4397eu){
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_437FE or loc_4397E: move.b, jsr GetSineCosine */
        int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,o[38],&sine,&cosine));int32_t x=cosine>=0?cosine/4:-((-cosine+3)/4);s3k_put16(o+16,(uint16_t)(s3k_be16(o+68)+x));
        cpu_time(10,12,12);                                                         /* TONGARA-EXTRAS: 68000 time: asr.w, add.w, move.w */
        if(code==0x437feu){
            cpu_time(16,20,12,(o[38]&0x80u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, tst.b, bpl.s */
            if(o[38]&0x80u)cpu_time(20,16);                                         /* TONGARA-EXTRAS: 68000 time: ori.w, move.b */
            o[40]=0;s3k_put16(o+10,(uint16_t)(s3k_be16(o+10)&0x7fffu));if(o[38]&0x80u){s3k_put16(o+10,(uint16_t)(s3k_be16(o+10)|0x8000u));o[40]=0x8f;}
            uint16_t y=(uint16_t)(s3k_be16(R(S3K_RAM_PLAYER_1+20u))-s3k_be16(o+70)+64u);
            int behind=s3k_be16(R(S3K_RAM_PLAYER_1+16u))<s3k_be16(o+68),debug=s3k_be16(R(S3K_RAM_DEBUG_PLACEMENT))!=0; /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,12,12,8,8,y<128u?8:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_43830: lea, move.w, sub.w, addi.w, cmpi.w, bhs.s */
            if(y<128u){                                                             /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,12,behind?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, bcc.s */
                if(behind){                                                         /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(12,debug?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
                    if(!debug)cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: move.b */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            (void)behind;(void)debug;                                               /* TONGARA-EXTRAS: 68000 time */
            if(y<128u&&s3k_be16(R(S3K_RAM_PLAYER_1+16u))<s3k_be16(o+68)&&!s3k_be16(R(S3K_RAM_DEBUG_PLACEMENT)))o[48]=1;
            cpu_time(12,o[48]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_4385C: tst.b, beq.s */
            if(o[48]){                                                              /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,12,o[44]==o[38]?8:10);                                  /* TONGARA-EXTRAS: 68000 time: move.b, cmp.b, bne.s */
                if(o[44]==o[38])cpu_time(20,16,16);                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,12,o[48]?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_4387E: subq.b, tst.b, bne.s */
            if(!o[48])cpu_time(12,12);                                              /* TONGARA-EXTRAS: 68000 time: move.w, jmp loc_1B666 */
            if(o[48]&&o[44]==o[38]){s3k_put32(o,0x4389eu);s3k_put16(o+24,0xfc00);s3k_put16(o+26,0);}
            o[38]=(uint8_t)(o[38]-2u);
            if(!o[48])return range_touch(m,a);
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_43892: jsr Add_SpriteToCollisionResponseList */
            TRY(s3k_add_sprite_to_collision_list(m,a));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
            return s3k_draw_sprite(m,a);
        }
        cpu_time(16,(o[42]&2u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if(!(o[42]&2u))cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        if(!(o[42]&2u)){int16_t distance;TRY(floor_dist(m,a,&distance));
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: add.w */
            s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+distance));}
        cpu_time(12,(o[4]&0x80u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_439A4: tst.b, bpl.s */
        if(o[4]&0x80u){                                                             /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,8,(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&15u)?10:8);           /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
            if(!(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&15u))cpu_time(4,20);            /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if((o[4]&0x80u)&&!(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&15u))TRY(s3k_play_sfx(m,0x96,bus,user));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_439BC: bsr.w sub_439EC */
        TRY(debris(m,a));animate(o);
        cpu_time(16,12,12);                                                         /* TONGARA-EXTRAS: 68000 time: loc_439DE: subq.b, move.w, jmp loc_1B666 */
        o[38]=(uint8_t)(o[38]-2u);return range_touch(m,a);
    }
    int16_t wall,floor;
    cpu_time(16,(o[42]&2u)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_4389E: btst, bne.s */
    if(!(o[42]&2u)){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)o);
        cpu_time(4,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: moveq, add.w, jsr ObjCheckLeftWallDist_Part2 */
        TRY(left_dist(m,a,&wall));
        cpu_time(4,wall<0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if(wall<0)cpu_time(16,16,16);                                               /* TONGARA-EXTRAS: 68000 time: sub.w, move.w, move.b */
        if(wall<0){s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)-wall));s3k_put16(o+24,0);o[48]=0;}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_438CC: jsr ObjCheckFloorDist */
        TRY(floor_dist(m,a,&floor));
        cpu_time(8,floor>14?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.s */
        if(floor>14)cpu_time(20,10);                                                /* TONGARA-EXTRAS: 68000 time: loc_43906: bset, bra.s */
        if(floor>14)o[42]|=2;else{
            cpu_time(16,16,12,s3k_be16(o+24)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: add.w, move.w, tst.w, beq.s */
            if(s3k_be16(o+24)){                                                     /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,8,(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&15u)?10:8);       /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
                if(!(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&15u))cpu_time(4,20);        /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+floor));s3k_put16(o+26,0);
            if(s3k_be16(o+24)&&!(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&15u))TRY(s3k_play_sfx(m,0x96,bus,user));
            cpu_time(20,18);                                                        /* TONGARA-EXTRAS: 68000 time: loc_438FA: subi.w, bsr.w sub_439EC */
            s3k_put16(o+24,(uint16_t)(s3k_be16(o+24)-4u));TRY(debris(m,a));
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.s */
        }
    }else{
        cpu_time(4,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_4390E: moveq, add.w, jsr ObjCheckLeftWallDist_Part2 */
        TRY(left_dist(m,a,&wall));
        cpu_time(4,wall<0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if(wall<0)cpu_time(16,16);                                                  /* TONGARA-EXTRAS: 68000 time: sub.w, move.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_43928: jsr MoveSprite */
        if(wall<0){s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)-wall));s3k_put16(o+24,0);}
        s3k_move_sprite((S3kObject *)o);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        TRY(floor_dist(m,a,&floor));
        cpu_time(4,floor<0?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if(floor<0)cpu_time(16,20,16);                                              /* TONGARA-EXTRAS: 68000 time: add.w, bclr, move.w */
        if(floor<0){s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+floor));o[42]&=0xfd;s3k_put16(o+26,0);}
    }
    animate(o);
    cpu_time(12,o[48]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_43966: tst.b, beq.s */
    if(!o[48])cpu_time(12);                                                         /* TONGARA-EXTRAS: 68000 time: loc_43978: jmp Sprite_CheckDeleteTouch3 */
    if(!o[48])return s3k_sprite_check_delete_touch3(m,a);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a);
}
