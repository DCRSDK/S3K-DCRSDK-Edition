/* Special stage results screen (sonic3k.asm 63050-64305): SpecialStage_Results (Game_mode $48),
 * sub_2E2C0, Obj_SpecialStage_Results with all of its routines, sub_2E802 and the ObjDat2 tables
 * (kept in the supplied ROM), every result element (loc_2E9D8 ... loc_2ED2A), sub_2EC80/2ECA8/2ECBC,
 * plus SaveGame_SpecialStage (sonic3k.asm 15966).  Original labels are kept in comments.
 * FixBugs=0: the quirks of the source (word/byte widths, st on word halves, dbne exits) are kept. */
#include "s3k.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_ss_e.h"
#include "s3k_amy.h"
#include "s3k_savescreen.h"
#include "s3k_rom_symbols.h"
#include <string.h>
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
#define OBJECT_SIZE 0x4au
#define ART_SHIELD_DEST 0xf380u                                       /* tiles_to_bytes(ArtTile_Shield) */
#define DYN(n) (S3K_SSE_RAM_DYNAMIC_OBJECT_RAM+OBJECT_SIZE*(n))
enum { RENDER=4,ROUTINE=5,WIDTH=7,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,CHILDREN=0x16,SUB2_X=0x18,FRAME=0x22,COLL=0x28,
       T2E=0x2e,T30=0x30,T32=0x32,T34=0x34,T36=0x36,DEST_X=0x46,PARENT2=0x48 };
enum { MUS_GOT_THROUGH_ACT=0x29,CMD_FADE_OUT=0xe1,SFX_SWITCH=0x5b,SFX_REGISTER=0xb0,SFX_CONTINUE=0xac,SFX_SIGNPOST=0xb8,
       SFX_SUPER_EMERALD=0x9c,SFX_PERFECT=0x68,GAME_MODE_LEVEL=0x0c,GAME_MODE_SS_RESULTS=0x48,VINT_ID_1E=0x1e,VINT_ID_8=8 };
typedef struct { S3kZ80Bus bus;void *user; } SsHost;

static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static void put_ram16(S3kMemory *m,uint32_t a,uint16_t v) {s3k_put16(RAM(m,a),v);}
static uint32_t sext16(uint16_t v) {return (uint32_t)s3k_signed16(v);}               /* movea.w */
static S3kResult rd8(S3kMemory *m,uint32_t a,uint8_t *v) {return s3k_read8(m,a,v);}
static S3kResult rd16(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t hi,lo;TRY(rd8(m,a,&hi));TRY(rd8(m,a+1u,&lo));*v=(uint16_t)(hi<<8|lo);return S3K_OK;
}
static S3kResult rd32(S3kMemory *m,uint32_t a,uint32_t *v) {
    uint16_t hi,lo;TRY(rd16(m,a,&hi));TRY(rd16(m,a+2u,&lo));*v=(uint32_t)hi<<16|lo;return S3K_OK;
}
static S3kResult sfx(S3kMemory *m,SsHost *h,uint8_t id) {return s3k_play_sfx(m,id,h->bus,h->user);}
static S3kResult music(S3kMemory *m,SsHost *h,uint8_t id) {return s3k_play_music(m,id,h->bus,h->user);}
/* TONGARA-EXTRAS: 68000 time of the clearRAM macro: lea, moveq, the odd byte, move.w, */
/* TONGARA-EXTRAS: then the longs, the word and the byte left over. */
static void clear_ram_time(uint32_t address,uint32_t length) {                      /* TONGARA-EXTRAS: 68000 time */
    cpu_time(address&0x8000u?8:12,4);                                               /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    if (address&1u) cpu_time(8);                                                    /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    for (uint32_t n=(length-(address&1u))/4u;n;n--) cpu_time(12,n>1u?10:14);        /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    if ((length-(address&1u))&2u) cpu_time(8);                                      /* TONGARA-EXTRAS: 68000 time: move.w */
    if ((length-(address&1u))&1u) cpu_time(8);                                      /* TONGARA-EXTRAS: 68000 time: move.b */
}                                                                                   /* TONGARA-EXTRAS: 68000 time */
static int sk_flags_clear(S3kMemory *m) {                                            /* SK_alone_flag!=0 or SK_special_stage_flag==0 */
    return ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)!=0u || *RAM(m,S3K_SSE_RAM_SK_SPECIAL_STAGE_FLAG)==0u;
}

/* ---- SaveGame_SpecialStage ------------------------------------------------- */
S3kResult s3k_ss_savegame_specialstage(S3kMemory *m,S3kSsRegs *r) {
    (void)r;
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)?10:8);                           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)) cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: rts */
    if (ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)) return S3K_OK;                         /* playing Sonic and Knuckles: don't bother */
    uint32_t a1=s3k_be32(RAM(m,S3K_SSE_RAM_SAVE_POINTER));
    cpu_time(16,a1?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: move.l, beq.s */
    if (!a1) cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if (!a1) return S3K_OK;
    cpu_time(4,12,*RAM(m,S3K_SSE_RAM_SK_SPECIAL_STAGE_FLAG)?10:8);                  /* TONGARA-EXTRAS: 68000 time: movea.l, tst.b, bne.s */
    if (!*RAM(m,S3K_SSE_RAM_SK_SPECIAL_STAGE_FLAG)) cpu_time(20,12,8,16);           /* TONGARA-EXTRAS: 68000 time: andi.b, move.b, andi.b, or.b */
    if (!*RAM(m,S3K_SSE_RAM_SK_SPECIAL_STAGE_FLAG)) {
        uint8_t b;TRY(rd8(m,a1+2u,&b));
        b=(uint8_t)((b&0xf0u)|(*RAM(m,S3K_SSE_RAM_CURRENT_SPECIAL_STAGE)&0x0fu));
        TRY(s3k_write8(m,a1+2u,b));                                                /* last played special stage (S3 stages only) */
    }
    uint16_t d0=0;                                                                 /* loc_C4F8 */
    cpu_time(8,4,4);                                                                /* TONGARA-EXTRAS: 68000 time: lea, moveq, moveq */
    for (unsigned i=0;i<7u;i++) {
        cpu_time(8,8,4,10,i<6u?10:14);                                              /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, or.b, lsl.w, dbf */
        uint8_t d2=(uint8_t)(RAM(m,S3K_SSE_RAM_COLLECTED_EMERALDS_ARRAY)[i]&3u);
        d0=(uint16_t)((d0&0xff00u)|((d0|d2)&0xffu));                               /* or.b d2,d0 */
        d0=(uint16_t)(d0<<2);                                                      /* lsl.w #2,d0 */
    }
    TRY(s3k_write8(m,a1+6u,(uint8_t)(d0>>8)));TRY(s3k_write8(m,a1+7u,(uint8_t)d0));
    TRY(s3k_write8(m,a1+4u,RAM(m,S3K_SSE_RAM_COLLECTED_SPECIAL_RING_ARRAY)[2]));   /* Collected_special_ring_array+2 */
    TRY(s3k_write8(m,a1+5u,RAM(m,S3K_SSE_RAM_COLLECTED_SPECIAL_RING_ARRAY)[3]));
    uint8_t d=*RAM(m,S3K_SSE_RAM_CONTINUE_COUNT);
    cpu_time(12,20,12,8,d>99u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.b, cmpi.b, bls.s */
    if (d>99u) cpu_time(4);                                                         /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,12,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, jmp Write_SaveGame */
    if (d>99u) d=99u;                                                              /* loc_C524 */
    TRY(s3k_write8(m,a1+9u,d));*RAM(m,S3K_SSE_RAM_CONTINUE_COUNT)=d;
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK                                             /* TONGARA-EXTRAS: 68000 time: no save store */
    return m->save?s3k_write_save_game(m,m->save):s3k_write_save_game_time(m);     /* jmp Write_SaveGame; TONGARA-EXTRAS: 68000 time: no save store */
#else                                                                               /* TONGARA-EXTRAS: 68000 time: no save store */
    return m->save?s3k_write_save_game(m,m->save):S3K_OK;                          /* jmp Write_SaveGame */
#endif                                                                              /* TONGARA-EXTRAS: 68000 time: no save store */
}

/* ---- sub_2E2C0 ------------------------------------------------------------- */
S3kResult s3k_ss_sub_2e2c0(S3kMemory *m,S3kSsRegs *r) {
    (void)r;
    if (!m) return S3K_BAD_ARGUMENT;
    int alone=ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)!=0u;                              /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,ram16(m,S3K_SSE_RAM_PLAYER_MODE)==3u?8:10);                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (ram16(m,S3K_SSE_RAM_PLAYER_MODE)==3u) cpu_time(8,12,16,12,12,12,alone?10:8);/* TONGARA-EXTRAS: 68000 time: lea, move.l, move.l, move.l, move.l, tst.w, bne.s */
    else cpu_time(12,alone?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!alone) cpu_time(12,*RAM(m,S3K_SSE_RAM_SK_SPECIAL_STAGE_FLAG)?8:10);        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (ram16(m,S3K_SSE_RAM_PLAYER_MODE)==3u) {
        uint8_t *a0=RAM(m,S3K_SSE_RAM_NORMAL_PALETTE+4u),*t=RAM(m,S3K_SSE_RAM_TARGET_PALETTE+4u);
        if (!sk_flags_clear(m)) cpu_time(8);                                        /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16,12,10,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.l, bra.s, rts */
        s3k_put32(t,0x084e040cu);s3k_put32(a0,0x084e040cu);                       /* d0=$84E040C */
        uint32_t d0=0x02060080u;
        if (!sk_flags_clear(m)) d0=(d0&0xffff0000u)|0x00eeu;                       /* move.w #$EE,d0 */
        s3k_put32(t+4,d0);s3k_put32(a0+4,d0);
        return S3K_OK;
    }
    if (!sk_flags_clear(m)) cpu_time(16,16);                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (sk_flags_clear(m)) return S3K_OK;                                          /* loc_2E2F6 */
    put_ram16(m,S3K_SSE_RAM_NORMAL_PALETTE_LINE_2+0xau,0xee);
    put_ram16(m,S3K_SSE_RAM_TARGET_PALETTE_LINE_2+0xau,0xee);
    return S3K_OK;
}

/* ---- sub_2E802: copy one ObjDat2 entry per object ------------------------------- */
S3kResult s3k_ss_sub_2e802(S3kMemory *m,S3kSsRegs *r) {
    if (!m || !r) return S3K_BAD_ARGUMENT;
    for (;;) {
        uint8_t *o=obj(m,r->a[1]);uint32_t a2=r->a[2];uint32_t v32;uint16_t v16;uint8_t v8;
        TRY(rd32(m,a2,&v32));s3k_put32(o,v32);a2+=4u;                              /* move.l (a2)+,(a1) */
        TRY(rd16(m,a2,&v16));p16(o,DEST_X,v16);a2+=2u;                              /* move.w (a2)+,$46(a1) */
        TRY(rd16(m,a2,&v16));p16(o,X,v16);a2+=2u;
        TRY(rd16(m,a2,&v16));p16(o,Y,v16);a2+=2u;
        TRY(rd8(m,a2,&v8));o[FRAME]=v8;a2+=1u;
        TRY(rd8(m,a2,&v8));o[WIDTH]=v8;a2+=1u;
        o[RENDER]=0x40;s3k_put32(o+MAP,S3K_SSE_ROM_MAP_RESULTS);
        p16(o,PARENT2,(uint16_t)r->a[0]);                                           /* move.w a0,parent2(a1) */
        r->a[2]=a2;r->a[1]+=OBJECT_SIZE;
        uint16_t d1=(uint16_t)(r->d[1]-1u);r->d[1]=(r->d[1]&0xffff0000u)|d1;       /* dbf d1 */
        cpu_time(20,16,16,16,16,16,16,24,12,8,d1!=0xffffu?10:14);                   /* TONGARA-EXTRAS: 68000 time: move.l, three move.w, two move.b, move.b, move.l, move.w, lea, dbf */
        if (d1==0xffffu) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
        if (d1==0xffffu) return S3K_OK;
    }
}

