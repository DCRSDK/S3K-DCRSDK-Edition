/* AMY — a fifth data-select character, shown when the CHEATS page's AMY option is on.
 *
 * She is stored in a save slot as character 4 (the slot's high nybble already
 * holds 0-3), and starts the game as player option 1, so every zone, boss and
 * cutscene follows Sonic's route; S3kMemory.amy marks that it is her. Her own
 * parts, all keyed on that mark:
 *  - sprites: each Map_Sonic frame the animation scripts pick is drawn from an
 *    Amy set built by tools/build_amy_assets.py from the S2A "Origins Amy" mod,
 *    DMAed to ArtTile_Player_1 in place of Sonic's DPLC pieces;
 *  - palette: Sonic's blues in line 0 (slots 2-4) and his dark red (7) become
 *    her pinks and dress red; Super cycling still writes slots 2-4, so Super
 *    Amy is gold;
 *  - moves, the mod's classic set (PlayerObject.txt, saved.AmyMoveset 0):
 *    her jump is 6.0 (Sonic's 6.5); Up and jump on the ground is the Hammer
 *    Jump, 4 px a frame higher with no early-release cap; jump again in the
 *    air is the Hammer Spin, falling at a seventh of the usual gravity while
 *    jump is held. No instashield, drop dash or peel-out. Both hammer moves
 *    stay a rolling jump to the game, so everything a roll breaks, they break;
 *  - the HUD life icon, the data select picture and lives block.
 * Competition never shows her.
 *
 * METAL SONIC (src/dcrsdk_metal.c) shares the hooks here that swap Sonic's art outside the
 * player object, picking his where S3kMemory.metal is set; the moves above are hers alone. */
#include "s3k_amy.h"
#include "s3k_metal.h"
#include "s3k_origins.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"
#include <string.h>
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define NORMAL_PALETTE 0xfffffc00u
#define TARGET_PALETTE 0xfffffc80u
#define ROM_SONIC_LIFE_ICON 0x190d34u   /* ArtNem_SonicLifeIcon */
enum { AMY_HAMMER_JUMP=1, AMY_HAMMER_SPIN=2 };
static void swap_slots(S3kMemory *,unsigned,const unsigned *,unsigned,const uint16_t *,const uint16_t *);
/* One palette line 0 at base: each slot holding exactly from[] gets to[]. */
static void swap_at(S3kMemory *m,uint32_t base,const unsigned *slots,unsigned count,const uint16_t *from,const uint16_t *to)
{
    for (unsigned i=0;i<count;i++) {
        uint8_t *w=RAM(m,base+2u*slots[i]);
        if (s3k_be16(w)==from[i]) s3k_put16(w,to[i]);
    }
}

int s3k_amy_playing(const S3kMemory *m)
{
    return m->amy && !m->ram[(S3K_RAM_PLAYER_1+56u)&65535u] &&
        !s3k_be16(m->ram+(S3K_RAM_COMPETITION&65535u));
}

static int32_t asr8(int32_t v) { return v>=0?v/256:-((-v+255)/256); }

