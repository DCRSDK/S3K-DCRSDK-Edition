#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define TRY(call) do { S3kResult result=(call);if (result!=S3K_OK) return result; } while (0)
static S3kResult card_word(S3kMemory *m,uint32_t address,uint16_t *word) {
    uint8_t b[2];TRY(s3k_read8(m,address,b));TRY(s3k_read8(m,address+1u,b+1));*word=s3k_be16(b);return S3K_OK;
}
S3kResult s3k_title_card_wait(S3kMemory *m,uint32_t address,int exiting,S3kZ80Bus bus,void *user) {
    if (!m || (exiting!=0 && exiting!=1) || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *p=m->ram+(address&65535u);
    if (!exiting) {
        cpu_time(12,s3k_be16(p+52)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: Obj_TitleCardWait: tst.w, beq.s */
        if (s3k_be16(p+52)) cpu_time(16,16);                                        /* TONGARA-EXTRAS: 68000 time: clr.w, rts */
        if (s3k_be16(p+52)) { s3k_put16(p+52,0);return S3K_OK; }
        cpu_time(12,s3k_be16(p+62)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (s3k_be16(p+62)) {
            cpu_time(24,16,16,16,24,16,16,16,16,16,16,20);                          /* TONGARA-EXTRAS: 68000 time: clr.l, clr.w, clr.w, clr.b, clr.l, clr.w, clr.w, st, st, move.b, move.b, jsr Restore_LevelMusic */
#if S3K_TONGARA_EXTRAS
            s3k_put32(m->ram+(S3K_RAM_TIMER&65535u),0);                             /* TONGARA-EXTRAS: Game Genie codes */
            if (!dcrsdk_game_genie(m,DCRSDK_GG_KEEP_RINGS_AFTER_ACTS)) s3k_put16(m->ram+(S3K_RAM_RING_COUNT&65535u),0);   /* TONGARA-EXTRAS: Game Genie codes */
#else
            s3k_put32(m->ram+(S3K_RAM_TIMER&65535u),0);s3k_put16(m->ram+(S3K_RAM_RING_COUNT&65535u),0);
#endif
            s3k_put16(m->ram+(S3K_RAM_TOTAL_RINGS&65535u),0);m->ram[S3K_RAM_EXTRA_LIFE_FLAGS&65535u]=0;
            s3k_put32(m->ram+(S3K_RAM_TIMER_P2&65535u),0);s3k_put16(m->ram+(S3K_RAM_RING_COUNT_P2&65535u),0);
            s3k_put16(m->ram+(S3K_RAM_TOTAL_RINGS_P2&65535u),0);m->ram[S3K_RAM_HUD_TIMER_UPDATE&65535u]=255;
            m->ram[S3K_RAM_HUD_RING_UPDATE&65535u]=255;m->ram[(S3K_RAM_PLAYER_1+S3K_OBJECT_AIR_LEFT)&65535u]=30;
            m->ram[(S3K_RAM_PLAYER_2+S3K_OBJECT_AIR_LEFT)&65535u]=30;TRY(s3k_restore_level_music(m,bus,user));
        }
        cpu_time(16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: clr.w, addq.b, rts */
        s3k_put16(p+72,0);p[5]=(uint8_t)(p[5]+2u);return S3K_OK;
    }
    uint16_t timer=s3k_be16(p+46);
    cpu_time(12,timer?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: Obj_TitleCardWait2: tst.w, beq.s */
    if (timer) cpu_time(16,16);                                                     /* TONGARA-EXTRAS: 68000 time: subq.w, rts */
    if (timer) { s3k_put16(p+46,(uint16_t)(timer-1u));return S3K_OK; }
    cpu_time(12,s3k_be16(p+48)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (s3k_be16(p+48)) cpu_time(16,16);                                            /* TONGARA-EXTRAS: 68000 time: addq.w, rts */
    if (s3k_be16(p+48)) { s3k_put16(p+50,(uint16_t)(s3k_be16(p+50)+1u));return S3K_OK; }
    cpu_time(12,p[68]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (p[68]) cpu_time(12);                                                        /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if (p[68]) return s3k_delete_sprite(m,address);
    uint8_t *zone=m->ram+(S3K_RAM_ZONE_ACT&65535u);uint16_t zone_act=s3k_be16(zone);
    cpu_time(16,zone_act==0x801u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (zone_act==0x801u) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object(m,&child,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (found) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l */
        if (found) s3k_put32(m->ram+(child&65535u),S3K_ROM_HYUDORO_OBJECT);
    }
    cpu_time(16,zone[0]==22u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (zone[0]!=22u) cpu_time(16,zone_act==0x1700u?10:8);                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
    if (zone[0]!=22u && zone_act!=0x1700u) cpu_time(16,zone[0]>=19u?10:8);          /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (zone[0]!=22u && zone_act!=0x1700u && zone[0]>=19u) cpu_time(12);            /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if (zone[0]!=22u && zone_act!=0x1700u && zone[0]>=19u) return s3k_delete_sprite(m,address);
    cpu_time(12,s3k_be16(p+62)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (s3k_be16(p+62)) cpu_time(16,10);                                            /* TONGARA-EXTRAS: 68000 time: st, bra.s */
    if (s3k_be16(p+62)) m->ram[S3K_RAM_END_OF_LEVEL&65535u]=255;
    else {
        cpu_time(16,zone[0]==12u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (zone[0]!=12u) cpu_time(16,zone_act==0x1700u?10:8);                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (zone[0]==12u || zone_act==0x1700u) cpu_time(12);                        /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        if (zone[0]==12u || zone_act==0x1700u) return s3k_delete_sprite(m,address);
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr Load_PLC_Raw */
        TRY(s3k_load_plc_raw(m,S3K_ROM_PLC_SPIKES_SPRINGS));
    }
    cpu_time(16,zone_act==0x1700u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
    if (zone_act!=0x1700u) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr LoadEnemyArt */
        TRY(s3k_load_enemy_art(m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr PLCLoad_AnimalsAndExplosion */
        TRY(s3k_load_animals_and_explosion(m));
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    return s3k_delete_sprite(m,address);
}
S3kResult s3k_title_card(S3kMemory *m,uint32_t address,S3kZ80Bus bus,void *user) {
    if (!m || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_TitleCard: moveq, move.b, move.w, jmp */
    switch (m->ram[(address+5u)&65535u]) {
    case 0:return s3k_title_card_init(m,address);
    case 2:return s3k_title_card_create(m,address);
    case 4:return s3k_title_card_wait(m,address,0,bus,user);
    case 6:return s3k_title_card_wait(m,address,1,bus,user);
    default:return S3K_UNMAPPED;
    }
}
S3kResult s3k_load_enemy_art(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *zone=m->ram+(S3K_RAM_ZONE_ACT&65535u);uint16_t index=s3k_be16(zone);
    int by_act=zone[0]==22u || index==0x1700u;                                      /* TONGARA-EXTRAS: 68000 time */
    (void)by_act;                                                                   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,8,16,zone[0]==22u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: LoadEnemyArt: lea, move.w, cmpi.b, beq.s */
    if (zone[0]!=22u) cpu_time(8,16,index==0x1700u?8:10);                           /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, bne.s */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b or move.w */
    if (by_act) cpu_time(10);                                                       /* TONGARA-EXTRAS: 68000 time: bra.s */
    if (zone[0]==22u) index=(uint16_t)(0xd00u|zone[1]);
    else if (index==0x1700u) index=(uint16_t)(0xe00u|zone[1]);
    uint8_t act=(uint8_t)index;act=(uint8_t)((act>>1)|(act<<7));index=(uint16_t)((index&0xff00u)|act);index>>=6;
    uint16_t offset,count;TRY(card_word(m,S3K_ROM_ENEMY_ART_OFFSETS+index,&offset));
    uint32_t table=S3K_ROM_ENEMY_ART_OFFSETS+(uint32_t)s3k_signed16(offset);TRY(card_word(m,table,&count));table+=2u;
    cpu_time(8,18,18,8,count&32768u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: ror.b, lsr.w, adda.w, move.w, bmi.s */
    if (count&32768u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (count&32768u) return S3K_OK;
    for (unsigned i=0;i<=(unsigned)count;i++) {
        uint8_t b[4];for (unsigned j=0;j<4u;j++) { TRY(s3k_read8(m,table+j,b+j)); }
        uint16_t destination;TRY(card_word(m,table+4u,&destination));table+=6u;
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,s3k_be32(b),destination));
        cpu_time(i<(unsigned)count?10:14);                                          /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_load_animals_and_explosion(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: PLCLoad_AnimalsAndExplosion: lea, jsr Load_PLC_Raw */
    TRY(s3k_load_plc_raw(m,S3K_ROM_EXPLOSION_PLC));
    cpu_time(4,12,4,14,12,12);                                                      /* TONGARA-EXTRAS: 68000 time: moveq, move.b, add.w, move.w, lea, jmp Load_PLC_Raw */
    unsigned zone=m->ram[S3K_RAM_ZONE_ACT&65535u];uint16_t offset;
    TRY(card_word(m,S3K_ROM_ANIMAL_PLC_INDEX+2u*zone,&offset));
    return s3k_load_plc_raw(m,S3K_ROM_ANIMAL_PLC_INDEX+(uint32_t)s3k_signed16(offset));
}
S3kResult s3k_title_card_child(S3kMemory *m,uint32_t address,unsigned kind) {
    if (!m || kind>4u || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *p=m->ram+(address&65535u),*zone=m->ram+(S3K_RAM_ZONE_ACT&65535u);uint16_t zone_act=s3k_be16(zone);
    if (kind==1u) {
        cpu_time(12,16,4,16,zone_act==0x1600u?10:8);                                /* TONGARA-EXTRAS: 68000 time: Obj_TitleCardName: move.b, add.b, moveq, cmpi.w, beq.s */
        if (zone_act!=0x1600u) cpu_time(4,16,zone_act==0x1601u?10:8);               /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, beq.s */
        if (zone_act!=0x1600u && zone_act!=0x1601u) cpu_time(4,16,zone_act==0x1700u?8:10);/* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, bne.s */
        if (zone_act==0x1600u || zone_act==0x1601u || zone_act==0x1700u) cpu_time(12);/* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        p[34]=(uint8_t)(p[34]+m->ram[S3K_RAM_APPARENT_ZONE_AND_ACT&65535u]);
        if (zone_act==0x1600u) p[34]=13;
        else if (zone_act==0x1601u) p[34]=17;
        else if (zone_act==0x1700u) p[34]=15;
        s3k_put32(p,S3K_ROM_TITLE_CARD_ELEMENT);
    }
    if (kind==3u) {
        cpu_time(20,16,zone[0]==10u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: Obj_TitleCardAct: move.l, cmpi.b, beq.s */
        if (zone[0]!=10u) cpu_time(16,zone[0]==12u?10:8);                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (zone[0]!=10u && zone[0]!=12u) cpu_time(16,zone_act==0x1601u?8:10);      /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    }
    if (kind==3u) s3k_put32(p,S3K_ROM_TITLE_CARD_ELEMENT);
    if (kind==4u) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: Obj_TitleCardElement2: clr.b */
    if (kind==4u) p[4]=0;
    uint32_t parent=(uint32_t)s3k_signed16(s3k_be16(p+72));
    if ((parent&0xffffffu)<0xff0000u || (parent&65535u)>65536u-74u) return S3K_UNMAPPED;
    uint8_t *q=m->ram+(parent&65535u);uint16_t phase=s3k_be16(q+50);
    int remove=kind==3u && (zone[0]==10u || zone[0]==12u || zone_act==0x1601u);
    int act_gone=remove;                                                            /* TONGARA-EXTRAS: 68000 time */
    if (act_gone) cpu_time(12,16,12);                                               /* TONGARA-EXTRAS: 68000 time: movea.w, subq.w, jmp Delete_Current_Sprite */
    else { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,phase?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_TitleCardElement: movea.w, move.w, beq.s */
        if (phase) { /* TONGARA-EXTRAS: 68000 time */
            if (kind==4u) cpu_time(16,s3k_be16(p+16)>=0x20cu?8:10);                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
            else cpu_time(12,(p[4]&128u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
        } /* TONGARA-EXTRAS: 68000 time */
    } /* TONGARA-EXTRAS: 68000 time */
    if (phase && !remove) remove=kind==4u?s3k_be16(p+16)>=0x20cu:!(p[4]&128u);
    if (remove && !act_gone) cpu_time(16,12);                                       /* TONGARA-EXTRAS: 68000 time: subq.w, jmp Delete_Current_Sprite */
    if (remove) {
        s3k_put16(q+48,(uint16_t)(s3k_be16(q+48)-1u));return s3k_delete_sprite(m,address);
    }
    unsigned axis=kind==0u?20u:16u;uint16_t position=s3k_be16(p+axis);
    if (phase) cpu_time(12,(uint8_t)phase<p[40]?10:8);                              /* TONGARA-EXTRAS: 68000 time: cmp.b, blo.s */
    if (phase && (uint8_t)phase>=p[40]) cpu_time(20,10);                            /* TONGARA-EXTRAS: 68000 time: addi.w or subi.w, bra.s */
    if (!phase) cpu_time(12,12,position==s3k_be16(p+70)?10:8);                      /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, beq.s */
    if (!phase && position!=s3k_be16(p+70)) cpu_time(8,12,16);                      /* TONGARA-EXTRAS: 68000 time: subi.w or addi.w, move.w, st */
    if (phase) {
        if ((uint8_t)phase>=p[40]) s3k_put16(p+axis,(uint16_t)(position+(kind==0u?-32:32)));
    } else if (position!=s3k_be16(p+70)) {
        s3k_put16(p+axis,(uint16_t)(position+(kind==0u?16:-16)));q[52]=255;
    }
    if (kind==0u) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
    if (kind==0u) p[6]=0x70;
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,address);
}
S3kResult s3k_title_card_create(S3kMemory *m,uint32_t address) {
    if (!m || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *p=m->ram+(address&65535u);
    cpu_time(12,m->ram[S3K_RAM_KOS_MODULES_LEFT&65535u]?10:12);                     /* TONGARA-EXTRAS: 68000 time: Obj_TitleCardCreate: tst.b, bne.w */
    if (m->ram[S3K_RAM_KOS_MODULES_LEFT&65535u]) cpu_time(16);                      /* TONGARA-EXTRAS: 68000 time: rts */
    if (m->ram[S3K_RAM_KOS_MODULES_LEFT&65535u]) return S3K_OK;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
    uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,address,&child,&counter,&found));
    cpu_time(found?12:10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.w */
    if (!found) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
    if (!found) return S3K_OK;
    uint8_t *zone=m->ram+(S3K_RAM_ZONE_ACT&65535u);uint32_t table=S3K_ROM_TITLE_CARD_BONUS_CHILDREN;unsigned remaining=1;
    cpu_time(16,zone[0]==22u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (zone[0]!=22u) cpu_time(16,s3k_be16(zone)==0x1700u?10:8);                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
    if (zone[0]!=22u && s3k_be16(zone)!=0x1700u) cpu_time(8,4,16,zone[0]>=19u?10:8);/* TONGARA-EXTRAS: 68000 time: lea, moveq, cmpi.b, bhs.s */
    if (zone[0]==22u || s3k_be16(zone)==0x1700u || zone[0]<19u) {
        cpu_time(8,4,12,p[68]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: lea, moveq, tst.b, beq.s */
        if (p[68]) cpu_time(8,4);                                                   /* TONGARA-EXTRAS: 68000 time: lea, moveq */
        table=S3K_ROM_TITLE_CARD_CHILDREN;remaining=3;
        if (p[68]) { table=S3K_ROM_TITLE_CARD_CHILDREN2;remaining=0; }
    }
    for (;;) {
        cpu_time(16,20,16,16,16,16,16,8,12,16,24,12,20);                            /* TONGARA-EXTRAS: 68000 time: addq.w, move.l, move.w, move.w, move.w, move.b, move.b, move.w, move.b, move.b, move.l, move.w, jsr CreateNewSprite4 */
        const uint8_t *record;TRY(s3k_rom_slice(&m->rom,table,14,&record));table+=14;
        s3k_put16(p+48,(uint16_t)(s3k_be16(p+48)+1u));uint8_t *q=m->ram+(child&65535u);
        s3k_put32(q,s3k_be32(record));s3k_put16(q+70,s3k_be16(record+4));
        s3k_put16(q+16,s3k_be16(record+6));s3k_put16(q+20,s3k_be16(record+8));
        q[34]=record[10];q[7]=record[11];q[40]=record[13];q[4]=0x40;
        s3k_put32(q+12,S3K_ROM_TITLE_CARD_MAP);s3k_put16(q+72,(uint16_t)address);
        TRY(s3k_create_new_sprite4(m,&child,&counter,&found));
        cpu_time(!found?12:remaining?10:14);                                        /* TONGARA-EXTRAS: 68000 time: dbne */
        if (!found || !remaining) break;
        remaining--;
    }
    cpu_time(12,p[62]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (p[62]) cpu_time(16,zone[0]==6u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (p[62] && zone[0]==6u) cpu_time(4,20);                                       /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
    if (p[62] && zone[0]==6u) { TRY(s3k_load_plc(m,S3K_PLC_LBZ2_MISC,0)); }
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: addq.b, rts */
    p[5]=(uint8_t)(p[5]+2u);return S3K_OK;
}
S3kResult s3k_title_card_init(S3kMemory *m,uint32_t address) {
    if (!m || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *p=m->ram+(address&65535u),*zone=m->ram+(S3K_RAM_ZONE_ACT&65535u);
    uint16_t act=s3k_be16(zone);
    cpu_time(16,act==0xd01u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: Obj_TitleCardInit: cmpi.w, beq.s */
    if (act==0xd01u) cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if (act==0xd01u) return s3k_delete_sprite(m,address);
    cpu_time(16,zone[0]<14u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    if (zone[0]>=14u) cpu_time(16,zone[0]>18u?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhi.s */
    if (zone[0]>=14u && zone[0]<=18u) cpu_time(16,12);                              /* TONGARA-EXTRAS: 68000 time: st, jmp Delete_Current_Sprite */
    if (zone[0]>=14u && zone[0]<=18u) { p[68]=255;return s3k_delete_sprite(m,address); }
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,S3K_ROM_TITLE_CARD_RED_ACT_ART,0xa000));
    uint32_t art=s3k_be16(m->ram+(S3K_RAM_SK_ALONE_FLAG&65535u))?S3K_ROM_TITLE_CARD_SK_ZONE_ART:S3K_ROM_TITLE_CARD_S3K_ZONE_ART;
    cpu_time(12,12,art==S3K_ROM_TITLE_CARD_SK_ZONE_ART?10:8);                       /* TONGARA-EXTRAS: 68000 time: lea, tst.w, bne.s */
    if (art!=S3K_ROM_TITLE_CARD_SK_ZONE_ART) cpu_time(12);                          /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,art,0xa200));
    uint8_t *apparent=m->ram+(S3K_RAM_APPARENT_ZONE_AND_ACT&65535u);
    cpu_time(12,16,act==0x1600u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: lea, cmpi.w, beq.s */
    if (act!=0x1600u) cpu_time(16,act==0x1700u?10:8);                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
    if (act!=0x1600u && act!=0x1700u) cpu_time(12,apparent[1]?10:8);                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (act!=0x1600u && act!=0x1700u && !apparent[1]) cpu_time(12);                 /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, jsr Queue_Kos_Module */
    art=(act==0x1600u || act==0x1700u || apparent[1])?S3K_ROM_TITLE_CARD_NUM2_ART:S3K_ROM_TITLE_CARD_NUM1_ART;
    TRY(s3k_queue_kos_module(m,art,0xa7a0));
    cpu_time(8,4,16,act==0x1600u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: lea, moveq, cmpi.w, beq.s */
    if (act!=0x1600u) cpu_time(4,16,act==0x1601u?10:8);                             /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, beq.s */
    if (act!=0x1600u && act!=0x1601u) cpu_time(4,16,act==0x1700u?10:8);             /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, beq.s */
    if (act!=0x1600u && act!=0x1601u && act!=0x1700u) cpu_time(12);                 /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(10,18,8,20);                                                           /* TONGARA-EXTRAS: 68000 time: lsl.w, movea.l, move.w, jsr Queue_Kos_Module */
    unsigned index=act==0x1600u?9u:act==0x1601u?13u:act==0x1700u?11u:apparent[0];uint8_t bytes[4];
    for (unsigned i=0;i<4;i++) { TRY(s3k_read8(m,S3K_ROM_TITLE_CARD_LEVEL_GFX+4u*index+i,bytes+i)); }
    TRY(s3k_queue_kos_module(m,s3k_be32(bytes),0xa9a0));
    cpu_time(16,16,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, st, addq.b, rts */
    s3k_put16(p+46,90);s3k_put16(p+50,0);p[72]=255;p[5]=(uint8_t)(p[5]+2u);return S3K_OK;
}
