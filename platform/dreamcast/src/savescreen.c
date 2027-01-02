/* Native translation of the SaveScreen game mode (sonic3k.asm "SaveScreen" through
 * sub_DA4E, plus SRAM_Load / Write_SRAM / Get_From_SRAM and the Sonic 3 save
 * migration). The screen draws the data select menu and runs its twelve objects
 * (Process_Sprites over the original object RAM, dispatched by ROM code address).
 *
 * Saves live in cartridge SRAM in the original; here every SRAM access goes
 * through S3kSaveStore (see s3k_savescreen.h). Static data tables (object data,
 * text, map lists, palettes, level list) are read from the ROM at run time. */
#include "s3k_amy.h"
#include "s3k_metal.h"
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_competition_menu.h"
#include "s3k_rom_symbols.h"
#include "s3k_savescreen.h"
#include "dcrsdk_extras.h"
#include <string.h>
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(x) do { S3kResult e_=(x); if (e_!=S3K_OK) return e_; } while (0)

/* ---- constants (sonic3k.constants.asm) ----------------------------------- */
enum {
    BTN_UP=0x01,BTN_DOWN=0x02,BTN_LEFT=0x04,BTN_RIGHT=0x08,BTN_B=0x10,BTN_ACS=0xe0,   /* A|C|Start */
    SFX_SWITCH=0x5b,SFX_STARPOST=0x63,SFX_PERFECT=0x68,SFX_SMALL_BUMPERS=0x7b,SFX_ENTER_SS=0xaf,SFX_SLOT_MACHINE=0xb7,
    MUS_DATA_SELECT=0x2f,
    OBJECT_SIZE=0x4a,
    TILE_SAVE_MISC=0x029f,TILE_SAVE_EXTRA=0x0454,TILE_SAVE_TEXT=0x0562,TILE_S3_MENU_BG=0x0001,
    ART_SAVE_MISC=0x8000|TILE_SAVE_MISC,                   /* make_art_tile(ArtTile_Save_Misc,0,1) */
    PLANE_A=0xc000,PLANE_B=0xe000                          /* VRAM_Plane_A/B_Name_Table */
};
/* Object field offsets */
enum {
    O_RENDER=4,O_ROUTINE=5,O_WIDTH=7,O_ART=0x0a,O_MAPPINGS=0x0c,O_X=0x10,O_X_COPY=0x12,O_Y=0x14,
    O_CHILDREN=0x16,O_SUB2_X=0x18,O_SUB2_Y=0x1a,O_SUB2_FRAME=0x1d,O_SUB3_X=0x1e,O_SUB3_Y=0x20,O_SUB3_FRAME=0x23,
    O_FRAME=0x22,O_ANIM_FRAME=0x23,O_ANIM_TIMER=0x24,O_PARENT2=0x48
};
#define EVENTS_BG_10 (S3K_RAM_AIZ_BG_EVENTS+0x10u)          /* Events_bg+$10: delete confirm active */
#define EVENTS_BG_12 (S3K_RAM_AIZ_BG_EVENTS+0x12u)          /* Events_bg+$12: delete mode active */
#define PLAYER_2_X (S3K_RAM_PLAYER_2+O_X)
#define PLAYER_2_CTRL (S3K_RAM_PLAYER_2+0x2eu)              /* Player_2+object_control (selector scroll step) */
#define PLAYER_2_30 (S3K_RAM_PLAYER_2+0x30u)                /* Player_2+objoff_30 (selector scroll counter) */
#define SAVE_BLOCK_WORDS 42u                                /* SRAM_competition_size / SRAM_SKgame_size, in words */
#define S3_BLOCK_WORDS 26u

typedef struct { S3kMemory *m;S3kZ80Bus bus;void *bus_user;S3kSaveStore *store; } Ctx;

static uint16_t rd16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static uint32_t rd32(S3kMemory *m,uint32_t a) {return s3k_be32(RAM(m,a));}
static void wr16(S3kMemory *m,uint32_t a,uint16_t v) {s3k_put16(RAM(m,a),v);}
static void wr32(S3kMemory *m,uint32_t a,uint32_t v) {s3k_put32(RAM(m,a),v);}
static S3kResult sfx(Ctx *c,uint8_t id) {return s3k_play_sfx(c->m,id,c->bus,c->bus_user);}
static S3kResult rom_at(S3kMemory *m,uint32_t a,size_t n,const uint8_t **p) {return s3k_rom_slice(&m->rom,a,n,p);}
/* AMY: character 4 in a slot's high nybble, after Knuckles, while the AMY option is on. */
#define AMY_CHARACTER 4u
static int amy_slots(S3kMemory *m) {return dcrsdk_feature(m,DCRSDK_FEATURE_PLAY_AS_AMY);}
/* METAL SONIC: character 5, after Amy or, with her off, straight after Knuckles; a save's number never depends on that. */
#define METAL_CHARACTER 5u
static int metal_slots(S3kMemory *m) {return dcrsdk_feature(m,DCRSDK_FEATURE_PLAY_AS_METAL);}
static int character_offered(S3kMemory *m,uint16_t c) {return c<=3u || (c==AMY_CHARACTER && amy_slots(m)) || (c==METAL_CHARACTER && metal_slots(m));}
/* The next character shown, up (1) or down (-1), round from the last to the first. */
static uint16_t next_character(S3kMemory *m,uint16_t c,int step) {
    do c=(uint16_t)((c+(step>0?1u:METAL_CHARACTER))%(METAL_CHARACTER+1u)); while (!character_offered(m,c));
    return c;
}
static uint16_t route_of(uint16_t c) {return c>=AMY_CHARACTER?1u:c;}   /* she and Metal Sonic take Sonic's route */
static uint8_t char_frame(uint16_t c) {
    return c==AMY_CHARACTER?(uint8_t)S3K_AMY_DS_FRAME_NUMBER:c==METAL_CHARACTER?(uint8_t)S3K_METAL_DS_FRAME_NUMBER:(uint8_t)(c+4u);
}
static void start_as(S3kMemory *m,uint16_t c) {
    m->amy=c==AMY_CHARACTER && amy_slots(m);m->amy_move=0;
    m->metal=c==METAL_CHARACTER && metal_slots(m);
    s3k_put16(m->ram+(S3K_RAM_PLAYER_OPTION&65535u),route_of(c));
}
static S3kResult rom_word(S3kMemory *m,uint32_t a,uint16_t *v) {
    const uint8_t *p;TRY(rom_at(m,a,2,&p));*v=s3k_be16(p);return S3K_OK;
}

/* ---- Set_Lives_and_Continues (sub_C104) ------------------------------------- */
void s3k_set_lives_and_continues(S3kMemory *m) {
    cpu_time(16,16,16,4,12,12,12,16,16,12,16,16,12,24,24,16);                       /* TONGARA-EXTRAS: 68000 time: Set_Lives_and_Continues: clr.w, move.b, move.b, moveq, move.b, move.b, move.w, move.l, move.l, move.w, move.l, move.l, move.b, move.l, move.l, rts */
    wr16(m,S3K_RAM_COMPETITION,0);
    *RAM(m,S3K_RAM_LIFE_COUNT)=3;*RAM(m,S3K_RAM_LIFE_COUNT_P2)=3;
    *RAM(m,S3K_RAM_LAST_STAR_POST)=0;*RAM(m,S3K_RAM_SPECIAL_BONUS_ENTRY)=0;
    wr16(m,S3K_RAM_RING_COUNT,0);wr32(m,S3K_RAM_TIMER,0);wr32(m,S3K_RAM_SCORE,0);
    wr16(m,S3K_RAM_RING_COUNT_P2,0);wr32(m,S3K_RAM_TIMER_P2,0);wr32(m,S3K_RAM_SCORE_P2,0);
    *RAM(m,S3K_RAM_CONTINUE_COUNT)=0;
    wr32(m,S3K_RAM_NEXT_EXTRA_LIFE_SCORE,5000);wr32(m,S3K_RAM_NEXT_EXTRA_LIFE_SCORE_P2,5000);
#if S3K_TONGARA_EXTRAS
    dcrsdk_apply_continues_cheat(m);                                                  /* TONGARA-EXTRAS: continues cheat */
#endif
}