/* frame is a Map_Sonic frame number. */
S3kResult s3k_amy_load(S3kMemory *m,uint32_t a,uint8_t frame,int object_path)
{
    uint8_t *o=RAM(m,a);uint32_t old_map=s3k_be32(o+12);
    int mine=old_map==S3K_AMY_MAP || old_map==S3K_AMY_PEEL_MAP || old_map==S3K_AMY_HAMMER_MAP || old_map==S3K_AMY_IDLE_MAP ||
        (old_map>=S3K_AMY_DDZ_MAP && old_map<S3K_AMY_DDZ_MAP+4u*2u*0x31u);
    { S3kResult metal=s3k_metal_load(m,a,frame,object_path);if (metal!=S3K_UNMAPPED) return metal; }   /* METAL SONIC */
    if (!s3k_amy_playing(m)) {
        if (mine) {
            s3k_put32(o+12,*RAM(m,S3K_RAM_SUPER_FLAG)?S3K_ROM_SUPER_SONIC_MAP:S3K_ROM_SONIC_MAP);
            m->origins_prev=0xffffu;*RAM(m,S3K_RAM_PLAYER_PREV_FRAME)=255;
        }
        return S3K_UNMAPPED;
    }
    /* Only Sonic's own sprite sets: a snowboard or other scripted set keeps its art. */
    if (!mine && old_map!=S3K_ROM_SONIC_MAP && old_map!=S3K_ROM_SUPER_SONIC_MAP &&
        old_map!=S3K_ORIGINS_SUPER_MAP && old_map!=S3K_ORIGINS_PEEL_MAP)
        return S3K_UNMAPPED;
    /* The Doomsday: Super Amy flies on Super Peelout (Unused) [CD], four steps in turn, the game's
     * frame ($21-$30, run at 0/45/90/135) still choosing the angle through her four maps. */
    if (*RAM(m,S3K_RAM_SUPER_FLAG) && RAM(m,S3K_RAM_ZONE_ACT)[0]==0x0cu && frame>=0x21u && frame<=0x30u) {
        unsigned g=frame>=0x2du?3u:frame>=0x29u?2u:frame>=0x25u?1u:0u,step=(m->amy_clock>>2)&3u,k=g*4u+step;
        s3k_put32(o+12,S3K_AMY_DDZ_MAP+step*2u*0x31u);
        uint16_t key=(uint16_t)(0x600u+k);
        if (m->origins_prev==key) return S3K_OK;
        int queued;S3kResult e=s3k_dma_queue_add(m,s3k_amy_ddz_tiles[k][0],S3K_TILE_PLAYER_1*32u,
            (uint16_t)s3k_amy_ddz_tiles[k][1],&queued);
        if (e==S3K_OK && queued) {m->origins_prev=key;*RAM(m,S3K_RAM_PLAYER_PREV_FRAME)=255;}
        return e;
    }
    unsigned index=frame;uint32_t mapping=S3K_AMY_MAP;
    if (object_path && m->amy_move && o[32]==2u && (o[42]&2u)) {
        unsigned hammer=m->amy_move==AMY_HAMMER_JUMP?(m->amy_clock/2u)%8u:8u+(m->amy_clock/3u)%6u;
        index=267u+hammer;mapping=S3K_AMY_HAMMER_MAP;o[34]=(uint8_t)hammer;
    }
#if DCRSDK_IDLE_ANIMATIONS
    int idle=object_path?dcrsdk_amy_idle(m,o):-1;   /* TONGARA-EXTRAS: IDLE ANIMATIONS */
    if (idle>=0) { index=281u+(unsigned)idle;mapping=S3K_AMY_IDLE_MAP;o[34]=(uint8_t)idle; }   /* TONGARA-EXTRAS */
#endif
    s3k_put32(o+12,mapping);
    if (index>=294u) return S3K_BAD_STREAM;
    uint16_t key=(uint16_t)(0x400u+index);   /* apart from the Origins keys, which stay below 0x400 */
    if (m->origins_prev==key) return S3K_OK;
    if (!s3k_amy_tiles[index][1]) {m->origins_prev=key;return S3K_OK;}
    int queued;S3kResult e=s3k_dma_queue_add(m,s3k_amy_tiles[index][0],S3K_TILE_PLAYER_1*32u,
        (uint16_t)s3k_amy_tiles[index][1],&queued);
    if (e==S3K_OK && queued) {m->origins_prev=key;*RAM(m,S3K_RAM_PLAYER_PREV_FRAME)=255;}
    return e;
}

/* After Sonic_Jump has jumped: her height, and Up for the Hammer Jump. */
S3kResult s3k_amy_jump(S3kMemory *m,uint32_t object)
{
    if (!s3k_amy_playing(m)) return S3K_OK;
    uint8_t *o=RAM(m,object);
    int super=*RAM(m,S3K_RAM_SUPER_FLAG)!=0,water=(o[42]&64u)!=0;
    int sonic=water?896:super?2048:1664,amy=water?768:super?2048:1536;
    int32_t sine,cosine;S3kResult e=s3k_sine_cosine(&m->rom,(uint8_t)(o[38]-64u),&sine,&cosine);
    if (e!=S3K_OK) return e;
    s3k_put16(o+24,(uint16_t)(s3k_be16(o+24)+asr8(cosine*(amy-sonic))));
    s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)+asr8(sine*(amy-sonic))));
    m->amy_move=0;
    if ((*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&1u) && !((uint8_t)(o[38]+0x20u)&0xc0u)) {
        s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)-0x400u));
        o[64]=0;                           /* no early-release cap, as the mod clears its jumping flag */
        m->amy_move=AMY_HAMMER_JUMP;m->amy_clock=0;
    }
    return S3K_OK;
}

