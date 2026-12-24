/* Trigger bridges retain the original shape records and replacement timing. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t word(const uint8_t *o,unsigned a){return s3k_be16(o+a);}
static S3kResult replace_bridge(S3kMemory *m,uint32_t object){
    cpu_time(16,16,16,20);                                                          /* TONGARA-EXTRAS: 68000 time: addq.b, move.w, addq.w, jsr AllocateObjectAfterCurrent */
    uint8_t *o=RAM(m,object);o[34]++;s3k_put16(o+56,7);s3k_put16(o+54,(uint16_t)(word(o,54)+2u));uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,object,&child,&counter,&found));
    cpu_time(found?12:10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.w */
    if(found) cpu_time(20,20,20,12,8,8,12,16,16);                                   /* TONGARA-EXTRAS: 68000 time: move.l to move.b */
    if(found){uint8_t *q=RAM(m,child);s3k_put32(q,0x25f6a);s3k_put16(q+16,word(o,48));s3k_put16(q+20,word(o,50));q[44]=(uint8_t)((o[44]+64u)&127u);s3k_put16(q+56,8);q[52]=1;}return S3K_OK;
}
S3kResult s3k_lbz_trigger_bridge_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x25f6a || code==0x25ffe;if(!*handled)return S3K_OK;uint8_t *o=RAM(m,object);
    if(code==0x25f6a){
        unsigned subtype=o[44];/* The initializer indexes the trigger with the full byte. */
        cpu_time(12,4,8,12,o[52]?10:8);                                             /* TONGARA-EXTRAS: 68000 time: Obj_LBZTriggerBridge: move.b, move.b, andi.w, tst.b, bne.s */
        if(!o[52]) cpu_time(8,14,*RAM(m,S3K_RAM_LEVEL_TRIGGERS+subtype)?8:10);      /* TONGARA-EXTRAS: 68000 time: lea, tst.b, beq.s */
        if(!o[52] && *RAM(m,S3K_RAM_LEVEL_TRIGGERS+subtype)) cpu_time(4);           /* TONGARA-EXTRAS: 68000 time: addq.w */
        if(!o[52] && *RAM(m,S3K_RAM_LEVEL_TRIGGERS+subtype))subtype+=4u;
        cpu_time(8,8,12,24,16,16,16,20,20,8,4,12,12,8,4,12,12,16,16,4,8,12,16,12,o[52]?8:10);/* TONGARA-EXTRAS: 68000 time: loc_25F86: lsr.b to tst.b, beq.s */
        if(o[52]) cpu_time(8,12,16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.b, move.b */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_25FF8: move.l */
        const uint8_t *record;TRY(s3k_rom_slice(&m->rom,0x25f2au+(((uint8_t)subtype>>1)&56u),8,&record));s3k_put32(o+12,0x224de6);s3k_put16(o+10,0x43c3);o[4]=4;s3k_put16(o+8,0x200);s3k_put16(o+48,word(o,16));s3k_put16(o+50,word(o,20));s3k_put16(o+16,(uint16_t)(word(o,48)+(int8_t)record[0]));s3k_put16(o+20,(uint16_t)(word(o,50)+(int8_t)record[1]));o[7]=record[2];o[6]=record[3];s3k_put16(o+54,record[4]);o[34]=record[5];if(o[52]){s3k_put16(o+54,record[6]);o[34]=record[7];o[52]=0;}s3k_put32(o,0x25ffe);
    }
    unsigned state=word(o,54);uint8_t trigger=*RAM(m,S3K_RAM_LEVEL_TRIGGERS+(o[44]&15u));
    if(state<=10u && !(state&1u)) cpu_time(12,14,22);                               /* TONGARA-EXTRAS: 68000 time: loc_25FFE: move.w, move.w, jsr */
    switch(state){
    case 0:
        cpu_time(12,8,8,14,trigger?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_26044: move.b, andi.w, lea, tst.b, beq.s */
        if(trigger)TRY(replace_bridge(m,object));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_2609C: rts */
        break;
    case 6:
        cpu_time(12,8,8,14,trigger?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_260D2: move.b, andi.w, lea, tst.b, bne.s */
        if(!trigger)TRY(replace_bridge(m,object));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_2612A: rts */
        break;
    case 2:case 8:{o[34]++;uint16_t timer=(uint16_t)(word(o,56)-1u);s3k_put16(o+56,timer);
        cpu_time(16,16,timer?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_2609E: addq.b, subq.w, bne.s */
        if(!timer) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_260AE: rts */
        if(!timer)s3k_put16(o+16,0x7fff);
        break;}
    case 4:case 10:{o[34]--;uint16_t timer=(uint16_t)(word(o,56)-1u);s3k_put16(o+56,timer);
        cpu_time(16,16,timer?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_260B0 or loc_260C0: subq.b, subq.w, bne.s */
        if(!timer) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: addq.w or move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(!timer)s3k_put16(o+54,state==4?(uint16_t)(state+2u):0);
        break;}
    default:return S3K_UNMAPPED;
    }
    cpu_time(12,(o[4]&128u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
    if(o[4]&128u) cpu_time(4,12,8,4,12,4,4,12,20);                                  /* TONGARA-EXTRAS: 68000 time: moveq to jsr SolidObjectFull2 */
    if(o[4]&128u){S3kSolidResult result;TRY(s3k_solid_object_full(m,object,(uint16_t)(o[7]+11u),o[6],(uint16_t)(o[6]+1u),word(o,16),1,bus,user,&result));}
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: loc_2602E: move.w, jmp Sprite_OnScreen_Test2 */
    return s3k_sprite_onscreen_test2(m,object,word(o,48));
}
