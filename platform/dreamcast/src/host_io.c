#include <stdio.h>
#include <stdlib.h>
/* Reusable host-side hardware glue for platform frontends: two 3-button pads
 * (TH-multiplexed reads at $A10003/$A10005), an 8 KB Z80 RAM image for the
 * sound mailbox (no Z80 program runs yet), and the cold-start state used to
 * enter the Level game mode directly. Not game logic. */
#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include <string.h>

static S3kResult host_read(void *user,uint32_t address,uint8_t *value) {
    S3kHostIo *io=user;
    if (address==0xa10003u || address==0xa10005u) {
        unsigned port=address==0xa10005u;uint8_t held=io->pad[port];
        if (io->th[port]&0x40u) *value=(uint8_t)(0x40u|(~held&0x3fu));            /* TH=1: ?1CBRLDU */
        else *value=(uint8_t)(((~held>>2)&0x30u)|(~held&0x03u));                  /* TH=0: ?0SA00DU */
        return S3K_OK;
    }
    if (address>=0xa00000u && address<0xa02000u) {*value=io->z80[address-0xa00000u];return S3K_OK;}
    if (address>=0xa10000u && address<0xa12000u) {*value=0;return S3K_OK;}
    io->bad_address=address;return S3K_UNMAPPED;
}
static S3kResult host_write(void *user,uint32_t address,uint8_t value) {
    S3kHostIo *io=user;
    if (address>=0xa00000u && address<0xa02000u) {io->z80[address-0xa00000u]=value;return S3K_OK;}
    if (address==0xa10003u || address==0xa10005u) {io->th[address==0xa10005u]=value;return S3K_OK;}
    if (address>=0xa10000u && address<0xa12000u) return S3K_OK;
    io->bad_address=address;return S3K_UNMAPPED;
}
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK                                             /* TONGARA-EXTRAS */
static S3kResult host_bus(void *user,int stopped) {                                 /* TONGARA-EXTRAS */
    (void)user;                                                                     /* TONGARA-EXTRAS */
    dcrsdk_fm_mix_bus(stopped);                                                     /* TONGARA-EXTRAS: FM MIX: the 68000 holds the Z80 */
    return S3K_OK;                                                                  /* TONGARA-EXTRAS */
}                                                                                   /* TONGARA-EXTRAS */
#else                                                                               /* TONGARA-EXTRAS */
static S3kResult host_bus(void *user,int stopped) {(void)user;(void)stopped;return S3K_OK;}
#endif                                                                              /* TONGARA-EXTRAS */

void s3k_host_io_attach(S3kHostIo *io,S3kMemory *memory) {
    memset(io,0,sizeof *io);io->th[0]=io->th[1]=0x40;
    memory->user=io;memory->io_read=host_read;memory->io_write=host_write;
}
S3kZ80Bus s3k_host_bus(void) {return host_bus;}

/* State a Level run inherits from boot (Init_VDP) and the SEGA/title screens
 * (display enabled, overseas console, Level game mode, chosen characters).
 * Replaced once the title screen game mode runs natively. */
S3kResult s3k_host_cold_start_level(S3kVdp *vdp,S3kMemory *memory,uint16_t zone_act,uint16_t player_option) {
    if (!vdp || !memory) return S3K_BAD_ARGUMENT;
    S3kResult e=s3k_vdp_init(vdp,memory);if (e!=S3K_OK) return e;
    e=s3k_init_vdp(vdp);if (e!=S3K_OK) return e;
    e=s3k_vdp_control_write(vdp,(uint16_t)(0x8100u|vdp->registers[1]|0x40u));if (e!=S3K_OK) return e;
    memory->ram[S3K_RAM_GAME_MODE&65535u]=(uint8_t)S3K_MODE_LEVEL;
    memory->ram[S3K_RAM_GRAPHICS_FLAGS&65535u]=0x80u;
    s3k_put16(memory->ram+(S3K_RAM_SK_ALONE_FLAG&65535u),memory->rom.sk_alone?1u:0u);   /* SonicAndKnucklesStartup: move.w d1,(SK_alone_flag).w */
    if (memory->rom.sk_alone && (player_option==2 || player_option==0)) player_option=1;
    s3k_put16(memory->ram+(S3K_RAM_PLAYER_OPTION&65535u),player_option);
    s3k_put16(memory->ram+(S3K_RAM_ZONE_ACT&65535u),zone_act);
    s3k_put16(memory->ram+(S3K_RAM_APPARENT_ZONE_AND_ACT&65535u),zone_act);   /* title/level select: move.w d0,(Apparent_zone_and_act).w */
    /* Title screen start (sonic3k.asm after "Repeat until start has been pressed"):
     * three lives each, no continues, first extra life at 5000 points. Pause_Game
     * is disabled while Life_count is zero, so this matters. */
    memory->ram[S3K_RAM_LIFE_COUNT&65535u]=3;memory->ram[S3K_RAM_LIFE_COUNT_P2&65535u]=3;
    memory->ram[S3K_RAM_CONTINUE_COUNT&65535u]=0;
    s3k_put32(memory->ram+(S3K_RAM_NEXT_EXTRA_LIFE_SCORE&65535u),5000);
    s3k_put32(memory->ram+(S3K_RAM_NEXT_EXTRA_LIFE_SCORE_P2&65535u),5000);
    return S3K_OK;
}