/* Each airborne frame, in place of Sonic_ShieldMoves. */
S3kResult s3k_amy_air(S3kMemory *m,uint32_t object,int continuation,uint32_t speeds,S3kZ80Bus bus,void *user)
{
    uint8_t *o=RAM(m,object);int16_t yvel=(int16_t)s3k_be16(o+26);
    if (m->amy_move==AMY_HAMMER_JUMP) {
        if (yvel>=0) m->amy_move=0;
        return S3K_OK;
    }
    if (m->amy_move==AMY_HAMMER_SPIN) {
        if (!(*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&112u)) {m->amy_move=0;return S3K_OK;}
        /* ObjectMoveAndFall adds 0x38 (0x10 under water) after this: leave 0x08 (0x04). */
        s3k_put16(o+26,(uint16_t)(yvel-((o[42]&64u)?0x0c:0x30)));
        return S3K_OK;
    }
    if (!continuation || o[47] || !(*RAM(m,S3K_RAM_CTRL_PRESSED_LOGICAL)&112u)) return S3K_OK;
    int emeralds=*RAM(m,S3K_RAM_SUPER_EMERALDS)>=7u ||
        (*RAM(m,S3K_RAM_CHAOS_EMERALDS)>=7u && !*RAM(m,S3K_RAM_EMERALDS_CONVERTED));
    if (!*RAM(m,S3K_RAM_SUPER_FLAG) && emeralds && s3k_be16(RAM(m,S3K_RAM_RING_COUNT))>=50u &&
        *RAM(m,S3K_RAM_HUD_TIMER_UPDATE) && !dcrsdk_super_button_on(m))
        return s3k_sonic_transform(m,object,speeds,bus,user);
    o[47]=1;m->amy_move=AMY_HAMMER_SPIN;m->amy_clock=0;
    s3k_put16(o+26,8);
    return s3k_play_sfx(m,S3K_SOUND_ROLL,bus,user);
}

/* Sonic's palette line 0, as Pal_SonicTails holds it. */
static const uint16_t sonic_line[16]={0x000,0xEEE,0xE66,0xC42,0x822,0x080,0x00E,0x008,
                                      0x0AE,0x08E,0x8AE,0x46A,0xECC,0xCAA,0x866,0x222};
static void swap_line(uint8_t *line,const uint16_t *from,const uint16_t *to)
{
    static const unsigned slots[]={2u,3u,4u,7u};
    for (unsigned i=0;i<sizeof slots/sizeof slots[0];i++) {
        unsigned s=slots[i];
        if (s3k_be16(line+2u*s)==from[s]) s3k_put16(line+2u*s,to[s]);
    }
}
/* Each frame in a level: only colours still exactly Sonic's (or Amy's, to undo)
 * change, so fades, flashes and Super cycling are the game's; the target
 * palette changes too, so fades in head for her colours. The hammer clock
 * runs, and a hammer move ends on landing, a hit, or anything but a roll. */
void dcrsdk_amy_palette(S3kMemory *m)
{
    int on=s3k_amy_playing(m);
    const uint16_t *from=on?sonic_line:s3k_amy_palette,*to=on?s3k_amy_palette:sonic_line;
    swap_line(RAM(m,NORMAL_PALETTE),from,to);
    swap_line(RAM(m,TARGET_PALETTE),from,to);
    {   /* the slot machine stage: reel line 1 slot 10, Sonic's blue there, is her pink */
        static const unsigned slot[1]={10u};static const uint16_t blue[1]={0xE80},pink[1]={0xE6E};
        uint8_t *line=RAM(m,NORMAL_PALETTE+32u);
        if (s3k_be16(line+18)==0x408u && s3k_be16(line+22)==0xE42u)
            swap_slots(m,1,slot,1,on?blue:pink,on?pink:blue);
    }
    if (on) {   /* the ending's far plane: line 1 is Pal_EndingSmallPlane, whose slots 2 and 3 only the rider uses */
        static const unsigned slot[2]={2u,3u};static const uint16_t blue[2]={0xC42,0x822},pink[2]={0xE6E,0x84A};
        const uint8_t *line=RAM(m,NORMAL_PALETTE+32u);
        if (s3k_be16(line+8)==0x00Eu && s3k_be16(line+10)==0x008u && s3k_be16(line+14)==0x0AEu && s3k_be16(line+26)==0x222u)
            swap_slots(m,1,slot,2,blue,pink);
    }
    {   /* under water: her colours for this zone in Water_palette and its fade target */
        const uint8_t *rows=s3k_amy_data+(S3K_AMY_WATER-S3K_AMY_BASE),*water;
        uint32_t source=s3k_be32(RAM(m,S3K_RAM_WATER_PALETTE_DATA));
        for (unsigned r=0;r<S3K_AMY_WATER_ZONES;r++,rows+=10) {
            if (s3k_be16(rows)!=s3k_be16(RAM(m,S3K_RAM_ZONE_ACT)) || !source ||
                s3k_rom_slice(&m->rom,source,32,&water)!=S3K_OK) continue;
            static const unsigned slots[4]={2u,3u,4u,7u};uint16_t sonic[4],amy[4];
            for (unsigned i=0;i<4;i++) {sonic[i]=s3k_be16(water+2u*slots[i]);amy[i]=s3k_be16(rows+2u+2u*i);}
            swap_at(m,S3K_RAM_WATER_PALETTE,slots,4,on?sonic:amy,on?amy:sonic);
            swap_at(m,S3K_RAM_TARGET_WATER_PALETTE,slots,4,on?sonic:amy,on?amy:sonic);
            break;
        }
    }
    uint8_t *o=RAM(m,S3K_RAM_PLAYER_1);m->amy_clock++;
    /* Anything that put Sonic's mappings back on her (a set piece's init, the
     * end of a scripted fall) without loading a frame: her frame now, so not
     * even one frame is drawn in his shapes. */
    if (on && s3k_be32(o+12)==S3K_ROM_SONIC_MAP && !*RAM(m,S3K_RAM_SUPER_FLAG))
        (void)s3k_amy_load(m,S3K_RAM_PLAYER_1,o[34],0);
    if (!on || o[5]!=2u || !(o[42]&2u) || o[32]!=2u) m->amy_move=0;
}