/* ---- sub_2EC80 / sub_2ECA8 / sub_2ECBC ------------------------------------------ */
S3kResult s3k_ss_sub_2ec80(S3kMemory *m,S3kSsRegs *r) {
    if (!m || !r) return S3K_BAD_ARGUMENT;
    r->d[0]=0;r->d[1]=0;
    uint16_t mode=ram16(m,S3K_SSE_RAM_PLAYER_MODE);
    cpu_time(4,4,16,mode<=1u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, moveq, cmpi.w, bls.s */
    if (mode>1u) cpu_time(4,4,16,mode==3u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: moveq, moveq, cmpi.w, beq.s */
    if (mode>1u && mode!=3u) cpu_time(4,4,12,*RAM(m,S3K_SSE_RAM_GRAPHICS_FLAGS)&0x80u?8:10);/* TONGARA-EXTRAS: 68000 time: moveq, moveq, tst.b, bpl.s */
    if (mode>1u && mode!=3u && (*RAM(m,S3K_SSE_RAM_GRAPHICS_FLAGS)&0x80u)) cpu_time(4,4);/* TONGARA-EXTRAS: 68000 time: moveq, moveq */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (mode<=1u) return S3K_OK;
    r->d[0]=(uint32_t)-0x18;r->d[1]=3;
    if (mode==3u) return S3K_OK;
    r->d[0]=0;r->d[1]=1;
    if (!(*RAM(m,S3K_SSE_RAM_GRAPHICS_FLAGS)&0x80u)) return S3K_OK;              /* bpl.s */
    r->d[0]=4;r->d[1]=2;return S3K_OK;
}
S3kResult s3k_ss_sub_2eca8(S3kMemory *m,S3kSsRegs *r) {
    if (!m || !r) return S3K_BAD_ARGUMENT;
    r->a[1]=S3K_SSE_RAM_CHAOS_EMERALD_COUNT;
    cpu_time(8,12,ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)?10:8);                         /* TONGARA-EXTRAS: 68000 time: lea, tst.w, bne.s */
    if (!ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)) cpu_time(12,*RAM(m,S3K_SSE_RAM_SK_SPECIAL_STAGE_FLAG)?8:10);/* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!sk_flags_clear(m)) cpu_time(8);                                            /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)) return S3K_OK;
    if (!*RAM(m,S3K_SSE_RAM_SK_SPECIAL_STAGE_FLAG)) return S3K_OK;
    r->a[1]+=1u;return S3K_OK;                                                      /* Super_emerald_count */
}
S3kResult s3k_ss_sub_2ecbc(S3kMemory *m,S3kSsRegs *r) {
    if (!m || !r) return S3K_BAD_ARGUMENT;
    cpu_time(12,ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)?10:8);                           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)) cpu_time(12,*RAM(m,S3K_SSE_RAM_SK_SPECIAL_STAGE_FLAG)?10:8);/* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (sk_flags_clear(m)) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG) && *RAM(m,S3K_SSE_RAM_SK_SPECIAL_STAGE_FLAG)) return S3K_OK;
    p16(obj(m,r->a[0]),ART,0x6000);return S3K_OK;                                   /* make_art_tile($000,3,0) */
}

