/* Original chained segmented ice columns, rolling break and falling segments. */
#include "s3k_icz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(const uint8_t *o,unsigned off){return s3k_be16(o+off);}
static void put(uint8_t *o,unsigned off,uint16_t v){s3k_put16(o+off,v);}
static S3kResult tree(S3kMemory *m,uint32_t object,uint32_t table){
    const uint8_t *data;TRY(s3k_rom_slice(&m->rom,table,6,&data));uint16_t count=s3k_be16(data);uint32_t code=s3k_be32(data+2),previous=object;uint8_t *parent=RAM(m,object);
    cpu_time(4,4,8);                                                                /* TONGARA-EXTRAS: 68000 time: CreateChild8_TreeListRepeated: movea.l, moveq, move.w */
    int whole=1;                                                                    /* TONGARA-EXTRAS: 68000 time */
    for(unsigned i=0;i<(unsigned)count+1u;i++){uint32_t child;uint16_t counter;int found;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: .loop: jsr AllocateObjectAfterCurrent */
        TRY(s3k_allocate_object_after(m,object,&child,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(12,12,4,28,20,20,12,20,20,4,i<(unsigned)count?10:14);     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, movea.l, move.l, move.w, move.l, move.b, move.w, move.w, addq.w, dbf */
        if(!found)whole=0;                                                          /* TONGARA-EXTRAS: 68000 time */
        if(!found)break;
        uint8_t *o=RAM(m,child);put(o,70,(uint16_t)previous);put(o,68,(uint16_t)object);previous=child;s3k_put32(o+12,s3k_be32(parent+12));put(o,10,w(parent,10));s3k_put32(o,code);o[44]=(uint8_t)(i*2u);put(o,16,w(parent,16));put(o,20,w(parent,20));}
    if(whole)cpu_time(4);                                                           /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: .end: rts */
    return S3K_OK;
}
static S3kResult solid(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user){S3kSolidResult result;
    cpu_time(4,4,4,12,12);                                                          /* TONGARA-EXTRAS: 68000 time: sub_8AC70: moveq, moveq, moveq, move.w, jmp SolidObjectFull */
    return s3k_solid_object_full(m,object,43,16,16,w(RAM(m,object),16),0,bus,user,&result);}
static S3kResult draw(S3kMemory *m,uint32_t object){uint8_t *o=RAM(m,object),*root=RAM(m,(uint32_t)s3k_signed16(w(o,68)));
    cpu_time(12,16,(root[56]&16u)?10:12);                                           /* TONGARA-EXTRAS: 68000 time: loc_8ACCE: movea.w, btst, bne.w Go_Delete_Sprite_2 */
    if(!(root[56]&16u))cpu_time(12);                                                /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if(root[56]&16u)return s3k_go_delete_sprite2(m,object);
    return s3k_draw_sprite(m,object);}
static S3kResult continuation(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){
    (void)counter;S3kRingObjectHost *host=user;uint8_t *o=RAM(m,*object);
    if(code==0x8ac2au)cpu_time(20,16,24,16,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_8AC2A: move.l, move.w, move.l, subq.b, rts */
    if(code==0x8ac2au){s3k_put32(o,0x8ac44u);put(o,46,7);s3k_put32(o+52,0x8ac54u);o[44]-=2u;return S3K_OK;}
    if(code==0x8ac54u)cpu_time(20,20,16,4,20);                                      /* TONGARA-EXTRAS: 68000 time: loc_8AC54: move.l, bclr, move.w, moveq, jsr Play_SFX */
    if(code==0x8ac54u){s3k_put32(o,0x8abb0u);o[56]&=254u;s3k_put16(RAM(m,S3K_RAM_SCREEN_SHAKE_FLAG),16);TRY(s3k_play_sfx(m,0x96,host->bus,host->user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;}
    if(code==S3K_ROM_GO_DELETE_SPRITE)return s3k_go_delete_sprite(m,*object);
    return S3K_UNMAPPED;
}
static S3kResult break_segment(S3kMemory *m,uint32_t object,unsigned index,uint16_t speed,S3kZ80Bus bus,void *user,int *broke){
    uint8_t *o=RAM(m,object),*p=RAM(m,index?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);unsigned bit=index?6u:5u;*broke=0;
    uint16_t magnitude=(speed&0x8000u)?(uint16_t)(0u-speed):speed;
    int pushing=(o[42]&(1u<<bit))!=0;                                               /* TONGARA-EXTRAS: 68000 time */
    int rolling=pushing&&p[32]==2u;                                                 /* TONGARA-EXTRAS: 68000 time */
    int fast=rolling&&magnitude>=0x600u;                                            /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,pushing?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: sub_8AC80: btst, beq.s */
    if(pushing){                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,4,(speed&0x8000u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, bpl.s */
        if(speed&0x8000u)cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16,rolling?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_8AC8E: cmpi.b, bne.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(rolling)cpu_time(8,fast?8:10);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if(!fast)cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: locret_8ACCC: rts */
    else cpu_time(12,12,16,16,20,8,18);                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bclr, bclr, bset, lea, jsr CreateChild1_Normal */
    if(!(o[42]&(1u<<bit)) || p[32]!=2u || magnitude<0x600u)return S3K_OK;
    put(p,24,speed);put(p,28,speed);o[42]&=(uint8_t)~(1u<<bit);p[42]&=(uint8_t)~(1u<<bit);o[56]|=1u;
    uint32_t table=0x8aaeau;unsigned created;TRY(s3k_create_child1_normal(m,object,&table,&created));
    cpu_time(18,12,8,(o[42]&24u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: jsr Displace_PlayerOffObject, move.b, andi.b, beq.s */
    if(o[42]&24u)cpu_time(20,(o[42]&8u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
    if(o[42]&8u)cpu_time(8,20,20);                                                  /* TONGARA-EXTRAS: 68000 time: lea, bclr, bset */
    if(o[42]&24u)cpu_time(20,(o[42]&16u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_85970: bclr, beq.s */
    if(o[42]&16u)cpu_time(8,20,20);                                                 /* TONGARA-EXTRAS: 68000 time: lea, bclr, bset */
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: locret_85988: rts, jsr Go_Delete_Sprite */
    for(unsigned i=0;i<2;i++){unsigned standing=8u<<i;if(o[42]&standing){o[42]&=(uint8_t)~standing;uint8_t *player=RAM(m,i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);player[42]=(uint8_t)((player[42]&~8u)|2u);}}
    TRY(s3k_go_delete_sprite(m,object));
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    TRY(s3k_play_sfx(m,0x59,bus,user));
    cpu_time(8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: addq.w, rts */
    *broke=1;return S3K_OK;
}
S3kResult s3k_icz_segment_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=1;uint8_t *o=RAM(m,object);S3kRingObjectHost host={0};host.bus=bus;host.user=user;
    switch(code){
    case 0x8ab4eu:{uint32_t table=0x8ace2u;
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: Obj_ICZSegmentColumn: lea, jsr SetUp_ObjAttributes */
        TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(20,8,12,o[44]?8:10);                                               /* TONGARA-EXTRAS: 68000 time: move.l, lea, tst.b, beq.s */
        if(o[44])cpu_time(8);                                                       /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8AB6A: jmp CreateChild8_TreeListRepeated */
        s3k_put32(o,0x850a2u);return tree(m,object,o[44]?0x8acfcu:0x8acf4u);}
    case 0x8ab86u:{uint32_t table=0x8aceeu;
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8AB86: lea, jsr SetUp_ObjAttributes3 */
        TRY(s3k_set_up_obj_attributes(m,object,&table,3));
        cpu_time(20,4,12,8,o[44]==6?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, cmpi.b, bne.s */
        if(o[44]==6)cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(14,16,10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_8ABA6: lsl.w, sub.w, bra.w loc_8ACCE */
        s3k_put32(o,0x8abb0u);if(o[44]==6)o[34]=3;put(o,20,(uint16_t)(w(o,20)-o[44]*16u));return draw(m,object);}
    case 0x8abb0u:{uint8_t *parent=RAM(m,(uint32_t)s3k_signed16(w(o,70)));
        cpu_time(12,o[44]?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_8ABB0: tst.b, beq.s */
        if(o[44]){                                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,16,(parent[56]&1u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
            if(parent[56]&1u)cpu_time(20,20,4,12,10,8,12,24,16);                    /* TONGARA-EXTRAS: 68000 time: loc_8ABF8: move.l, bset, moveq, move.b, lsl.w, addi.w, move.w, move.l, rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(o[44] && (parent[56]&1u)){s3k_put32(o,0x8ac1eu);o[56]|=1u;put(o,46,(uint16_t)(o[44]*4u+15u));s3k_put32(o+52,0x8ac2au);return S3K_OK;}
        cpu_time(16,16,18);                                                         /* TONGARA-EXTRAS: 68000 time: loc_8ABC2: move.w, move.w, bsr.w sub_8AC70 */
        uint16_t speeds[2]={s3k_be16(RAM(m,S3K_RAM_PLAYER_1+24u)),s3k_be16(RAM(m,S3K_RAM_PLAYER_2+24u))};TRY(solid(m,object,bus,user));
        cpu_time(12,4,16,o[34]==3u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.l, moveq, cmpi.b, beq.s */
        if(o[34]!=3u)cpu_time(12,o[44]?10:8);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(o[34]!=3u && !o[44]){for(unsigned i=0;i<2;i++){int broke;
            cpu_time(8);                                                            /* TONGARA-EXTRAS: 68000 time: lea */
            if(i)cpu_time(4,4);                                                     /* TONGARA-EXTRAS: 68000 time: swap, addq.b */
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8AC80 */
            TRY(break_segment(m,object,i,speeds[i],bus,user,&broke));if(broke)return S3K_OK;}}
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8ABF4: bra.w loc_8ACCE */
        return draw(m,object);}
    case 0x8ac1eu:case 0x8ac44u:{
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8AC1E: bsr.w sub_8AC70 */
        TRY(solid(m,object,bus,user));
        if(code==0x8ac44u)cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: addq.w */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
        if(code==0x8ac44u)put(o,20,(uint16_t)(w(o,20)+4u));
        uint16_t counter=0;TRY(s3k_object_wait(m,&object,&counter,continuation,&host));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_8ACCE */
        return draw(m,object);}
    case 0x8ac2au:case 0x8ac54u:{uint16_t counter=0;return continuation(&host,m,code,&object,&counter);}
    case 0x8a8dcu:{uint32_t table=0x8aab6u;
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8A8DC: lea, jsr SetUp_ObjAttributes */
        TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(20,24,16,o[44]>=8u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.l, cmpi.b, bhs.s */
        if(o[44]<8u) cpu_time(24);                                                  /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8A902: jsr Random_Number */
        s3k_put32(o,0x856ccu);s3k_put32(o+48,o[44]<8u?0x8ab34u:0x8ab3eu);uint32_t seed=s3k_be32(RAM(m,S3K_RAM_RNG_SEED)),value=s3k_random_number(&seed);s3k_put32(RAM(m,S3K_RAM_RNG_SEED),seed);o[35]=(uint8_t)(value&3u);
        cpu_time(8,12,4,10);                                                        /* TONGARA-EXTRAS: 68000 time: andi.b, move.b, moveq, jmp Set_IndexedVelocity */
        return s3k_set_indexed_velocity(m,object,12);}
    case 0x856ccu:{uint32_t script=s3k_be32(o+48);if(script!=0x8ab34u && script!=0x8ab3eu && script!=0x8ab46u && script!=0x8a43eu){*handled=0;return S3K_OK;}uint16_t counter=0;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: AnimateRaw_MoveChkDel: jsr Animate_Raw */
        TRY(s3k_animate_raw(m,&object,&counter,continuation,&host));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)(void *)RAM(m,object));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteXY */
        return s3k_sprite_check_delete(m,object,0,0,1);}
    default:*handled=0;return S3K_OK;
    }
}