/* Load_PLC: her life icon in place of Sonic's. */
void dcrsdk_amy_plc(S3kMemory *m,uint8_t *entries,unsigned count)
{
    if (!m->amy && !m->metal) return;
    for (unsigned i=0;i<count;i++)
        if (s3k_be32(entries+6u*i)==ROM_SONIC_LIFE_ICON) s3k_put32(entries+6u*i,m->metal?S3K_METAL_LIFE_NEM:S3K_AMY_LIFE_NEM);
}

/* Data select: the emeralds flash by their palette line going white, but her pinks are in it and have to stay,
 * and the purple emerald and a little of the red one are in the same three colours. All the emeralds have one
 * shape, so on the white frame those two are drawn with the blue one's tiles, which are all white then. */
static const struct { uint8_t frame,white; } emerald_flash[S3K_AMY_DS_FLASH_FRAMES]={
    {0x12,0x13},{0x15,0x13},   /* Chaos Emeralds: purple and red, as blue */
    {0x1e,0x1f},{0x21,0x1f},   /* Super Emeralds */
};
uint8_t dcrsdk_amy_emerald_frame(uint8_t frame)
{
    for (unsigned i=0;i<S3K_AMY_DS_FLASH_FRAMES;i++) if (emerald_flash[i].frame==frame) return (uint8_t)(S3K_AMY_DS_FLASH_FRAME+i);
    return frame;
}

/* Data select: Map_SaveScreen with her picture added as frame 36, Metal Sonic's as 37 and the flash's from 38. Built from
 * the ROM the first time it is wanted; core.c serves it at S3K_AMY_SS_MAP. */
uint8_t dcrsdk_amy_ss_map[0x1000];
size_t dcrsdk_amy_ss_map_size;
uint32_t dcrsdk_amy_ss_mappings(S3kMemory *m)
{
    if (!dcrsdk_feature(m,DCRSDK_FEATURE_PLAY_AS_AMY) && !dcrsdk_feature(m,DCRSDK_FEATURE_PLAY_AS_METAL)) return S3K_ROM_SS_MAPPINGS;
    if (dcrsdk_amy_ss_map_size) return S3K_AMY_SS_MAP;
    const uint8_t *rom;
    if (s3k_rom_slice(&m->rom,S3K_ROM_SS_MAPPINGS,2,&rom)!=S3K_OK) return S3K_ROM_SS_MAPPINGS;
    unsigned frames=s3k_be16(rom)/2u,end=0;
    if (frames!=S3K_AMY_DS_FRAME_NUMBER) return S3K_ROM_SS_MAPPINGS;
    if (s3k_rom_slice(&m->rom,S3K_ROM_SS_MAPPINGS,2u*frames,&rom)!=S3K_OK) return S3K_ROM_SS_MAPPINGS;
    for (unsigned f=0;f<frames;f++) {
        unsigned at=s3k_be16(rom+2u*f);const uint8_t *count;
        if (s3k_rom_slice(&m->rom,S3K_ROM_SS_MAPPINGS+at,2,&count)!=S3K_OK) return S3K_ROM_SS_MAPPINGS;
        if (at+2u+6u*s3k_be16(count)>end) end=at+2u+6u*s3k_be16(count);
    }
    unsigned added=2u+S3K_AMY_DS_FLASH_FRAMES,table=2u*(frames+added),size=table+(end-2u*frames)+S3K_AMY_DS_FRAME_SIZE+S3K_METAL_DS_FRAME_SIZE;
    unsigned flash=size;size+=8u*S3K_AMY_DS_FLASH_FRAMES;   /* one sprite each */
    if (size>sizeof dcrsdk_amy_ss_map || s3k_rom_slice(&m->rom,S3K_ROM_SS_MAPPINGS,end,&rom)!=S3K_OK)
        return S3K_ROM_SS_MAPPINGS;
    for (unsigned f=0;f<frames;f++) s3k_put16(dcrsdk_amy_ss_map+2u*f,(uint16_t)(s3k_be16(rom+2u*f)+2u*added));
    s3k_put16(dcrsdk_amy_ss_map+2u*frames,(uint16_t)(table+end-2u*frames));
    s3k_put16(dcrsdk_amy_ss_map+2u*S3K_METAL_DS_FRAME_NUMBER,(uint16_t)(flash-S3K_METAL_DS_FRAME_SIZE));
    memcpy(dcrsdk_amy_ss_map+table,rom+2u*frames,end-2u*frames);
    memcpy(dcrsdk_amy_ss_map+table+end-2u*frames,s3k_amy_data+(S3K_AMY_DS_FRAME-S3K_AMY_BASE),S3K_AMY_DS_FRAME_SIZE);
    memcpy(dcrsdk_amy_ss_map+flash-S3K_METAL_DS_FRAME_SIZE,s3k_metal_data+(S3K_METAL_DS_FRAME-S3K_METAL_BASE),S3K_METAL_DS_FRAME_SIZE);
    for (unsigned i=0;i<S3K_AMY_DS_FLASH_FRAMES;i++,flash+=8u) {
        uint8_t *to=dcrsdk_amy_ss_map+flash;
        s3k_put16(dcrsdk_amy_ss_map+2u*(S3K_AMY_DS_FLASH_FRAME+i),(uint16_t)flash);
        memcpy(to,rom+s3k_be16(rom+2u*emerald_flash[i].frame),8);            /* where it is, and behind what */
        uint16_t tiles=s3k_be16(rom+s3k_be16(rom+2u*emerald_flash[i].white)+4u);
        s3k_put16(to+4,(uint16_t)((s3k_be16(to+4)&0xf800u)|(tiles&0x7ffu))); /* only the tiles are the other's */
    }
    dcrsdk_amy_ss_map_size=size;
    return S3K_AMY_SS_MAP;
}