/* Mid-frame H-int (water palette split; HInt7's vertical scroll split). The original raises H-int after
 * registers[10] lines when enabled; HInt2-4 then load the water palette (and
 * run the V-int work deferred to it). Hosts call this once per frame between
 * V-int and drawing: lines >= split->line take colours from v->cram (after
 * the H-int), lines above take split->cram (the palette shown before it). */
S3kResult s3k_host_hblank(S3kVdp *v,S3kZ80Bus bus,void *user,S3kRasterSplit *split) {
    if (!v || !v->memory || !split) return S3K_BAD_ARGUMENT;
#if S3K_TONGARA_EXTRAS && DCRSDK_LINE_SHADOW   /* TONGARA-EXTRAS */
    dcrsdk_line_shadow_start(v);                                              /* TONGARA-EXTRAS: shadow mode line by line */
#endif   /* TONGARA-EXTRAS */
    split->line=0;   /* no H-int this frame: every line uses v->cram (split->cram is not filled) */
    split->sprite_split=0;
    unsigned height=(v->registers[1]&8u)?240u:224u;
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK   /* TONGARA-EXTRAS */
    unsigned early;                                                           /* TONGARA-EXTRAS: the line interrupt ran in a long V-int */
    if (s3k_hint_early(&early,split->cram,split->vsram)) {   /* TONGARA-EXTRAS */
        split->line=(uint16_t)(early+1u);   /* TONGARA-EXTRAS */
#if DCRSDK_LINE_SHADOW   /* TONGARA-EXTRAS */
        return dcrsdk_more_line_interrupts(v,bus,user,early+1u,height);   /* TONGARA-EXTRAS */
#else   /* TONGARA-EXTRAS */
        return S3K_OK;   /* TONGARA-EXTRAS */
#endif   /* TONGARA-EXTRAS */
    }   /* TONGARA-EXTRAS */
#endif   /* TONGARA-EXTRAS */
    if (!(v->registers[0]&0x10u) || v->registers[10]>=height) return S3K_OK;
    unsigned counter=v->registers[10];uint8_t before[128],vsram[80];for (unsigned i=0;i<128u;i++) before[i]=v->cram[i];
    int competition=s3k_be32(v->memory->ram+(S3K_RAM_H_INT_ADDRESS&65535u))==S3K_ROM_HINT_MAIN && s3k_be16(v->memory->ram+(S3K_RAM_HINT_FLAG&65535u));
    if(competition){unsigned base=(unsigned)(v->registers[5]&126u)<<9;for(unsigned i=0;i<640;i++)split->sprites[i]=v->vram[(base+i)&65535u];}
    for (unsigned i=0;i<80u;i++) vsram[i]=v->vsram[i];
    S3kResult e=s3k_hblank_event(v,bus,user);
    if (e==S3K_UNMAPPED) return S3K_OK;                                    /* handler without an H-int body here */
    if (e!=S3K_OK) return e;
    for (unsigned i=0;i<128u;i++) split->cram[i]=before[i];
    for (unsigned i=0;i<80u;i++) split->vsram[i]=vsram[i];             /* HInt7 rewrites VSRAM for the lines below */
    split->line=(uint16_t)(counter+1u);
    split->sprite_split=(uint8_t)competition;
#if S3K_TONGARA_EXTRAS && DCRSDK_LINE_SHADOW   /* TONGARA-EXTRAS */
    return dcrsdk_more_line_interrupts(v,bus,user,counter+1u,height);         /* TONGARA-EXTRAS: the frame's other line interrupts */
#else   /* TONGARA-EXTRAS */
    return S3K_OK;
#endif   /* TONGARA-EXTRAS */
}
/* Defined in preview.c (no shared header in the platform tree). Reads the CRAM
 * image directly: the previous implementation copied a whole S3kVdp (64 KiB
 * VRAM) onto the stack to override two palette bytes, which overran the 64 KiB
 * main-thread stack the moment a raster split went active (the S3K title
 * screen's water H-int). */
void s3k_vdp_preview_cram_rgb(const uint8_t *cram,uint8_t index,uint8_t rgb[3]);
void s3k_host_split_rgb(const S3kVdp *v,const S3kRasterSplit *split,unsigned line,uint8_t index,uint8_t rgb[3]) {
    s3k_vdp_preview_cram_rgb(split && line<split->line?split->cram:v->cram,index,rgb);
}