/* ---- SRAM ------------------------------------------------------------------- */
static S3kResult mem_read(void *user,uint32_t offset,uint8_t *data,size_t size) {
    S3kMemorySaveStore *s=user;
    if (offset>S3K_SRAM_SIZE || size>S3K_SRAM_SIZE-offset) return S3K_BAD_ARGUMENT;
    memcpy(data,s->bytes+offset,size);return S3K_OK;
}
static S3kResult mem_write(void *user,uint32_t offset,const uint8_t *data,size_t size) {
    S3kMemorySaveStore *s=user;
    if (offset>S3K_SRAM_SIZE || size>S3K_SRAM_SIZE-offset) return S3K_BAD_ARGUMENT;
    memcpy(s->bytes+offset,data,size);return S3K_OK;
}
void s3k_save_store_memory_init(S3kMemorySaveStore *s) {
    memset(s,0,sizeof *s);s->store.read=mem_read;s->store.write=mem_write;s->store.user=s;
}
/* Create_SRAMChecksum over `words` big-endian words. */
static uint16_t sram_checksum(const uint8_t *p,unsigned words) {
    uint16_t d7=0;
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: Create_SRAMChecksum: moveq */
    for (unsigned i=0;i<words;i++) {
        d7=(uint16_t)(d7^s3k_be16(p+2u*i));
        unsigned carry=d7&1u;d7=(uint16_t)(d7>>1);
        cpu_time(8,4,8,carry?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, eor.w, lsr.w, bcc.s */
        if (carry) cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: eori.w */
        cpu_time(i+1u<words?10:14);                                                 /* TONGARA-EXTRAS: 68000 time: dbf */
        if (carry) d7=(uint16_t)(d7^0x8810u);
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return d7;
}
/* Write_SRAM: checksum the RAM block (all but its last word), store the checksum in
 * that last word, then write the block to the primary and backup SRAM (movep.w). */
/* TONGARA-EXTRAS: 68000 time: set while Write_SaveGame runs only for its time (the port has no
 * save store; the console always writes the save): nothing is written, not even the checksum. */
static int time_only;                                                               /* TONGARA-EXTRAS: 68000 time */
static S3kResult write_sram(S3kSaveStore *st,uint32_t primary,uint32_t backup,uint8_t *ram,unsigned words,int masked) {
#if S3K_TONGARA_EXTRAS
    if (!time_only && (!st || !st->write)) return S3K_BAD_ARGUMENT;              /* TONGARA-EXTRAS: 68000 time: time_only */
#else
    if (!st || !st->write) return S3K_BAD_ARGUMENT;
#endif
    (void)masked;
    cpu_time(4,4,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: Write_SRAM: movea.l, move.w, subq.w, bsr.s Create_SRAMChecksum */
#if S3K_TONGARA_EXTRAS
    uint16_t sum=sram_checksum(ram,words-1u);
    if (!time_only) s3k_put16(ram+2u*(words-1u),sum);                              /* TONGARA-EXTRAS: 68000 time: time_only */
#else
    s3k_put16(ram+2u*(words-1u),sram_checksum(ram,words-1u));
#endif
    cpu_time(8,12,masked?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, beq.s */
    if (masked) {                                                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move #$2700,sr */
        cpu_mask(1);                                                                /* TONGARA-EXTRAS: interrupts masked */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(20,4,4);                                                               /* TONGARA-EXTRAS: 68000 time: move.b, movea.l, move.w */
    for (unsigned copy=0;copy<2;copy++) {
        uint32_t offset=(copy?backup:primary)-S3K_SRAM_START;
        for (unsigned i=0;i<words;i++) {
            cpu_time(8,16,8,i+1u<words?10:14);                                      /* TONGARA-EXTRAS: 68000 time: move.w, movep.w, addq.w, dbf */
            if (time_only) continue;                                                /* TONGARA-EXTRAS: 68000 time: time_only */
            TRY(st->write(st->user,offset+4u*i,ram+2u*i,1));
            TRY(st->write(st->user,offset+4u*i+2u,ram+2u*i+1u,1));
        }
    }
    cpu_time(20,12,masked?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, tst.w, beq.s */
    if (masked) {                                                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move #$2300,sr */
        cpu_mask(0);                                                                /* TONGARA-EXTRAS: interrupts unmasked */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* SRAM_mask_interrupts_flag: Write_SRAM masks interrupts while it writes when it is set. */
static int sram_masked(const S3kMemory *m) {
    return s3k_be16(m->ram+(S3K_RAM_SRAM_MASK_INTERRUPTS&65535u))!=0;
}
/* Read_SRAM: *valid is the original Z flag (checksum word and integrity word match). */
static S3kResult read_sram(S3kSaveStore *st,uint32_t address,uint8_t *ram,unsigned words,uint16_t integrity,int *valid) {
    if (!st || !st->read) return S3K_BAD_ARGUMENT;
    uint32_t offset=address-S3K_SRAM_START;
    for (unsigned i=0;i<words;i++) {
        TRY(st->read(st->user,offset+4u*i,ram+2u*i,1));
        TRY(st->read(st->user,offset+4u*i+2u,ram+2u*i+1u,1));
    }
    *valid=sram_checksum(ram,words-1u)==s3k_be16(ram+2u*(words-1u)) && s3k_be16(ram+2u*(words-2u))==integrity;
    return S3K_OK;
}
/* Get_From_SRAM: primary copy, then the backup copy if the first is invalid. */
static S3kResult get_from_sram(S3kSaveStore *st,uint32_t primary,uint32_t backup,uint8_t *ram,unsigned words,uint16_t integrity,int *valid) {
    TRY(read_sram(st,primary,ram,words,integrity,valid));
    if (*valid) return S3K_OK;
    return read_sram(st,backup,ram,words,integrity,valid);
}
S3kResult s3k_write_save_general2(S3kMemory *m,S3kSaveStore *st) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,8,12,12,8,4,18);                                                    /* TONGARA-EXTRAS: 68000 time: Write_SaveGeneral2: move.l, move.w, lea, lea, lea, moveq, bsr.s Write_SRAM */
    TRY(write_sram(st,S3K_SRAM_COMPETITION,S3K_SRAM_COMPETITION_BACKUP,RAM(m,S3K_RAM_COMPETITION_SAVED_DATA),SAVE_BLOCK_WORDS,sram_masked(m)));
    cpu_time(8,12,16);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, movea.l, rts */
    return S3K_OK;
}
S3kResult s3k_write_save_general(S3kMemory *m,S3kSaveStore *st) {
    if (!m) return S3K_BAD_ARGUMENT;
    *RAM(m,S3K_RAM_SRAM_MASK_INTERRUPTS)=255; /* Write_SaveGeneral: st, before Write_SaveGeneral2. */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: Write_SaveGeneral: st */
    return s3k_write_save_general2(m,st);
}
S3kResult s3k_write_save_game(S3kMemory *m,S3kSaveStore *st) {
    cpu_time(12,8,12,12,8,4,18);                                                    /* TONGARA-EXTRAS: 68000 time: Write_SaveGame: move.l, move.w, lea, lea, lea, moveq, jsr Write_SRAM */
    TRY(write_sram(st,S3K_SRAM_SKGAME,S3K_SRAM_SKGAME_BACKUP,RAM(m,S3K_RAM_SAVED_DATA),SAVE_BLOCK_WORDS,sram_masked(m)));
    cpu_time(8,12,16);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, movea.l, rts */
    return S3K_OK;
}
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
/* TONGARA-EXTRAS: 68000 time: the time of Write_SaveGame alone, for a port with no save store. */
S3kResult s3k_write_save_game_time(S3kMemory *m) {
    time_only=1;S3kResult e=s3k_write_save_game(m,NULL);time_only=0;
    return e;
}
#endif
/* SaveGame_NextLevel */
static const uint8_t save_next_level[48]={1,1,2,2,3,3,4,4,8,8,5,5,6,6,7,7,9,9,0xa,0xa,0xc,0xc,0xd,0xd,0xe,0xe,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0xa,0xb,0xd,0};
/* SaveGame */
S3kResult s3k_save_game(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,rd16(m,S3K_RAM_SK_ALONE_FLAG)?10:12);                               /* TONGARA-EXTRAS: 68000 time: SaveGame: tst.w, bne.w */
    if (!rd16(m,S3K_RAM_SK_ALONE_FLAG)) {
        uint32_t ptr=s3k_be32(RAM(m,S3K_RAM_SAVE_POINTER));
        cpu_time(16,ptr?12:10);                                                     /* TONGARA-EXTRAS: 68000 time: move.l, beq.w */
        if (ptr) {
            uint8_t *a1=m->ram+(ptr&65535u);
            uint16_t za=rd16(m,S3K_RAM_ZONE_ACT);
            uint8_t lo=(uint8_t)(((za&0xffu)>>1)|((za&1u)<<7));               /* ror.b #1,d0 */
            unsigned index=(unsigned)(((za&0xff00u)|lo)>>7);
            if (index>=sizeof save_next_level) return S3K_BAD_STREAM;
            uint8_t d0=save_next_level[index];
            int skip_progress=0;
            cpu_time(4,12,8,20,14,8,8,(a1[0]&3u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, ror.b, lsr.w, move.b, move.b, andi.w, beq.s */
            if (a1[0]&3u) {                                                         /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,d0<a1[3]?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmp.b, blo.s */
                if (!(d0<a1[3])) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: andi.b */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if (a1[0]&3u) {                                                    /* game complete */
                if (d0<a1[3]) skip_progress=1;                                /* blo loc_C4B4 */
                else a1[0]&=0xfcu;
            }
            if (!skip_progress) {
                a1[3]=d0;                                                      /* loc_C464 */
                uint16_t mode=rd16(m,S3K_RAM_PLAYER_MODE);int complete;
                cpu_time(12,16,mode==3u?8:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_C464: move.b, cmpi.w, bne.s */
                if (mode==3u) cpu_time(8,d0>=0xc?8:10);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
                else cpu_time(16,mode==2u?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_C478: cmpi.w, bne.s */
                if (mode==2u) cpu_time(8,d0>=0xd?8:10);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
                if ((mode==3u && d0>=0xc) || (mode==2u && d0>=0xd)) cpu_time(10);   /* TONGARA-EXTRAS: 68000 time: bra.s loc_C498 */
                if (mode!=3u && mode!=2u) {                                         /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(8,d0>0xd?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_C488: cmpi.b, bhi.s */
                    if (d0<=0xd) cpu_time(d0!=0xd?10:8);                            /* TONGARA-EXTRAS: 68000 time: bne.s */
                    if (d0==0xd) cpu_time(16,*RAM(m,S3K_RAM_CHAOS_EMERALDS)>=7?10:8); /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
                if (mode==3u) complete=d0>=0xc;
                else if (mode==2u) complete=d0>=0xd;
                else complete=d0>0xd || (d0==0xd && *RAM(m,S3K_RAM_CHAOS_EMERALDS)<7);
                if (complete) {                                                /* loc_C498 */
                    uint8_t code=1;
                    cpu_time(4,16,*RAM(m,S3K_RAM_CHAOS_EMERALDS)>=7?8:10);          /* TONGARA-EXTRAS: 68000 time: loc_C498: moveq, cmpi.b, blo.s */
                    if (*RAM(m,S3K_RAM_CHAOS_EMERALDS)>=7) {                        /* TONGARA-EXTRAS: 68000 time */
                        cpu_time(4,16,*RAM(m,S3K_RAM_SUPER_EMERALDS)>=7?8:10);      /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, blo.s */
                        if (*RAM(m,S3K_RAM_SUPER_EMERALDS)>=7) cpu_time(4);         /* TONGARA-EXTRAS: 68000 time: addq.b */
                    }                                                               /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_C4AE: move.b */
                    if (*RAM(m,S3K_RAM_CHAOS_EMERALDS)>=7) {
                        code=2;if (*RAM(m,S3K_RAM_SUPER_EMERALDS)>=7) code=3;
                    }
                    a1[0]=code;
                }
                cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_C4B0: clr.w */
                a1[4]=0;a1[5]=0;                                               /* loc_C4B0 */
            }
            uint8_t lives=*RAM(m,S3K_RAM_LIFE_COUNT);                          /* loc_C4B4 */
            cpu_time(12,8,lives>99?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_C4B4: move.b, cmpi.b, bls.s */
            if (lives>99) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: moveq */
            cpu_time(12,12,18);                                                     /* TONGARA-EXTRAS: 68000 time: loc_C4C0: move.b, move.b, jsr Write_SaveGame */
            if (lives>99) lives=99;
            a1[8]=lives;*RAM(m,S3K_RAM_LIFE_COUNT)=lives;
            if (m->save) TRY(s3k_write_save_game(m,m->save));
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK                                             /* TONGARA-EXTRAS: 68000 time: no save store */
            else TRY(s3k_write_save_game_time(m));                                  /* TONGARA-EXTRAS: 68000 time: no save store */
#endif                                                                              /* TONGARA-EXTRAS: 68000 time: no save store */
        }
    }
    cpu_time(24,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_C4CC: clr.l, rts */
    s3k_put32(RAM(m,S3K_RAM_COLLECTED_SPECIAL_RINGS),0);                       /* loc_C4CC */
    return S3K_OK;
}
/* SRAM_Load */
S3kResult s3k_sram_load(S3kMemory *m,S3kSaveStore *st) {
    if (!m || !st) return S3K_BAD_ARGUMENT;
    if (rd16(m,S3K_RAM_SK_ALONE_FLAG)) return S3K_OK;                      /* S&K alone: no saves */
    wr16(m,S3K_RAM_SRAM_MASK_INTERRUPTS,0);
    int valid;const uint8_t *src;
    TRY(get_from_sram(st,S3K_SRAM_COMPETITION,S3K_SRAM_COMPETITION_BACKUP,RAM(m,S3K_RAM_COMPETITION_SAVED_DATA),SAVE_BLOCK_WORDS,0x4c44,&valid));
    if (!valid) {
        TRY(rom_at(m,S3K_ROM_SAVE_GENERAL_DEFAULT,0x52,&src));
        memcpy(RAM(m,S3K_RAM_COMPETITION_SAVED_DATA),src,0x52);          /* general save data defaults */
        TRY(s3k_write_save_general2(m,st)); /* SRAM_Load uses the unmasked entry. */
    }
    TRY(get_from_sram(st,S3K_SRAM_SKGAME,S3K_SRAM_SKGAME_BACKUP,RAM(m,S3K_RAM_SAVED_DATA),SAVE_BLOCK_WORDS,0x4244,&valid));
    int done=0;
    if (valid) {
        for (unsigned i=0;i<8;i++) if (!(*RAM(m,S3K_RAM_SAVED_DATA+10u*i)&128u)) {done=1;break;}   /* any active slot */
    }
    if (!done) {                                                          /* loc_C1C0 */
        TRY(rom_at(m,S3K_ROM_SAVE_GAME_DEFAULT,0x52,&src));
        memcpy(RAM(m,S3K_RAM_SAVED_DATA),src,0x52);
        uint8_t *s3=m->ram;                                               /* ($FF0000): scratch for an S3 save */
        TRY(get_from_sram(st,S3K_SRAM_S3GAME,S3K_SRAM_S3GAME_BACKUP,s3,S3_BLOCK_WORDS,0x4244,&valid));
        if (valid) {
            const uint8_t *levels;TRY(rom_at(m,S3K_ROM_SAVE_S3_LEVEL_REF,7,&levels));
            uint8_t *a0=RAM(m,S3K_RAM_SAVED_DATA),*a1=s3;
            for (unsigned slot=0;slot<6;slot++,a0+=10,a1+=8) {
                if (a1[0]&128u) continue;                                 /* not an active slot */
                a0[0]=0;a0[4]=a1[1];a0[5]=a1[7];
                a0[2]=(uint8_t)(a1[2]<<4);                                /* character id is stored differently */
                uint8_t level=levels[a1[3]];a0[3]=level;                   /* level ids change between S3 and SK */
                a0[2]=(uint8_t)(a0[2]|a1[4]);                             /* last completed special stage */
                uint8_t d1=a1[6];uint16_t d2=0;
                for (unsigned bit=0;bit<7;bit++) {                        /* chaos/super emeralds are interleaved in SK */
                    unsigned carry=(d1>>7)&1u;d1=(uint8_t)(d1<<1);
                    if (carry) d2=(uint16_t)(d2|1u);
                    d2=(uint16_t)(d2<<2);
                }
                s3k_put16(a0+6,d2);
            }
        }
        TRY(s3k_write_save_game(m,st));                                   /* loc_C252 */
    }
    wr16(m,S3K_RAM_DATASELECT_NOSAVE_PLAYER,0);                           /* loc_C256 */
    *RAM(m,S3K_RAM_DATASELECT_ENTRY)=1;
    st->loaded=1;
    return S3K_OK;
}

/* ---- small shared routines ------------------------------------------------ */
/* sub_C87E: VRAM address word -> VDP command (high word first). */
static uint32_t vram_command(uint16_t address) {
    cpu_time(4,4,4,12,10,8,4,16);                                                   /* TONGARA-EXTRAS: 68000 time: sub_C87E: swap, clr.w, swap, lsl.l, lsr.w, ori.w, swap, rts */
    return ((uint32_t)(0x4000u|(address&0x3fffu))<<16)|(uint32_t)(address>>14);
}
static S3kResult send_command(S3kVdp *v,uint32_t command) {
    TRY(s3k_vdp_control_write(v,(uint16_t)(command>>16)));
    return s3k_vdp_control_write(v,(uint16_t)command);
}
/* Plane_Map_To_VRAM_2: 128-cell plane, the row step is added to the command long. */
static S3kResult plane_map2(S3kVdp *v,const uint8_t *map,uint32_t command,unsigned columns,unsigned rows) {
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: Plane_Map_To_VRAM_2: lea, move.l */
    for (unsigned row=0;row<rows;row++) {
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
        TRY(send_command(v,command));
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: move.w */
        for (unsigned col=0;col<columns;col++) {
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
            TRY(s3k_vdp_data_write(v,s3k_be16(map)));map+=2;
            cpu_time(col+1u<columns?10:14);                                         /* TONGARA-EXTRAS: 68000 time: dbf */
        }
        cpu_time(8,row+1u<rows?10:14);                                              /* TONGARA-EXTRAS: 68000 time: add.l, dbf */
        command+=UINT32_C(0x100)<<16;
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static S3kResult plane_map2_rom(S3kVdp *v,uint32_t source,uint16_t vram,unsigned columns,unsigned rows) {
    const uint8_t *p;TRY(rom_at(v->memory,source,(size_t)columns*rows*2u,&p));
    uint32_t command=vram_command(vram);
    cpu_time(4,4,20);                                                               /* TONGARA-EXTRAS: 68000 time: moveq, moveq, jsr Plane_Map_To_VRAM_2 (after sub_C87E) */
    return plane_map2(v,p,command,columns,rows);
}
/* sub_D9F4: write a $FF terminated string as tiles; *source ends after the terminator. */
static S3kResult draw_text(S3kVdp *v,uint32_t *source,uint16_t vram) {
    S3kMemory *m=v->memory;
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: sub_D9F4: lea, jsr sub_C87E */
    uint32_t command=vram_command(vram);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
    TRY(send_command(v,command));
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: move.w, moveq */
    const uint16_t base=0x8000u|0x2000u|(TILE_SAVE_TEXT-0x10u);           /* make_art_tile(ArtTile_Save_Text-$10,1,1) */
    for (;;) {
        const uint8_t *p;TRY(rom_at(m,(*source)++,1,&p));
        cpu_time(8,*p?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: loc_DA08: move.b, bne.s */
        if (!*p) cpu_time(12);                                                      /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
        if (!*p) {TRY(s3k_vdp_data_write(v,0x8000));
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.s */
            continue;}
        cpu_time((*p&128u)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_DA12: bmi.s */
        if (*p&128u) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_DA1C: rts */
        if (*p&128u) return S3K_OK;
        cpu_time(4,4,8);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w to the VDP */
        TRY(s3k_vdp_data_write(v,(uint16_t)(base+*p)));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
    }
}
static uint16_t rol16(uint16_t v,unsigned n) {return (uint16_t)((v<<n)|(v>>(16u-n)));}
/* sub_DA1E */
void s3k_save_decode_emeralds(S3kMemory *m,uint16_t d0,uint16_t *chaos,uint16_t *super_emeralds) {
    uint8_t *a2=RAM(m,S3K_RAM_COLLECTED_EMERALDS);
    *RAM(m,S3K_RAM_EMERALDS_CONVERTED)=0;
    uint16_t d1=0,d2=0;
    cpu_time(16,4,4,4);                                                             /* TONGARA-EXTRAS: 68000 time: sub_DA1E: clr.b, moveq, moveq, moveq */
    for (unsigned i=0;i<7;i++) {
        d0=rol16(d0,2);uint16_t d4=(uint16_t)(d0&3u);*a2++=(uint8_t)d4;
        cpu_time(10,4,8,8,d4?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_DA28: rol.w, move.w, andi.w, move.b, beq.s */
        if (d4) cpu_time(4,8,d4==3?8:10);                                           /* TONGARA-EXTRAS: 68000 time: addq.w, cmpi.w, bne.s */
        if (d4==3) cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: addq.w */
        cpu_time(8,d4>=2?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_DA3E: cmpi.w, blo.s */
        if (d4>=2) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: st */
        cpu_time(i<6?10:14);                                                        /* TONGARA-EXTRAS: 68000 time: loc_DA48: dbf */
        if (d4) {d1++;if (d4==3) d2++;}
        if (d4>=2) *RAM(m,S3K_RAM_EMERALDS_CONVERTED)=255;
    }
    *chaos=d1;*super_emeralds=d2;
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
}
/* sub_CA14 */
S3kResult s3k_save_number_tiles(S3kMemory *m,uint8_t value) {
    uint8_t d0=value;uint16_t d1=0;int borrow;
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: sub_CA14: moveq */
    do {d1++;borrow=d0<10;d0=(uint8_t)(d0-10);
        cpu_time(4,8,borrow?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_CA16: addq.w, subi.b, bcc.s */
    } while (!borrow);
    d1--;d0=(uint8_t)(d0+10);
    d1=(uint16_t)(d1<<2);
    cpu_time(4,8,8,10,d1?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: subq.w, addi.b, lea, lsl.w, bne.s */
    if (!d1) cpu_time(4);                                                           /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(18,22,8,10,22,22,16);                                                  /* TONGARA-EXTRAS: 68000 time: loc_CA2E: move.w, move.w, andi.w, lsl.w, move.w, move.w, rts */
    if (!d1) d1=0x28;
    uint16_t t;
    TRY(rom_word(m,S3K_ROM_SS_LIFE_NUMS+d1,&t));wr16(m,S3K_RAM_UNK_EEEA,t);
    TRY(rom_word(m,S3K_ROM_SS_LIFE_NUMS+d1+2u,&t));wr16(m,S3K_RAM_UNK_EEEA+4u,t);
    uint16_t ones=(uint16_t)((uint16_t)d0<<2);
    TRY(rom_word(m,S3K_ROM_SS_LIFE_NUMS+ones,&t));wr16(m,S3K_RAM_UNK_EEEA+2u,t);
    TRY(rom_word(m,S3K_ROM_SS_LIFE_NUMS+ones+2u,&t));wr16(m,S3K_RAM_UNK_EEEA+6u,t);
    return S3K_OK;
}
/* sub_DA4E: d0 is the level index byte; a0 is the slot object ($34 = character). */
static S3kResult level_for_slot(Ctx *c,uint32_t a0,uint16_t d0,uint16_t *zone_act) {
    S3kMemory *m=c->m;
    cpu_time(16,rd16(m,a0+0x34)==3?8:10);                                           /* TONGARA-EXTRAS: 68000 time: sub_DA4E: cmpi.w, bne.s */
    if (rd16(m,a0+0x34)==3) cpu_time(8,(uint8_t)d0==0x0b?8:10);                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (rd16(m,a0+0x34)==3 && (uint8_t)d0==0x0b) cpu_time(8,10,16);                 /* TONGARA-EXTRAS: 68000 time: move.w, bra.s, rts */
    else cpu_time(8,4,14,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_DA62: andi.w, add.w, move.w, rts */
    if (rd16(m,a0+0x34)==3 && (uint8_t)d0==0x0b) {*zone_act=0x0a01;return S3K_OK;}
    return rom_word(m,S3K_ROM_SS_LEVEL_LIST+2u*(d0&0xfu),zone_act);
}
/* Load_Icon_Art (a0 slot object, d1 icon index, a1 save slot): queue the zone card art and load its palette. */
static S3kResult load_icon_art(Ctx *c,uint32_t a0,uint16_t d1) {
    S3kMemory *m=c->m;uint8_t *o=RAM(m,a0);uint16_t d0;uint16_t character=route_of(s3k_be16(o+0x34));uint8_t status=o[0x3b];
    if (s3k_be16(o+0x34)>=AMY_CHARACTER && (uint8_t)d1==o[0x3a] && o[0x3b] &&   /* AMY, METAL SONIC: their game clear cards */
        dcrsdk_amy_card(m,(uint16_t)((TILE_SAVE_MISC+0x31bu)*32u),s3k_be16(o+0x34)==METAL_CHARACTER,o[0x3b])) return S3K_OK;
    const uint8_t *palette;
    int same=(uint8_t)d1==o[0x3a];                                                  /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,same?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: Load_Icon_Art: cmp.b, bne.s */
    if (same) {                                                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,status?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (status) {                                                               /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,character<=1?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bls.s */
            if (character>1) cpu_time(16,status==3?10:8);                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if ((uint8_t)d1==o[0x3a] && status && !(character<=1 || status==3)) {      /* loc_D99C: finish-card art slot */
        cpu_time(4,16,character==3?10:8);                                           /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, beq.s */
        if (character!=3) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: addq.w */
        cpu_time(16,status==1?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_D992: cmpi.b, beq.s */
        if (status!=1) cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: addq.w */
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: loc_D99C: move.w, bra.s */
        d1=0xe;if (character!=3) d1=(uint16_t)(d1+2);
        if (status!=1) d1++;
        cpu_time(12,8);                                                             /* TONGARA-EXTRAS: 68000 time: loc_D9A6: move.l, move.w */
        cpu_mulu(0x8c0,4);                                                          /* TONGARA-EXTRAS: 68000 time: mulu.w */
        cpu_time(16,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: addi.l, move.w, jsr Add_To_DMA_Queue */
        uint16_t destination=(uint16_t)((TILE_SAVE_MISC+0x27du)*32u);
        int queued;TRY(s3k_dma_queue_add(m,0xff0000u+(uint32_t)d1*0x8c0u,destination,0x460,&queued));
        cpu_time(8,12,8,10);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, movea.l, lea, bra.s */
        d0=d1;TRY(rom_at(m,S3K_ROM_SS_PAL_ZONE_CARD+((uint32_t)d0<<5),0x20,&palette));
    } else if ((uint8_t)d1==o[0x3a] && status && (character<=1 || status==3)) {  /* loc_D9C8 */
        cpu_time(8,4,16,status==1?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_D9C8: lea, moveq, cmpi.b, beq.s */
        if (status!=1) {                                                            /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,16,status==2?10:8);                                          /* TONGARA-EXTRAS: 68000 time: addq.w, cmpi.b, beq.s */
            if (status!=2) cpu_time(4);                                             /* TONGARA-EXTRAS: 68000 time: addq.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        d0=0;if (status!=1) {d0++;if (status!=2) d0++;}
        TRY(rom_at(m,S3K_ROM_SS_PAL_FINISH_CARD+((uint32_t)d0<<5),0x20,&palette));
    } else {                                                                    /* loc_D9A2 */
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: loc_D9A2: move.w */
        cpu_time(12,8);                                                             /* TONGARA-EXTRAS: 68000 time: loc_D9A6: move.l, move.w */
        cpu_mulu(0x8c0,4);                                                          /* TONGARA-EXTRAS: 68000 time: mulu.w */
        cpu_time(16,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: addi.l, move.w, jsr Add_To_DMA_Queue */
        uint16_t destination=(uint16_t)((TILE_SAVE_MISC+0x31bu)*32u);
        int queued;TRY(s3k_dma_queue_add(m,0xff0000u+(uint32_t)d1*0x8c0u,destination,0x460,&queued));
        cpu_time(8,12,8,10);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, movea.l, lea, bra.s */
        d0=d1;TRY(rom_at(m,S3K_ROM_SS_PAL_ZONE_CARD+((uint32_t)d0<<5),0x20,&palette));
    }
    cpu_time(16,8,8,4);                                                             /* TONGARA-EXTRAS: 68000 time: loc_D9E2: lsl.w, adda.w, lea, moveq */
    for (unsigned i=0;i<8u;i++) cpu_time(20,i<7u?10:14);                            /* TONGARA-EXTRAS: 68000 time: loc_D9EC: move.l, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    memcpy(RAM(m,S3K_RAM_NORMAL_PALETTE_LINE_4),palette,0x20);
    return S3K_OK;
}

/* ---- objects -------------------------------------------------------------- */
/* TONGARA-EXTRAS: WIDESCREEN. With the picture widened, the view is held so
 * that NO SAVE sits at the left edge of the screen and DELETE at the right, as
 * they do in 4:3, and the ends of the row never show past them. Only what is
 * drawn moves: the camera the selector keeps, and so its logic and timing,
 * are the game's own. Without widescreen the shift is always 0. */
#define WIDE_VIEW_MAX 0x2c0                                   /* the selector's own camera range */
static int view_shift(S3kMemory *m) {
#if S3K_TONGARA_EXTRAS
    int margin=(int)dcrsdk_view_margin(m);
    if (!margin) return 0;
    int camera=s3k_signed16(rd16(m,S3K_RAM_CAMERA_COPY));
    if (camera<margin) return margin-camera;
    if (camera>WIDE_VIEW_MAX-margin) return WIDE_VIEW_MAX-margin-camera;
#else
    (void)m;
#endif
    return 0;
}
static uint16_t view_camera(S3kMemory *m) {return (uint16_t)(rd16(m,S3K_RAM_CAMERA_COPY)+view_shift(m));}
/* Set_ChildSprites */
static S3kResult set_child_sprites(Ctx *c,uint32_t a0) {
    S3kMemory *m=c->m;uint8_t *o=RAM(m,a0);
    uint16_t d0=(uint16_t)(s3k_be16(o+O_X_COPY)-view_camera(m)),d1=s3k_be16(o+O_Y);
    s3k_put16(o+O_X,d0);s3k_put16(o+O_SUB2_X,d0);s3k_put16(o+O_SUB2_Y,d1);
    s3k_put16(o+O_SUB3_X,d0);s3k_put16(o+O_SUB3_Y,d1);
    cpu_time(12,12,12,12,12,12,12,12,16,o[O_SUB2_FRAME]==0x1a?8:10);                /* TONGARA-EXTRAS: 68000 time: Set_ChildSprites: move.w, sub.w, move.w, move.w, move.w, move.w, move.w, move.w, cmpi.b, bne.s */
    if (o[O_SUB2_FRAME]==0x1a) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: subq.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_D6CA: jmp Draw_Sprite */
    if (o[O_SUB2_FRAME]==0x1a) s3k_put16(o+O_SUB2_Y,(uint16_t)(d1-8u));
    return s3k_draw_sprite(m,a0);
}
static uint8_t frame_bit(S3kMemory *m,unsigned bit) {return (uint8_t)((RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]>>bit)&1u);}
static uint8_t pressed(S3kMemory *m) {return *RAM(m,S3K_RAM_CTRL_1_PRESSED);}
static void clear_new_game_state(S3kMemory *m) {
    cpu_time(16,16,16,16,24,16,16,24,16);                                           /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, clr.w, clr.w, clr.l, clr.w, clr.b, clr.l, clr.b */
    wr16(m,S3K_RAM_ZONE_ACT,0);wr16(m,S3K_RAM_APPARENT_ZONE_AND_ACT,0);wr16(m,S3K_RAM_CURRENT_SPECIAL_STAGE,0);
    wr16(m,S3K_RAM_EMERALD_COUNTS,0);wr32(m,S3K_RAM_COLLECTED_EMERALDS,0);wr16(m,S3K_RAM_COLLECTED_EMERALDS+4u,0);
    *RAM(m,S3K_RAM_COLLECTED_EMERALDS+6u)=0;wr32(m,S3K_RAM_COLLECTED_SPECIAL_RINGS,0);*RAM(m,S3K_RAM_EMERALDS_CONVERTED)=0;
}
/* Obj_SaveScreen_Selector, entry at loc_D1FA when `initialize` is 0 */
static S3kResult selector(Ctx *c,uint32_t a0,int initialize) {
    S3kMemory *m=c->m;uint8_t *o=RAM(m,a0);
    if (initialize) {
        uint16_t d0=0xa8,d1=0;unsigned entry=*RAM(m,S3K_RAM_DATASELECT_ENTRY);
        cpu_time(8,4,4,12,4,entry?8:10);                                            /* TONGARA-EXTRAS: 68000 time: Obj_SaveScreen_Selector: move.w, moveq, moveq, move.b, subq.w, bcs.s */
        for (unsigned i=0;i<entry;i++) {                                          /* loc_D1C6 */
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: loc_D1C6: moveq */
            for (unsigned k=0;k<13;k++) {
                int fits=(uint16_t)(d0+8)<=0x120;                                   /* TONGARA-EXTRAS: 68000 time */
                int fits2=(uint16_t)(d1+8)<=0x2c0;                                  /* TONGARA-EXTRAS: 68000 time */
                cpu_time(4,8,fits?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_D1C8: addq.w, cmpi.w, bls.s */
                if (!fits) cpu_time(4,4,8,fits2?10:8);                              /* TONGARA-EXTRAS: 68000 time: subq.w, addq.w, cmpi.w, bls.s */
                if (!fits && !fits2) cpu_time(4,4);                                 /* TONGARA-EXTRAS: 68000 time: subq.w, addq.w */
                cpu_time(k<12?10:14);                                               /* TONGARA-EXTRAS: 68000 time: loc_D1DE: dbf */
                d0=(uint16_t)(d0+8);
                if (d0<=0x120) continue;
                d0=(uint16_t)(d0-8);d1=(uint16_t)(d1+8);
                if (d1<=0x2c0) continue;
                d1=(uint16_t)(d1-8);d0=(uint16_t)(d0+8);
            }
            cpu_time(i+1u<entry?10:14);                                             /* TONGARA-EXTRAS: 68000 time: dbf */
        }
        cpu_time(12,12,4,12,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_D1E6: move.w, move.w, neg.w, move.w, move.l */
        s3k_put16(o+O_X_COPY,d0);wr16(m,S3K_RAM_CAMERA_COPY,d1);wr16(m,S3K_RAM_H_SCROLL+2u,(uint16_t)(0u-view_camera(m)));
        s3k_put32(o,S3K_ROM_SS_SELECTOR_MAIN);
    }
    int center=0;                                                                  /* reach loc_D2CE */
    cpu_time(12,rd16(m,EVENTS_BG_12)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_D1FA: tst.w, bne.s */
    if (!rd16(m,EVENTS_BG_12)) cpu_time(16,(pressed(m)&BTN_B)?8:10);                /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (!rd16(m,EVENTS_BG_12) && (pressed(m)&BTN_B)) cpu_time(16,10);               /* TONGARA-EXTRAS: 68000 time: move.b, bra.w */
    if (rd16(m,EVENTS_BG_12) || !(pressed(m)&BTN_B)) cpu_time(12,rd16(m,EVENTS_BG_10)?10:12);/* TONGARA-EXTRAS: 68000 time: loc_D212: tst.w, bne.w */
    if ((rd16(m,EVENTS_BG_12) || !(pressed(m)&BTN_B)) && !rd16(m,EVENTS_BG_10)) cpu_time(12,s3k_be16(o+0x30)?10:8);/* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!rd16(m,EVENTS_BG_12) && (pressed(m)&BTN_B)) {
        *RAM(m,S3K_RAM_GAME_MODE)=S3K_MODE_TITLE_SCREEN;center=1;
    }
    if (!center && rd16(m,EVENTS_BG_10)) center=1;
    if (!center && !s3k_be16(o+0x30)) {
        uint16_t d0=0;uint8_t *entry=RAM(m,S3K_RAM_DATASELECT_ENTRY);
        int bg12=rd16(m,EVENTS_BG_12)!=0;                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,16,(pressed(m)&BTN_LEFT)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: moveq, btst, beq.s */
        if (pressed(m)&BTN_LEFT) {
            cpu_time(12,bg12?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
            if (bg12) cpu_time(16,*entry==1?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
            if (!(bg12 && *entry==1)) cpu_time(12,*entry?8:10);                     /* TONGARA-EXTRAS: 68000 time: loc_D238: tst.b, beq.s */
            if (!(rd16(m,EVENTS_BG_12) && *entry==1) && *entry) {
                cpu_time(16,4,12,bg12?8:10);                                        /* TONGARA-EXTRAS: 68000 time: subq.b, moveq, tst.w, beq.s */
                if (bg12) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: moveq */
                cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_D24C: jsr Play_SFX */
                (*entry)--;TRY(sfx(c,rd16(m,EVENTS_BG_12)?SFX_SMALL_BUMPERS:SFX_SLOT_MACHINE));d0=(uint16_t)-8;
                cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: moveq */
            }
        }
        cpu_time(16,(pressed(m)&BTN_RIGHT)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_D254: btst, beq.s */
        if (pressed(m)&BTN_RIGHT) cpu_time(16,*entry==9?10:8);                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if ((pressed(m)&BTN_RIGHT) && *entry!=9) {
            cpu_time(16,4,12,bg12?8:10);                                            /* TONGARA-EXTRAS: 68000 time: addq.b, moveq, tst.w, beq.s */
            if (bg12) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: moveq */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_D272: jsr Play_SFX */
            (*entry)++;TRY(sfx(c,rd16(m,EVENTS_BG_12)?SFX_SMALL_BUMPERS:SFX_SLOT_MACHINE));d0=8;
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: moveq */
        }
        cpu_time(12,d0?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_D27A: move.w, beq.s */
        if (d0) cpu_time(16,10);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
        else cpu_time(10);                                                          /* TONGARA-EXTRAS: 68000 time: loc_D288: bra.s */
        s3k_put16(o+0x2e,d0);
        if (!d0) center=1;else s3k_put16(o+0x30,0x0d);
    }
    if (!center) {                                                                 /* loc_D28A */
        uint16_t d0=s3k_be16(o+O_X_COPY),d1=rd16(m,S3K_RAM_CAMERA_COPY),d2=s3k_be16(o+0x2e);
        cpu_time(12,12,12,(d2&0x8000u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_D28A: move.w, move.w, move.w, bmi.s */
        if (!(d2&0x8000u)) {
            int fits=(uint16_t)(d0+d2)<=0x120;                                      /* TONGARA-EXTRAS: 68000 time */
            int fits2=(uint16_t)(d1+d2)<=0x2c0;                                     /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,8,fits?10:8);                                                /* TONGARA-EXTRAS: 68000 time: add.w, cmpi.w, bls.s */
            if (!fits) cpu_time(4,4,8,fits2?10:8);                                  /* TONGARA-EXTRAS: 68000 time: sub.w, add.w, cmpi.w, bls.s */
            if (!fits && !fits2) cpu_time(4,4,10);                                  /* TONGARA-EXTRAS: 68000 time: sub.w, add.w, bra.s */
            d0=(uint16_t)(d0+d2);
            if (!(d0<=0x120)) {
                d0=(uint16_t)(d0-d2);d1=(uint16_t)(d1+d2);
                if (!(d1<=0x2c0)) {d1=(uint16_t)(d1-d2);d0=(uint16_t)(d0+d2);}
            }
        } else {
            int fits=(uint16_t)(d0+d2)>=0x120;                                      /* TONGARA-EXTRAS: 68000 time */
            int fits2=!((uint16_t)(d1+d2)&0x8000u);                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,8,fits?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_D2B0: add.w, cmpi.w, bhs.s */
            if (!fits) cpu_time(4,4,fits2?10:8);                                    /* TONGARA-EXTRAS: 68000 time: sub.w, add.w, bpl.s */
            if (!fits && !fits2) cpu_time(4,4);                                     /* TONGARA-EXTRAS: 68000 time: sub.w, add.w */
            d0=(uint16_t)(d0+d2);
            if (!(d0>=0x120)) {
                d0=(uint16_t)(d0-d2);d1=(uint16_t)(d1+d2);
                if (d1&0x8000u) {d1=(uint16_t)(d1-d2);d0=(uint16_t)(d0+d2);}
            }
        }
        s3k_put16(o+O_X_COPY,d0);wr16(m,S3K_RAM_CAMERA_COPY,d1);s3k_put16(o+0x30,(uint16_t)(s3k_be16(o+0x30)-1u));
        cpu_time(12,12,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_D2C2: move.w, move.w, subq.w */
    }
    uint8_t entry=*RAM(m,S3K_RAM_DATASELECT_ENTRY);                                /* loc_D2CE */
    cpu_time(4,12,entry?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_D2CE: moveq, move.b, beq.s */
    if (entry) {                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,8,entry==9?10:8);                                                /* TONGARA-EXTRAS: 68000 time: neg.w, cmpi.b, beq.s */
        if (entry!=9) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: moveq */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    uint16_t d2=8;
    if (entry) {d2=(uint16_t)-8;if (entry!=9) d2=0;}
    d2=(uint16_t)(d2+s3k_be16(o+O_X_COPY));s3k_put16(o+O_X,(uint16_t)(d2-view_shift(m)));   /* TONGARA-EXTRAS: WIDESCREEN view */
    cpu_time(12,12,4,8,d2<0xf0?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_D2E0: add.w, move.w, moveq, cmpi.w, blo.s */
    if (d2>=0xf0) {                                                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,d2>0x148?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhi.s */
        if (d2<=0x148) cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: moveq */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,16,(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&4u)?8:10);                /* TONGARA-EXTRAS: 68000 time: loc_D2F8: move.b, btst, beq.s */
    if (!(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&4u)) cpu_time(16);                  /* TONGARA-EXTRAS: 68000 time: locret_D30A: rts */
    else cpu_time(12);                                                              /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    o[O_FRAME]=(d2<0xf0 || d2>0x148)?2:1;
    if (!(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&4u)) return S3K_OK;
    return s3k_draw_sprite(m,a0);
}
/* sub_D6D0: cycle the character with left/right (bits 0/1 here: up/down shift), returns the new d0. */
static S3kResult player_cycle(Ctx *c,uint16_t d0,uint16_t *result) {
    S3kMemory *m=c->m;uint8_t d2=0;
    cpu_time(4,12,rd16(m,PLAYER_2_30)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: sub_D6D0: moveq, tst.w, bne.s */
    if (!rd16(m,PLAYER_2_30)) {
        uint8_t buttons=pressed(m);
        cpu_time(12,8,(buttons&1u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.b, lsr.w, bcc.s */
        if (buttons&1u) {                                                           /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,4,8,(uint16_t)(d0+1)<=3?10:8);                               /* TONGARA-EXTRAS: 68000 time: moveq, addq.w, cmpi.w, bls.s */
            if ((uint16_t)(d0+1)>3) cpu_time(4,10);                                 /* TONGARA-EXTRAS: 68000 time: moveq, bra.s */
        } else {                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,(buttons&2u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_D6EE: lsr.w, bcc.s */
            if (buttons&2u) {                                                       /* TONGARA-EXTRAS: 68000 time */
                cpu_time(4,4,((uint16_t)(d0-1)&0x8000u)?8:10);                      /* TONGARA-EXTRAS: 68000 time: moveq, subq.w, bpl.s */
                if ((uint16_t)(d0-1)&0x8000u) cpu_time(4);                          /* TONGARA-EXTRAS: 68000 time: moveq */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (buttons&1u) {d2=SFX_SWITCH;d0=next_character(m,d0,1);}                  /* AMY, METAL SONIC: whichever are on */
        else if (buttons&2u) {d2=SFX_SWITCH;d0=next_character(m,d0,-1);}
    }
    cpu_time(4,d2?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_D6FA: tst.w, beq.s */
    if (d2) cpu_time(12,4,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.l, jsr Play_SFX */
    if (d2) TRY(sfx(c,d2));
    if (d2) cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_D70A: rts */

    *result=d0;return S3K_OK;
}
/* Obj_SaveScreen_NoSave_Slot */
static S3kResult nosave_slot(Ctx *c,uint32_t a0) {
    S3kMemory *m=c->m;uint8_t *o=RAM(m,a0);
    o[O_SUB2_FRAME]=0x0f;
    uint16_t d0=rd16(m,S3K_RAM_DATASELECT_NOSAVE_PLAYER);o[O_FRAME]=char_frame(d0);
    int hide=*RAM(m,S3K_RAM_DATASELECT_ENTRY)!=0 || (rd16(m,PLAYER_2_CTRL)|rd16(m,EVENTS_BG_12))!=0;
    cpu_time(16,12,4,12,12,*RAM(m,S3K_RAM_DATASELECT_ENTRY)?10:8);                  /* TONGARA-EXTRAS: 68000 time: Obj_SaveScreen_NoSave_Slot: move.b, move.w, addq.w, move.b, tst.b, bne.s */
    if (!*RAM(m,S3K_RAM_DATASELECT_ENTRY)) cpu_time(12,12,hide?10:8);               /* TONGARA-EXTRAS: 68000 time: move.w, or.w, bne.s */
    if (!hide) {
        cpu_time(12,8,(pressed(m)&BTN_ACS)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, beq.s */
        if (pressed(m)&BTN_ACS) {
            cpu_time(16,20);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
            *RAM(m,S3K_RAM_GAME_MODE)=S3K_MODE_LEVEL;
            start_as(m,rd16(m,S3K_RAM_DATASELECT_NOSAVE_PLAYER));
            clear_new_game_state(m);
            cpu_time(24,20);                                                        /* TONGARA-EXTRAS: 68000 time: clr.l, jsr Set_Lives_and_Continues */
            wr32(m,S3K_RAM_SAVE_POINTER,0);
            s3k_set_lives_and_continues(m);
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
            return s3k_draw_sprite(m,a0);
        }
        cpu_time(12,18);                                                            /* TONGARA-EXTRAS: 68000 time: loc_D376: move.w, jsr sub_D6D0 */
        TRY(player_cycle(c,rd16(m,S3K_RAM_DATASELECT_NOSAVE_PLAYER),&d0));         /* loc_D376 */
        wr16(m,S3K_RAM_DATASELECT_NOSAVE_PLAYER,d0);
        cpu_time(12,4,12,16,16,frame_bit(m,4)?10:8);                                /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, move.b, move.w, btst, bne.s */
        if (frame_bit(m,4)) cpu_time(10);                                           /* TONGARA-EXTRAS: 68000 time: loc_D39A: bra.w Set_ChildSprites */
        o[O_FRAME]=char_frame(d0);s3k_put16(o+O_CHILDREN,1);
        if (frame_bit(m,4)) return set_child_sprites(c,a0);
    }
    cpu_time(16,10);                                                                /* TONGARA-EXTRAS: 68000 time: loc_D396: clr.w, bra.w Set_ChildSprites */
    s3k_put16(o+O_CHILDREN,0);                                                      /* loc_D396 */
    return set_child_sprites(c,a0);
}
/* loc_D42C: Save slot main */
static S3kResult save_slot_icons(Ctx *c,uint32_t a0,uint32_t a1);
static S3kResult save_slot_main(Ctx *c,uint32_t a0) {
    S3kMemory *m=c->m;uint8_t *o=RAM(m,a0);
    s3k_put16(o+O_CHILDREN,0);
    uint32_t a1=s3k_be32(o+0x30);
    uint8_t d0=(uint8_t)(*RAM(m,S3K_RAM_DATASELECT_ENTRY)-1u);
    cpu_time(16,16,12,4,12,d0==o[0x2e]?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_D42C: clr.w, movea.l, move.b, subq.b, cmp.b, beq.s */
    if (d0==o[0x2e]) return save_slot_icons(c,a0,a1);
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, clr.w */
    cpu_time(12,4,12,10);                                                           /* TONGARA-EXTRAS: 68000 time: loc_D44A: move.w, addq.w, move.b, bra.w Set_ChildSprites */
    o[0x37]=RAM(m,a1)[3];s3k_put16(o+0x38,0);
    o[O_FRAME]=char_frame(s3k_be16(o+0x34));                                       /* loc_D44A */
    return set_child_sprites(c,a0);
}
static S3kResult save_slot_icons(Ctx *c,uint32_t a0,uint32_t a1) {
    S3kMemory *m=c->m;uint8_t *o=RAM(m,a0),*s=RAM(m,a1);
#define SHOW_FRAME() do { o[O_FRAME]=char_frame(s3k_be16(o+0x34));return set_child_sprites(c,a0); } while (0)
    int hidden=(rd16(m,PLAYER_2_CTRL)|rd16(m,EVENTS_BG_12))!=0;                     /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,(s[0]&128u)?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: Load_Level_Icons: tst.b, bmi.w */
    if (s[0]&128u) {                                                                  /* loc_D5FE: empty slot */
        cpu_time(16,16,12,12,hidden?10:12);                                         /* TONGARA-EXTRAS: 68000 time: loc_D5FE: move.b, clr.b, move.w, or.w, bne.w */
        if (hidden) cpu_time(12,4,12,10);                                           /* TONGARA-EXTRAS: 68000 time: loc_D44A: move.w, addq.w, move.b, bra.w Set_ChildSprites */
        o[O_SUB2_FRAME]=0x0f;o[O_SUB3_FRAME]=0;
        if (rd16(m,PLAYER_2_CTRL)|rd16(m,EVENTS_BG_12)) SHOW_FRAME();
        cpu_time(12,8,(pressed(m)&BTN_ACS)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, beq.s */
        if (pressed(m)&BTN_ACS) {
            cpu_time(16,20,24,16,12,12,14,12);                                      /* TONGARA-EXTRAS: 68000 time: move.b, clr.l, clr.l, move.w, move.w, move.w, lsl.b, move.b */
            *RAM(m,S3K_RAM_GAME_MODE)=S3K_MODE_LEVEL;
            s3k_put32(s,0);s3k_put32(s+4,0);s3k_put16(s+8,0x300);
            uint16_t d0=s3k_be16(o+0x34);start_as(m,d0);s[2]=(uint8_t)(d0<<4);
            clear_new_game_state(m);
            cpu_time(16,20);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, jsr Set_Lives_and_Continues */
            wr32(m,S3K_RAM_SAVE_POINTER,a1);s3k_set_lives_and_continues(m);
            cpu_time(16,18);                                                        /* TONGARA-EXTRAS: 68000 time: st, jsr Write_SaveGame */
            *RAM(m,S3K_RAM_SRAM_MASK_INTERRUPTS)=255;TRY(s3k_write_save_game(m,c->store));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
            return s3k_draw_sprite(m,a0);
        }
        cpu_time(12,18);                                                            /* TONGARA-EXTRAS: 68000 time: loc_D67A: move.w, jsr sub_D6D0 */
        uint16_t d0=s3k_be16(o+0x34);                                                  /* loc_D67A */
        TRY(player_cycle(c,d0,&d0));s3k_put16(o+0x34,d0);
        cpu_time(12,4,12,16,16,frame_bit(m,4)?10:8);                                /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, move.b, move.w, btst, bne.s Set_ChildSprites */
        if (!frame_bit(m,4)) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: clr.w */
        o[O_FRAME]=char_frame(d0);s3k_put16(o+O_CHILDREN,1);
        if (!frame_bit(m,4)) s3k_put16(o+O_CHILDREN,0);
        return set_child_sprites(c,a0);
    }
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr Load_Icon_Art */
    uint16_t d1=s3k_be16(o+0x36);
    TRY(load_icon_art(c,a0,d1));
    o[O_SUB3_FRAME]=0x17;
    d1=s3k_be16(o+0x36);
    {
        int same=(uint8_t)d1==o[0x3a];uint8_t status=o[0x3b];                       /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,12,12,same?8:10);                                               /* TONGARA-EXTRAS: 68000 time: move.b, move.w, cmp.b, bne.s */
        if (same) {                                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,status?8:10);                                               /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
            if (status) {                                                           /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,8,status==1?10:8);                                      /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, beq.s */
                if (status!=1) cpu_time(16,8,status==2?10:8);                       /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, beq.s */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if (status>2) cpu_time(16,10);                                          /* TONGARA-EXTRAS: 68000 time: addq.b, bra.s */
            if (status==1 || status==2) {                                           /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,route_of(s3k_be16(o+0x34))<=1?10:8);                              /* TONGARA-EXTRAS: 68000 time: loc_D496: cmpi.w, bls.s */
                if (route_of(s3k_be16(o+0x34))>1) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: move.b */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,s3k_be16(o+0x38)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_D4A4: tst.w, bne.s */
        if (!s3k_be16(o+0x38)) {                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,status?12:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
            if (status) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: st */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }
    if ((uint8_t)d1==o[0x3a] && o[0x3b]) {
        uint8_t d0=o[0x3b];
        o[O_SUB3_FRAME]++;
        if (d0==1) {if (route_of(s3k_be16(o+0x34))>1) o[O_SUB3_FRAME]=0x23;}
        else {
            o[O_SUB3_FRAME]++;
            if (d0==2) {if (route_of(s3k_be16(o+0x34))>1) o[O_SUB3_FRAME]=0x23;}
            else o[O_SUB3_FRAME]=(uint8_t)(o[O_SUB3_FRAME]+2u);
        }
    }
    if (s3k_be16(o+0x34)>=AMY_CHARACTER && (uint8_t)s3k_be16(o+0x36)==o[0x3a] && o[0x3b]) o[O_SUB3_FRAME]=0x17;   /* AMY, METAL SONIC: the card sits where the zone card does */
    int blink_gate=0;                                                                  /* choose loc_D534 vs loc_D4B6 */
    if (!s3k_be16(o+0x38)) {                                                           /* loc_D4A4 */
        if (!o[0x3b]) blink_gate=1;else o[0x38]=255;
    }
    if (!blink_gate) {
        cpu_time(12,rd16(m,PLAYER_2_CTRL)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_D4B6: tst.w, bne.s */
        if (rd16(m,PLAYER_2_CTRL)) cpu_time(12,4,12,10);                            /* TONGARA-EXTRAS: 68000 time: loc_D44A: move.w, addq.w, move.b, bra.w Set_ChildSprites */
        if (rd16(m,PLAYER_2_CTRL)) SHOW_FRAME();                                         /* loc_D4B6 */
        cpu_time(12,rd16(m,EVENTS_BG_12)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (rd16(m,EVENTS_BG_12)) cpu_time(16,16,10,12,4,12,10);                    /* TONGARA-EXTRAS: 68000 time: clr.b, move.w, bra.w, loc_D44A: move.w, addq.w, move.b, bra.w Set_ChildSprites */
        if (rd16(m,EVENTS_BG_12)) {o[O_SUB2_FRAME]=0;s3k_put16(o+O_CHILDREN,2);SHOW_FRAME();}
        uint16_t d6=0x0b;                                                               /* loc_D4D0 */
        cpu_time(4,16,route_of(s3k_be16(o+0x34))==3?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_D4D0: moveq, cmpi.w, beq.s */
        if (route_of(s3k_be16(o+0x34))!=3) {                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,16,route_of(s3k_be16(o+0x34))==2?10:8);                                /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, beq.s */
            if (route_of(s3k_be16(o+0x34))!=2) {                                              /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,o[0x3b]<2?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
                if (o[0x3b]>=2) cpu_time(4);                                        /* TONGARA-EXTRAS: 68000 time: moveq */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (route_of(s3k_be16(o+0x34))!=3) {
            d6=0x0c;
            if (route_of(s3k_be16(o+0x34))!=2 && o[0x3b]>=2) d6=0x0d;
        }
        uint8_t d2=0,buttons=pressed(m);d1=s3k_be16(o+0x36);
        cpu_time(4,12,12,10,(buttons&BTN_DOWN)?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_D4EE: moveq, move.w, move.b, btst, beq.s */
        if (buttons&BTN_DOWN) {                                                     /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,4,((uint16_t)(d1-1u)&0x8000u)?8:10);                         /* TONGARA-EXTRAS: 68000 time: moveq, subq.w, bpl.s */
            if ((uint16_t)(d1-1u)&0x8000u) cpu_time(4,10);                          /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
        } else {                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(10,(buttons&BTN_UP)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_D508: btst, beq.s */
            if (buttons&BTN_UP) {                                                   /* TONGARA-EXTRAS: 68000 time */
                cpu_time(4,4,4,(uint16_t)(d1+1u)<=d6?10:8);                         /* TONGARA-EXTRAS: 68000 time: moveq, addq.w, cmp.w, bls.s */
                if ((uint16_t)(d1+1u)>d6) cpu_time(4);                              /* TONGARA-EXTRAS: 68000 time: moveq */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_D518: move.w, move.l, jsr Play_SFX */
        if (buttons&BTN_DOWN) {d2=SFX_SWITCH;d1=(uint16_t)(d1-1u);if (d1&0x8000u) d1=d6;}
        else if (buttons&BTN_UP) {d2=SFX_SWITCH;d1=(uint16_t)(d1+1u);if (d1>d6) d1=0;}
        s3k_put16(o+0x36,d1);TRY(sfx(c,d2));
        cpu_time(16,16,frame_bit(m,4)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.b, btst, beq.s */
        if (frame_bit(m,4)) cpu_time(10);                                           /* TONGARA-EXTRAS: 68000 time: bra.s */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: loc_D53C: clr.b */
        o[O_SUB2_FRAME]=0x1a;
        if (!frame_bit(m,4)) o[O_SUB2_FRAME]=0;
    } else {
        cpu_time(12,rd16(m,PLAYER_2_CTRL)?10:12);                                   /* TONGARA-EXTRAS: 68000 time: loc_D534: tst.w, bne.w */
        if (rd16(m,PLAYER_2_CTRL)) cpu_time(12,4,12,10);                            /* TONGARA-EXTRAS: 68000 time: loc_D44A: move.w, addq.w, move.b, bra.w Set_ChildSprites */
        if (rd16(m,PLAYER_2_CTRL)) SHOW_FRAME();                                         /* loc_D534 */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: loc_D53C: clr.b */
        o[O_SUB2_FRAME]=0;
    }
    cpu_time(16,12,rd16(m,EVENTS_BG_12)?10:12);                                     /* TONGARA-EXTRAS: 68000 time: loc_D540: move.w, tst.w, bne.w */
    if (rd16(m,EVENTS_BG_12)) cpu_time(12,4,12,10);                                 /* TONGARA-EXTRAS: 68000 time: loc_D44A: move.w, addq.w, move.b, bra.w Set_ChildSprites */
    s3k_put16(o+O_CHILDREN,2);                                                         /* loc_D540 */
    if (rd16(m,EVENTS_BG_12)) SHOW_FRAME();
    cpu_time(12,8,(pressed(m)&BTN_ACS)?12:10);                                      /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, beq.w */
    if (!(pressed(m)&BTN_ACS)) cpu_time(12,4,12,10);                                /* TONGARA-EXTRAS: 68000 time: loc_D44A: move.w, addq.w, move.b, bra.w Set_ChildSprites */
    if (!(pressed(m)&BTN_ACS)) SHOW_FRAME();
    cpu_time(20,12,12,o[0x3b]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.b, tst.b, beq.s */
    wr16(m,S3K_RAM_COLLECTED_SPECIAL_RINGS+2u,s3k_be16(s+4));
    uint16_t d0=s[3];
    if (o[0x3b]) {
        d0=s3k_be16(o+0x36);
        cpu_time(12,12,(uint8_t)d0>=o[0x3a]?10:12);                                 /* TONGARA-EXTRAS: 68000 time: move.w, cmp.b, bhs.w */
        if ((uint8_t)d0>=o[0x3a]) cpu_time(12,4,12,10);                             /* TONGARA-EXTRAS: 68000 time: loc_D44A: move.w, addq.w, move.b, bra.w Set_ChildSprites */
        else cpu_time(24);                                                          /* TONGARA-EXTRAS: 68000 time: clr.l */
        if ((uint8_t)d0>=o[0x3a]) SHOW_FRAME();
        wr32(m,S3K_RAM_COLLECTED_SPECIAL_RINGS,0);
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_D57A: jsr sub_DA4E */
    uint16_t zone_act;TRY(level_for_slot(c,a0,d0,&zone_act));                           /* loc_D57A */
    cpu_time(12,12,4,12,14,12,12,8,12,12,8,18);                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, move.b, lsr.b, move.w, move.b, andi.b, move.b, move.w, lea, jsr sub_DA1E */
    wr16(m,S3K_RAM_ZONE_ACT,zone_act);wr16(m,S3K_RAM_APPARENT_ZONE_AND_ACT,zone_act);
    start_as(m,(uint16_t)(s[2]>>4));
    *RAM(m,S3K_RAM_CURRENT_SPECIAL_STAGE)=(uint8_t)(s[2]&0xfu);
    uint16_t chaos,super_emeralds;s3k_save_decode_emeralds(m,s3k_be16(s+6),&chaos,&super_emeralds);
    cpu_time(12,12,16,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.l, jsr Set_Lives_and_Continues */
    *RAM(m,S3K_RAM_CHAOS_EMERALDS)=(uint8_t)chaos;*RAM(m,S3K_RAM_SUPER_EMERALDS)=(uint8_t)super_emeralds;
    wr32(m,S3K_RAM_SAVE_POINTER,a1);s3k_set_lives_and_continues(m);
    uint8_t lives=s[8];
    cpu_time(12,lives?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
    if (lives) {                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,lives>=3?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if (lives<3) cpu_time(12,s[9]?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (!lives || (lives<3 && !s[9])) cpu_time(16,16,s[9]?10:8);                    /* TONGARA-EXTRAS: 68000 time: loc_D5CE: move.b, subq.b, bcc.s */
    if ((!lives || (lives<3 && !s[9])) && !s[9]) cpu_time(16);                      /* TONGARA-EXTRAS: 68000 time: clr.b */
    if (!lives || (lives<3 && !s[9])) {                                                  /* loc_D5CE */
        s[8]=3;int borrow=s[9]==0;s[9]=(uint8_t)(s[9]-1u);
        if (borrow) s[9]=0;
    }
    cpu_time(20,20,16,18);                                                          /* TONGARA-EXTRAS: 68000 time: loc_D5DE: move.b, move.b, st, jsr Write_SaveGame */
    *RAM(m,S3K_RAM_LIFE_COUNT)=s[8];*RAM(m,S3K_RAM_CONTINUE_COUNT)=s[9];                /* loc_D5DE */
    *RAM(m,S3K_RAM_SRAM_MASK_INTERRUPTS)=255;TRY(s3k_write_save_game(m,c->store));
    cpu_time(16,12);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, jmp Draw_Sprite */
    *RAM(m,S3K_RAM_GAME_MODE)=S3K_MODE_LEVEL;
    return s3k_draw_sprite(m,a0);
#undef SHOW_FRAME
}
/* Obj_SaveScreen_Save_Slot (init) */
static S3kResult save_slot(Ctx *c,uint32_t a0) {
    S3kMemory *m=c->m;uint8_t *o=RAM(m,a0);
    uint32_t a1;uint16_t counter;int found;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: Obj_SaveScreen_Save_Slot: jsr AllocateObjectAfterCurrent */
    TRY(s3k_allocate_object_after(m,a0,&a1,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (found) cpu_time(20,12);                                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_D3B0: moveq, move.b */
    cpu_mulu(0xa,4);                                                                /* TONGARA-EXTRAS: 68000 time: mulu.w */
    cpu_time(16,16,4,12,14,12,12,12,12,8,8,12,12,8,18);                             /* TONGARA-EXTRAS: 68000 time: addi.l, move.l, movea.l, move.b, lsr.b, move.b, move.b, move.b, move.b, move.b, andi.b, move.b, move.w, lea, jsr sub_DA1E */
    if (found) {s3k_put32(RAM(m,a1),S3K_ROM_SS_EMERALDS);s3k_put16(RAM(m,a1)+O_PARENT2,(uint16_t)a0);}
    uint32_t d0=(uint32_t)o[0x2e]*10u+S3K_RAM_SAVED_DATA;                               /* mulu.w #$A / addi.l */
    s3k_put32(o+0x30,d0);a1=d0;uint8_t *s=RAM(m,a1);
    o[0x35]=(uint8_t)(s[2]>>4);if (!character_offered(m,o[0x35])) o[0x35]=1;   /* AMY, METAL SONIC: Sonic with the option off */o[0x37]=s[3];o[0x3a]=s[3];o[0x3b]=(uint8_t)(s[0]&3u);
    uint16_t chaos,super_emeralds;s3k_save_decode_emeralds(m,s3k_be16(s+6),&chaos,&super_emeralds);
    cpu_time(12,12,12,s[9]?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.b, tst.b, bne.s */
    if (!s[9]) {                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,s[8]>=3?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if (s[8]<3) cpu_time(16,12,16,18);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.l, st, jsr Write_SaveGame */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    o[0x3c]=(uint8_t)chaos;o[0x3d]=(uint8_t)super_emeralds;
    if (!s[9] && s[8]<3) {
        s[8]=3;*RAM(m,S3K_RAM_SRAM_MASK_INTERRUPTS)=255;TRY(s3k_write_save_game(m,c->store));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: movea.l */
    }
    cpu_time(20,20,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_D41A: move.b, move.b, move.l */
    o[0x3e]=s[8];o[0x3f]=s[9];
    s3k_put32(o,S3K_ROM_SS_SAVE_SLOT_MAIN);
    return save_slot_main(c,a0);
}
/* Obj_SaveScreen_Emeralds */
static S3kResult emeralds(Ctx *c,uint32_t a0) {
    S3kMemory *m=c->m;uint8_t *o=RAM(m,a0);
    o[O_RENDER]=0x40;s3k_put16(o+O_ART,ART_SAVE_MISC);s3k_put32(o+O_MAPPINGS,dcrsdk_amy_ss_mappings(m));
    o[O_WIDTH]=0x40;s3k_put16(o+O_CHILDREN,7);
    uint32_t parent=0xffff0000u|s3k_be16(o+O_PARENT2);                                    /* movea.w sign-extends */
    uint8_t *p=RAM(m,parent);uint32_t a2=s3k_be32(p+0x30);
    uint16_t d4=s3k_be16(RAM(m,a2)+6),d0=s3k_be16(p+O_X),d1=s3k_be16(p+O_Y);
    s3k_put16(o+O_X,d0);s3k_put16(o+O_Y,d1);
    uint8_t *a1=o+O_SUB2_X;uint8_t d2=0x10;
    cpu_time(16,16,24,16,16,12,16,12,12,12,12,12,8,4,4);                            /* TONGARA-EXTRAS: 68000 time: Obj_SaveScreen_Emeralds: move.b, move.w, move.l, move.b, move.w, movea.w, movea.l, move.w, move.w, move.w, move.w, move.w, lea, moveq, moveq */
    for (unsigned i=0;i<7;i++,d2++,a1+=6) {
        a1[5]=0;uint8_t d6=0;
        d4=rol16(d4,2);uint16_t d5=(uint16_t)(d4&3u);
        cpu_time(16,4,10,4,8,d5?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_D750: clr.b, moveq, rol.w, move.w, andi.w, beq.s */
        if (d5) cpu_time(8,d5==3?8:10);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if (d5==3) cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: moveq */
        if (d5) cpu_time(4,8,12,12);                                                /* TONGARA-EXTRAS: 68000 time: loc_D768: add.b, move.w, move.w, move.b */
        cpu_time(4,8,i<6?10:14);                                                    /* TONGARA-EXTRAS: 68000 time: loc_D774: addq.w, addq.w, dbf */
        if (!d5) continue;
        if (d5==3) d6=0x0c;
        d6=(uint8_t)(d6+d2);
        if (amy_slots(m) && rd16(m,S3K_RAM_EMERALD_FLICKER)==2u) d6=dcrsdk_amy_emerald_frame(d6);   /* AMY: the next frame is the white one */
        s3k_put16(a1,d0);s3k_put16(a1+2,d1);a1[5]=d6;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* sub_D912 */
static void delete_animate(S3kMemory *m,uint32_t a0,const uint8_t *table) {
    uint8_t *o=RAM(m,a0);
    o[O_ANIM_TIMER]=(uint8_t)(o[O_ANIM_TIMER]-1u);
    cpu_time(16,(o[O_ANIM_TIMER]&128u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: sub_D912: subq.b, bpl.s */
    if (!(o[O_ANIM_TIMER]&128u)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_D938: rts */
    if (o[O_ANIM_TIMER]&128u) {
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        o[O_ANIM_TIMER]=5;
        for (;;) {
            uint8_t d0=o[O_ANIM_FRAME];o[O_ANIM_FRAME]++;d0=table[d0];
            cpu_time(4,12,16,14,(d0&128u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_D91E: moveq, move.b, addq.b, move.b, bpl.s */
            if (d0&128u) cpu_time(16,10);                                           /* TONGARA-EXTRAS: 68000 time: clr.b, bra.s */
            else cpu_time(12,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_D934: move.b, rts */
            if (!(d0&128u)) {o[O_FRAME]=d0;return;}
            o[O_ANIM_FRAME]=0;
        }
    }
}
/* sub_D94A */
static void delete_spin(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    o[0x25]=(uint8_t)(o[0x25]-1u);
    cpu_time(16,(o[0x25]&128u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: sub_D94A: subq.b, bpl.s */
    if (o[0x25]&128u) cpu_time(16,16,12,8,4,12);                                    /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, move.b, andi.b, addq.b, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_D968: rts */
    if (o[0x25]&128u) {
        o[0x25]=3;o[0x28]++;o[O_SUB2_FRAME]=(uint8_t)((o[0x28]&3u)+8u);
    }
}
/* Obj_SaveScreen_Delete_Save */
static S3kResult delete_save(Ctx *c,uint32_t a0) {
    S3kMemory *m=c->m;uint8_t *o=RAM(m,a0);const uint8_t *anim;
    TRY(rom_at(m,S3K_ROM_SS_DELETE_ANIM,15,&anim));
    unsigned routine=o[O_ROUTINE];
    if (routine>0x14u || (routine&3u)) return S3K_UNMAPPED;
    cpu_time(4,12,14,10);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_SaveScreen_Delete_Save: moveq, move.b, jmp, bra.w */
    if (routine==0) {                                                                  /* loc_D7A4 */
        cpu_time(16,16,16,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_D7A4: move.b, move.b, move.w, move.b, addq.b */
        o[O_RENDER]=0x40;o[O_WIDTH]=0x30;s3k_put16(o+O_CHILDREN,1);o[O_SUB2_FRAME]=8;o[O_ROUTINE]+=4u;routine=4;
    }
    if (routine==4) {                                                                  /* loc_D7C0 */
        int last=*RAM(m,S3K_RAM_DATASELECT_ENTRY)==9;                               /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,last?12:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_D7C0: cmpi.b, bne.w */
        if (last) cpu_time(12,8,(pressed(m)&BTN_ACS)?12:10);                        /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, beq.w */
        if (*RAM(m,S3K_RAM_DATASELECT_ENTRY)==9 && (pressed(m)&BTN_ACS)) {
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
            TRY(sfx(c,SFX_STARPOST));*RAM(m,EVENTS_BG_12)=255;o[O_ROUTINE]+=4u;
            cpu_time(16,16,10);                                                     /* TONGARA-EXTRAS: 68000 time: st, addq.b, bra.w */
        }
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_D8A0: bra.w Set_ChildSprites */
        return set_child_sprites(c,a0);
    }
    int confirm=0;                                                                     /* reach loc_D854 */
    if (routine==8) {                                                                  /* loc_D7EA */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_D7EA: jsr sub_D912 */
        delete_animate(m,a0,anim);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_D94A */
        delete_spin(m,a0);
        cpu_time(12,rd16(m,PLAYER_2_CTRL)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!rd16(m,PLAYER_2_CTRL)) {
            uint8_t buttons=pressed(m);
            cpu_time(12,10,(buttons&BTN_B)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: move.b, btst, bne.s */
            if (!(buttons&BTN_B)) {                                                 /* TONGARA-EXTRAS: 68000 time */
                cpu_time(8,(buttons&BTN_ACS)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: andi.w, beq.s */
                if (buttons&BTN_ACS) cpu_time(16,*RAM(m,S3K_RAM_DATASELECT_ENTRY)==9?10:8); /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if (buttons&BTN_B) confirm=1;
            else if (buttons&BTN_ACS) {
                if (*RAM(m,S3K_RAM_DATASELECT_ENTRY)==9) confirm=1;
                else {
                    cpu_time(4,12,4);                                               /* TONGARA-EXTRAS: 68000 time: moveq, move.b, subq.w */
                    cpu_mulu(0xa,4);                                                /* TONGARA-EXTRAS: 68000 time: mulu.w */
                    uint32_t slot=(uint32_t)(uint16_t)(*RAM(m,S3K_RAM_DATASELECT_ENTRY)-1u)*10u+S3K_RAM_SAVED_DATA;
                    s3k_put32(o+0x2e,slot);uint8_t flag;
                    TRY(s3k_read8(m,slot,&flag));                                /* entry 0 wraps into ROM, as on the 68000 */
                    cpu_time(16,16,4,8,(flag&128u)?10:8);                           /* TONGARA-EXTRAS: 68000 time: addi.l, move.l, movea.l, tst.b, bmi.s */
                    if (!(flag&128u)) cpu_time(4,20);                               /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
                    if (flag&128u) confirm=1;
                    else {TRY(sfx(c,SFX_STARPOST));*RAM(m,EVENTS_BG_10)=255;o[O_ROUTINE]+=8u;}
                    if (!(flag&128u)) cpu_time(16,16);                              /* TONGARA-EXTRAS: 68000 time: st, addq.b */
                }
            }
        }
        if (!confirm) {                                                                /* loc_D83C */
            cpu_time(12,12,12,20,12);                                               /* TONGARA-EXTRAS: 68000 time: loc_D83C: move.w, move.w, move.w, move.w, jmp Draw_Sprite */
            uint16_t d0=rd16(m,PLAYER_2_X);s3k_put16(o+O_X,d0);s3k_put16(o+O_SUB2_X,d0);
            s3k_put16(o+O_SUB2_Y,s3k_be16(o+O_Y));return s3k_draw_sprite(m,a0);
        }
    } else if (routine==0xc) {                                                         /* loc_D884 */
        cpu_time(16,12,8,s3k_be16(o+O_X_COPY)>=0x448?8:10);                         /* TONGARA-EXTRAS: 68000 time: loc_D884: clr.w, move.w, cmpi.w, blo.s */
        if (s3k_be16(o+O_X_COPY)>=0x448) cpu_time(16,10);                           /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
        else cpu_time(4,12);                                                        /* TONGARA-EXTRAS: 68000 time: loc_D89A: addq.w, move.w */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_D8A0: bra.w Set_ChildSprites */
        wr16(m,EVENTS_BG_12,0);uint16_t d0=s3k_be16(o+O_X_COPY);
        if (d0>=0x448) o[O_ROUTINE]=4;else s3k_put16(o+O_X_COPY,(uint16_t)(d0+8u));
        return set_child_sprites(c,a0);
    } else if (routine==0x10) {                                                        /* loc_D8A4 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_D8A4: jsr sub_D912 */
        delete_animate(m,a0,anim);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_D94A */
        delete_spin(m,a0);
        cpu_time(16,o[O_SUB2_FRAME]==0x0b?8:10);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (o[O_SUB2_FRAME]==0x0b) cpu_time(16,16);                                 /* TONGARA-EXTRAS: 68000 time: move.b, addq.b */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_D8BE: jmp Draw_Sprite */
        if (o[O_SUB2_FRAME]==0x0b) {o[O_SUB2_FRAME]=0x0c;o[O_ROUTINE]+=4u;}
        return s3k_draw_sprite(m,a0);
    } else {                                                                           /* loc_D8C4 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_D8C4: jsr sub_D912 */
        delete_animate(m,a0,anim);
        cpu_time(16,(pressed(m)&BTN_RIGHT)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (!(pressed(m)&BTN_RIGHT)) {                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,(pressed(m)&BTN_LEFT)?8:10);                                /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if (!(pressed(m)&BTN_LEFT)) cpu_time(12);                               /* TONGARA-EXTRAS: 68000 time: loc_D90C: jmp Draw_Sprite */
            else cpu_time(4,20);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (pressed(m)&BTN_RIGHT) {
            cpu_time(16,16,10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_D8FE: move.b, clr.w, bra.w */
            o[O_ROUTINE]=8;wr16(m,EVENTS_BG_10,0);confirm=1;
        } else if (pressed(m)&BTN_LEFT) {
            TRY(sfx(c,SFX_PERFECT));
            cpu_time(16,12,24,16,16,16,18);                                         /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, clr.l, clr.w, move.w, st, jsr Write_SaveGame */
            uint8_t *s=RAM(m,s3k_be32(o+0x2e));
            s3k_put16(s,0x8000);s3k_put32(s+2,0);s3k_put16(s+6,0);s3k_put16(s+8,0x300);
            *RAM(m,S3K_RAM_SRAM_MASK_INTERRUPTS)=255;TRY(s3k_write_save_game(m,c->store));
            cpu_time(16,16,10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_D8FE: move.b, clr.w, bra.w */
            o[O_ROUTINE]=8;wr16(m,EVENTS_BG_10,0);confirm=1;
        } else return s3k_draw_sprite(m,a0);
    }
    cpu_time(16,16,16,16,16,16,12,12,12,16,10);                                     /* TONGARA-EXTRAS: 68000 time: loc_D854: clr.b, clr.b, clr.b, clr.b, move.b, move.b, move.w, add.w, move.w, addq.b, bra.w Set_ChildSprites */
    o[0x24]=0;o[0x23]=0;o[0x25]=0;o[0x28]=0;                                            /* loc_D854 */
    o[O_FRAME]=0x0d;o[O_SUB2_FRAME]=8;
    s3k_put16(o+O_X_COPY,(uint16_t)(rd16(m,PLAYER_2_X)+view_camera(m)));
    o[O_ROUTINE]+=4u;
    return set_child_sprites(c,a0);
}

S3kResult s3k_save_object_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,
                              S3kSaveStore *store,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    Ctx c={m,bus,user,store};*handled=1;
    switch (code) {
    case S3K_ROM_DRAW_SPRITE: return s3k_draw_sprite(m,object);
    case S3K_ROM_SS_SELECTOR: return selector(&c,object,1);
    case S3K_ROM_SS_SELECTOR_MAIN: return selector(&c,object,0);
    case S3K_ROM_SS_NOSAVE_SLOT: return nosave_slot(&c,object);
    case S3K_ROM_SS_SAVE_SLOT: return save_slot(&c,object);
    case S3K_ROM_SS_SAVE_SLOT_MAIN: return save_slot_main(&c,object);
    case S3K_ROM_SS_EMERALDS: return emeralds(&c,object);
    case S3K_ROM_SS_DELETE_SAVE: return delete_save(&c,object);
    default: *handled=0;return S3K_UNMAPPED;
    }
}

/* ---- V-int hook loc_C890 ---------------------------------------------------- */
S3kResult s3k_save_screen_vint(S3kVdp *v) {
    if (!v || !v->memory) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint32_t hook=rd32(m,S3K_RAM_VINT_1E_HOOK);
    if (hook==S3K_ROM_SS_VINT_HOOK_NONE || hook==0x2df62u || hook==0xa85cu) return S3K_OK;   /* locret_2DF62: SpecialStage_Results hook */
    if (hook==0xafc8u)return s3k_competition_stage_vint(v);
    if (hook!=S3K_ROM_SS_VINT_HOOK) return S3K_UNMAPPED;
    cpu_time(12,8,12,18,16,8,8,4);                                                  /* TONGARA-EXTRAS: 68000 time: loc_C890: move.w, andi.w, lea, movea.l, adda.l, move.w, lea, moveq */
    uint16_t d0=(uint16_t)(rd16(m,S3K_RAM_LEVEL_FRAME_COUNTER)&0xcu);
    const uint8_t *p;TRY(rom_at(m,S3K_ROM_SS_STATIC_MAP_PTRS+d0,4,&p));
    uint32_t static_map=s3k_be32(p)+S3K_ROM_LOCKON_START;                             /* Sonic3_Complete=0 */
    uint16_t d7=PLANE_A+0x21a;uint32_t a0=S3K_RAM_SAVED_DATA;
    for (unsigned slot=0;slot<8;slot++,a0+=10u,d7=(uint16_t)(d7+0x1a)) {
        uint32_t a1=(*RAM(m,a0)&128u)?S3K_ROM_SS_NEW_MAP:static_map;
        cpu_time(12,8,(*RAM(m,a0)&128u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_C8B2: lea, tst.b, bmi.s */
        if (!(*RAM(m,a0)&128u)) cpu_time(4);                                        /* TONGARA-EXTRAS: 68000 time: movea.l */
        cpu_time(4,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_C8BE: move.w, bsr.s sub_C87E */
        TRY(plane_map2_rom(v,a1,d7,10,7));
        cpu_time(8,8,slot<7?10:14);                                                 /* TONGARA-EXTRAS: 68000 time: addi.w, lea, dbf */
    }
    cpu_time(8,8,8,4);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, lea, moveq */

    uint32_t a3=S3K_RAM_DYNAMIC_OBJECTS+OBJECT_SIZE;a0=S3K_RAM_SAVED_DATA;d7=PLANE_A+0xa20;
    for (unsigned slot=0;slot<8;slot++,a0+=10u,a3+=OBJECT_SIZE,d7=(uint16_t)(d7+0x1a)) {
        uint8_t *o=RAM(m,a3);
        cpu_time(4,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: loc_C8E6: move.w, subq.w, jsr sub_C87E */
        uint32_t command=vram_command((uint16_t)(d7-2u));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
        TRY(send_command(v,command));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
        TRY(s3k_vdp_data_write(v,(uint16_t)(ART_SAVE_MISC+0x12u)));
        uint32_t text=S3K_ROM_SS_BLANK_TEXT;int clear_or_blank=0;
        cpu_time(8,8,(*RAM(m,a0)&128u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: lea, tst.b, bmi.s */
        if (!(*RAM(m,a0)&128u)) {                                                   /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,12,12,o[0x3a]==o[0x37]?8:10);                                /* TONGARA-EXTRAS: 68000 time: lea, move.b, cmp.b, bne.s */
            if (o[0x3a]==o[0x37]) cpu_time(12,o[0x3b]?10:8);                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (*RAM(m,a0)&128u) clear_or_blank=1;
        else {
            text=S3K_ROM_SS_CLEAR_TEXT;
            if (o[0x3a]==o[0x37] && o[0x3b]) clear_or_blank=1;
        }
        if (clear_or_blank) cpu_time(4,18);                                         /* TONGARA-EXTRAS: 68000 time: loc_C946: move.w, jsr sub_D9F4 */
        if (clear_or_blank) {TRY(draw_text(v,&text,d7));
            cpu_time(8,8,8,slot<7?10:14);                                           /* TONGARA-EXTRAS: 68000 time: loc_C94C: addi.w, lea, lea, dbf */
            continue;}                     /* loc_C946 */
        cpu_time(8,4,4,18);                                                         /* TONGARA-EXTRAS: 68000 time: loc_C912: lea, move.w, subq.w, jsr sub_D9F4 */
        text=S3K_ROM_SS_ZONE_TEXT;                                                    /* loc_C912 */
        TRY(draw_text(v,&text,(uint16_t)(d7-2u)));
        uint16_t index=(uint16_t)(2u*s3k_be16(o+0x36));
        const uint8_t *nums;TRY(rom_at(m,S3K_ROM_SS_ZONE_NUMS+index,2,&nums));
        cpu_time(12,4,4,14,(nums[0]&128u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: move.w, add.w, moveq, move.b, bpl.s */
        if (nums[0]&128u) cpu_time(8,10);                                           /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
        else cpu_time(8);                                                           /* TONGARA-EXTRAS: 68000 time: loc_C932: addi.w */
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: loc_C936: move.w to the VDP */
        uint16_t d1=nums[0];
        if (nums[0]&128u) d1=0x8000;else d1=(uint16_t)(d1+(0x8000u|0x2000u|TILE_SAVE_TEXT));
        TRY(s3k_vdp_data_write(v,d1));
        cpu_time(4,14,8,8);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addi.w, move.w to the VDP */
        d1=(uint16_t)(nums[1]+(0x8000u|0x2000u|TILE_SAVE_TEXT));
        TRY(s3k_vdp_data_write(v,d1));
        cpu_time(10,8,8,8,slot<7?10:14);                                            /* TONGARA-EXTRAS: 68000 time: bra.s, loc_C94C: addi.w, lea, lea, dbf */
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.s loc_C97A */

    a3=S3K_RAM_DYNAMIC_OBJECTS+OBJECT_SIZE;d7=PLANE_A+0x1220;a0=S3K_RAM_SAVED_DATA;   /* loc_C97A */
    cpu_time(8,8,8,8,4);                                                            /* TONGARA-EXTRAS: 68000 time: loc_C97A: lea, lea, move.w, lea, moveq */
    for (unsigned slot=0;slot<8;slot++,a0+=10u,a3+=OBJECT_SIZE,d7=(uint16_t)(d7+0x1a)) {
        uint8_t *o=RAM(m,a3);uint32_t command;
        cpu_time(12,s3k_be16(o+0x34)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_C98C: move.w, bne.s */
        if (!s3k_be16(o+0x34)) cpu_time(4);                                         /* TONGARA-EXTRAS: 68000 time: moveq */
        d0=s3k_be16(o+0x34);if (!d0) d0=1;
        int empty=*RAM(m,a0)&128u;if (empty) d0=0;
        cpu_time(8,empty?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_C994: tst.b, bpl.s */
        if (empty) cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(16,4,8,4,18);                                                      /* TONGARA-EXTRAS: 68000 time: loc_C99A: lsl.w, movea.l, adda.w, move.w, bsr.w sub_C87E */
        TRY(plane_map2_rom(v,d0==AMY_CHARACTER?S3K_AMY_DS_LIVES:d0==METAL_CHARACTER?S3K_METAL_DS_LIVES:S3K_ROM_SS_LIVES_MAP+((uint32_t)d0<<5),d7,3,5));   /* AMY, METAL SONIC */
        cpu_time(8,empty?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if (empty) cpu_time(8,4,4,18);                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, addq.w, bsr.w sub_C87E */
        if (empty) {TRY(plane_map2_rom(v,S3K_ROM_SS_EMPTY_LIVES_MAP,(uint16_t)(d7+6u),2,5));
            cpu_time(10,8,8,8,slot<7?10:14);                                        /* TONGARA-EXTRAS: 68000 time: bra.s, loc_CA02: addi.w, lea, lea, dbf */
            continue;}
        cpu_time(12,18);                                                            /* TONGARA-EXTRAS: 68000 time: loc_C9CC: move.b, jsr sub_CA14 */
        TRY(s3k_save_number_tiles(m,o[0x3e]));
        cpu_time(4,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, bsr.w sub_C87E */
        command=vram_command((uint16_t)(d7+6u));
        cpu_time(4,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, moveq, jsr Plane_Map_To_VRAM_2 */
        TRY(plane_map2(v,RAM(m,S3K_RAM_UNK_EEEA),command,2,2));
        cpu_time(12,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, jsr sub_CA14 */
        TRY(s3k_save_number_tiles(m,o[0x3f]));
        cpu_time(4,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, bsr.w sub_C87E */
        command=vram_command((uint16_t)(d7+0x306u));
        cpu_time(4,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, moveq, jsr Plane_Map_To_VRAM_2 */
        TRY(plane_map2(v,RAM(m,S3K_RAM_UNK_EEEA),command,2,2));
        cpu_time(8,8,8,slot<7?10:14);                                               /* TONGARA-EXTRAS: 68000 time: loc_CA02: addi.w, lea, lea, dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

/* ---- game mode ------------------------------------------------------------- */
static S3kMemory *host_memory(S3kGameHost *h) {return h->vdp->memory;}
static S3kResult wait_vsync(S3kGameHost *h,uint8_t id) {
    S3kMemory *m=host_memory(h);*RAM(m,S3K_RAM_VINT_ROUTINE)=id;return s3k_game_wait_vsync(h,m);
}
typedef struct { S3kGameHost *h;S3kSaveStore *store; } ObjectHost;
static S3kResult object_call(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    ObjectHost *o=user;int handled;(void)counter;
    S3kResult e=s3k_save_object_call(m,code,*address,o->h->bus,o->h->bus_user,o->store,&handled);
    if (handled || !o->h->object) return e;
    return o->h->object(o->h->object_user,m,code,address,counter);
}
/* KosArt_To_VDP: decompress to RAM_start and queue the DMA to VRAM. */
static S3kResult kos_art_to_vdp(S3kMemory *m,uint32_t source,uint16_t vram) {
    const uint8_t *p;size_t used,bytes;int queued;
    TRY(rom_at(m,source,m->rom.size-source,&p));
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: KosArt_To_VDP: movea.l, jsr Kos_Decomp */
    TRY(s3k_kosinski(p,m->rom.size-source,m->ram,0xac00,&used,&bytes));
    cpu_time(4,16,4,8,10,4,4,20);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, andi.l, move.l, sub.l, lsr.l, move.w, movea.l, jsr Add_To_DMA_Queue */
    S3kResult e=s3k_dma_queue_add(m,0xff0000u,vram,(uint16_t)(bytes/2u),&queued);
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    return e;
}
/* Kos_Decomp to RAM_start+offset, returning the end offset. */
static S3kResult kos_to_ram(S3kMemory *m,uint32_t source,uint32_t offset,uint32_t *end) {
    const uint8_t *p;size_t used,bytes;
    TRY(rom_at(m,source,m->rom.size-source,&p));
    TRY(s3k_kosinski(p,m->rom.size-source,m->ram+offset,0xac00-offset,&used,&bytes));
    *end=offset+(uint32_t)bytes;return S3K_OK;
}
static S3kResult nemesis_to_vram(S3kVdp *v,uint32_t source,uint16_t destination) {
    S3kMemory *m=v->memory;const uint8_t *p;size_t used,bytes;
    TRY(rom_at(m,source,m->rom.size-source,&p));
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_NEMESIS_CODE_TABLE
    TRY(s3k_nemesis_shared(m,p,m->rom.size-source,m->ram,0x8000,&used,&bytes));   /* TONGARA-EXTRAS: the code table in Nem_code_table, as Nem_Decomp builds it */
#else
    TRY(s3k_nemesis(p,m->rom.size-source,m->ram,0x8000,&used,&bytes));
#endif
    TRY(s3k_vdp_control_write(v,(uint16_t)(0x4000|(destination&0x3fffu))));
    TRY(s3k_vdp_control_write(v,(uint16_t)(destination>>14)));
    cpu_nemesis_rows(1);                                                            /* TONGARA-EXTRAS: written row by row on the console */
    for (size_t i=0;i<bytes;i+=2) TRY(s3k_vdp_data_write(v,s3k_be16(m->ram+i)));
    cpu_nemesis_rows(0);                                                            /* TONGARA-EXTRAS */
    return S3K_OK;
}
/* Pal_FadeFromBlack */
static S3kResult fade_from_black(S3kGameHost *h) {
    S3kMemory *m=host_memory(h);
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: Pal_FadeFromBlack: move.w, jsr Pal_FillBlack */
    wr16(m,S3K_RAM_FADE_INFO,0x3f);TRY(s3k_pal_fill_black(m));
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    for (int d4=0x15;d4>=0;d4--) {
        cpu_time(16,18);                                                            /* TONGARA-EXTRAS: 68000 time: loc_3AFE: move.b, bsr.w Wait_VSync */
        TRY(wait_vsync(h,0x12));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.s Pal_FromBlack */
        TRY(s3k_pal_step(m,S3K_FADE_FROM_BLACK));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Process_Nem_Queue_Init */
        TRY(s3k_nem_queue_init(m));
        cpu_time(d4?10:14);                                                         /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static S3kResult process_and_render(S3kGameHost *h,ObjectHost *oh) {
    S3kMemory *m=host_memory(h);
    TRY(s3k_process_sprites(m,object_call,oh));
    return S3K_OK;
}

S3kResult s3k_save_screen(S3kGameHost *h) {
    if (!h || !h->vdp || !h->vdp->memory) return S3K_BAD_ARGUMENT;
    S3kVdp *v=h->vdp;S3kMemory *m=v->memory;
    static S3kMemorySaveStore fallback;static int fallback_ready;
    S3kSaveStore *store=h->save;
    if (!store) {if (!fallback_ready) {s3k_save_store_memory_init(&fallback);fallback_ready=1;}store=&fallback.store;}
#if S3K_TONGARA_EXTRAS
    if (!store->loaded) {                                                           /* SRAM_Load runs once at power-on */
        cpu_uncounted(1);                                                           /* TONGARA-EXTRAS: SRAM_Load is power-on work, before the game loop */
        S3kResult loaded=s3k_sram_load(m,store);
        cpu_uncounted(0);                                                           /* TONGARA-EXTRAS: counted again */
        TRY(loaded);
    }
#else
    if (!store->loaded) TRY(s3k_sram_load(m,store));                       /* SRAM_Load runs once at power-on */
#endif
    ObjectHost oh={h,store};
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: SaveScreen: jsr Pal_FadeToBlack */
    TRY(s3k_pal_fade_out(m,S3K_FADE_TO_BLACK,s3k_game_wait_vsync,h));      /* Pal_FadeToBlack */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move to sr */
    cpu_mask(1);                                                                    /* TONGARA-EXTRAS: interrupts masked */
    cpu_time(12,8,16);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, andi.b, move.w to the VDP */
    TRY(s3k_vdp_control_write(v,(uint16_t)(rd16(m,S3K_RAM_VDP_REG_1_COMMAND)&0xffbfu)));   /* display off */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Clear_DisplayData */
    TRY(s3k_clear_display_data(v,h->bus,h->bus_user));
    {   /* dmaFillVRAM 0,$D000,$1000 */
        static const uint16_t fill[]={0x8f01,0x940f,0x93ff,0x9780};
        cpu_time(12,12,20,12,20,20);                                                /* TONGARA-EXTRAS: 68000 time: dmaFillVRAM to its data write */
        for (unsigned i=0;i<4;i++) TRY(s3k_vdp_control_write(v,fill[i]));
        cpu_uncounted(1);                                                           /* TONGARA-EXTRAS: the fill command is an immediate on the 68000, not sub_C87E */
#if S3K_TONGARA_EXTRAS
        S3kResult e=send_command(v,vram_command(0xd000)|0x80u);
        cpu_uncounted(0);                                                           /* TONGARA-EXTRAS: counted again */
        TRY(e);
#else
        TRY(send_command(v,vram_command(0xd000)|0x80u));
#endif
        TRY(s3k_vdp_data_write(v,0));
        cpu_wait_vdp();                                                             /* TONGARA-EXTRAS: 68000 time: the wait for the fill, move.w */
        TRY(s3k_vdp_control_write(v,0x8f02));
    }
    static const uint16_t setup[]={0x8004,0x8238,0x8338,0x8406,0x8700,0x8b00,0x8c81,0x9003,0x9280};
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: lea */
    for (unsigned i=0;i<sizeof setup/sizeof *setup;i++) {
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
        TRY(s3k_vdp_control_write(v,setup[i]));
    }
    cpu_time(8,4,8);                                                                /* TONGARA-EXTRAS: 68000 time: clearRAM Sprite_table_input: lea, moveq, move.w */
    for (unsigned i=0;i<256u;i++) cpu_time(12,i<255u?10:14);                        /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    memset(RAM(m,S3K_LEVEL_SPRITE_TABLE_INPUT),0,S3K_LEVEL_SPRITE_TABLE_INPUT_END-S3K_LEVEL_SPRITE_TABLE_INPUT);
    cpu_time(8,4,8);                                                                /* TONGARA-EXTRAS: 68000 time: clearRAM Object_RAM: lea, moveq, move.w */
    for (unsigned i=0;i<2048u;i++) cpu_time(12,i<2047u?10:14);                      /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    memset(RAM(m,S3K_RAM_OBJECTS),0,S3K_RAM_KOS_BUFFER-S3K_RAM_OBJECTS);
    cpu_time(16,24,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: clr.w, move.l, clr.w, clr.w, clr.w */
    s3k_dma_queue_init(m);
    wr16(m,S3K_RAM_LEVEL_FRAME_COUNTER,0);wr16(m,EVENTS_BG_10,0);wr16(m,EVENTS_BG_12,0);
    {   /* background map, layout map and the plane A boxes */
        const uint8_t *p;size_t used,bytes;
#if S3K_TONGARA_EXTRAS
        if (dcrsdk_wide_background_on(m)) TRY(dcrsdk_wide_background_draw(v,0)); /* TONGARA-EXTRAS: WIDESCREEN Origins background */
        else {
#endif
        TRY(rom_at(m,S3K_ROM_SS_MENU_BG_MAP,m->rom.size-S3K_ROM_SS_MENU_BG_MAP,&p));
        cpu_time(12,12,8,20);                                                       /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, jsr Eni_Decomp */
        TRY(s3k_enigma(p,m->rom.size-S3K_ROM_SS_MENU_BG_MAP,TILE_S3_MENU_BG,m->ram,0x8000,&used,&bytes));
        cpu_time(12,12,4,4,20);                                                     /* TONGARA-EXTRAS: 68000 time: lea, move.l, moveq, moveq, jsr Plane_Map_To_VRAM */
        TRY(s3k_plane_map_to_vram(v,m->ram,bytes,0x60000003u,39,27,&used));      /* Plane_Map_To_VRAM, plane B table */
#if S3K_TONGARA_EXTRAS
        }
#endif
        TRY(rom_at(m,S3K_ROM_SS_LAYOUT_MAP,m->rom.size-S3K_ROM_SS_LAYOUT_MAP,&p));
        cpu_time(12,12,8,20);                                                       /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, jsr Eni_Decomp */
        TRY(s3k_enigma(p,m->rom.size-S3K_ROM_SS_LAYOUT_MAP,ART_SAVE_MISC,m->ram,0x8000,&used,&bytes));
        cpu_time(8,18,8);                                                           /* TONGARA-EXTRAS: 68000 time: lea, jsr sub_C866, sub_C866: move.w */
        TRY(rom_at(m,S3K_ROM_SS_LAYOUT_LIST,2,&p));                                /* sub_C866 */
        unsigned count=(unsigned)s3k_be16(p)+1u;uint32_t list=S3K_ROM_SS_LAYOUT_LIST+2u;
        for (unsigned i=0;i<count;i++,list+=10u) {
            const uint8_t *e;TRY(rom_at(m,list,10,&e));
            uint32_t source=s3k_be32(e)&65535u;unsigned columns=s3k_be16(e+6)+1u,rows=s3k_be16(e+8)+1u;
            cpu_time(12,8,18);                                                      /* TONGARA-EXTRAS: 68000 time: .loop: movea.l, move.w, bsr.s sub_C87E */
            uint32_t command=vram_command(s3k_be16(e+4));
            cpu_time(8,8,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr Plane_Map_To_VRAM_2 */
            TRY(plane_map2(v,m->ram+source,command,columns,rows));
            cpu_time(i+1u<count?10:14);                                             /* TONGARA-EXTRAS: 68000 time: dbf */
        }
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
    }
    cpu_time(28,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.l to the VDP, lea, jsr Nem_Decomp */
    TRY(nemesis_to_vram(v,S3K_ROM_SS_OPTIONS_ART,(uint16_t)(TILE_SAVE_TEXT*32u)));
    {   uint32_t text=S3K_ROM_SS_NOSAVE_DELETE_TEXT;
        cpu_time(8,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr sub_D9F4 */
        TRY(draw_text(v,&text,PLANE_A+0xc06));
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jsr sub_D9F4 */
        TRY(draw_text(v,&text,PLANE_A+0xc0c));
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jsr sub_D9F4 */
        TRY(draw_text(v,&text,PLANE_A+0xcec));}
    cpu_time(12,12,8,20);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, movea.w, jsr KosArt_To_VDP */
#if S3K_TONGARA_EXTRAS
    if (!dcrsdk_wide_background_on(m))                                           /* TONGARA-EXTRAS: WIDESCREEN has its own */
#endif
    TRY(kos_art_to_vdp(m,S3K_ROM_SS_MENU_BG_ART,(uint16_t)(TILE_S3_MENU_BG*32u)));
    cpu_time(24,16,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.b, jsr Wait_VSync */
    wr32(m,S3K_RAM_VINT_1E_HOOK,S3K_ROM_SS_VINT_HOOK_NONE);
    TRY(wait_vsync(h,0x1e));
    cpu_time(12,12,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, movea.w, jsr KosArt_To_VDP */
    TRY(kos_art_to_vdp(m,S3K_ROM_SS_MISC_ART,(uint16_t)(TILE_SAVE_MISC*32u)));
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, jsr Wait_VSync */
    TRY(wait_vsync(h,0x1e));
    cpu_time(12,12,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, movea.w, jsr KosArt_To_VDP */
    TRY(kos_art_to_vdp(m,S3K_ROM_SS_EXTRA_ART,(uint16_t)(TILE_SAVE_EXTRA*32u)));
    if (amy_slots(m)) wr16(m,S3K_RAM_EMERALD_FLICKER,0);   /* AMY: no flash before the first one (see emeralds) */
    if (amy_slots(m))   /* AMY: her picture and lives block, where nothing else is on this screen */
        dcrsdk_vdp_vram_copy(v,(uint16_t)(S3K_AMY_DS_TILE*32u),s3k_amy_data+(S3K_AMY_DS_TILES-S3K_AMY_BASE),S3K_AMY_DS_TILES_SIZE);
    if (metal_slots(m))   /* METAL SONIC: his, in the free tiles between the Extra art and the zone card */
        dcrsdk_vdp_vram_copy(v,(uint16_t)(S3K_METAL_DS_TILE*32u),s3k_metal_data+(S3K_METAL_DS_TILES-S3K_METAL_BASE),S3K_METAL_DS_TILES_SIZE);
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, jsr Wait_VSync */
    TRY(wait_vsync(h,0x1e));
    cpu_time(12,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    for (unsigned i=0;i<8u;i++) cpu_time(20,i<7u?10:14);                            /* TONGARA-EXTRAS: 68000 time: loc_C710: move.l, dbf */
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    for (unsigned i=0;i<16u;i++) cpu_time(20,i<15u?10:14);                          /* TONGARA-EXTRAS: 68000 time: loc_C71C: move.l, dbf */
    cpu_time(8,8,4);                                                                /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    {   const uint8_t *p;
        TRY(rom_at(m,S3K_ROM_SS_BG_PALETTE,0x20,&p));memcpy(RAM(m,S3K_RAM_TARGET_PALETTE),p,0x20);
#if S3K_TONGARA_EXTRAS
        if (dcrsdk_wide_background_on(m)) dcrsdk_wide_background_colours(RAM(m,S3K_RAM_TARGET_PALETTE),0);   /* TONGARA-EXTRAS: WIDESCREEN */
#endif
        TRY(rom_at(m,S3K_ROM_SS_PAL_CHARS,0x40,&p));memcpy(RAM(m,S3K_RAM_TARGET_PALETTE_LINE_2),p,0x40);
    }
    for (unsigned i=0;i<12;i++) {                                                 /* loc_C72C */
        cpu_time(20,16,24,16,16,16,16,16,16,8,i<11u?10:14);                         /* TONGARA-EXTRAS: 68000 time: loc_C72C: move.l, move.w, move.l, move.w, move.w, move.w, move.b, move.b, move.b, lea, dbf */
        const uint8_t *d;TRY(rom_at(m,S3K_ROM_SS_OBJ_DATA+10u*i,10,&d));
        uint8_t *o=RAM(m,S3K_RAM_OBJECTS+OBJECT_SIZE*i);
        s3k_put32(o,s3k_be32(d));s3k_put16(o+O_ART,ART_SAVE_MISC);s3k_put32(o+O_MAPPINGS,dcrsdk_amy_ss_mappings(m));
        s3k_put16(o+O_X,s3k_be16(d+4));s3k_put16(o+O_X_COPY,s3k_be16(d+4));s3k_put16(o+O_Y,s3k_be16(d+6));
        o[O_FRAME]=d[8];o[0x2e]=d[9];o[O_RENDER]=0x40;
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Init_SpriteTable */
    TRY(s3k_init_sprite_table(m));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Process_Sprites */
    TRY(process_and_render(h,&oh));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Render_Sprites */
    TRY(s3k_render_sprite_queue(m));
    cpu_time(8,8,4);                                                                /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    for (unsigned i=0;i<8u;i++) cpu_time(20,20,i<7u?10:14);                         /* TONGARA-EXTRAS: 68000 time: loc_C77A: move.l, clr.l, dbf */
    for (unsigned i=0;i<0x20;i+=4) {                                              /* line 4 moves to the target, normal clears */
        memcpy(RAM(m,S3K_RAM_TARGET_PALETTE_LINE_4)+i,RAM(m,S3K_RAM_NORMAL_PALETTE_LINE_4)+i,4);
        memset(RAM(m,S3K_RAM_NORMAL_PALETTE_LINE_4)+i,0,4);
    }
    {   uint32_t end,mid;
        cpu_time(12,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Kos_Decomp */
        TRY(kos_to_ram(m,S3K_ROM_SS_S3ZONE_ART,0,&end));
        cpu_time(12,12,8);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w */
        for (unsigned i=0;i<560u;i++) cpu_time(20,20,i<559u?10:14);                 /* TONGARA-EXTRAS: 68000 time: loc_C7A4: move.l, move.l, dbf */
        memmove(m->ram+0x2300,m->ram+0x2bc0,0x1180);                              /* bytesToXcnt($1180,8) */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr Kos_Decomp */
        TRY(kos_to_ram(m,S3K_ROM_SS_SKZONE_ART,0x2300+0x1180,&mid));
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr Kos_Decomp */
        TRY(kos_to_ram(m,S3K_ROM_SS_PORTRAIT_ART,mid,&end));
        cpu_time(8,8);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w */
        for (unsigned i=0;i<336u;i++) cpu_time(20,i<335u?10:14);                    /* TONGARA-EXTRAS: 68000 time: loc_C7CC: move.l, dbf */
        memmove(m->ram+end,m->ram+end-0x8c0,0x540);
    }
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_Music */
    TRY(s3k_play_music(m,MUS_DATA_SELECT,h->bus,h->bus_user));
    cpu_time(24,16,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.b, jsr Wait_VSync */
    wr32(m,S3K_RAM_VINT_1E_HOOK,S3K_ROM_SS_VINT_HOOK);
    TRY(wait_vsync(h,0x1e));
    cpu_time(12,8,16);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, ori.b, move.w to the VDP */
    TRY(s3k_vdp_control_write(v,(uint16_t)(rd16(m,S3K_RAM_VDP_REG_1_COMMAND)|0x40u)));   /* display on */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Pal_FadeFromBlack */
    TRY(fade_from_black(h));
    do {                                                                           /* SaveScreen_MainLoop */
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: SaveScreen_MainLoop: move.b, jsr Wait_VSync */
        TRY(wait_vsync(h,0x1e));
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: addq.w, jsr Process_Sprites */
        wr16(m,S3K_RAM_LEVEL_FRAME_COUNTER,(uint16_t)(rd16(m,S3K_RAM_LEVEL_FRAME_COUNTER)+1u));
        TRY(process_and_render(h,&oh));
        cpu_time(12,4,12,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, neg.w, move.w, jsr Render_Sprites */
        wr16(m,S3K_RAM_H_SCROLL+2u,(uint16_t)(0u-view_camera(m)));
        TRY(s3k_render_sprite_queue(m));
        uint16_t d1=(uint16_t)(rd16(m,S3K_RAM_EMERALD_FLICKER)+1u);                /* emerald flicker */
        cpu_time(8,4,12,4,8,d1<3?10:8);                                             /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.w, addq.w, cmpi.w, blo.s */
        if (d1>=3) cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: moveq */
        if (d1>=3) d1=0;
        cpu_time(12,d1?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_C83C: move.w, beq.s */
        if (d1) cpu_time(8);                                                        /* TONGARA-EXTRAS: 68000 time: lea */
        for (unsigned i=0;i<15u;i++) cpu_time(12,i<14u?10:14);                      /* TONGARA-EXTRAS: 68000 time: loc_C846: move.w, dbf (or loc_C84E) */
        if (d1) cpu_time(10);                                                       /* TONGARA-EXTRAS: 68000 time: bra.s */
        wr16(m,S3K_RAM_EMERALD_FLICKER,d1);
        uint8_t *a0=RAM(m,S3K_RAM_NORMAL_PALETTE_LINE_3+2u);
        if (d1) {const uint8_t *p;TRY(rom_at(m,S3K_ROM_SS_PAL_EMERALDS,30,&p));memcpy(a0,p,30);}
        else for (unsigned i=0;i<15;i++) if (!(amy_slots(m) && i>=11u && i<=13u)) s3k_put16(a0+2u*i,0x0eee);   /* AMY: her pinks (12-14) stay */
        cpu_time(16,*RAM(m,S3K_RAM_GAME_MODE)==S3K_MODE_SAVE_SCREEN?10:8);          /* TONGARA-EXTRAS: 68000 time: loc_C856: cmpi.b, beq.s */
    } while (*RAM(m,S3K_RAM_GAME_MODE)==S3K_MODE_SAVE_SCREEN);
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Play_SFX */
    return s3k_play_sfx(m,SFX_ENTER_SS,h->bus,h->bus_user);
}

/* SaveGame_LivesContinues: update the selected slot, retaining 99-count caps. */
S3kResult s3k_save_game_lives_continues(S3kMemory *m) {
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(12,s3k_be16(RAM(m,S3K_RAM_SK_ALONE_FLAG))?10:8);                       /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(s3k_be16(RAM(m,S3K_RAM_SK_ALONE_FLAG)))cpu_time(16);                         /* TONGARA-EXTRAS: 68000 time: rts */
    if(s3k_be16(RAM(m,S3K_RAM_SK_ALONE_FLAG)))return S3K_OK;
    uint32_t pointer=s3k_be32(RAM(m,S3K_RAM_SAVE_POINTER));
    cpu_time(16,pointer?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, beq.s */
    if(!pointer)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
    if(!pointer)return S3K_OK;
    uint8_t lives=*RAM(m,S3K_RAM_LIFE_COUNT),continues=*RAM(m,S3K_RAM_CONTINUE_COUNT);
    cpu_time(4,12,8,lives>99?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: movea.l, move.b, cmpi.b, bls.s */
    if(lives>99)cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: moveq */
    if(lives>99)lives=99;
    cpu_time(12,12,12,8,continues>99?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, cmpi.b, bls.s */
    if(continues>99)cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
    if(continues>99)continues=99;
    cpu_time(12,12,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, jmp Write_SaveGame */
    TRY(s3k_write8(m,pointer+8u,lives));*RAM(m,S3K_RAM_LIFE_COUNT)=lives;
    TRY(s3k_write8(m,pointer+9u,continues));*RAM(m,S3K_RAM_CONTINUE_COUNT)=continues;
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK                                             /* TONGARA-EXTRAS: 68000 time: no save store */
    return m->save?s3k_write_save_game(m,m->save):s3k_write_save_game_time(m);     /* TONGARA-EXTRAS: 68000 time: no save store */
#else                                                                               /* TONGARA-EXTRAS: 68000 time: no save store */
    return m->save?s3k_write_save_game(m,m->save):S3K_OK;
#endif                                                                              /* TONGARA-EXTRAS: 68000 time: no save store */
}