/* ---- the rest of the game's Sonic art: results, signpost, slot reel, Blue Sphere, game clear ---- */
#define ROM_RESULTS_SONIC 0x15b95cu
#define S3K_AMY_CONTINUE_ICON_TILE 0xd9u   /* ArtTile_Continue_Icons */   /* ArtKosM_ResultsSONIC, level and special stage results */
/* A small work area the game reads as if it were cartridge data (core.c serves it at S3K_AMY_RAM). */
uint8_t dcrsdk_amy_ram[S3K_AMY_RAM_SIZE];
#define RAM_SIGN_TABLE 0u
#define RAM_CARD 0x100u

/* Queue_Kos_Module: "AMY" in place of "SONIC" on the results. */
uint32_t dcrsdk_amy_kos_source(const S3kMemory *m,uint32_t source)
{
    if (source!=ROM_RESULTS_SONIC) return source;
    return m->amy?S3K_AMY_RESULTS_KOSM:m->metal?S3K_METAL_RESULTS_KOSM:source;
}

/* Obj_EndSign's Perform_DPLC table: her face for frame 0, Sonic's (tiles $20-$37). */
uint32_t dcrsdk_amy_signpost_dplc(S3kMemory *m,uint32_t object,uint32_t table)
{
    const uint8_t *rom;
    if ((!m->amy && !m->metal) || RAM(m,object)[34] || s3k_rom_slice(&m->rom,table,8,&rom)!=S3K_OK) return table;
    s3k_put32(dcrsdk_amy_ram+RAM_SIGN_TABLE,(m->metal?S3K_METAL_SIGN_ART:S3K_AMY_SIGN_ART)-0x20u*32u);
    memcpy(dcrsdk_amy_ram+RAM_SIGN_TABLE+4u,rom+4,4);
    return S3K_AMY_RAM+RAM_SIGN_TABLE;
}

/* The slot machine: reel symbol 1 is Sonic's face. */
uint32_t dcrsdk_amy_slot_strip(const S3kMemory *m,uint8_t symbol,uint32_t strip,uint16_t offset)
{
    if ((!m->amy && !m->metal) || (symbol&7u)!=1u) return strip;
    return (m->metal?S3K_METAL_SLOT_ART:S3K_AMY_SLOT_ART)+offset;
}

/* A palette line swap: each slot that holds exactly from[] gets to[]. */
static void swap_slots(S3kMemory *m,unsigned line,const unsigned *slots,unsigned count,
                       const uint16_t *from,const uint16_t *to)
{
    static const uint32_t palettes[2]={NORMAL_PALETTE,TARGET_PALETTE};
    for (unsigned p=0;p<2;p++)
        for (unsigned i=0;i<count;i++) {
            uint8_t *w=RAM(m,palettes[p]+line*32u+2u*slots[i]);
            if (s3k_be16(w)==from[i]) s3k_put16(w,to[i]);
        }
}

/* Line 0, where it still holds Sonic's colours, as those of whoever plays. */
static void player_colours(S3kMemory *m)
{
    static const unsigned slots[4]={2u,3u,4u,7u};
    const uint16_t *line=m->metal?s3k_metal_palette:s3k_amy_palette;uint16_t from[4],to[4];
    for (unsigned i=0;i<4u;i++) {from[i]=sonic_line[slots[i]];to[i]=line[slots[i]];}
    swap_slots(m,0,slots,4,from,to);
}