/* ---- LevelResults_MoveElement / LevResults_DisplayScore (copies of the endsign versions) ------- */
static S3kResult move_element(S3kMemory *m,uint32_t a0,int *deleted) {
    uint8_t *o=obj(m,a0),*p=obj(m,sext16(w16(o,PARENT2)));uint16_t d0=w16(p,T32);*deleted=0;
    cpu_time(12,12,d0?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, beq.s */
    if (d0) {
        cpu_time(12,o[RENDER]&0x80u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
        if (!(o[RENDER]&0x80u)) {                                                   /* off screen: leave the queue */
            cpu_time(16,8,12);                                                      /* TONGARA-EXTRAS: 68000 time: subq.w, addq.w, jmp Delete_Current_Sprite */
            p16(p,T30,(uint16_t)(w16(p,T30)-1u));*deleted=1;return s3k_delete_sprite(m,a0);
        }
        cpu_time(12,(uint8_t)d0<o[COLL]?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmp.b, blo.s */
        if ((uint8_t)d0<o[COLL]) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if ((uint8_t)d0<o[COLL]) return S3K_OK;                                     /* loc_2DE20 */
        cpu_time(8,12,o[ROUTINE]?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, beq.s */
        if (o[ROUTINE]) cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,10,12,16);                                                      /* TONGARA-EXTRAS: 68000 time: add.w, bra.s, move.w, rts */
        uint16_t dx=o[ROUTINE]?0x20:(uint16_t)-0x20;
        p16(o,X,(uint16_t)(dx+w16(o,X)));return S3K_OK;                             /* loc_2DE32 */
    }
    d0=w16(o,X);                                                                    /* loc_2DE38: moving in */
    cpu_time(4,12,12,d0==w16(o,DEST_X)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.w, cmp.w, beq.s */
    if (d0!=w16(o,DEST_X)) cpu_time((int16_t)d0<(int16_t)w16(o,DEST_X)?10:8);       /* TONGARA-EXTRAS: 68000 time: blt.s */
    if (d0!=w16(o,DEST_X) && (int16_t)d0>=(int16_t)w16(o,DEST_X)) cpu_time(4);      /* TONGARA-EXTRAS: 68000 time: neg.w */
    if (d0!=w16(o,DEST_X)) cpu_time(4);                                             /* TONGARA-EXTRAS: 68000 time: add.w */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    if (d0!=w16(o,DEST_X)) d0=(uint16_t)(d0+((int16_t)d0<(int16_t)w16(o,DEST_X)?0x10u:(uint16_t)-0x10));
    p16(o,X,d0);return S3K_OK;
}
static S3kResult decimal_score(S3kMemory *m,uint16_t d0,uint32_t *d1) {            /* LevResults_GetDecimalScore */
    cpu_time(24,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: clr.l, lea, moveq */
    s3k_put32(RAM(m,S3K_SSE_RAM_UNKEF40_1),0);uint32_t a1=S3K_SSE_ROM_TIMEBONUS;
    for (unsigned d2=0;d2<16u;d2++) {
        unsigned carry=d0&1u;d0=(uint16_t)(d0>>1|d0<<15);
        cpu_time(8,carry?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: ror.w, bcs.s */
        if (!carry) cpu_time(8,10);                                                 /* TONGARA-EXTRAS: 68000 time: subq.w, bra.s */
        else cpu_time(8,8,18,18,18);                                                /* TONGARA-EXTRAS: 68000 time: lea, addi.w, three abcd */
        cpu_time(d2<15u?10:14);                                                     /* TONGARA-EXTRAS: 68000 time: dbf */
        if (!carry) {a1-=3u;continue;}
        unsigned x=0;uint32_t a2=S3K_SSE_RAM_UNKEF40_1+4u;
        for (unsigned k=0;k<3u;k++) {
            a1--;a2--;uint8_t s;TRY(rd8(m,a1,&s));uint8_t dst=*RAM(m,a2);
            unsigned lo=(s&15u)+(dst&15u)+x,hi=(unsigned)(s>>4)+(dst>>4);
            if (lo>9u) {lo-=10u;hi++;}
            x=hi>9u;if (x) hi-=10u;
            *RAM(m,a2)=(uint8_t)((hi<<4)|(lo&15u));
        }
    }
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, rts */
    *d1=s3k_be32(RAM(m,S3K_SSE_RAM_UNKEF40_1));return S3K_OK;
}
static S3kResult display_score(S3kMemory *m,uint32_t a0,uint16_t value) {
    uint8_t *o=obj(m,a0);p16(o,CHILDREN,7);
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr LevResults_GetDecimalScore */
    uint32_t d1;TRY(decimal_score(m,value,&d1));
    cpu_time(16,8,12,8,12,4,4);                                                     /* TONGARA-EXTRAS: 68000 time: rol.l, lea, move.w, subi.w, move.w, moveq, moveq */
    d1=d1<<4|d1>>28;
    uint16_t d2=(uint16_t)(w16(o,X)-0x38u),d3=w16(o,Y);unsigned d4=0;uint8_t *c=o+SUB2_X;
    for (unsigned i=0;i<7u;i++) {
        p16(c,0,d2);p16(c,2,d3);
        d1=d1<<4|d1>>28;unsigned digit=d1&15u;
        cpu_time(8,8,8,16,4,8,digit?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, rol.l, move.w, andi.w, beq.s */
        if (digit) cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(4,8,4,i<6u?10:14);                                                 /* TONGARA-EXTRAS: 68000 time: add.w, move.b, addq.w, dbf */
        if (digit) d4=1;
        c[5]=(uint8_t)(digit+d4);c+=6;d2=(uint16_t)(d2+8u);
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

/* ---- Obj_SpecialStage_Results: routine bodies --------------------------------------- */
static S3kResult sub2e802(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t table,uint16_t d1) {
    S3kSsRegs r;memset(&r,0,sizeof r);r.a[0]=a0;r.a[1]=a1;r.a[2]=table;r.d[1]=d1;return s3k_ss_sub_2e802(m,&r);
}
static S3kResult make_children(S3kMemory *m,uint32_t first,unsigned count,uint32_t code) {    /* move.l #code,(a1) / lea next_object(a1),a1 / dbf */
    for (unsigned i=0;i<count;i++) s3k_put32(obj(m,first+OBJECT_SIZE*i),code);
    return S3K_OK;
}
/* AllocateObject + 8 x (init, CreateNewSprite4, dbne) of loc_2ECD0 shields (loc_2E70C / loc_2E7A0). */
static S3kResult make_shields(S3kMemory *m,uint32_t a0,int flag36) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    uint32_t a1;uint16_t d0;int found;TRY(s3k_allocate_object(m,&a1,&d0,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (!found) return S3K_OK;                                                      /* bne.s */
    cpu_time(4,4,4);                                                                /* TONGARA-EXTRAS: 68000 time: moveq, moveq, moveq */
    uint16_t d1=0,d2=0,d3=7;
    for (;;) {
        cpu_time(20,12,12,12);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w */
        if (flag36) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: st */
        cpu_time(8,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: addi.w, addq.w, jsr CreateNewSprite4 */
        uint8_t *o=obj(m,a1);s3k_put32(o,S3K_SSE_ROM_LOC_2ECD0);
        p16(o,T2E,d1);p16(o,T30,d2);p16(o,T34,(uint16_t)a0);
        if (flag36) o[T36]=0xff;                                                    /* st $36(a1) */
        d1=(uint16_t)(d1+0x10u);d2=(uint16_t)(d2+1u);
        TRY(s3k_create_new_sprite4(m,&a1,&d0,&found));
        cpu_time(!found?12:d3?10:14);                                               /* TONGARA-EXTRAS: 68000 time: dbne */
        if (!found) break;                                                          /* dbne: Z clear terminates */
        d3=(uint16_t)(d3-1u);if (d3==0xffffu) break;
    }
    return S3K_OK;
}
static S3kResult results_object(S3kMemory *m,uint32_t a0,SsHost *h) {
    uint8_t *o=obj(m,a0);uint8_t rt=o[ROUTINE];
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jmp */
    switch (rt) {
    case 0x00:goto loc_2E3DA;case 0x02:goto loc_2E410;case 0x04:goto loc_2E4D6;case 0x06:goto loc_2E512;
    case 0x08:goto loc_2E5C0;case 0x0a:goto loc_2E5E0;case 0x0c:goto loc_2E5F4;case 0x0e:goto loc_2E616;
    case 0x10:goto loc_2E746;case 0x12:goto loc_2E7DA;default:return S3K_UNMAPPED;
    }
loc_2E3DA:
    cpu_time(8,8,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, jsr sub_2E802 */
    TRY(sub2e802(m,a0,a0+OBJECT_SIZE,S3K_SSE_ROM_OBJDAT2_2E834,0x13-1));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_mulu(10,4);                                                                 /* TONGARA-EXTRAS: 68000 time: mulu.w */
    cpu_time(12,16,12,ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_RINGS_LEFT)?10:8);          /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, tst.w, bne.s */
    if (!ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_RINGS_LEFT)) cpu_time(16);               /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, addq.b, rts */
    put_ram16(m,S3K_SSE_RAM_RING_BONUS_COUNTDOWN,(uint16_t)(ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_RING_COUNT)*10u));   /* mulu.w #10 */
    put_ram16(m,S3K_SSE_RAM_TIME_BONUS_COUNTDOWN,0);
    if (!ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_RINGS_LEFT)) put_ram16(m,S3K_SSE_RAM_TIME_BONUS_COUNTDOWN,5000);
    p16(o,T2E,6*60);o[ROUTINE]=(uint8_t)(o[ROUTINE]+2u);return S3K_OK;
loc_2E410:
    cpu_time(12,w16(o,T2E)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (!w16(o,T2E)) goto loc_2E484;
    p16(o,T2E,(uint16_t)(w16(o,T2E)-1u));
    cpu_time(16,w16(o,T2E)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
    if (!w16(o,T2E)) {                                                              /* bne.s loc_2E474 */
        cpu_time(12,ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)?10:8);                       /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)) cpu_time(12,*RAM(m,S3K_SSE_RAM_SK_SPECIAL_STAGE_FLAG)?8:10);/* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (!sk_flags_clear(m)) cpu_time(12,ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_SPHERES_LEFT)?10:8);/* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!sk_flags_clear(m) && !ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_SPHERES_LEFT)) cpu_time(16,16,8,16,16,16,16,16,16,16,16,16);/* TONGARA-EXTRAS: 68000 time: move.w, move.w, lea, nine move.w */
        if (!sk_flags_clear(m) && !ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_SPHERES_LEFT)) {
            put_ram16(m,S3K_SSE_RAM_PALETTE_FADE_INFO,0x40-1);put_ram16(m,S3K_SSE_RAM_PALETTE_FADE_TIMER,0x16);
            static const uint8_t white[9]={0x42,0x44,0x4c,0x62,0x66,0x6e,0x70,0x7c,0x7e};
            for (unsigned i=0;i<9u;i++) put_ram16(m,S3K_SSE_RAM_NORMAL_PALETTE+white[i],0x0eee);
        }
    }
    cpu_time(16,w16(o,T2E)==289u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (w16(o,T2E)!=289u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(4,12);                                                            /* TONGARA-EXTRAS: 68000 time: moveq, jmp Play_Music */
    if (w16(o,T2E)!=289u) return S3K_OK;                                            /* loc_2E474 */
    return music(m,h,MUS_GOT_THROUGH_ACT);
loc_2E484: {
    uint16_t d0=0;
    cpu_time(4,12,ram16(m,S3K_SSE_RAM_TIME_BONUS_COUNTDOWN)?8:10);                  /* TONGARA-EXTRAS: 68000 time: moveq, tst.w, beq.s */
    if (ram16(m,S3K_SSE_RAM_TIME_BONUS_COUNTDOWN)) cpu_time(8,20);                  /* TONGARA-EXTRAS: 68000 time: addi.w, subi.w */
    if (ram16(m,S3K_SSE_RAM_TIME_BONUS_COUNTDOWN)) {d0=(uint16_t)(d0+10u);put_ram16(m,S3K_SSE_RAM_TIME_BONUS_COUNTDOWN,(uint16_t)(ram16(m,S3K_SSE_RAM_TIME_BONUS_COUNTDOWN)-10u));}
    cpu_time(12,ram16(m,S3K_SSE_RAM_RING_BONUS_COUNTDOWN)?8:10);                    /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (ram16(m,S3K_SSE_RAM_RING_BONUS_COUNTDOWN)) cpu_time(8,20);                  /* TONGARA-EXTRAS: 68000 time: addi.w, subi.w */
    if (ram16(m,S3K_SSE_RAM_RING_BONUS_COUNTDOWN)) {d0=(uint16_t)(d0+10u);put_ram16(m,S3K_SSE_RAM_RING_BONUS_COUNTDOWN,(uint16_t)(ram16(m,S3K_SSE_RAM_RING_BONUS_COUNTDOWN)-10u));}
    cpu_time(4,d0?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (!d0) goto loc_2E4C4;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr HUD_AddToScore */
    TRY(s3k_hud_add_to_score(m,d0,h->bus,h->user));
    cpu_time(12,8,ram16(m,S3K_SSE_RAM_LEVEL_FRAME_COUNTER)&3u?10:8);                /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, bne.s */
    if (ram16(m,S3K_SSE_RAM_LEVEL_FRAME_COUNTER)&3u) cpu_time(16);                  /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(4,12);                                                            /* TONGARA-EXTRAS: 68000 time: moveq, jmp Play_SFX */
    if (ram16(m,S3K_SSE_RAM_LEVEL_FRAME_COUNTER)&3u) return S3K_OK;
    return sfx(m,h,SFX_SWITCH);
}
loc_2E4C4:
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    TRY(sfx(m,h,SFX_REGISTER));
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, addq.b */
    p16(o,T2E,2*60);o[ROUTINE]=(uint8_t)(o[ROUTINE]+2u);
loc_2E4D6:
    cpu_time(16,ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_RING_COUNT)<50u?10:8);            /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_RING_COUNT)<50u) goto loc_2E50E;
    cpu_time(12,w16(o,T2E)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (w16(o,T2E)) cpu_time(16,16);                                                /* TONGARA-EXTRAS: 68000 time: subq.w, rts */
    if (w16(o,T2E)) {p16(o,T2E,(uint16_t)(w16(o,T2E)-1u));return S3K_OK;}
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: clr.w, jsr AllocateObjectAfterCurrent */
    put_ram16(m,S3K_SSE_RAM_SSTAGE_RESULTS_OBJECT_ADDR,0);                          /* loc_2E4EA */
    {
        uint32_t a1;uint16_t d0;int found;TRY(s3k_allocate_object_after(m,a0,&a1,&d0,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (found) cpu_time(12,20,16,4,20);                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.w, moveq, jsr Play_SFX */
        if (found) {
            put_ram16(m,S3K_SSE_RAM_SSTAGE_RESULTS_OBJECT_ADDR,(uint16_t)a1);
            s3k_put32(obj(m,a1),S3K_SSE_ROM_LOC_2EBE8);p16(o,T2E,270);
            TRY(sfx(m,h,SFX_CONTINUE));
        }
    }
loc_2E50E:
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: addq.b */
    o=obj(m,a0);o[ROUTINE]=(uint8_t)(o[ROUTINE]+2u);
loc_2E512:
    cpu_time(12,ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)?10:8);                           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)) cpu_time(12,*RAM(m,S3K_SSE_RAM_SK_SPECIAL_STAGE_FLAG)?8:10);/* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!sk_flags_clear(m)) cpu_time(12,ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_SPHERES_LEFT)?10:8);/* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!sk_flags_clear(m) && !ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_SPHERES_LEFT)) {
        cpu_time(16,16,10);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.b, bra.w */
        p16(o,T2E,60);o[ROUTINE]=0x0e;goto loc_2E616;
    }
    cpu_time(12,w16(o,T2E)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (w16(o,T2E)) cpu_time(16,16);                                                /* TONGARA-EXTRAS: 68000 time: subq.w, rts */
    if (w16(o,T2E)) {p16(o,T2E,(uint16_t)(w16(o,T2E)-1u));return S3K_OK;}           /* loc_2E534 */
    cpu_time(12,ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_SPHERES_LEFT)?10:8);              /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_SPHERES_LEFT)) goto loc_2E5B8;            /* loc_2E540 */
    cpu_time(16,*RAM(m,S3K_SSE_RAM_CHAOS_EMERALD_COUNT)<7u?10:8);                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    if (*RAM(m,S3K_SSE_RAM_CHAOS_EMERALD_COUNT)<7u) goto loc_2E5B8;
    {
        uint16_t mode=ram16(m,S3K_SSE_RAM_PLAYER_MODE);uint8_t zone=*RAM(m,S3K_SSE_RAM_SPECIAL_STAGE_ZONE_AND_ACT);
        cpu_time(16,mode==3u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (mode!=3u) cpu_time(16,mode<=1u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bls.s */
#if S3K_TONGARA_EXTRAS                                                                  /* TONGARA-EXTRAS: SUPER TAILS */
        if (mode==3u || mode<=1u || dcrsdk_super_hyper_tails(m)) {                  /* loc_2E570 */   /* TONGARA-EXTRAS: SUPER TAILS */
#else                                                                                   /* TONGARA-EXTRAS */
        if (mode==3u || mode<=1u) {                                                 /* loc_2E570 */
#endif                                                                                  /* TONGARA-EXTRAS */
            cpu_time(12,ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)?10:8);                   /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
            if (!ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)) cpu_time(16,zone==4u?10:8);    /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
            if (!ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG) && zone!=4u) cpu_time(16,zone<7u?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
            if (ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)) goto loc_2E58C;
            if (zone!=4u && zone<7u) goto loc_2E58C;
        } else {
            cpu_time(16,zone==4u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
            if (zone!=4u) cpu_time(16,zone<7u?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
            if (zone!=4u && zone>=7u) cpu_time(10);                                 /* TONGARA-EXTRAS: 68000 time: bra.s */
            if (zone!=4u && zone<7u) goto loc_2E5B8;
        }
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
    o[ROUTINE]=0x0a;                                                                /* loc_2E586 */
loc_2E58C:
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    for (unsigned n=0;n<5u;n++) cpu_time(20,8,n<4u?10:14);                          /* TONGARA-EXTRAS: 68000 time: move.l, lea, dbf */
    cpu_time(16,16,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, addq.b, rts */
    TRY(make_children(m,DYN(44),5,S3K_SSE_ROM_LOC_2EC1E));
    p16(obj(m,DYN(46)),T2E,4);p16(obj(m,DYN(48)),T2E,4);
    p16(o,T30,5);o[ROUTINE]=(uint8_t)(o[ROUTINE]+2u);return S3K_OK;
loc_2E5B8:
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    *RAM(m,S3K_SSE_RAM_GAME_MODE)=GAME_MODE_LEVEL;return S3K_OK;
loc_2E5C0:
    cpu_time(12,w16(o,T30)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (w16(o,T30)) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (w16(o,T30)) return S3K_OK;
    cpu_time(8,8,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, jsr sub_2E802 */
    TRY(sub2e802(m,a0,DYN(44),S3K_SSE_ROM_OBJDAT2_2E918,6-1));
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, addq.b, rts */
    p16(o,T2E,4*60);o[ROUTINE]=(uint8_t)(o[ROUTINE]+2u);return S3K_OK;
loc_2E5E0:
    cpu_time(12,w16(o,T2E)?8:10,16,16);                                             /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s, subq.w or move.b, rts */
    if (w16(o,T2E)) {p16(o,T2E,(uint16_t)(w16(o,T2E)-1u));return S3K_OK;}
    *RAM(m,S3K_SSE_RAM_GAME_MODE)=GAME_MODE_LEVEL;return S3K_OK;                    /* loc_2E5EC */
loc_2E5F4:
    cpu_time(12,w16(o,T30)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (w16(o,T30)) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (w16(o,T30)) return S3K_OK;
    cpu_time(8,8,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, jsr sub_2E802 */
    TRY(sub2e802(m,a0,DYN(44),S3K_SSE_ROM_OBJDAT2_2E960,3-1));
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.b, rts */
    p16(o,T2E,4*60);o[ROUTINE]=0x0a;return S3K_OK;
loc_2E616:
    cpu_time(12,w16(o,T2E)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (w16(o,T2E)) cpu_time(16,16);                                                /* TONGARA-EXTRAS: 68000 time: subq.w, rts */
    if (w16(o,T2E)) {p16(o,T2E,(uint16_t)(w16(o,T2E)-1u));return S3K_OK;}
    {                                                                               /* loc_2E622 */
        uint16_t d0=ram16(m,S3K_SSE_RAM_CAMERA_Y_POS);
        cpu_time(12,8,d0>=0x320u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, bhs.w */
        if (d0>=0x320u) goto loc_2E6EA;
        d0=(uint16_t)(d0+1u);put_ram16(m,S3K_SSE_RAM_CAMERA_Y_POS,d0);
        cpu_time(4,12,8,d0!=0x2a0u?10:12);                                          /* TONGARA-EXTRAS: 68000 time: addq.w, move.w, cmpi.w, bne.w */
        if (d0!=0x2a0u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (d0!=0x2a0u) return S3K_OK;
        d0=4;
        cpu_time(4,16,ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_RING_COUNT)<50u?10:8);      /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, blo.s */
        if (ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_RING_COUNT)>=50u) {
            uint16_t d1=ram16(m,S3K_SSE_RAM_SSTAGE_RESULTS_OBJECT_ADDR);
            cpu_time(12,d1?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
            if (d1) cpu_time(4,20,16);                                              /* TONGARA-EXTRAS: 68000 time: movea.w, move.l, move.w */
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: addq.w */
            if (d1) {
                uint8_t *r=obj(m,sext16(d1));s3k_put32(r,S3K_SSE_ROM_LOC_2EC4A);p16(r,T2E,20);
            }
            d0=(uint16_t)(d0+1u);                                                   /* loc_2E65A */
        }
        cpu_time(12,8);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, lea */
        for (unsigned n=0;n<=d0;n++) cpu_time(20,8,n<d0?10:14);                     /* TONGARA-EXTRAS: 68000 time: move.l, lea, dbf */
        cpu_time(4,16,*RAM(m,S3K_SSE_RAM_SUPER_EMERALD_COUNT)<7u?10:8);             /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.b, blo.s */
        if (*RAM(m,S3K_SSE_RAM_SUPER_EMERALD_COUNT)>=7u) cpu_time(4);               /* TONGARA-EXTRAS: 68000 time: addq.w */
        p16(o,T30,d0);                                                              /* loc_2E65C */
        TRY(make_children(m,DYN(30),(unsigned)d0+1u,S3K_SSE_ROM_LOC_2EC1E));
        d0=2;
        if (*RAM(m,S3K_SSE_RAM_SUPER_EMERALD_COUNT)>=7u) d0=(uint16_t)(d0+2u);
        cpu_time(16,8);                                                             /* TONGARA-EXTRAS: 68000 time: add.w, lea */
        for (unsigned n=0;n<=d0;n++) cpu_time(20,8,n<d0?10:14);                     /* TONGARA-EXTRAS: 68000 time: move.l, lea, dbf */
        cpu_time(16,8,16,16,16,16,16,16,ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_RING_COUNT)<50u?10:8);/* TONGARA-EXTRAS: 68000 time: addq.w, lea, five move.w, cmpi.w, blo.s */
        if (ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_RING_COUNT)>=50u) cpu_time(16);       /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16,16,8,16,16,*RAM(m,S3K_SSE_RAM_SUPER_EMERALD_COUNT)<7u?10:8);    /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, lea, move.w, cmpi.b, blo.s */
        if (*RAM(m,S3K_SSE_RAM_SUPER_EMERALD_COUNT)>=7u) cpu_time(16);              /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(10,16);                                                            /* TONGARA-EXTRAS: 68000 time: bra.s, rts */
        p16(o,T30,(uint16_t)(w16(o,T30)+d0));                                       /* loc_2E67E */
        TRY(make_children(m,DYN(44),(unsigned)d0+1u,S3K_SSE_ROM_LOC_2EC1E));
        p16(o,T30,(uint16_t)(w16(o,T30)+2u));
        uint32_t a1=DYN(30);
        p16(obj(m,a1),T2E,8);p16(obj(m,a1+OBJECT_SIZE),T2E,12);p16(obj(m,a1+OBJECT_SIZE*2),T2E,12);
        p16(obj(m,a1+OBJECT_SIZE*3),T2E,16);p16(obj(m,a1+OBJECT_SIZE*4),T2E,16);
        if (ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_RING_COUNT)>=50u) p16(obj(m,a1+OBJECT_SIZE*5),T2E,20);
        p16(obj(m,a1+OBJECT_SIZE*2),CHILDREN,0);p16(obj(m,a1+OBJECT_SIZE*4),CHILDREN,0);   /* loc_2E6C8 */
        a1=DYN(44);
        p16(obj(m,a1+OBJECT_SIZE*2),T2E,4);
        if (*RAM(m,S3K_SSE_RAM_SUPER_EMERALD_COUNT)>=7u) p16(obj(m,a1+OBJECT_SIZE*4),T2E,4);
        return S3K_OK;
    }
loc_2E6EA: {
    int queued;
    cpu_time(12,8,8,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, jsr Add_To_DMA_Queue */
    TRY(s3k_dma_queue_add(m,S3K_SSE_ROM_ARTUNC_INVINCIBILITY,ART_SHIELD_DEST,0x200,&queued));
    TRY(make_shields(m,a0,0));
    cpu_time(16,16,16,4,12);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, addq.b, moveq, jmp Play_SFX */
    o=obj(m,a0);p16(o,T2E,30);p16(o,T30,0);o[ROUTINE]=(uint8_t)(o[ROUTINE]+2u);      /* loc_2E72E */
    return sfx(m,h,SFX_SIGNPOST);
}
loc_2E746:
    cpu_time(12,w16(o,T30)?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
    if (!w16(o,T30)) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if (!w16(o,T30)) return S3K_OK;                                                 /* locret_2E7D8 */
    cpu_time(w16(o,T30)&0x8000u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: bmi.s */
    if (!(w16(o,T30)&0x8000u)) cpu_time(16,4,20);                                   /* TONGARA-EXTRAS: 68000 time: st, moveq, jsr Play_SFX */
    if (!(w16(o,T30)&0x8000u)) {                                                    /* bmi.s loc_2E75C */
        o[T30]=0xff;                                                                /* st $30(a0) */
        TRY(sfx(m,h,SFX_SUPER_EMERALD));
    }
    cpu_time(16,*RAM(m,S3K_SSE_RAM_SUPER_EMERALD_COUNT)<7u?8:10);                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (*RAM(m,S3K_SSE_RAM_SUPER_EMERALD_COUNT)<7u) cpu_time(16,16,10,16);          /* TONGARA-EXTRAS: 68000 time: move.w, move.b, bra.s, rts */
    if (*RAM(m,S3K_SSE_RAM_SUPER_EMERALD_COUNT)<7u) {                               /* loc_2E75C */
        p16(o,T2E,60);o[ROUTINE]=0x0a;return S3K_OK;
    }
    cpu_time(12,w16(o,T2E)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (w16(o,T2E)) cpu_time(16,10,16);                                             /* TONGARA-EXTRAS: 68000 time: subq.w, bra.s, rts */
    if (w16(o,T2E)) {p16(o,T2E,(uint16_t)(w16(o,T2E)-1u));return S3K_OK;}           /* loc_2E772 */
    {                                                                               /* loc_2E77E */
        uint16_t cam=ram16(m,S3K_SSE_RAM_CAMERA_X_POS);
        cpu_time(4,16,cam==0x15a0u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, beq.s */
        if (cam!=0x15a0u) cpu_time(cam<0x15a0u?10:8);                               /* TONGARA-EXTRAS: 68000 time: bcs.s */
        if (cam>0x15a0u) cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: neg.w */
        if (cam!=0x15a0u) cpu_time(16,10,16);                                       /* TONGARA-EXTRAS: 68000 time: add.w, bra.s, rts */
        if (cam==0x15a0u) {
            TRY(make_shields(m,a0,1));                                              /* loc_2E792 */
            cpu_time(16,16,4,12);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, addq.b, moveq, jmp Play_SFX */
            o=obj(m,a0);p16(o,T2E,2*60);o[ROUTINE]=(uint8_t)(o[ROUTINE]+2u);
            return sfx(m,h,SFX_SIGNPOST);
        }
        put_ram16(m,S3K_SSE_RAM_CAMERA_X_POS,(uint16_t)(cam+(cam<0x15a0u?1u:(uint16_t)-1)));
        return S3K_OK;
    }
loc_2E7DA:
    cpu_time(12,w16(o,T2E)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (w16(o,T2E)) cpu_time(16,16);                                                /* TONGARA-EXTRAS: 68000 time: subq.w, rts */
    if (w16(o,T2E)) {p16(o,T2E,(uint16_t)(w16(o,T2E)-1u));return S3K_OK;}
    cpu_time(8,8,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, jsr sub_2E802 */
    TRY(sub2e802(m,a0,DYN(61),S3K_SSE_ROM_OBJDAT2_2E984,7-1));                      /* loc_2E7E6 */
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.b, rts */
    p16(o,T2E,6*60);o[ROUTINE]=0x0a;return S3K_OK;
}

/* ---- result elements --------------------------------------------------------------- */
static S3kResult regs_2ec80(S3kMemory *m,uint32_t *d0,uint32_t *d1) {
    S3kSsRegs r;memset(&r,0,sizeof r);TRY(s3k_ss_sub_2ec80(m,&r));*d0=r.d[0];*d1=r.d[1];return S3K_OK;
}
static S3kResult regs_2eca8(S3kMemory *m,uint32_t *a1) {
    S3kSsRegs r;memset(&r,0,sizeof r);TRY(s3k_ss_sub_2eca8(m,&r));*a1=r.a[1];return S3K_OK;
}
static S3kResult regs_2ecbc(S3kMemory *m,uint32_t a0) {
    S3kSsRegs r;memset(&r,0,sizeof r);r.a[0]=a0;return s3k_ss_sub_2ecbc(m,&r);
}
static void shift_x(uint8_t *o,uint16_t d,int add) {                                    /* add.w/sub.w d0,x_pos(a0) / d0,$46(a0) */
    if (add) {p16(o,X,(uint16_t)(w16(o,X)+d));p16(o,DEST_X,(uint16_t)(w16(o,DEST_X)+d));}
    else {p16(o,X,(uint16_t)(w16(o,X)-d));p16(o,DEST_X,(uint16_t)(w16(o,DEST_X)-d));}
}
static S3kResult result_element(S3kMemory *m,uint32_t a0,uint32_t code,SsHost *h) {
    uint8_t *o=obj(m,a0);uint32_t d0,d1,a1;int deleted;
    int clear=sk_flags_clear(m);                                                    /* TONGARA-EXTRAS: 68000 time */
    switch (code) {
    case S3K_SSE_ROM_LOC_2E9D8:goto loc_2E9D8;case S3K_SSE_ROM_LOC_2E9F6:goto loc_2E9F6;
    case S3K_SSE_ROM_LOC_2EA10:goto loc_2EA10;case S3K_SSE_ROM_LOC_2EA1E:goto loc_2EA1E;
    case S3K_SSE_ROM_LOC_2EA3E:goto loc_2EA3E;case S3K_SSE_ROM_LOC_2EA4A:goto loc_2EA4A;
    case S3K_SSE_ROM_LOC_2EA50:goto loc_2EA50;case S3K_SSE_ROM_LOC_2EA5A:goto loc_2EA5A;
    case S3K_SSE_ROM_LOC_2EA64:goto loc_2EA64;case S3K_SSE_ROM_LOC_2EA7C:goto loc_2EA7C;
    case S3K_SSE_ROM_LOC_2EAA6:goto loc_2EAA6;case S3K_SSE_ROM_LOC_2EAC8:goto loc_2EAC8;
    case S3K_SSE_ROM_LOC_2EAD8:goto loc_2EAD8;case S3K_SSE_ROM_LOC_2EAF6:goto loc_2EAF6;
    case S3K_SSE_ROM_LOC_2EB30:goto loc_2EB30;case S3K_SSE_ROM_LOC_2EB64:goto loc_2EB64;
    case S3K_SSE_ROM_LOC_2EBA4:goto loc_2EBA4;case S3K_SSE_ROM_LOC_2EBCC:goto loc_2EBCC;
    case S3K_SSE_ROM_LOC_2EBE8:goto loc_2EBE8;case S3K_SSE_ROM_LOC_2EC1E:goto loc_2EC1E;
    case S3K_SSE_ROM_LOC_2EC4A:goto loc_2EC4A;case S3K_SSE_ROM_LOC_2EC7A:goto loc_2EC7A;
    case S3K_SSE_ROM_LOC_2ECD0:goto loc_2ECD0;case S3K_SSE_ROM_LOC_2ED2A:goto loc_2ED2A;
    default:return S3K_UNMAPPED;
    }
loc_2E9D8: {                                                                        /* the last element: waits for the one before it */
    uint16_t pos=ram16(m,a0-0x3au),dest=ram16(m,a0-4u);
    cpu_time(12,12,pos!=dest?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bne.s */
    if (pos!=dest) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(16,4,20);                                                         /* TONGARA-EXTRAS: 68000 time: clr.b, moveq, jsr Play_SFX */
    if (pos!=dest) return S3K_OK;                                                   /* locret_2E9F4 */
    *RAM(m,S3K_SSE_RAM_UNKFAC1)=0;
    TRY(sfx(m,h,SFX_PERFECT));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    return s3k_delete_sprite(m,a0);
}
loc_2E9F6:
    cpu_time(12,ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)?10:8);                           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)) cpu_time(12,*RAM(m,S3K_SSE_RAM_SK_SPECIAL_STAGE_FLAG)?8:10);/* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!clear) cpu_time(16,ram16(m,S3K_SSE_RAM_PLAYER_MODE)!=3u?10:8);             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (!clear && ram16(m,S3K_SSE_RAM_PLAYER_MODE)==3u) cpu_time(16);               /* TONGARA-EXTRAS: 68000 time: move.w */
    if (!sk_flags_clear(m) && ram16(m,S3K_SSE_RAM_PLAYER_MODE)==3u) p16(o,ART,0x2000);   /* make_art_tile($000,1,0) */
loc_2EA10:
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_2EC80 */
    TRY(regs_2ec80(m,&d0,&d1));
    cpu_time(16,16,10);                                                             /* TONGARA-EXTRAS: 68000 time: add.w, add.w, bra.s */
    shift_x(o,(uint16_t)d0,1);goto loc_2EA4A;
loc_2EA1E:
    cpu_time(12,ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)?10:8);                           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)) cpu_time(12,*RAM(m,S3K_SSE_RAM_SK_SPECIAL_STAGE_FLAG)?8:10);/* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!clear) cpu_time(20,16,ram16(m,S3K_SSE_RAM_PLAYER_MODE)!=3u?10:8);          /* TONGARA-EXTRAS: 68000 time: addi.b, cmpi.w, bne.s */
    if (!clear && ram16(m,S3K_SSE_RAM_PLAYER_MODE)==3u) cpu_time(16,10);            /* TONGARA-EXTRAS: 68000 time: addq.b, bra.s */
    if (sk_flags_clear(m)) goto loc_2EA4A;
    o[FRAME]=(uint8_t)(o[FRAME]+0x1au);
    if (ram16(m,S3K_SSE_RAM_PLAYER_MODE)!=3u) goto loc_2EA4A;
    o[FRAME]=(uint8_t)(o[FRAME]+5u);goto loc_2EA4A;
loc_2EA3E:
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_2EC80 */
    TRY(regs_2ec80(m,&d0,&d1));
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: sub.w, sub.w */
    shift_x(o,(uint16_t)d0,0);
loc_2EA4A:
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    s3k_put32(o,S3K_SSE_ROM_LOC_2EA50);
loc_2EA50:
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr LevelResults_MoveElement */
    TRY(move_element(m,a0,&deleted));if (deleted) return S3K_OK;
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
loc_2EA5A:
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr LevelResults_MoveElement */
    TRY(move_element(m,a0,&deleted));if (deleted) return S3K_OK;
    cpu_time(12,10);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
    d0=ram16(m,S3K_SSE_RAM_RING_BONUS_COUNTDOWN);goto loc_2EA6C;
loc_2EA64:
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr LevelResults_MoveElement */
    TRY(move_element(m,a0,&deleted));if (deleted) return S3K_OK;
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    d0=ram16(m,S3K_SSE_RAM_TIME_BONUS_COUNTDOWN);
loc_2EA6C:
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr LevResults_DisplayScore */
    TRY(display_score(m,a0,(uint16_t)d0));
    cpu_time(20,12);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jmp Draw_Sprite */
    p16(obj(m,a0),ART,ram16(m,S3K_SSE_RAM_UNKEF68));
    return s3k_draw_sprite(m,a0);
loc_2EA7C:
    cpu_time(16,ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_RING_COUNT)<50u?10:12);           /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
    if (ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_RING_COUNT)<50u) goto loc_2EC7A;
    cpu_time(12,ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)?10:8);                           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)) cpu_time(12,*RAM(m,S3K_SSE_RAM_SK_SPECIAL_STAGE_FLAG)?8:10);/* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!clear) cpu_time(20,16,ram16(m,S3K_SSE_RAM_PLAYER_MODE)!=3u?10:8);          /* TONGARA-EXTRAS: 68000 time: addi.b, cmpi.w, bne.s */
    if (!clear && ram16(m,S3K_SSE_RAM_PLAYER_MODE)==3u) cpu_time(16,10);            /* TONGARA-EXTRAS: 68000 time: addq.b, bra.s */
    if (sk_flags_clear(m)) goto loc_2EA4A;
    o[FRAME]=(uint8_t)(o[FRAME]+0x1au);
    if (ram16(m,S3K_SSE_RAM_PLAYER_MODE)!=3u) goto loc_2EA4A;
    o[FRAME]=(uint8_t)(o[FRAME]+5u);goto loc_2EA4A;
loc_2EAA6:
    cpu_time(8,4,12,18,RAM(m,S3K_SSE_RAM_COLLECTED_EMERALDS_ARRAY)[o[WIDTH]]!=1u?10:12);/* TONGARA-EXTRAS: 68000 time: lea, moveq, move.b, cmpi.b, bne.w */
    if (RAM(m,S3K_SSE_RAM_COLLECTED_EMERALDS_ARRAY)[o[WIDTH]]!=1u) goto loc_2EC7A;
    cpu_time(12,ram16(m,S3K_SSE_RAM_EMERALD_FLICKER_FLAG)?8:10,ram16(m,S3K_SSE_RAM_EMERALD_FLICKER_FLAG)?12:16);/* TONGARA-EXTRAS: 68000 time: tst.w, beq.s, jmp Draw_Sprite or rts */
    if (!ram16(m,S3K_SSE_RAM_EMERALD_FLICKER_FLAG)) return S3K_OK;                  /* locret_2EAC6 */
    return s3k_draw_sprite(m,a0);
loc_2EAC8:
    cpu_time(12,ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_SPHERES_LEFT)?12:10);             /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
    if (!ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_SPHERES_LEFT)) goto loc_2EC7A;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_2ECBC */
    TRY(regs_2ecbc(m,a0));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w */
    goto loc_2EA50;
loc_2EAD8:
    cpu_time(12,ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_SPHERES_LEFT)?10:12);             /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_SPHERES_LEFT)) goto loc_2EC7A;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_2ECA8 */
    TRY(regs_2eca8(m,&a1));
    cpu_time(12,*RAM(m,a1)<7u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    if (*RAM(m,a1)>=7u) cpu_time(20,20);                                            /* TONGARA-EXTRAS: 68000 time: subi.w, subi.w */
    if (*RAM(m,a1)>=7u) {p16(o,X,(uint16_t)(w16(o,X)-0x10u));p16(o,DEST_X,(uint16_t)(w16(o,DEST_X)-0x10u));}
loc_2EAF6:
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_2EC80 */
    TRY(regs_2ec80(m,&d0,&d1));
    cpu_time(16,16,16,16,12,ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)?10:12);              /* TONGARA-EXTRAS: 68000 time: add.w, add.w, add.b, move.w, tst.w, bne.w */
    if (!ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)) cpu_time(12,*RAM(m,S3K_SSE_RAM_SK_SPECIAL_STAGE_FLAG)?12:10);/* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
    if (!clear) cpu_time(16,ram16(m,S3K_SSE_RAM_PLAYER_MODE)!=3u?10:12);            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.w */
    if (!clear && ram16(m,S3K_SSE_RAM_PLAYER_MODE)==3u) cpu_time(20,10);            /* TONGARA-EXTRAS: 68000 time: addi.w, bra.w */
    shift_x(o,(uint16_t)d0,1);
    o[FRAME]=(uint8_t)(o[FRAME]+(uint8_t)d1);
    p16(o,ART,(uint16_t)-0x87);
    if (sk_flags_clear(m)) goto loc_2EA4A;
    if (ram16(m,S3K_SSE_RAM_PLAYER_MODE)!=3u) goto loc_2EA4A;
    p16(o,ART,(uint16_t)(w16(o,ART)+0x2000u));goto loc_2EA4A;                        /* addi.w #palette_line_1 */
loc_2EB30:
    cpu_time(12,ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_SPHERES_LEFT)?10:12);             /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_SPHERES_LEFT)) goto loc_2EC7A;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_2ECBC */
    TRY(regs_2ecbc(m,a0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_2EC80 */
    TRY(regs_2ec80(m,&d0,&d1));
    cpu_time(16,16,18);                                                             /* TONGARA-EXTRAS: 68000 time: sub.w, sub.w, jsr sub_2ECA8 */
    shift_x(o,(uint16_t)d0,0);
    TRY(regs_2eca8(m,&a1));
    cpu_time(12,*RAM(m,a1)<7u?10:12);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.w */
    if (*RAM(m,a1)>=7u) cpu_time(20,20,10);                                         /* TONGARA-EXTRAS: 68000 time: subi.w, subi.w, bra.w */
    if (*RAM(m,a1)<7u) goto loc_2EA4A;
    p16(o,X,(uint16_t)(w16(o,X)-0x10u));p16(o,DEST_X,(uint16_t)(w16(o,DEST_X)-0x10u));goto loc_2EA4A;
loc_2EB64:
    cpu_time(12,ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_SPHERES_LEFT)?10:12);             /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_SPHERES_LEFT)) goto loc_2EC7A;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_2ECBC */
    TRY(regs_2ecbc(m,a0));
    cpu_time(12,ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)?10:8);                           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)) cpu_time(12,*RAM(m,S3K_SSE_RAM_SK_SPECIAL_STAGE_FLAG)?10:8);/* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG) || !*RAM(m,S3K_SSE_RAM_SK_SPECIAL_STAGE_FLAG)) {   /* loc_2EB7C */
        cpu_time(16,*RAM(m,S3K_SSE_RAM_CHAOS_EMERALD_COUNT)<7u?10:12);              /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.w */
        if (*RAM(m,S3K_SSE_RAM_CHAOS_EMERALD_COUNT)>=7u) cpu_time(10);              /* TONGARA-EXTRAS: 68000 time: bra.s */
        if (*RAM(m,S3K_SSE_RAM_CHAOS_EMERALD_COUNT)<7u) goto loc_2EA4A;
    } else {
        cpu_time(16,16,*RAM(m,S3K_SSE_RAM_SUPER_EMERALD_COUNT)<7u?10:12);           /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.b, blo.w */
        o[FRAME]=0x30;                                                              /* loc_2EB88 */
        if (*RAM(m,S3K_SSE_RAM_SUPER_EMERALD_COUNT)<7u) goto loc_2EA4A;
    }
    cpu_time(16,16,10);                                                             /* TONGARA-EXTRAS: 68000 time: subq.w, subq.w, bra.w */
    p16(o,X,(uint16_t)(w16(o,X)-8u));p16(o,DEST_X,(uint16_t)(w16(o,DEST_X)-8u));goto loc_2EA4A;   /* loc_2EB98 */
