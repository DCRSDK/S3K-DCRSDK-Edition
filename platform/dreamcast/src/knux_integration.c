/* Playable Knuckles integration objects.  Translated from skdisasm/sonic3k.asm (Obj_HyperSonicKnux_Trail). */
#include "s3k_knux.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define TRY(call) do { S3kResult e=(call);if(e!=S3K_OK)return e; } while(0)
#define RAM(m,a) ((m)->ram+((a)&65535u))
static S3kResult object_at(S3kMemory *m,uint32_t address,uint8_t **out) {
    if (!m || !out) return S3K_BAD_ARGUMENT;
    if ((address&0xff0000u)!=0xff0000u || (address&65535u)>65536u-sizeof(S3kObject)) return S3K_UNMAPPED;
    *out=RAM(m,address);return S3K_OK;
}
/* Obj_HyperSonicKnux_Trail: after-image of Hyper Sonic / (Super) Knuckles, one per Super_stars slot. */
S3kResult s3k_knux_hyper_trail(S3kMemory *m,uint32_t address,int initialize) {
    uint8_t *o;TRY(object_at(m,address,&o));
#if S3K_TONGARA_EXTRAS && DCRSDK_SUPER_HYPER_TAILS
    if (s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==2u) {   /* TONGARA-EXTRAS: SUPER TAILS */
        if (initialize) {o[4]=4;s3k_put32(o,S3K_KNUX_OBJ_HYPER_TRAIL_MAIN);}
        return dcrsdk_hyper_tails_trail(m,address);
    }
#endif
    uint8_t *p=RAM(m,S3K_RAM_PLAYER_1);
    if (initialize) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(24,16,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u?10:8);              /* TONGARA-EXTRAS: 68000 time: Obj_HyperSonicKnux_Trail: move.l, cmpi.w, beq.s */
        if (s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))!=3u) cpu_time(24);                 /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16,16,16,16,16,20);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.b, move.b, move.b, move.l */
    } /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,*RAM(m,S3K_KNUX_RAM_SUPER_FLAG)?12:10);                             /* TONGARA-EXTRAS: 68000 time: Obj_HyperSonicKnux_Trail_Main: tst.b, beq.w Delete_Current_Sprite */
    if (*RAM(m,S3K_KNUX_RAM_SUPER_FLAG)) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,16,(*RAM(m,S3K_KNUX_RAM_LEVEL_FRAME_COUNTER+1u)&1u)?8:10);       /* TONGARA-EXTRAS: 68000 time: moveq, btst, beq.s */
        if (*RAM(m,S3K_KNUX_RAM_LEVEL_FRAME_COUNTER+1u)&1u) cpu_time(4);            /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(12,8,4,12,16,16,8,22,20,20,20,10);                                 /* TONGARA-EXTRAS: 68000 time: move.w, lea, sub.b, lea, move.w, move.w, lea, move.b, move.b, move.b, move.w, bra.w Draw_Sprite */
    } /* TONGARA-EXTRAS: 68000 time */
    if (initialize) {
        /* Obj_HyperSonicKnux_Trail: Knuckles' mappings unless Player_mode != 3 (then Super/Hyper Sonic's). */
        s3k_put32(o+12,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u?S3K_KNUX_MAP_KNUCKLES:S3K_KNUX_MAP_SUPER_SONIC);
        s3k_put16(o+10,S3K_KNUX_ART_TILE_PLAYER_1);
        s3k_put16(o+8,0x100);o[7]=0x18;o[6]=0x18;o[4]=4;
        s3k_put32(o,S3K_KNUX_OBJ_HYPER_TRAIL_MAIN);
    }
    /* Obj_HyperSonicKnux_Trail_Main */
    if (!*RAM(m,S3K_KNUX_RAM_SUPER_FLAG)) return s3k_delete_sprite(m,address);   /* beq.w Delete_Current_Sprite */
    uint8_t d1=0x0c;                                                              /* moveq #$C,d1 */
    if (*RAM(m,S3K_KNUX_RAM_LEVEL_FRAME_COUNTER+1u)&1u) d1=0x14;                  /* btst #0 / beq.s .evenframe */
    uint16_t d0=s3k_be16(RAM(m,S3K_KNUX_RAM_POS_TABLE_INDEX));
    d0=(uint16_t)((d0&0xff00u)|(uint8_t)((uint8_t)d0-d1));                        /* sub.b d1,d0 (high byte kept) */
    const uint8_t *pos=RAM(m,S3K_KNUX_RAM_POS_TABLE+d0);                          /* lea (a1,d0.w),a1 */
    s3k_put16(o+16,s3k_be16(pos));s3k_put16(o+20,s3k_be16(pos+2));                /* x_pos / y_pos from history */
    o[10]=*RAM(m,S3K_KNUX_RAM_STAT_TABLE+3u+d0);                                  /* move.b 3(a1,d0.w),art_tile(a0) (high byte) */
    o[34]=p[34];o[4]=p[4];s3k_put16(o+8,s3k_be16(p+8));                           /* mapping_frame, render_flags, priority */
    /* The trail shares Sonic's live tiles, so it must share his active
     * mapping too. Origins art uses a different piece/tile arrangement. */
    if (!p[56]) s3k_put32(o+12,s3k_be32(p+12));
    return s3k_draw_sprite(m,address);                                            /* bra.w Draw_Sprite */
}
S3kResult s3k_knux_objects_call(S3kMemory *m,uint32_t code,uint32_t object,int *handled) {
    if (!handled) return S3K_BAD_ARGUMENT;
    *handled=0;
    if (code==S3K_KNUX_OBJ_HYPER_TRAIL || code==S3K_KNUX_OBJ_HYPER_TRAIL_MAIN) {
        *handled=1;return s3k_knux_hyper_trail(m,object,code==S3K_KNUX_OBJ_HYPER_TRAIL);
    }
    if (code==0x44a0cu || code==0x44a26u) {   /* Obj_LevelIntro_PlayerRun / loc_44A26: Knuckles' CNZ1/MHZ1/... run-in */
        uint8_t *o;TRY(object_at(m,object,&o));
        uint8_t *p=RAM(m,S3K_RAM_PLAYER_1);
        *handled=1;
        if (code==0x44a0cu) {
            cpu_time(12,8,12,12,12,20);                                             /* TONGARA-EXTRAS: 68000 time: Obj_LevelIntro_PlayerRun: move.w, addi.w, move.w, move.w, move.w, move.l */
            s3k_put16(o+0x30,(uint16_t)(s3k_be16(p+16)+0xb0u));s3k_put16(o+0x32,s3k_be16(p+20));
            s3k_put32(o,0x44a26u);
        }
        *RAM(m,S3K_RAM_CTRL_1_LOCKED)=1;s3k_put16(RAM(m,S3K_LEVEL_CTRL_1_LOGICAL),0x0800u);   /* button_right_mask<<8 */
        *RAM(m,S3K_RAM_SCROLL_FORCE_POSITIONS)=1;
        s3k_put16(RAM(m,S3K_RAM_SCROLL_FORCED_X_POS),s3k_be16(o+0x30));s3k_put16(RAM(m,S3K_RAM_SCROLL_FORCED_X_POS+4u),s3k_be16(o+0x32));
        cpu_time(16,8,12,16,20,20,12,8,12,(uint16_t)(s3k_be16(p+16)+0x10u)>=s3k_be16(o+0x30)?10:8);/* TONGARA-EXTRAS: 68000 time: loc_44A26: move.b, move.w, move.w, move.b, move.w, move.w, move.w, addi.w, cmp.w, bhs.s */
        if ((uint16_t)(s3k_be16(p+16)+0x10u)<s3k_be16(o+0x30)) cpu_time(16);        /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,16,12);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.b, jmp Delete_Current_Sprite */
        if ((uint16_t)(s3k_be16(p+16)+0x10u)<s3k_be16(o+0x30)) return S3K_OK;      /* cmp.w / bhs.s loc_44A56 not taken */
        *RAM(m,S3K_RAM_CTRL_1_LOCKED)=0;*RAM(m,S3K_RAM_CTRL_2_LOCKED)=0;           /* loc_44A56 */
        return s3k_delete_sprite(m,object);
    }
    return S3K_OK;
}
/* Player_Load_PLC (object==0: a0=Player_1) / Player_Load_PLC2 (object=a1, skipped when its code long is 0):
 * dispatch through Player_Load_PLC_Index on character_id(a0): 0 Sonic_Load_PLC, 1 Tails_Load_PLC, 2 Knuckles_Load_PLC.
 * An index past 2 would jump into the following code in the ROM: reported as S3K_UNMAPPED. */