/* Blue Sphere: her (or Metal Sonic's) frames, DMAed as PLC_SStageSonic would, and Sonic's own
 * slots of Pal_SStage_Main line 0 (8-11, 13, 15) as her colours. */
S3kResult dcrsdk_amy_bs_load(S3kMemory *m,uint32_t object,uint16_t destination)
{
    static const unsigned slots[6]={8u,9u,10u,11u,13u,15u};
    static const uint16_t sonic[6]={0xE44,0xE22,0xA02,0x400,0x248,0xA66};
    uint16_t amy[6];const uint8_t *pal=m->metal?s3k_metal_data+(S3K_METAL_BS_PALETTE-S3K_METAL_BASE):s3k_amy_data+(S3K_AMY_BS_PALETTE-S3K_AMY_BASE);
    const uint32_t (*tiles)[2]=m->metal?s3k_metal_bs_tiles:s3k_amy_bs_tiles;
    for (unsigned i=0;i<6;i++) amy[i]=s3k_be16(pal+2u*slots[i]);
    swap_slots(m,0,slots,6,sonic,amy);
    uint8_t *o=RAM(m,object);uint8_t frame=o[34];
    if (frame==o[0x3a]) return S3K_OK;
    o[0x3a]=frame;
    if (frame>=12u) return S3K_BAD_STREAM;
    if (!tiles[frame][1]) return S3K_OK;
    int queued;return s3k_dma_queue_add(m,tiles[frame][0],destination,(uint16_t)tiles[frame][1],&queued);
}

/* Data select, a finished game: her card in place of the zone card, laid out
 * tile for tile as Map_SaveScreen frame $17 (the zone card) draws it, with its
 * own palette in line 3. Metal Sonic has two: his own and, for a clear with all the Chaos or
 * Super Emeralds (status 2 or 3), the red one. Returns 0 if that frame is not the 80x56 card expected. */
int dcrsdk_amy_card(S3kMemory *m,uint16_t destination,int metal,uint8_t status)
{
    const uint8_t *cells=s3k_amy_data+(S3K_AMY_CARD_TILES-S3K_AMY_BASE),*palette=s3k_amy_data+(S3K_AMY_CARD_PALETTE-S3K_AMY_BASE);
    if (metal) {
        cells=s3k_metal_data+((status>=2u?S3K_METAL_CARD2_TILES:S3K_METAL_CARD_TILES)-S3K_METAL_BASE);
        palette=s3k_metal_data+((status>=2u?S3K_METAL_CARD2_PALETTE:S3K_METAL_CARD_PALETTE)-S3K_METAL_BASE);
    }
    const uint8_t *table,*frame;int16_t minx=32767,miny=32767;
    if (s3k_rom_slice(&m->rom,S3K_ROM_SS_MAPPINGS+2u*0x17u,2,&table)!=S3K_OK) return 0;
    uint32_t at=S3K_ROM_SS_MAPPINGS+s3k_be16(table);
    if (s3k_rom_slice(&m->rom,at,2,&frame)!=S3K_OK) return 0;
    unsigned pieces=s3k_be16(frame);
    if (!pieces || pieces>16u || s3k_rom_slice(&m->rom,at,2u+6u*pieces,&frame)!=S3K_OK) return 0;
    uint16_t first=0xffff;
    for (unsigned p=0;p<pieces;p++) {
        const uint8_t *e=frame+2+6*p;int16_t y=(int8_t)e[0],x=(int16_t)s3k_be16(e+4);
        if (x<minx) minx=x;
        if (y<miny) miny=y;
        if ((s3k_be16(e+2)&0x7ffu)<first) first=s3k_be16(e+2)&0x7ffu;
    }
    uint8_t *card=dcrsdk_amy_ram+RAM_CARD;memset(card,0,S3K_AMY_CARD_TILES_SIZE);
    for (unsigned p=0;p<pieces;p++) {
        const uint8_t *e=frame+2+6*p;int16_t y=(int8_t)e[0],x=(int16_t)s3k_be16(e+4);
        unsigned w=((e[1]>>2)&3u)+1u,h=(e[1]&3u)+1u,tile=(s3k_be16(e+2)&0x7ffu)-first;
        if (s3k_be16(e+2)&0x1800u) return 0;   /* the card is never flipped */
        for (unsigned c=0;c<w;c++) for (unsigned r=0;r<h;r++) {
            unsigned col=(unsigned)(x-minx)/8u+c,row=(unsigned)(y-miny)/8u+r,k=tile+c*h+r;
            if (col>=10u || row>=7u || k>=70u) return 0;
            memcpy(card+32u*k,cells+32u*(row*10u+col),32);
        }
    }
    int queued;
    if (s3k_dma_queue_add(m,S3K_AMY_RAM+RAM_CARD,destination,S3K_AMY_CARD_TILES_SIZE/2u,&queued)!=S3K_OK) return 0;
    memcpy(RAM(m,S3K_RAM_NORMAL_PALETTE_LINE_4),palette,32);
    return 1;
}