loc_2EBA4:
    cpu_time(12,ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_SPHERES_LEFT)?10:12);             /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_SPHERES_LEFT)) goto loc_2EC7A;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_2ECBC */
    TRY(regs_2ecbc(m,a0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_2ECA8 */
    TRY(regs_2eca8(m,&a1));
    cpu_time(12,*RAM(m,a1)<7u?10:12);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.w */
    if (*RAM(m,a1)<7u) goto loc_2EC7A;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_2EC80 */
    TRY(regs_2ec80(m,&d0,&d1));
    cpu_time(16,16,10);                                                             /* TONGARA-EXTRAS: 68000 time: sub.w, sub.w, bra.w */
    shift_x(o,(uint16_t)d0,0);goto loc_2EA4A;
loc_2EBCC:
    cpu_time(12,ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_SPHERES_LEFT)?10:12);             /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_SPHERES_LEFT)) goto loc_2EC7A;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_2ECBC */
    TRY(regs_2ecbc(m,a0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_2ECA8 */
    TRY(regs_2eca8(m,&a1));
    cpu_time(12,*RAM(m,a1)<7u?10:12);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.w */
    if (*RAM(m,a1)>=7u) cpu_time(10);                                               /* TONGARA-EXTRAS: 68000 time: bra.w */
    if (*RAM(m,a1)<7u) goto loc_2EC7A;
    goto loc_2EA50;
loc_2EBE8: {
    s3k_put32(o+MAP,S3K_SSE_ROM_MAP_RESULTS);p16(o,X,0x17c);p16(o,Y,0x14c);
    uint16_t mode=ram16(m,S3K_SSE_RAM_PLAYER_MODE);
    cpu_time(24,16,16,12,4,mode>=1u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, subq.w, bcc.s */
    if (mode<1u) cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(8,12,16,RAM(m,S3K_SSE_RAM_LEVEL_FRAME_COUNTER)[1]&8u?8:10);            /* TONGARA-EXTRAS: 68000 time: addi.w, move.b, btst, beq.s */
    cpu_time(RAM(m,S3K_SSE_RAM_LEVEL_FRAME_COUNTER)[1]&8u?12:16);                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite or rts */
    uint16_t v=mode>=1u?(uint16_t)(mode-1u):0u;                                      /* subq.w #1 / bcc / moveq #0 */
    o[FRAME]=(uint8_t)(v+0x29u);
    if (!(RAM(m,S3K_SSE_RAM_LEVEL_FRAME_COUNTER)[1]&8u)) return S3K_OK;
    return s3k_draw_sprite(m,a0);
}
loc_2EC1E:
    cpu_time(12,w16(o,T2E)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (w16(o,T2E)) cpu_time(16,10,12);                                             /* TONGARA-EXTRAS: 68000 time: subq.w, bra.s, jmp Draw_Sprite */
    if (w16(o,T2E)) {p16(o,T2E,(uint16_t)(w16(o,T2E)-1u));return s3k_draw_sprite(m,a0);}
    cpu_time(12,o[RENDER]&0x80u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if (!(o[RENDER]&0x80u)) cpu_time(12,16,12);                                     /* TONGARA-EXTRAS: 68000 time: movea.w, subq.w, jmp Delete_Current_Sprite */
    else cpu_time(20,12);                                                           /* TONGARA-EXTRAS: 68000 time: addi.w, jmp Draw_Sprite */
    if (!(o[RENDER]&0x80u)) {                                                       /* loc_2EC2A */
        uint8_t *p=obj(m,sext16(w16(o,PARENT2)));p16(p,T30,(uint16_t)(w16(p,T30)-1u));
        return s3k_delete_sprite(m,a0);
    }
    p16(o,X,(uint16_t)(w16(o,X)+0x20u));return s3k_draw_sprite(m,a0);                /* loc_2EC3E */
loc_2EC4A:
    cpu_time(12,w16(o,T2E)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (w16(o,T2E)) cpu_time(16,10);                                                /* TONGARA-EXTRAS: 68000 time: subq.w, bra.s */
    else cpu_time(16,w16(o,X)>=0x1ccu?8:10,w16(o,X)>=0x1ccu?12:20);                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s, jmp Delete_Current_Sprite or addi.w */
    if (w16(o,T2E)) {p16(o,T2E,(uint16_t)(w16(o,T2E)-1u));goto loc_2EC6A;}
    if (w16(o,X)>=0x1ccu) return s3k_delete_sprite(m,a0);                           /* loc_2EC56 */
    p16(o,X,(uint16_t)(w16(o,X)+0x20u));
loc_2EC6A:
    cpu_time(16,RAM(m,S3K_SSE_RAM_LEVEL_FRAME_COUNTER)[1]&8u?8:10,RAM(m,S3K_SSE_RAM_LEVEL_FRAME_COUNTER)[1]&8u?12:16);/* TONGARA-EXTRAS: 68000 time: btst, beq.s, jmp Draw_Sprite or rts */
    if (!(RAM(m,S3K_SSE_RAM_LEVEL_FRAME_COUNTER)[1]&8u)) return S3K_OK;
    return s3k_draw_sprite(m,a0);
loc_2EC7A:
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    return s3k_delete_sprite(m,a0);
loc_2ECD0: {
    cpu_time(20,16,16,24,4,12,4,8,14,8,12,22,16,16,12,w16(o,T36)?8:10);             /* TONGARA-EXTRAS: 68000 time: move.l to tst.w, beq.s */
    if (w16(o,T36)) cpu_time(16,16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, clr.w */
    s3k_put32(o,S3K_SSE_ROM_LOC_2ED2A);o[RENDER]=0x44;
    p16(o,ART,0x8000u|0x79cu);s3k_put32(o+MAP,S3K_SSE_ROM_MAP_INVINCIBILITY);        /* make_art_tile(ArtTile_Shield,0,1) */
    uint32_t idx=(uint32_t)(*RAM(m,S3K_SSE_RAM_CURRENT_SPECIAL_STAGE_2))*2u;
    uint16_t px,py;TRY(rd16(m,S3K_SSE_ROM_WORD_2E398+idx,&px));TRY(rd16(m,S3K_SSE_ROM_WORD_2E398+0x10u+idx,&py));
    p16(o,X,(uint16_t)(px+0xa0u));p16(o,Y,py);p16(o,CHILDREN,2);p16(o,T32,(uint16_t)-0x2000);
    if (w16(o,T36)) {p16(o,X,0x1640);p16(o,Y,0x340);p16(o,T32,0);}
}
loc_2ED2A: {
    S3kRom *rom=&m->rom;int32_t sn,cs;
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr GetSineCosine */
    TRY(s3k_sine_cosine(rom,w16(o,T2E),&sn,&cs));
    uint16_t sine=(uint16_t)sn,cosine=(uint16_t)cs,d2=w16(o,T32);
    uint16_t xo=cosine;int neg=(xo&0x8000u)!=0;                                      /* tst.w d1 / smi d3 */
    cpu_time(12,4,neg?6:4,neg?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, smi, bpl.s */
    if (neg) cpu_time(4);                                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
    if (neg) xo=(uint16_t)-xo;
    cpu_mulu(d2,0);                                                                 /* TONGARA-EXTRAS: 68000 time: mulu.w */
    cpu_time(4,4,neg?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: swap, tst.b, beq.s */
    if (neg) cpu_time(4);                                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
    xo=(uint16_t)(((uint32_t)xo*d2)>>16);                                            /* mulu.w d2,d1 / swap d1 */
    if (neg) xo=(uint16_t)-xo;
    uint16_t yo=sine;neg=(yo&0x8000u)!=0;
    cpu_time(4,neg?6:4,neg?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, smi, bpl.s */
    if (neg) cpu_time(4);                                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
    if (neg) yo=(uint16_t)-yo;
    cpu_mulu(d2,0);                                                                 /* TONGARA-EXTRAS: 68000 time: mulu.w */
    cpu_time(4,4,neg?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: swap, tst.b, beq.s */
    if (neg) cpu_time(4);                                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
    yo=(uint16_t)(((uint32_t)yo*d2)>>16);
    if (neg) yo=(uint16_t)-yo;
    d2=(uint16_t)(w16(o,T30)+1u);
    cpu_time(12,4,8,d2>8u?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, cmpi.w, bls.s */
    if (d2>8u) cpu_time(4);                                                         /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,8,12,4,8,12,4,8,8,4,12,8,4,12,8,8,16,12,w16(o,T36)?10:8);           /* TONGARA-EXTRAS: 68000 time: move.w to tst.w, bne.s */
    if (d2>8u) d2=0;
    p16(o,T30,d2);
    uint8_t *c=o+SUB2_X;
    p16(c,0,(uint16_t)(w16(o,X)+xo));p16(c,2,(uint16_t)(w16(o,Y)+yo));p16(c,4,d2);
    p16(c,6,(uint16_t)(w16(o,X)+(uint16_t)-xo));p16(c,8,(uint16_t)(w16(o,Y)+(uint16_t)-yo));p16(c,10,d2);
    p16(o,T2E,(uint16_t)(w16(o,T2E)+2u));
    if (!w16(o,T36)) {
        uint16_t t=w16(o,T32);p16(o,T32,(uint16_t)(t-0x100u));
        cpu_time(20,t<0x100u?10:8,t<0x100u?12:12);                                  /* TONGARA-EXTRAS: 68000 time: subi.w, bcs.s, movea.w or jmp Draw_Sprite */
        if (t<0x100u) cpu_time(16,16,10,12);                                        /* TONGARA-EXTRAS: 68000 time: st, clr.b, bra.s, jmp Delete_Current_Sprite */
        if (t<0x100u) {                                                              /* loc_2EDAE (borrow) */
            uint8_t *p=obj(m,sext16(w16(o,T34)));p[T30+1]=0xff;                      /* st $31(a1) */
            *RAM(m,S3K_SSE_RAM_UNKFAC0)=0;
            return s3k_delete_sprite(m,a0);
        }
        return s3k_draw_sprite(m,a0);
    }
    {
        uint32_t t=(uint32_t)w16(o,T32)+0x100u;p16(o,T32,(uint16_t)t);               /* loc_2EDBC */
        cpu_time(20,t>0xffffu?10:8,12);                                             /* TONGARA-EXTRAS: 68000 time: addi.w, bcs.s, jmp */
        if (t>0xffffu) return s3k_delete_sprite(m,a0);
        return s3k_draw_sprite(m,a0);
    }
}
}

/* ---- dispatch by ROM code address ------------------------------------------------- */
S3kResult s3k_ss_e_call(S3kMemory *m,uint32_t code,uint32_t a0,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    SsHost h={bus,user};*handled=1;
    if (code==S3K_SSE_ROM_OBJ_SPECIALSTAGE_RESULTS) return results_object(m,a0,&h);
    switch (code) {
    case S3K_SSE_ROM_LOC_2E9D8:case S3K_SSE_ROM_LOC_2E9F6:case S3K_SSE_ROM_LOC_2EA10:case S3K_SSE_ROM_LOC_2EA1E:
    case S3K_SSE_ROM_LOC_2EA3E:case S3K_SSE_ROM_LOC_2EA4A:case S3K_SSE_ROM_LOC_2EA50:case S3K_SSE_ROM_LOC_2EA5A:
    case S3K_SSE_ROM_LOC_2EA64:case S3K_SSE_ROM_LOC_2EA7C:case S3K_SSE_ROM_LOC_2EAA6:case S3K_SSE_ROM_LOC_2EAC8:
    case S3K_SSE_ROM_LOC_2EAD8:case S3K_SSE_ROM_LOC_2EAF6:case S3K_SSE_ROM_LOC_2EB30:case S3K_SSE_ROM_LOC_2EB64:
    case S3K_SSE_ROM_LOC_2EBA4:case S3K_SSE_ROM_LOC_2EBCC:case S3K_SSE_ROM_LOC_2EBE8:case S3K_SSE_ROM_LOC_2EC1E:
    case S3K_SSE_ROM_LOC_2EC4A:case S3K_SSE_ROM_LOC_2EC7A:case S3K_SSE_ROM_LOC_2ECD0:case S3K_SSE_ROM_LOC_2ED2A:
        return result_element(m,a0,code,&h);
    default:*handled=0;return S3K_OK;
    }
}

/* ---- SpecialStage_Results (Game_mode $48) -------------------------------------------- */
typedef struct { S3kGameHost *host; } ResultsHost;
static S3kResult results_object_call(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    ResultsHost *r=user;int handled=0;
    S3kResult e=s3k_ss_e_call(m,code,*address,r->host->bus,r->host->bus_user,&handled);
    if (e!=S3K_OK || handled) return e;
    return r->host->object?r->host->object(r->host->object_user,m,code,address,counter):S3K_UNMAPPED;
}
static S3kResult kos_decomp(S3kMemory *m,uint32_t source,uint32_t *destination) {          /* Kos_Decomp: a1 ends after the output */
    const uint8_t *p;size_t size=m->rom.size-source,used,written;uint32_t off=*destination&65535u;
    TRY(s3k_rom_slice(&m->rom,source,size,&p));
    TRY(s3k_kosinski(p,size,m->ram+off,0x10000u-off,&used,&written));
    *destination+=(uint32_t)written;return S3K_OK;
}
static S3kResult copy_rom_longs(S3kMemory *m,uint32_t source,uint32_t destination,unsigned count) {
    for (unsigned i=0;i<count;i++) {uint32_t v;TRY(rd32(m,source+4u*i,&v));s3k_put32(RAM(m,destination+4u*i),v);}
    return S3K_OK;
}
S3kResult s3k_special_stage_results(S3kGameHost *h) {
    if (!h || !h->vdp || !h->vdp->memory) return S3K_BAD_ARGUMENT;
    S3kMemory *m=h->vdp->memory;S3kVdp *v=h->vdp;SsHost sh={h->bus,h->bus_user};S3kSsRegs regs;memset(&regs,0,sizeof regs);
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_Music */
    TRY(music(m,&sh,CMD_FADE_OUT));
    uint8_t d0=*RAM(m,S3K_SSE_RAM_CURRENT_SPECIAL_STAGE);
    *RAM(m,S3K_SSE_RAM_CURRENT_SPECIAL_STAGE_2)=d0;
    uint8_t d1=*RAM(m,S3K_SSE_RAM_HPZ_CURRENT_SPECIAL_STAGE);
    cpu_time(12,12,12,d1?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, beq.s */
    if (d1) cpu_time(8,4,10);                                                       /* TONGARA-EXTRAS: 68000 time: andi.b, move.b, bra.s */
    else cpu_time(4,8,(uint8_t)(d0+1u)<7u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, blo.s */
    if (!d1 && (uint8_t)(d0+1u)>=7u) cpu_time(4);                                   /* TONGARA-EXTRAS: 68000 time: moveq */
    if (d1) {d1&=0x7fu;d0=d1;}                                                          /* HPZ stage chosen */
    else {d0=(uint8_t)(d0+1u);if (d0>=7u) d0=0;}                                         /* loc_2DF82 */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
    *RAM(m,S3K_SSE_RAM_CURRENT_SPECIAL_STAGE)=d0;                                        /* loc_2DF8C */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move #$2700,sr */
    cpu_mask(1);                                                                    /* TONGARA-EXTRAS: interrupts masked, until Wait_VSync */
    {
        uint16_t reg1=ram16(m,S3K_SSE_RAM_VDP_REG_1_COMMAND);reg1=(uint16_t)((reg1&0xff00u)|(reg1&0xbfu));   /* andi.b #$BF */
        cpu_time(12,8,16);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, andi.b, move.w to the VDP */
        TRY(s3k_vdp_control_write(v,reg1));
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Clear_DisplayData */
    TRY(s3k_clear_display_data(v,h->bus,h->bus_user));
    dcrsdk_ss_display_set(0);                                                    /* TONGARA-EXTRAS: WIDESCREEN. The stage's picture is gone */
    {
        static const uint16_t regs_init[6]={0x8004,0x8230,0x8407,0x8b03,0x8c81,0x9001};
        cpu_time(12,12,12,12,12,12,12);                                             /* TONGARA-EXTRAS: 68000 time: lea, six move.w to the VDP */
        for (unsigned i=0;i<6u;i++) TRY(s3k_vdp_control_write(v,regs_init[i]));
    }
    clear_ram_time(S3K_SSE_RAM_SPRITE_TABLE_INPUT,0x400);                                /* TONGARA-EXTRAS: 68000 time: clearRAM */
    memset(RAM(m,S3K_SSE_RAM_SPRITE_TABLE_INPUT),0,0x400);                               /* clearRAM Sprite_table_input */
    clear_ram_time(S3K_SSE_RAM_OBJECT_RAM,S3K_SSE_RAM_KOS_DECOMP_BUFFER-S3K_SSE_RAM_OBJECT_RAM);   /* TONGARA-EXTRAS: 68000 time: clearRAM */
    memset(RAM(m,S3K_SSE_RAM_OBJECT_RAM),0,S3K_SSE_RAM_KOS_DECOMP_BUFFER-S3K_SSE_RAM_OBJECT_RAM);
    cpu_time(16,24);                                                                /* TONGARA-EXTRAS: 68000 time: clr.w, move.l */
    s3k_dma_queue_init(m);
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: clr.w, jsr SaveGame_SpecialStage */
    put_ram16(m,S3K_SSE_RAM_SRAM_MASK_INTERRUPTS_FLAG,0);
    TRY(s3k_ss_savegame_specialstage(m,&regs));
    cpu_time(16,16,16,16,16,20);                                                    /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, clr.w, clr.b, clr.w, move.w */
    put_ram16(m,S3K_SSE_RAM_COMPETITION_MODE,0);put_ram16(m,S3K_SSE_RAM_PLANE_BUFFER,0);
    put_ram16(m,S3K_SSE_RAM_SPECIAL_V_INT_ROUTINE,0);*RAM(m,S3K_SSE_RAM_UPDATE_HUD_TIMER)=0;
    put_ram16(m,S3K_SSE_RAM_PALETTE_FADE_TIMER,0);
    put_ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_ZONE_AND_ACT,ram16(m,S3K_SSE_RAM_CURRENT_ZONE_AND_ACT));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Load_PLC_Raw */
    TRY(s3k_load_plc_raw(m,S3K_SSE_ROM_PLC_SPECIALRESULTSTEXT));
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,S3K_SSE_ROM_ARTKOSM_RESULTSGENERAL,0x5b8u*32u));
    {
        uint32_t a1;uint16_t mode=ram16(m,S3K_SSE_RAM_PLAYER_MODE);uint8_t sup=*RAM(m,S3K_SSE_RAM_SUPER_EMERALD_COUNT);
        int tails=mode==2u && !dcrsdk_super_hyper_tails(m);                         /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,mode==3u?8:10,12);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s, lea */
        if (mode!=3u) cpu_time(16,tails?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (mode==3u || !tails) cpu_time(16,sup>=7u?8:10);                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
        if ((mode==3u || !tails) && sup>=7u) cpu_time(12);                          /* TONGARA-EXTRAS: 68000 time: lea */
        if (mode==3u && sup>=7u) cpu_time(10);                                      /* TONGARA-EXTRAS: 68000 time: bra.s */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jsr Queue_Kos_Module */
        if (mode==3u) {
            a1=S3K_SSE_ROM_ARTKOSM_SSRESULTSSUPERK;if (sup>=7u) a1=S3K_SSE_ROM_ARTKOSM_SSRESULTSHYPERK;
        } else {                                                                         /* loc_2E04E */
            a1=S3K_SSE_ROM_ARTKOSM_SSRESULTSSUPER;
#if S3K_TONGARA_EXTRAS                                                                  /* TONGARA-EXTRAS: SUPER TAILS */
            if ((mode!=2u || dcrsdk_super_hyper_tails(m)) && sup>=7u) a1=S3K_SSE_ROM_ARTKOSM_SSRESULTSHYPER;   /* TONGARA-EXTRAS: SUPER TAILS */
#else                                                                                   /* TONGARA-EXTRAS */
            if (mode!=2u && sup>=7u) a1=S3K_SSE_ROM_ARTKOSM_SSRESULTSHYPER;
#endif                                                                                  /* TONGARA-EXTRAS */
        }
        TRY(s3k_queue_kos_module(m,a1,0x50fu*32u));                                      /* loc_2E06A */
        cpu_time(12,16,mode>1u?8:10);                                               /* TONGARA-EXTRAS: 68000 time: lea, cmpi.w, bls.s */
        if (mode>1u) cpu_time(12,16,mode==3u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: lea, cmpi.w, beq.s */
        if (mode>1u && mode!=3u) cpu_time(12,12,*RAM(m,S3K_SSE_RAM_GRAPHICS_FLAGS)&0x80u?8:10);/* TONGARA-EXTRAS: 68000 time: lea, tst.b, bpl.s */
        if (mode>1u && mode!=3u && (*RAM(m,S3K_SSE_RAM_GRAPHICS_FLAGS)&0x80u)) cpu_time(12);/* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jsr Queue_Kos_Module */
        a1=S3K_SSE_ROM_ARTKOSM_RESULTSSONIC;
        if (mode>1u) {
            a1=S3K_SSE_ROM_ARTKOSM_RESULTSKNUCKLES;
            if (mode!=3u) {
                a1=S3K_SSE_ROM_ARTKOSM_RESULTSMILES;
                if (*RAM(m,S3K_SSE_RAM_GRAPHICS_FLAGS)&0x80u) a1=S3K_SSE_ROM_ARTKOSM_RESULTSTAILS;
            }
        }
        TRY(s3k_queue_kos_module(m,a1,0x4f1u*32u));                                      /* loc_2E0A2 */
    }
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,S3K_SSE_ROM_ARTKOSM_SSRESULTS,0x523u*32u));
    cpu_time(24);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    s3k_put32(RAM(m,S3K_SSE_RAM_UNKEF44_1),S3K_SSE_ROM_LOCRET_2DF62);
    do {                                                                                 /* loc_2E0C4 */
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, jsr Process_Kos_Queue */
        *RAM(m,S3K_SSE_RAM_V_INT_ROUTINE)=VINT_ID_1E;
        TRY(s3k_game_process_kos(h,m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Wait_VSync */
        TRY(s3k_game_wait_vsync(h,m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Process_Nem_Queue_Init */
        TRY(s3k_nem_queue_init(m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Process_Kos_Module_Queue */
        TRY(s3k_kos_module_queue_process(m));
        cpu_time(12,*RAM(m,S3K_SSE_RAM_KOS_MODULES_LEFT)?10:8);                     /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!*RAM(m,S3K_SSE_RAM_KOS_MODULES_LEFT)) cpu_time(16,s3k_be32(RAM(m,S3K_SSE_RAM_NEM_DECOMP_QUEUE))?10:8);/* TONGARA-EXTRAS: 68000 time: tst.l, bne.s */
    } while (*RAM(m,S3K_SSE_RAM_KOS_MODULES_LEFT) || s3k_be32(RAM(m,S3K_SSE_RAM_NEM_DECOMP_QUEUE)));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr HUD_DrawInitial */
    TRY(s3k_hud_draw_initial(v));
    cpu_time(16,8,8,4);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, lea, lea, moveq */
    for (unsigned n=0;n<32u;n++) cpu_time(20,24,n<31u?10:14);                       /* TONGARA-EXTRAS: 68000 time: move.l, move.l, dbf */
    *RAM(m,S3K_SSE_RAM_UPDATE_HUD_SCORE)=1;
    TRY(copy_rom_longs(m,S3K_SSE_ROM_PAL_RESULTS,S3K_SSE_RAM_NORMAL_PALETTE,32));       /* loc_2E104: Normal and Target palette */
    TRY(copy_rom_longs(m,S3K_SSE_ROM_PAL_RESULTS,S3K_SSE_RAM_TARGET_PALETTE,32));
    dcrsdk_amy_ss_results(v);                                                       /* PLAY AS AMY: her figure and colours */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_2E2C0 */
    TRY(s3k_ss_sub_2e2c0(m,&regs));
    cpu_time(12,ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)?10:12);                          /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (!ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)) cpu_time(12,*RAM(m,S3K_SSE_RAM_SK_SPECIAL_STAGE_FLAG)?12:10);/* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
    if (!sk_flags_clear(m)) {
        cpu_time(8,8,4);                                                            /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
        for (unsigned i=0;i<8u;i++) {                                                    /* loc_2E12C */
            cpu_time(12,16,16,16,12,i<7u?10:14);                                    /* TONGARA-EXTRAS: 68000 time: move.l, four move.l, dbf */
            uint32_t value;TRY(rd32(m,S3K_SSE_ROM_PAL_RESULTS+4u*i,&value));
            s3k_put32(RAM(m,S3K_SSE_RAM_TARGET_PALETTE_LINE_2+4u*i),value);
            s3k_put32(RAM(m,S3K_SSE_RAM_NORMAL_PALETTE_LINE_2+4u*i),value);
            s3k_put32(RAM(m,S3K_SSE_RAM_TARGET_PALETTE+4u*i),value);
            s3k_put32(RAM(m,S3K_SSE_RAM_NORMAL_PALETTE+4u*i),value);
        }
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_2E2C0 */
        TRY(s3k_ss_sub_2e2c0(m,&regs));
        cpu_time(12,8,4);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
        for (unsigned i=0;i<16u;i++) {                                                   /* loc_2E150 */
            cpu_time(20,24,i<15u?10:14);                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.l, dbf */
            uint32_t value;TRY(rd32(m,S3K_SSE_ROM_PAL_HPZINTRO+0x20u+4u*i,&value));
            s3k_put32(RAM(m,S3K_SSE_RAM_NORMAL_PALETTE_LINE_3+4u*i),0x0ccc0cccu);
            s3k_put32(RAM(m,S3K_SSE_RAM_TARGET_PALETTE_LINE_3+4u*i),value);
        }
        cpu_time(12,8,8);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w */
        for (unsigned n=0;n<0x400u;n++) cpu_time(20,n<0x3ffu?10:14);                /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        TRY(copy_rom_longs(m,S3K_SSE_ROM_LAYOUT_HPZ,S3K_SSE_RAM_LEVEL_LAYOUT_HEADER,0x400)); /* loc_2E16C */
        uint32_t a1=S3K_SSE_RAM_RAM_START;
        cpu_time(12,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Kos_Decomp */
        TRY(kos_decomp(m,S3K_SSE_ROM_HPZ_128X128_PRIMARY_KOS,&a1));
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr Kos_Decomp */
        TRY(kos_decomp(m,S3K_SSE_ROM_HPZ_128X128_SECONDARY_KOS,&a1));
        a1=S3K_SSE_RAM_BLOCK_TABLE;
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Kos_Decomp */
        TRY(kos_decomp(m,S3K_SSE_ROM_HPZ_16X16_PRIMARY_KOS,&a1));
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr Kos_Decomp */
        TRY(kos_decomp(m,S3K_SSE_ROM_HPZ_16X16_SECONDARY_KOS,&a1));
        cpu_time(12,8,8,20);                                                        /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, jsr Queue_Kos_Module */
        uint16_t d4;TRY(rd16(m,S3K_SSE_ROM_ARTKOSM_HPZ_PRIMARY,&d4));
        TRY(s3k_queue_kos_module(m,S3K_SSE_ROM_ARTKOSM_HPZ_PRIMARY,0));
        cpu_time(12,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,S3K_SSE_ROM_ARTKOSM_HPZ_SECONDARY,d4));
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
        TRY(s3k_load_plc(m,0x48,0));                                                     /* PLCID_48 */
        cpu_time(16,16,16,16,20);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, clr.b, jsr Load_Sprites */
        put_ram16(m,S3K_SSE_RAM_CURRENT_ZONE_AND_ACT,0x1701);
        put_ram16(m,S3K_SSE_RAM_CAMERA_X_POS,0x15a0);put_ram16(m,S3K_SSE_RAM_CAMERA_Y_POS,0x240);
        *RAM(m,S3K_SSE_RAM_OBJECT_LOAD_ROUTINE)=0;
        TRY(s3k_load_sprites(m));
        cpu_time(4,12,4,8,22);                                                      /* TONGARA-EXTRAS: 68000 time: moveq, move.b, add.w, lea, move.w */
        {
            uint16_t x;TRY(rd16(m,S3K_SSE_ROM_WORD_2E398+2u*(*RAM(m,S3K_SSE_RAM_CURRENT_SPECIAL_STAGE_2)),&x));
            put_ram16(m,S3K_SSE_RAM_CAMERA_X_POS,x);
        }
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move #$2700,sr */
        cpu_mask(1);                                                                    /* TONGARA-EXTRAS: interrupts masked */
        cpu_time(20,12);                                                            /* TONGARA-EXTRAS: 68000 time: jsr j_LevelSetup, jmp LevelSetup */
        TRY(s3k_level_setup(v,h->stage,h->stage_user));                                  /* j_LevelSetup */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move #$2300,sr */
        TRY(s3k_game_unmask(h,m));                                                      /* TONGARA-EXTRAS: interrupts unmasked */
        cpu_time(12,ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_SPHERES_LEFT)?10:8);          /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_SPHERES_LEFT)) cpu_time(12,8,12,16); /* TONGARA-EXTRAS: 68000 time: move.b, ori.b, move.b, st */
        if (!ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_SPHERES_LEFT)) {
            *RAM(m,S3K_SSE_RAM_UNKFAC0)=(uint8_t)(*RAM(m,S3K_SSE_RAM_CURRENT_SPECIAL_STAGE_2)|0x80u);
            *RAM(m,S3K_SSE_RAM_UNKFAC1)=0xff;
        }
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Init_SpriteTable */
    TRY(s3k_init_sprite_table(m));                                                       /* loc_2E226 */
    cpu_time(16,16,24);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, st, move.l */
    put_ram16(m,S3K_SSE_RAM_UNKEF68,0x98);*RAM(m,S3K_SSE_RAM_HPZ_SPECIAL_STAGE_COMPLETED)=0xff;
    s3k_put32(RAM(m,DYN(29)),S3K_SSE_ROM_OBJ_SPECIALSTAGE_RESULTS);
    cpu_time(12,8,16);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, ori.b, move.w to the VDP */
    TRY(s3k_vdp_control_write(v,(uint16_t)((ram16(m,S3K_SSE_RAM_VDP_REG_1_COMMAND)&0xff00u)|((ram16(m,S3K_SSE_RAM_VDP_REG_1_COMMAND)|0x40u)&0xffu))));
    ResultsHost rh={h};
    do {                                                                                 /* loc_2E24C */
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, jsr Process_Kos_Queue */
        *RAM(m,S3K_SSE_RAM_V_INT_ROUTINE)=VINT_ID_8;
        TRY(s3k_game_process_kos(h,m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Wait_VSync */
        TRY(s3k_game_wait_vsync(h,m));
        put_ram16(m,S3K_SSE_RAM_LEVEL_FRAME_COUNTER,(uint16_t)(ram16(m,S3K_SSE_RAM_LEVEL_FRAME_COUNTER)+1u));
        uint16_t flicker=(uint16_t)(ram16(m,S3K_SSE_RAM_EMERALD_FLICKER_FLAG)+1u);
        cpu_time(16,12,4,8,flicker>=3u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: addq.w, move.w, addq.w, cmpi.w, blo.s */
        if (flicker>=3u) cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jsr Process_Sprites */
        if (flicker>=3u) flicker=0;
        put_ram16(m,S3K_SSE_RAM_EMERALD_FLICKER_FLAG,flicker);
        TRY(s3k_aiz_intro_objects(m,h->bus,h->bus_user,results_object_call,&rh));        /* Process_Sprites */
        cpu_time(12,ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)?10:8);                       /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!ram16(m,S3K_SSE_RAM_SK_ALONE_FLAG)) cpu_time(12,*RAM(m,S3K_SSE_RAM_SK_SPECIAL_STAGE_FLAG)?8:10);/* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (!sk_flags_clear(m)) cpu_time(20);                                       /* TONGARA-EXTRAS: 68000 time: jsr ScreenEvents */
        if (!sk_flags_clear(m)) TRY(s3k_screen_events(v,h->stage,h->stage_user));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Render_Sprites */
        TRY(s3k_render_sprite_queue(m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Process_Nem_Queue_Init */
        TRY(s3k_nem_queue_init(m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Process_Kos_Module_Queue */
        TRY(s3k_kos_module_queue_process(m));
        uint16_t timer=ram16(m,S3K_SSE_RAM_PALETTE_FADE_TIMER);
        cpu_time(12,timer?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (timer) cpu_time(timer&0x8000u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: bmi.s */
        if (timer && !(timer&0x8000u)) cpu_time(16,20);                             /* TONGARA-EXTRAS: 68000 time: subq.w, jsr Pal_FromWhite */
        if (timer && !(timer&0x8000u)) {
            put_ram16(m,S3K_SSE_RAM_PALETTE_FADE_TIMER,(uint16_t)(timer-1u));
            TRY(s3k_pal_step(m,S3K_FADE_FROM_WHITE));                                    /* Pal_FromWhite */
        }
        cpu_time(16,*RAM(m,S3K_SSE_RAM_GAME_MODE)==GAME_MODE_SS_RESULTS?10:8);      /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    } while (*RAM(m,S3K_SSE_RAM_GAME_MODE)==GAME_MODE_SS_RESULTS);
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    put_ram16(m,S3K_SSE_RAM_CURRENT_ZONE_AND_ACT,ram16(m,S3K_SSE_RAM_SPECIAL_STAGE_ZONE_AND_ACT));
    return S3K_OK;
}