S3kResult s3k_knux_player_load_plc(S3kMemory *m,uint32_t object,int check_empty) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint32_t a0=object?object:S3K_RAM_PLAYER_1;
    uint8_t *o;TRY(object_at(m,a0,&o));
    int empty=check_empty && object && !s3k_be32(o);                                /* TONGARA-EXTRAS: 68000 time: Player_Load_PLC2 finds no object, for the costs */
    if (check_empty) cpu_time(12,4,12,empty?10:8);                                  /* TONGARA-EXTRAS: 68000 time: Player_Load_PLC2: move.l, movea.l, tst.l, beq.s */
    else cpu_time(12,8);                                                            /* TONGARA-EXTRAS: 68000 time: Player_Load_PLC: move.l, lea */
    if (!empty) cpu_time(4,12,10,18,16);                                            /* TONGARA-EXTRAS: 68000 time: moveq, move.b, lsl.w, movea.l, jsr (a1) */
    if (empty) cpu_time(12,16);                                                     /* TONGARA-EXTRAS: 68000 time: .skip: movea.l, rts */
    if (!empty && o[S3K_OBJECT_CHARACTER_ID]==2u) cpu_time(4,12);                   /* TONGARA-EXTRAS: 68000 time: Knuckles_Load_PLC: moveq, move.b */
    if (check_empty && object && !s3k_be32(o)) return S3K_OK;            /* .skip */
    S3kResult e;
    switch (o[S3K_OBJECT_CHARACTER_ID]) {
    case 0: e=s3k_sonic_load_plc(m,a0);break;                             /* Sonic_Load_PLC */
    case 1: e=s3k_tails_load_plc(m,a0);break;                             /* Tails_Load_PLC */
    case 2: e=s3k_knuckles_load_plc_frame(m,o[34]);break;                 /* Knuckles_Load_PLC (mapping_frame(a0)) */
    default: return S3K_UNMAPPED;
    }
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    return e;
}