/* Continue screen, once its art and Pal_ContinueScreen are in: her icons over
 * Sonic's (ArtNem_ContinueIcons tiles 0-9) and her colours in line 0. She
 * stands alone, as Obj_Continue_SonicAlone (continue_screen.c) draws Sonic. */
void dcrsdk_amy_continue(S3kVdp *v)
{
    S3kMemory *m=v->memory;
    if (!m->amy && !m->metal) return;
    dcrsdk_vdp_vram_copy(v,(uint16_t)(S3K_AMY_CONTINUE_ICON_TILE*32u),m->metal?
        s3k_metal_data+(S3K_METAL_CONTINUE_ICONS-S3K_METAL_BASE):
        s3k_amy_data+(S3K_AMY_CONTINUE_ICONS-S3K_AMY_BASE),S3K_AMY_CONTINUE_ICONS_SIZE);   /* both 10 tiles */
    player_colours(m);
}

/* Special Stage results (loc_2E104, once Pal_Results is in): Map_Results frame
 * $29, Sonic's waving figure, is nine tiles at $59D in line 0; hers go over
 * them, and line 0 takes her colours where it still holds Sonic's. */
void dcrsdk_amy_ss_results(S3kVdp *v)
{
    S3kMemory *m=v->memory;
    if (!m->amy && !m->metal) return;
    dcrsdk_vdp_vram_copy(v,(uint16_t)(0x59Du*32u),m->metal?s3k_metal_data+(S3K_METAL_SSR_ICON-S3K_METAL_BASE):
        s3k_amy_data+(S3K_AMY_SSR_ICON-S3K_AMY_BASE),S3K_AMY_SSR_ICON_SIZE);               /* both 3x3 */
    player_colours(m);
}

/* ICZ snowboard (sub_3968E): while she plays, Map_SonicSnowboard's frames are hers,
 * from her own map, DMAed to ArtTile_Player_1 when the frame changes, as its DPLC
 * would. Returns 1 if done here; 0 leaves Sonic's set to the original code (and
 * puts his mappings back on an object still carrying hers). */
int dcrsdk_amy_snowboard(S3kMemory *m,uint32_t object)
{
    uint8_t *o=RAM(m,object);
    int metal=s3k_metal_playing(m);const uint32_t (*tiles)[2]=metal?s3k_metal_sb_tiles:s3k_amy_sb_tiles;
    if (!metal && !s3k_amy_playing(m)) {
        if (s3k_be32(o+12)==S3K_AMY_SB_MAP || s3k_be32(o+12)==S3K_METAL_SB_MAP) {s3k_put32(o+12,0x347e30u);o[50]=0xff;}   /* Map_SonicSnowboard */
        return 0;
    }
    s3k_put32(o+12,metal?S3K_METAL_SB_MAP:S3K_AMY_SB_MAP);
    unsigned frame=o[34];
    if (frame==o[50]) return 1;
    o[50]=(uint8_t)frame;
    if (frame>=13u || !tiles[frame][1]) return 1;
    int queued;
    (void)s3k_dma_queue_add(m,tiles[frame][0],0xd000u,(uint16_t)tiles[frame][1],&queued);
    return 1;
}

/* The ending's pose (loc_5E2B6 / loc_5E37A): Sonic's (d0 4) or Super Sonic's (d0 8) art,
 * map and line 3 palette, as hers while she plays. Tails (d0 0) keeps his. */
uint32_t dcrsdk_amy_end_pose(const S3kMemory *m,uint16_t d0,uint32_t source,int what)
{
    if (d0!=4u && d0!=8u) return source;
    if (s3k_metal_playing(m)) return what==0?S3K_METAL_POSE_KOSM:what==1?S3K_METAL_POSE_MAP:
        d0==8u?S3K_METAL_POSE_SUPER_PALETTE:S3K_METAL_POSE_PALETTE;
    if (!s3k_amy_playing(m)) return source;
    return what==0?S3K_AMY_POSE_KOSM:what==1?S3K_AMY_POSE_MAP:d0==8u?S3K_AMY_POSE_SUPER_PALETTE:S3K_AMY_POSE_PALETTE;
}

/* The ending's plane art (ArtKosM_SonicPlaneEnding): his small standing figure, tiles 111-116
 * (Map_SonicPlaneEnding frame 14), is hers, written into each unpacked module of that art
 * before Process_Kos_Module_Queue DMAs it. */
