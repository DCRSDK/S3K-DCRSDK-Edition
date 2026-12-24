#include "s3k.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#include <string.h>
#define TRY(call) do { S3kResult e=(call);if(e!=S3K_OK)return e; } while(0)
static S3kResult s3k_read16(S3kMemory *m,uint32_t address,uint16_t *value) {
    uint8_t bytes[2];TRY(s3k_read8(m,address,bytes));TRY(s3k_read8(m,address+1u,bytes+1));
    *value=s3k_be16(bytes);return S3K_OK;
}
static S3kResult effect(S3kMemory *m,uint32_t address,uint8_t **out) {
    if (!m) return S3K_BAD_ARGUMENT;
    if ((address&0xff0000u)!=0xff0000u || (address&65535u)>65536u-sizeof(S3kObject)) return S3K_UNMAPPED;
    *out=m->ram+(address&65535u);return S3K_OK;
}
/* sub_19236: sixteen paired radial stars; preserve partial allocation. */
static S3kResult super_star_burst(S3kMemory *m,uint8_t *o) {
    o[32]=0;uint16_t angle=0x488,vx=0,vy=0;
    cpu_time(16,8,4,8);                                                             /* TONGARA-EXTRAS: 68000 time: sub_19236: move.b, lea, moveq, move.w */
    uint8_t *player=m->ram+(S3K_RAM_PLAYER_1&65535u);
    for (unsigned i=0;i<16u;i++) {
        uint32_t address;uint16_t counter;int found;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_19246: bsr.w AllocateObject */
        TRY(s3k_allocate_object(m,&address,&counter,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if (!found) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
        if (!found) return S3K_OK;
        cpu_time(20,20,20,24,16,16,16,16,16,4,(angle&0x8000u)?10:8);                /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.l, move.w, move.b, move.w, move.b, move.b, tst.w, bmi.s */
        uint8_t *star;TRY(effect(m,address,&star));s3k_put32(star,0x192c0);
        s3k_put16(star+16,s3k_be16(player+16));s3k_put16(star+20,s3k_be16(player+20));
        s3k_put32(star+12,0x192ea);s3k_put16(star+10,(uint16_t)(S3K_TILE_SHIELD|0x8000u));
        star[4]=0x84;s3k_put16(star+8,0x380);star[7]=8;star[6]=8;
        if (!(angle&0x8000u)) {
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, jsr GetSineCosine */
            int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,angle,&sine,&cosine));
            unsigned shift=angle>>8;vx=(uint16_t)((uint16_t)sine<<shift);vy=(uint16_t)((uint16_t)cosine<<shift);
            cpu_time(4,22);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, lsr.w */
            cpu_shift(shift&63u,6);                                                 /* TONGARA-EXTRAS: 68000 time: asl.w */
            cpu_shift(shift&63u,6);                                                 /* TONGARA-EXTRAS: 68000 time: asl.w */
            uint8_t low=(uint8_t)angle;angle=(uint16_t)((angle&0xff00u)|(uint8_t)(low+16u));
            cpu_time(4,4,8,low>239u?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addi.b, bcc.s */
            if (low>239u) cpu_time(8,angle<0x80u?8:10);                             /* TONGARA-EXTRAS: 68000 time: subi.w, bcc.s */
            if (low>239u && angle<0x80u) cpu_time(8);                               /* TONGARA-EXTRAS: 68000 time: move.w */
            if (low>239u) {uint16_t before=angle;angle=(uint16_t)(angle-0x80u);if (before<0x80u) angle=0x488;}
        }
        cpu_time(12,12,4,4,i<15u?10:14);                                            /* TONGARA-EXTRAS: 68000 time: loc_192AE: move.w, move.w, neg.w, neg.w, dbf */
        s3k_put16(star+24,vx);s3k_put16(star+26,vy);
        vx=(uint16_t)(0u-vx);angle=(uint16_t)(0u-angle);
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* Obj_SuperSonicKnux_Stars / loc_191A4. */
S3kResult s3k_super_stars(S3kMemory *m,uint32_t address,int initialize) {
    uint8_t *o;TRY(effect(m,address,&o));uint8_t *p=m->ram+(S3K_RAM_PLAYER_1&65535u);
    if (initialize) {
        cpu_time(12,8,8,20);                                                        /* TONGARA-EXTRAS: 68000 time: Obj_SuperSonicKnux_Stars: move.l, move.w, move.w, jsr Add_To_DMA_Queue */
        int queued;TRY(s3k_dma_queue_add(m,0x18bd44,(uint16_t)(S3K_TILE_SHIELD*32u),0x1a0,&queued));
        cpu_time(24,16,16,16,16,16,16,(p[10]&128u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.w, move.b, move.b, move.w, btst, beq.s */
        if (p[10]&128u) cpu_time(20);                                               /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_1919E: move.l */
        s3k_put32(o+12,0x192de);o[4]=4;s3k_put16(o+8,0x80);o[7]=o[6]=24;
        s3k_put16(o+10,(uint16_t)(S3K_TILE_SHIELD|((p[10]&128u)?0x8000u:0u)));s3k_put32(o,0x191a4);
    }
    cpu_time(12,m->ram[S3K_RAM_SUPER_FLAG&65535u]?12:10);                           /* TONGARA-EXTRAS: 68000 time: loc_191A4: tst.b, beq.w */
    if (!m->ram[S3K_RAM_SUPER_FLAG&65535u]) cpu_time(12);                           /* TONGARA-EXTRAS: 68000 time: loc_19230: jmp Delete_Current_Sprite */
    if (!m->ram[S3K_RAM_SUPER_FLAG&65535u]) return s3k_delete_sprite(m,address);
    cpu_time(12,o[32]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[32]) cpu_time(18);                                                        /* TONGARA-EXTRAS: 68000 time: bsr.w sub_19236 */
    if (o[32]) TRY(super_star_burst(m,o));
    cpu_time(12,o[52]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_191B6: tst.b, beq.s */
    if (o[52]) {
        o[36]=(uint8_t)(o[36]-1u);
        cpu_time(16,(o[36]&128u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
        if (o[36]&128u) {
            o[36]=1;o[34]=(uint8_t)(o[34]+1u);
            cpu_time(16,16,16,o[34]<6u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, blo.s */
            if (o[34]>=6u) cpu_time(16,16,16,16);                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, rts */
            if (o[34]>=6u) {o[34]=0;o[52]=0;o[53]=1;return S3K_OK;}
        }
        cpu_time(12,o[53]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_191E8: tst.b, bne.s */
        if (!o[53]) cpu_time(20,20);                                                /* TONGARA-EXTRAS: 68000 time: loc_191EE: move.w, move.w */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_191FA: jmp Draw_Sprite */
        if (!o[53]) {s3k_put16(o+16,s3k_be16(p+16));s3k_put16(o+20,s3k_be16(p+20));}
        return s3k_draw_sprite(m,address);
    }
    uint16_t speed=s3k_be16(p+28);if (speed&0x8000u) speed=(uint16_t)(0u-speed);
    cpu_time(12,p[46]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: loc_19200: tst.b, bne.s */
    if (!p[46]) {                                                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,(s3k_be16(p+28)&0x8000u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
        if (s3k_be16(p+28)&0x8000u) cpu_time(4);                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(8,speed<0x800u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_1920E: cmpi.w, blo.s */
        if (speed>=0x800u) cpu_time(16,16,10,20,20,12);                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bra.s, move.w, move.w, jmp Draw_Sprite */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (!p[46] && speed>=0x800u) {
        o[34]=0;o[52]=1;s3k_put16(o+16,s3k_be16(p+16));s3k_put16(o+20,s3k_be16(p+20));
        return s3k_draw_sprite(m,address);
    }
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_19222: move.b, move.b, rts */
    o[52]=o[53]=0;return S3K_OK;
}
/* Obj_SuperSonicKnux_Stars_Timer */
S3kResult s3k_super_star_timer(S3kMemory *m,uint32_t address) {
    uint8_t *o;TRY(effect(m,address,&o));
    cpu_time(12,(o[4]&128u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: Obj_SuperSonicKnux_Stars_Timer: tst.b, bmi.s */
    if (!(o[4]&128u)) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if (!(o[4]&128u)) return s3k_delete_sprite(m,address);
    cpu_time(16,20,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_192CC: addq.b, andi.b, bsr.w MoveSprite2 */
    o[34]=(uint8_t)((o[34]+1u)&3u);s3k_move_sprite2((S3kObject *)(void *)o);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w Draw_Sprite */
    return s3k_draw_sprite(m,address);
}
S3kResult s3k_shield_load_plc(S3kMemory *m,uint32_t address) {
    uint8_t *o;TRY(effect(m,address,&o));uint8_t frame=o[34];
    cpu_time(4,12,12,frame==o[52]?10:8);                                            /* TONGARA-EXTRAS: 68000 time: PLCLoad_Shields: moveq, move.b, cmp.b, beq.s */
    if (frame==o[52]) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (frame==o[52]) return S3K_OK;
    o[52]=frame;uint32_t table=s3k_be32(o+60);uint16_t offset,count;
    TRY(s3k_read16(m,table+2u*frame,&offset));table+=(uint32_t)s3k_signed16(offset);
    TRY(s3k_read16(m,table,&count));table+=2;count--;
    cpu_time(12,16,4,18,8,4,(count&32768u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: move.b, movea.l, add.w, adda.w, move.w, subq.w, bmi.s */
    if (count&32768u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(12);                                                              /* TONGARA-EXTRAS: 68000 time: move.w */
    if (count&32768u) return S3K_OK;
    uint16_t destination=s3k_be16(o+64);
    do {
        cpu_time(4,8,4,22,8,8,8,18,18,4,4,4,20);                                    /* TONGARA-EXTRAS: 68000 time: moveq, move.w, move.w, lsr.w, andi.w, addi.w, andi.w, lsl.l, add.l, move.w, add.w, add.w, jsr Add_To_DMA_Queue */
        uint16_t entry;TRY(s3k_read16(m,table,&entry));table+=2;
        uint16_t words=(uint16_t)(((entry>>8)&240u)+16u);int queued;
        uint32_t source=s3k_be32(o+56)+((uint32_t)(entry&4095u)<<5);
        TRY(s3k_dma_queue_add(m,source,destination,words,&queued));
        cpu_time(count?10:14);                                                      /* TONGARA-EXTRAS: 68000 time: dbf */
        destination=(uint16_t)(destination+2u*words);
    } while(count--);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_dash_dust_load_plc(S3kMemory *m,uint32_t address,uint32_t art) {
    uint8_t *o;TRY(effect(m,address,&o));uint8_t frame=o[34];
    cpu_time(4,12,12,frame==o[52]?10:8);                                            /* TONGARA-EXTRAS: 68000 time: SplashDrown_Load_DPLC: moveq, move.b, cmp.b, beq.s */
    if (frame==o[52]) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (frame==o[52]) return S3K_OK;
    o[52]=frame;uint32_t table=S3K_ROM_DASH_DUST_DPLC;uint16_t offset,count;
    TRY(s3k_read16(m,table+2u*frame,&offset));table+=(uint32_t)s3k_signed16(offset);
    TRY(s3k_read16(m,table,&count));table+=2;count--;
    cpu_time(12,12,4,18,8,4,(count&32768u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: move.b, lea, add.w, adda.w, move.w, subq.w, bmi.s */
    if (count&32768u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(12);                                                              /* TONGARA-EXTRAS: 68000 time: move.w */
    if (count&32768u) return S3K_OK;
    uint16_t destination=s3k_be16(o+64);
    do {
        cpu_time(4,8,4,22,8,8,8,18,8,4,4,4,20);                                     /* TONGARA-EXTRAS: 68000 time: moveq, move.w, move.w, lsr.w, andi.w, addi.w, andi.w, lsl.l, add.l, move.w, add.w, add.w, jsr Add_To_DMA_Queue */
        uint16_t entry;TRY(s3k_read16(m,table,&entry));table+=2;
        uint16_t words=(uint16_t)(((entry>>8)&240u)+16u);int queued;
        TRY(s3k_dma_queue_add(m,art+((uint32_t)(entry&4095u)<<5),destination,words,&queued));
        cpu_time(count?10:14);                                                      /* TONGARA-EXTRAS: 68000 time: dbf */
        destination=(uint16_t)(destination+2u*words);
    } while(count--);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_dash_dust(S3kMemory *m,uint32_t address) {
    uint8_t *o;TRY(effect(m,address,&o));
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_DashDust: moveq, move.b, move.w, jmp */
    if (o[5]==4u) cpu_time(10);                                                     /* TONGARA-EXTRAS: 68000 time: bra.w Delete_Current_Sprite */
    if (o[5]==4u) return s3k_delete_sprite(m,address);
    if (o[5]==0u) {
        cpu_time(16,24,20,16,16,16,16,16,10,(uint16_t)address==(uint16_t)S3K_RAM_DUST?10:8);/* TONGARA-EXTRAS: 68000 time: addq.b, move.l, ori.b, move.w, move.b, move.w, move.w, move.w, cmpa.w, beq.s */
        if ((uint16_t)address!=(uint16_t)S3K_RAM_DUST) cpu_time(16,16,s3k_be16(m->ram+(S3K_RAM_PLAYER_MODE&65535u))==2u?10:8);/* TONGARA-EXTRAS: 68000 time: move.b, cmpi.w, beq.s */
        if ((uint16_t)address!=(uint16_t)S3K_RAM_DUST && s3k_be16(m->ram+(S3K_RAM_PLAYER_MODE&65535u))!=2u) cpu_time(16,16,16);/* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w */
        o[5]+=2;s3k_put32(o+12,S3K_ROM_DASH_DUST_MAP);o[4]|=4u;s3k_put16(o+8,128);o[7]=16;
        s3k_put16(o+10,S3K_TILE_DASH_DUST);s3k_put16(o+66,(uint16_t)S3K_RAM_PLAYER_1);
        s3k_put16(o+64,S3K_TILE_DASH_DUST*32u);
        if ((uint16_t)address!=(uint16_t)S3K_RAM_DUST) {
            o[56]=1;
            if (s3k_be16(m->ram+(S3K_RAM_PLAYER_MODE&65535u))!=2u) {
                s3k_put16(o+10,S3K_TILE_DASH_DUST_P2);s3k_put16(o+66,(uint16_t)S3K_RAM_PLAYER_2);
                s3k_put16(o+64,S3K_TILE_DASH_DUST_P2*32u);
            }
        }
    }
    if (o[5]==8u) {
        uint8_t *p;TRY(effect(m,0xffff0000u|s3k_be16(o+66),&p));
        /* A splash, new spindash, or scripted player transition takes priority.
         * Otherwise play frames 10..16 once, without following Sonic. */
        if (o[32]!=2u || p[61] || p[5]!=2u || (p[42]&64u)) {
            o[5]=2;o[33]=255;
            if (o[32]==2u && !p[61]) o[32]=0;
        } else {
            if (o[54]>=14u) {o[5]=2;o[32]=0;o[33]=255;o[34]=0;return S3K_OK;}
            o[34]=(uint8_t)(10u+o[54]/2u);o[54]++;
            TRY(s3k_dash_dust_load_plc(m,address,S3K_ROM_DASH_DUST_ART));
            return s3k_draw_sprite(m,address);
        }
    }
    if (o[5]!=2u && o[5]!=6u) return S3K_BAD_STREAM;
    uint8_t *parent;TRY(effect(m,0xffff0000u|s3k_be16(o+66),&parent));
    if (o[5]==6u) {
        int displacement=16;
        cpu_time(12,4,16,parent[32]==13u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_18CB6: movea.w, moveq, cmpi.b, beq.s */
        if (parent[32]!=13u) {                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,parent[56]!=2u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
            if (parent[56]==2u) cpu_time(4,16,parent[47]==3u?10:8);                 /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.b, beq.s */
            if (parent[56]!=2u || parent[47]!=3u) cpu_time(16,16,16);               /* TONGARA-EXTRAS: 68000 time: loc_18CD6: move.b, move.b, rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (parent[32]!=13u) {
            if (parent[56]!=2u || parent[47]!=3u) {o[5]=2;o[54]=0;return S3K_OK;}
            displacement=6;
        }
        o[54]--;
        cpu_time(16,(o[54]&128u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_18CE4: subq.b, bpl.s */
        if ((o[54]&128u)) {
            o[54]=3;
            cpu_time(16,16,(parent[42]&64u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: move.b, btst, bne.s */
            if (!(parent[42]&64u)) {
                cpu_time(18);                                                       /* TONGARA-EXTRAS: 68000 time: bsr.w AllocateObject */
                uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object(m,&child,&counter,&found));
                cpu_time(found?8:10);                                               /* TONGARA-EXTRAS: 68000 time: bne.s */
                if (found) {                                                        /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(20,20,20,12,o[56]?8:10);                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, tst.b, beq.s */
                    if (o[56]) cpu_time(4);                                         /* TONGARA-EXTRAS: 68000 time: subq.w */
                    cpu_time(12,m->ram[S3K_RAM_REVERSE_GRAVITY&65535u]?8:10);       /* TONGARA-EXTRAS: 68000 time: loc_18D14: tst.b, beq.s */
                    if (m->ram[S3K_RAM_REVERSE_GRAVITY&65535u]) cpu_time(4);        /* TONGARA-EXTRAS: 68000 time: neg.w */
                    cpu_time(16,16,16,16,28,20,16,16,20,20,20,12,(parent[10]&128u)?8:10); /* TONGARA-EXTRAS: 68000 time: loc_18D1C: add.w, move.b, move.b, addq.b, move.l, move.b, move.w, move.b, move.w, move.w, andi.w, tst.w, bpl.s */
                    if (parent[10]&128u) cpu_time(20);                              /* TONGARA-EXTRAS: 68000 time: ori.w */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
                if (found) {
                    uint8_t *p;TRY(effect(m,child,&p));s3k_put32(p,s3k_be32(o));
                    s3k_put16(p+16,s3k_be16(parent+16));s3k_put16(p+20,s3k_be16(parent+20));
                    if (o[56]) displacement-=4;
                    if (m->ram[S3K_RAM_REVERSE_GRAVITY&65535u]) displacement=-displacement;
                    s3k_put16(p+20,(uint16_t)(s3k_be16(p+20)+displacement));p[42]=0;p[32]=3;p[5]+=2;
                    s3k_put32(p+12,s3k_be32(o+12));p[4]=o[4];s3k_put16(p+8,128);p[7]=4;
                    s3k_put16(p+10,(uint16_t)((s3k_be16(o+10)&32767u)|(s3k_be16(parent+10)&32768u)));
                    s3k_put16(p+66,s3k_be16(o+66));
                }
            }
        }
        cpu_time(18,12);                                                            /* TONGARA-EXTRAS: 68000 time: loc_18D66: bsr.s DashDust_Load_DPLC, move.l */
        TRY(s3k_dash_dust_load_plc(m,address,S3K_ROM_DASH_DUST_ART));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    }
    uint32_t art=S3K_ROM_DASH_DUST_ART;
    cpu_time(12,4,12,4,14,14);                                                      /* TONGARA-EXTRAS: 68000 time: loc_18BAA: movea.w, moveq, move.b, add.w, move.w, jmp */
    if (o[32]==3u) {                                                                /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,parent[44]<12u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
        if (parent[44]>=12u) cpu_time(16,(o[42]&64u)?10:8);                         /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (parent[44]<12u || (o[42]&64u)) cpu_time(16,16);                         /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    switch (o[32]) {
    case 0:break;
    case 1:
        cpu_time(20,12,o[33]?10:12);                                                /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, bne.w */
        if (!o[33]) cpu_time(20,16,20,10);                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.b, andi.w, bra.w */
        s3k_put16(o+20,s3k_be16(m->ram+(S3K_RAM_WATER_LEVEL&65535u)));
        if (!o[33]) {s3k_put16(o+16,s3k_be16(parent+16));o[42]=0;o[10]&=127u;}break;
    case 4:
        cpu_time(12,o[33]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!o[33]) cpu_time(20,16,20);                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.b, andi.w */
        if (!o[33]) {s3k_put16(o+16,s3k_be16(parent+16));o[42]=0;o[10]&=127u;}
        art=S3K_ROM_SPLASH_DROWN_ART;break;
    case 2:
        cpu_time(16,parent[44]<12u?10:12);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.w */
        if (parent[44]>=12u) cpu_time(16,parent[5]>=4u?10:8);                       /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if (parent[44]>=12u && parent[5]<4u) cpu_time(12,parent[61]?8:10);          /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (parent[44]<12u || parent[5]>=4u || !parent[61]) cpu_time(16,16);        /* TONGARA-EXTRAS: 68000 time: move.b, rts */
        if (parent[44]<12u || parent[5]>=4u || !parent[61]) {o[32]=0;return S3K_OK;}
        cpu_time(20,20,20,20,4,12,m->ram[S3K_RAM_REVERSE_GRAVITY&65535u]?8:10);     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.b, andi.b, moveq, tst.b, beq.s */
        if (m->ram[S3K_RAM_REVERSE_GRAVITY&65535u]) cpu_time(20,4);                 /* TONGARA-EXTRAS: 68000 time: ori.b, neg.w */
        cpu_time(12,o[56]?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (o[56]) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: sub.w */
        cpu_time(12,o[33]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!o[33]) cpu_time(20,12,(parent[10]&128u)?8:10);                         /* TONGARA-EXTRAS: 68000 time: andi.w, tst.w, bpl.s */
        if (!o[33] && (parent[10]&128u)) cpu_time(20,10);                           /* TONGARA-EXTRAS: 68000 time: ori.w, bra.s */
        s3k_put16(o+16,s3k_be16(parent+16));s3k_put16(o+20,s3k_be16(parent+20));o[42]=parent[42]&1u;
        if (m->ram[S3K_RAM_REVERSE_GRAVITY&65535u]) o[42]|=2u;
        if (o[56]) s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+(m->ram[S3K_RAM_REVERSE_GRAVITY&65535u]?4u:65532u)));
        if (!o[33]) s3k_put16(o+10,(uint16_t)((s3k_be16(o+10)&32767u)|(s3k_be16(parent+10)&32768u)));
        break;
    case 3:if (parent[44]<12u || (o[42]&64u)) {o[32]=0;return S3K_OK;}break;
    default:return S3K_BAD_STREAM;
    }
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
    S3kObject animated;memcpy(animated.bytes,o,sizeof animated.bytes);
    TRY(s3k_animate_sprite(&m->rom,&animated,S3K_ROM_DASH_DUST_ANIMATION,0));memcpy(o,animated.bytes,sizeof animated.bytes);
    if (art==S3K_ROM_SPLASH_DROWN_ART) cpu_time(12,18);                             /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w SplashDrown_Load_DPLC */
    else cpu_time(18,12);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w DashDust_Load_DPLC, move.l */
    TRY(s3k_dash_dust_load_plc(m,address,art));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,address);
}
/* Competition dust has preloaded art and distinct positioning/animation rules. */
S3kResult s3k_dash_dust_2p(S3kMemory *m,uint32_t address) {
    uint8_t *o;TRY(effect(m,address,&o));
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_DashDust2P: moveq, move.b, move.w, jmp */
    if(o[5]==4u)cpu_time(10);                                                       /* TONGARA-EXTRAS: 68000 time: bra.w Delete_Current_Sprite */
    if(o[5]==4u)return s3k_delete_sprite(m,address);
    if(!o[5])cpu_time(16,24,20,16,16,16,16,10,(uint16_t)address==(uint16_t)S3K_RAM_DUST?10:8);/* TONGARA-EXTRAS: 68000 time: addq.b, move.l, ori.b, move.w, move.b, move.w, move.w, cmpa.w, beq.s */
    if(!o[5] && (uint16_t)address!=(uint16_t)S3K_RAM_DUST)cpu_time(16);             /* TONGARA-EXTRAS: 68000 time: move.w */
    if(!o[5]){o[5]=2;s3k_put32(o+12,0x1910c);o[4]|=4;s3k_put16(o+8,128);o[7]=16;s3k_put16(o+10,0x7e0);s3k_put16(o+66,(uint16_t)((uint16_t)address==(uint16_t)S3K_RAM_DUST?S3K_RAM_PLAYER_1:S3K_RAM_PLAYER_2));}
    if(o[5]!=2u&&o[5]!=6u)return S3K_BAD_STREAM;
    uint8_t *p;TRY(effect(m,0xffff0000u|s3k_be16(o+66),&p));
    if(o[5]==6u){
        cpu_time(12,16,p[32]==13u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: movea.w, cmpi.b, beq.s */
        if(p[32]!=13u)cpu_time(16,16,16);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.b, rts */
        if(p[32]!=13u){o[5]=2;o[54]=0;return S3K_OK;}
        int wait=!((uint8_t)(o[54]-1u)&128u);                                       /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,wait?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, subq.b, bpl.s */
        if(wait)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
        o[34]=0;o[54]--;if(!(o[54]&128u))return S3K_OK;o[54]=3;
        cpu_time(16,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w AllocateObject */
        uint32_t child;uint16_t cursor;int found;TRY(s3k_allocate_object(m,&child,&cursor,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20,20,20,20,16,16,16,28,20,16,16,20,20,20,12,(p[10]&128u)?8:10);/* TONGARA-EXTRAS: 68000 time: move.l to andi.w, tst.w, bpl.s */
        if(found && (p[10]&128u))cpu_time(20);                                      /* TONGARA-EXTRAS: 68000 time: ori.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(found){uint8_t*c;TRY(effect(m,child,&c));s3k_put32(c,s3k_be32(o));s3k_put16(c+16,s3k_be16(p+16));s3k_put16(c+20,(uint16_t)(s3k_be16(p+20)+12u));c[42]=0;c[32]=3;c[5]+=2;s3k_put32(c+12,s3k_be32(o+12));c[4]=o[4];s3k_put16(c+8,128);c[7]=4;s3k_put16(c+10,(uint16_t)((s3k_be16(o+10)&0x7fffu)|(s3k_be16(p+10)&0x8000u)));s3k_put16(c+66,s3k_be16(o+66));}
        return S3K_OK;
    }
    cpu_time(12,4,12,4,14,14);                                                      /* TONGARA-EXTRAS: 68000 time: movea.w, moveq, move.b, add.w, move.w, jmp */
    switch(o[32]){
    case 0:case 1:o[34]=0;
        cpu_time(16,10);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
        break;
    case 2:
        cpu_time(16,p[44]<12u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
        if(p[44]>=12u)cpu_time(16,p[5]>=4u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if(p[44]>=12u && p[5]<4u)cpu_time(12,p[61]?8:10);                           /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if(p[44]<12u||p[5]>=4u||!p[61])cpu_time(16,16);                             /* TONGARA-EXTRAS: 68000 time: move.b, rts */
        if(p[44]<12u||p[5]>=4u||!p[61]){o[32]=0;return S3K_OK;}
        cpu_time(20,20,20,20,12,o[33]?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.b, andi.b, tst.b, bne.s */
        if(!o[33])cpu_time(20,12,(p[10]&128u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: andi.w, tst.w, bpl.s */
        if(!o[33] && (p[10]&128u))cpu_time(20,10);                                  /* TONGARA-EXTRAS: 68000 time: ori.w, bra.s */
        s3k_put16(o+16,s3k_be16(p+16));s3k_put16(o+20,s3k_be16(p+20));o[42]=p[42]&1u;
        if(!o[33])s3k_put16(o+10,(uint16_t)((s3k_be16(o+10)&0x7fffu)|(s3k_be16(p+10)&0x8000u)));
        break;
    case 3:
        cpu_time(16,p[44]<12u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
        if(p[44]<12u)cpu_time(16,16);                                               /* TONGARA-EXTRAS: 68000 time: move.b, rts */
        if(p[44]<12u){o[32]=0;return S3K_OK;}break;
    default:return S3K_BAD_STREAM;
    }
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
    TRY(s3k_animate_sprite(&m->rom,(S3kObject*)o,0x190f2,0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,address);
}
S3kResult s3k_insta_shield(S3kMemory *m,uint32_t address,int initialize) {
    uint8_t *o;TRY(effect(m,address,&o));
    if (initialize) {
        s3k_put32(o+12,S3K_ROM_INSTA_SHIELD_MAP);s3k_put32(o+60,S3K_ROM_INSTA_SHIELD_DPLC);
        s3k_put32(o+56,S3K_ROM_INSTA_SHIELD_ART);o[4]=4;s3k_put16(o+8,128);o[7]=24;o[6]=24;
        s3k_put16(o+10,S3K_TILE_SHIELD);s3k_put16(o+64,S3K_TILE_SHIELD*32u);
        int high=(m->ram[(S3K_RAM_PLAYER_1+10u)&65535u]&128u)!=0;                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(24,24,24,16,16,16,16,16,16,16,high?8:10);                          /* TONGARA-EXTRAS: 68000 time: Obj_InstaShield: move.l, move.l, move.l, move.b, move.w, move.b, move.b, move.w, move.w, btst, beq.s */
        if (high) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(16,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.l */
        if (m->ram[(S3K_RAM_PLAYER_1+10u)&65535u]&128u) o[10]|=128u;
        s3k_put16(o+32,1);o[52]=255;s3k_put32(o,S3K_ROM_INSTA_SHIELD_MAIN);
    }
    uint8_t *parent;TRY(effect(m,0xffff0000u|s3k_be16(o+66),&parent));
    cpu_time(12,16,(parent[43]&2u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: Obj_InstaShield_Main: movea.w, btst, bne.s */
    if (parent[43]&2u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    if (parent[43]&2u) return S3K_OK;
    int reverse=m->ram[S3K_RAM_REVERSE_GRAVITY&65535u]!=0,front=(parent[10]&128u)!=0; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(20,20,20,20,12,reverse?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.b, andi.b, tst.b, beq.s */
    if (reverse) cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: ori.b */
    cpu_time(20,12,front?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: andi.w, tst.w, bpl.s */
    if (front) cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: ori.w */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
    s3k_put16(o+16,s3k_be16(parent+16));s3k_put16(o+20,s3k_be16(parent+20));o[42]=parent[42]&1u;
    if (m->ram[S3K_RAM_REVERSE_GRAVITY&65535u]) o[42]|=2u;
    s3k_put16(o+10,(uint16_t)((s3k_be16(o+10)&32767u)|(s3k_be16(parent+10)&32768u)));
    S3kObject animated;memcpy(animated.bytes,o,sizeof animated.bytes);
    TRY(s3k_animate_sprite(&m->rom,&animated,S3K_ROM_INSTA_SHIELD_ANIMATION,0));memcpy(o,animated.bytes,sizeof animated.bytes);
    cpu_time(16,o[34]==7u?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (o[34]==7u) cpu_time(12,parent[47]?8:10);                                    /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[34]==7u && parent[47]) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: move.b */
    if (o[34]==7u && parent[47]) parent[47]=2;
    cpu_time(12,o[34]==0u?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[34]!=0u) cpu_time(16,o[34]==3u?8:10);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (o[34]==0u || o[34]==3u) cpu_time(18);                                       /* TONGARA-EXTRAS: 68000 time: bsr.w PLCLoad_Shields */
    if (o[34]==0u || o[34]==3u) TRY(s3k_shield_load_plc(m,address));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,address);
}