#define ROM_SONIC_PLANE_ENDING 0x162914u
static uint32_t plane_ending_base=0xffffffffu;
void dcrsdk_amy_kos_queued(uint32_t source,uint16_t destination)
{
    /* Kept while that art is queued (Angel Island queues it twice); other art queued over its
     * place ends it, so nothing loaded there later is touched. */
    if (source==ROM_SONIC_PLANE_ENDING) plane_ending_base=destination;
    else if (plane_ending_base!=0xffffffffu && destination<plane_ending_base+145u*32u &&
             (uint32_t)destination+0x1000u>plane_ending_base)
        plane_ending_base=0xffffffffu;
}
static void pixel(uint8_t *tile,unsigned x,unsigned y,unsigned v)
{
    uint8_t *b=tile+y*4u+x/2u;
    *b=(uint8_t)((x&1u)?((*b&0xf0u)|v):((*b&0x0fu)|(v<<4)));
}
static uint8_t *plane_tile(S3kMemory *m,uint16_t destination,uint16_t words,unsigned tile)
{
    uint32_t at=plane_ending_base+tile*32u;
    if (at<destination || at+32u>(uint32_t)destination+2u*words) return NULL;
    return RAM(m,S3K_RAM_KOS_BUFFER+(at-destination));
}
void dcrsdk_amy_kos_module(S3kMemory *m,uint16_t destination,uint16_t words)
{
    if (plane_ending_base==0xffffffffu || (!m->amy && !m->metal)) return;   /* m->amy: Player_1 is Knuckles in AIZ's scene */
    const uint8_t *tiles=m->metal?s3k_metal_data+(S3K_METAL_END_STAND-S3K_METAL_BASE):s3k_amy_data+(S3K_AMY_END_STAND-S3K_AMY_BASE);
    const uint8_t *riders=s3k_amy_data+(S3K_AMY_END_RIDERS-S3K_AMY_BASE);
    unsigned last=0;uint8_t *t;
    for (unsigned k=0;k<6u;k++)                       /* frame 14: her small standing figure, whole tiles */
        if ((t=plane_tile(m,destination,words,111u+k))!=NULL) {memcpy(t,tiles+32u*k,32);if (k==5u) last=1;}
    if (m->metal) {                                               /* METAL SONIC: frame 5's rider; Tails' cockpit is his own */
        const uint8_t *rider=s3k_metal_data+(S3K_METAL_END_RIDER-S3K_METAL_BASE);
        if ((t=plane_tile(m,destination,words,87u))!=NULL)
            for (unsigned y=0;y<4u;y++) for (unsigned x=0;x<4u;x++) pixel(t,x,4u+y,rider[y*4u+x]);
        return;
    }
    if ((t=plane_tile(m,destination,words,87u))!=NULL) {          /* frame 5: the rider on the wing */
        for (unsigned y=4;y<8u;y++) for (unsigned x=1;x<4u;x++) pixel(t,x,y,0);
        for (unsigned y=0;y<5u;y++) for (unsigned x=0;x<4u;x++) if (riders[y*4u+x]) pixel(t,x,3u+y,riders[y*4u+x]);
    }
    if ((t=plane_tile(m,destination,words,90u))!=NULL)            /* frames 6, 26: the cockpit */
        for (unsigned y=0;y<2u;y++) for (unsigned x=0;x<2u;x++) pixel(t,6u+x,1u+y,riders[20u+y*2u+x]);
    (void)last;
}

/* The end logo (loc_5F31C): Sonic's figure, Map_S3EndingGraphics frames 1-4, as hers while she is
 * the one who played: her map on the object, and each frame's tiles DMAed to tile 167 of
 * ArtTile_Ending_S3Sprites when it is shown, and every 32 frames after in case the logo's
 * own art is still being unpacked there. reset: the object has just been set up. */
#define ARTTILE_ENDING_S3SPRITES 0x45du
void dcrsdk_amy_logo(S3kMemory *m,uint32_t a0,int reset)
{
    static uint8_t shown=0xffu;static uint16_t ticks;
    if (!m->amy && !m->metal) return;
    const uint32_t (*tiles)[2]=m->metal?s3k_metal_logo_tiles:s3k_amy_logo_tiles;
    uint8_t *o=RAM(m,a0);
    if (reset) {shown=0xffu;ticks=0;}
    s3k_put32(o+12,m->metal?S3K_METAL_LOGO_MAP:S3K_AMY_LOGO_MAP);
    unsigned frame=o[34];
    if (frame>4u) return;
    if (frame==shown && (++ticks&31u)) return;
    shown=(uint8_t)frame;
    if (!tiles[frame][1]) return;
    int queued;(void)s3k_dma_queue_add(m,tiles[frame][0],(uint16_t)((ARTTILE_ENDING_S3SPRITES+167u)*32u),
        (uint16_t)tiles[frame][1],&queued);
}
