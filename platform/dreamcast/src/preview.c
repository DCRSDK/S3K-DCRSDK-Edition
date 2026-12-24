#include "s3k.h"
#include "vdp_dirty.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#define PIXEL_SHADOW 0x40u      /* output index bit 6: shadowed (S/H mode) */
#define PIXEL_HIGHLIGHT 0x80u   /* output index bit 7: highlighted (S/H mode) */
static uint16_t vram_word(const S3kVdp *v,unsigned address) {
    return (uint16_t)((uint16_t)v->vram[address&65535u]<<8|v->vram[(address+1)&65535u]);
}
static const uint8_t *line_vsram(const S3kVdp *v,const S3kRasterSplit *split,unsigned y) {
    return split && y<split->line?split->vsram:v->vsram;
}
/* Window plane (registers 3, 17, 18): replaces plane A inside its area. It has no
 * scrolling and a fixed width (64 cells in H40, 32 in H32). Returns 1 if covered. */
static int window_pixel(const S3kVdp *v,unsigned x,unsigned y,unsigned *pixel,unsigned *priority) {
    /* TONGARA-EXTRAS: WIDESCREEN. In the margins (x below 0, wrapped, or past
     * 319) the window covers what it covers at the nearest edge, and its
     * cells carry on round its 64 cell width. */
    unsigned edge=x>=0x80000000u?0u:x>=320u?319u:x;
    x&=511u;
    unsigned h40=v->registers[12]&1u,right=v->registers[17]&128u,down=v->registers[18]&128u;
    unsigned px=(unsigned)(v->registers[17]&31u)*16u,py=(unsigned)(v->registers[18]&31u)*8u;
    int covered=(right?edge>=px:edge<px)||(down?y>=py:y<py);
    if (!covered || (!px && !py && !right && !down)) return 0;
    if (!right && !px && !down && !py) return 0;
    unsigned cells=h40?64u:32u,base=(unsigned)(v->registers[3]&(h40?0x3cu:0x3eu))<<10;
    uint16_t tile=vram_word(v,base+2*((y/8)*cells+x/8));
    unsigned tx=x&7u,ty=y&7u;
    if (tile&0x800u) tx=7-tx;
    if (tile&0x1000u) ty=7-ty;
    unsigned p=(v->vram[(tile&0x7ffu)*32+ty*4+tx/2]>>((tx&1u)?0:4))&15u;
    *priority=tile>>15;*pixel=p?p+((tile>>9)&48u):0;
    return 1;
}
#if S3K_TONGARA_EXTRAS && DCRSDK_WIDESCREEN
/* TONGARA-EXTRAS: WIDESCREEN. The Blue Sphere floor past the 320, from the
 * Sonic Mania floor shapes (dcrsdk_ss_floor.c), which line up 1:1 with the
 * Mega Drive floor. Each frame the shape that best matches the game's own
 * floor is picked, and its two checker values take the game's colours, so
 * every stage's palette (and its cycling) carries on into the margins. */
extern const unsigned dcrsdk_ss_floor_frames;
extern const uint32_t dcrsdk_ss_floor_line[];
extern const uint16_t dcrsdk_ss_floor_runs[];
static struct {int on;unsigned frame,colour[3];} ss_floor;
static uint8_t ss_shape[224][424];                                 /* the shape in use, unpacked */
static unsigned ss_shape_frame=~0u;
static unsigned ss_floor_value(unsigned frame,int x,unsigned y) {   /* x: -52 to 371 */
    (void)frame;
    if (y>=224u || x<-52 || x>371) return 0;
    return ss_shape[y][x+52];
}
#endif
static unsigned plane_pixel(const S3kVdp *v,const uint8_t *vsram,unsigned plane,unsigned x,unsigned y,
                             unsigned cells_x,unsigned cells_y,unsigned *priority) {
    /* TONGARA-EXTRAS: WIDESCREEN. x is the game's screen x, so in the margins it
     * is below 0 (wrapped) or past 319. */
    {unsigned wp;if (plane==0 && window_pixel(v,x,y,&wp,priority)) return wp;}
    /* TONGARA-EXTRAS: WIDESCREEN. Off the levels, plane A stays inside the 320:
     * its other columns hold whatever was last left there. */
#if S3K_TONGARA_EXTRAS && DCRSDK_WIDESCREEN
    if (plane==0 && x>=320u && ss_floor.on) {
        unsigned value=ss_floor_value(ss_floor.frame,(int)x,y);
        *priority=1;return ss_floor.colour[value];         /* like the game's own floor and sky tiles */
    }
#endif
    if (plane==0 && x>=320u && v->memory && (v->memory->ram[S3K_RAM_GAME_MODE&65535u]&0x7fu)!=S3K_MODE_LEVEL &&
        (v->memory->ram[S3K_RAM_GAME_MODE&65535u]&0x7fu)!=S3K_MODE_DEMO &&
        (v->memory->ram[S3K_RAM_GAME_MODE&65535u]&0x7fu)!=0x34u) {             /* $34 before its own display: still the level's picture */
        *priority=0;return 0;
    }
    /* TONGARA-EXTRAS: WIDESCREEN. A background that holds still and is only
     * drawn for the 320 (Death Egg) is mirrored out from each edge. */
    if (plane==1 && x>=320u && v->memory && dcrsdk_mirror_background(v->memory))
        x=x>=0x80000000u?(unsigned)(-1-(int)x):639u-x;
    unsigned mode=v->registers[11]&3u;
    unsigned scroll_line=mode==3?y:mode==2?(y&~7u):0;
    unsigned scroll_base=(unsigned)(v->registers[13]&63u)<<10;
    int32_t horizontal=s3k_signed16(vram_word(v,scroll_base+scroll_line*4+plane*2));
    unsigned pair=x>=0x80000000u?0u:x>=320u?19u:(x>>4);                    /* TONGARA-EXTRAS: WIDESCREEN margins take the edge columns */
    if (x>=320u && (v->registers[11]&4u) && v->memory) {
        /* TONGARA-EXTRAS: WIDESCREEN. Column steps that repeat (Angel Island's
         * fire) carry on into the margins instead. */
        unsigned period=dcrsdk_column_scroll_period(v->memory);
        if (period) {
            int column=(int)x>>4;                                             /* x wraps below 0: arithmetic shift */
            while (column<0) column+=(int)period;
            while (column>19) column-=(int)period;
            pair=(unsigned)column;
        }
    }
    unsigned column=(v->registers[11]&4u)?pair*4u:0u;                     /* 2-cell column vertical scroll */
    unsigned vertical=s3k_be16(vsram+((column+plane*2)%80u))&0x7ffu;
    if (plane==0 && x>=320u && (v->registers[11]&4u) && v->memory) {
        /* TONGARA-EXTRAS: WIDESCREEN. The foreground's own column scroll past
         * the 20 columns, where the game worked it out (Apply_FGVScroll). */
        uint16_t value;
        if (dcrsdk_fg_vscroll_margin(v->memory,(int)x>>4,&value)) vertical=value&0x7ffu;
    }
    unsigned sx=(x-(uint32_t)horizontal)&(cells_x*8-1);
    /* TONGARA-EXTRAS: WIDESCREEN. Icecap 2's floe rows (scroll 0 to 127 to the
     * left) repeat every 128; columns past the 447 the console ever shows are
     * read 128 to the left. */
    if (plane==1 && horizontal<=0 && horizontal>=-127 && sx>=447u && v->memory && dcrsdk_icz2_floes(v->memory)) sx-=128u;
#if S3K_TONGARA_EXTRAS && DCRSDK_WIDESCREEN
    /* The starfield is drawn for the 40 columns the game shows: past the 320
     * it carries on from the other side of those 40, at the plane's scroll. */
    if (plane==1 && x>=320u && ss_floor.on && sx>=320u) sx-=320u;
#endif
    unsigned sy=(y+vertical)&(cells_y*8-1);
    unsigned base=plane?((unsigned)(v->registers[4]&7u)<<13):
                        ((unsigned)(v->registers[2]&56u)<<10);
    uint16_t tile=vram_word(v,base+2*((sy/8)*cells_x+sx/8));
    unsigned tx=sx&7u,ty=sy&7u;
    if (tile&0x800u) tx=7-tx;
    if (tile&0x1000u) ty=7-ty;
    unsigned address=(tile&0x7ffu)*32+ty*4+tx/2;
    unsigned pixel=(v->vram[address]>>((tx&1u)?0:4))&15u;
    *priority=tile>>15;
#if S3K_TONGARA_EXTRAS && DCRSDK_WIDESCREEN   /* Dreamcast port: the declarations are only there with WIDESCREEN */
    if (plane==1 && v->memory) {
        /* TONGARA-EXTRAS: WIDESCREEN. Death Egg's background from the Sonic
         * Origins picture, at the plane's own scroll, on its own palette line.
         * Past the picture's sides it is mirrored back. */
        const DcrsdkWideBackground *bg=dcrsdk_wide_level_background(v->memory);
        if (bg) {
            int px=(int)x-horizontal+bg->ox,py=(int)y+(int)vertical+bg->oy;
            px%=2*bg->width;if (px<0) px+=2*bg->width;
            if (px>=bg->width) px=2*bg->width-1-px;
            if (py<0) py=0;
            if (py>=bg->height) py=bg->height-1;
            uint8_t two=bg->pixels[(size_t)py*(size_t)(bg->width/2)+(size_t)(px/2)];
            unsigned entry=(px&1)?(two&15u):(two>>4);
            return entry+bg->line*16u;
        }
    }
#endif
#if S3K_TONGARA_EXTRAS && DCRSDK_WIDESCREEN
    /* TONGARA-EXTRAS: WIDESCREEN. Inside the 320 too, the Blue Sphere floor
     * (the cycling entries 8-15 of palette line 3) and the sky above it take
     * the same shape as the margins, so the globe is one piece with no join.
     * Anything else on the plane (the counters) is kept. */
    if (plane==0 && x<320u && ss_floor.on) {
        unsigned colour=pixel?pixel+((tile>>9)&48u):0;
        if (!colour || (colour>=0x38u && colour<=0x3fu)) return ss_floor.colour[ss_floor_value(ss_floor.frame,(int)x,y)];
    }
#endif
    return pixel?pixel+((tile>>9)&48u):0;
}
/* TONGARA-EXTRAS: WIDESCREEN. The pixels drawn beyond each side of the 320. */
static unsigned view_margin(const S3kVdp *v) {
    return (v->registers[12]&1u) && v->memory?dcrsdk_view_margin(v->memory):0u;
}
/* Shadow/highlight mode (register 12 bit 3) on a line. TONGARA-EXTRAS: a line interrupt can change it
 * partway down the frame (src/dcrsdk_line_shadow.c). */
static unsigned shadow_mode(const S3kVdp *v,unsigned y) {
#if S3K_TONGARA_EXTRAS && DCRSDK_LINE_SHADOW
    return dcrsdk_line_shadow(v,y);
#else
    (void)y;return v->registers[12]&8u;
#endif
}
static S3kResult preview_planes(const S3kVdp *v,const S3kRasterSplit *split,uint8_t *pixels,size_t capacity,
                                unsigned *width,unsigned *height) {
    if (!v || !pixels || !width || !height) return S3K_BAD_ARGUMENT;
    unsigned margin=view_margin(v);
    *width=(v->registers[12]&1u)?320+2*margin:256;
    *height=(v->registers[1]&8u)?240:224;
    if (capacity<(size_t)(*width)*(*height)) return S3K_OUTPUT_FULL;
    unsigned hx=v->registers[16]&3u,vy=(v->registers[16]>>4)&3u;
    static const unsigned cells[4]={32,64,0,128};
    if (hx==2 || vy==2 || (v->registers[12]&6u) ||
        (v->registers[11]&3u)==1 || cells[hx]*cells[vy]>4096u) return S3K_UNMAPPED;
#if S3K_TONGARA_EXTRAS && DCRSDK_WIDESCREEN
    ss_floor.on=0;
    if (margin && dcrsdk_ss_display(v->memory)) {
        /* The game's floor frame says which shape: running frames 0-15 are
         * every second rolling shape (the second eight with the colours
         * changed over), turning frames 16-22 every second turning shape.
         * The shape is unpacked once, when it changes. */
        unsigned frame=s3k_be16(v->memory->ram+0xe420u),shape;      /* Special_stage_anim_frame */
        if (frame<16u) shape=2u*(frame&7u); else if (frame<23u) shape=33u+2u*(frame-16u); else shape=ss_shape_frame<47u?ss_shape_frame:0u;
        if (shape>=dcrsdk_ss_floor_frames) shape=0;
        if (shape!=ss_shape_frame) {
            for (unsigned y=0;y<224u;y++) {
                uint8_t *row=ss_shape[y];unsigned x=0;
                for (uint32_t i=dcrsdk_ss_floor_line[shape*224u+y];i<dcrsdk_ss_floor_line[shape*224u+y+1u];i++) {
                    unsigned n=dcrsdk_ss_floor_runs[i]>>2,value=dcrsdk_ss_floor_runs[i]&3u;
                    while (n-- && x<424u) row[x++]=(uint8_t)value;
                }
                while (x<424u) row[x++]=0;
            }
            ss_shape_frame=shape;
        }
        /* Its two checker values take the game's own two floor colours. The
         * floor's eight palette entries hold those two, which the game cycles
         * to roll the floor forward: entries are compared by colour. */
        static uint16_t count[3][64];
        unsigned same[64];
        memset(count,0,sizeof count);
        for (unsigned k=0;k<64u;k++) same[k]=k;
        for (unsigned k=0x39u;k<0x40u;k++) for (unsigned j=0x38u;j<k;j++)
            if (s3k_be16(v->cram+2u*j)==s3k_be16(v->cram+2u*k)) {same[k]=j;break;}
        ss_floor.on=0;
        for (unsigned y=36;y<224u;y+=4) {
            const uint8_t *vsram=line_vsram(v,split,y);
            for (unsigned x=0;x<320u;x+=5u) {
                unsigned ap,a=same[plane_pixel(v,vsram,0,x,y,cells[hx],cells[vy],&ap)&63u];
                if (a>=0x38u) count[ss_shape[y][x+52u]][a]++;
            }
        }
        ss_floor.frame=shape;ss_floor.colour[0]=0;
        for (unsigned c=1;c<3u;c++) {
            unsigned top=0,k_best=0x38u+c;
            for (unsigned k=0x38u;k<64u;k++) if (count[c][k]>top) {top=count[c][k];k_best=k;}
            ss_floor.colour[c]=k_best;
        }
        ss_floor.on=1;
        if (getenv("S3K_SS_DUMP")) {static unsigned n;char name[64];FILE *q;   /* debug: floor + cell table for alignment work */
            snprintf(name,sizeof name,"%s-%04u.bin",getenv("S3K_SS_DUMP"),n++);q=fopen(name,"wb");
            if (q) {const uint8_t *ram=v->memory->ram;unsigned af=s3k_be16(ram+0xe420u)&0x1fu;uint32_t t=s3k_be32(ram+4u*af);
                fputc((int)ss_floor.frame,q);fputc((int)af,q);fputc(ram[0xe426],q);fputc((int)ss_floor.colour[1],q);
                ss_floor.on=0;
                for (unsigned y=0;y<224u;y++){const uint8_t *vs=line_vsram(v,split,y);for(unsigned x=0;x<320u;x++){unsigned ap;fputc((int)(plane_pixel(v,vs,0,x,y,cells[hx],cells[vy],&ap)&63u),q);}}
                ss_floor.on=1;
                fwrite(ram+(t&65535u),1,240u*6u,q);fwrite(v->cram,1,128,q);fclose(q);}}
        if (getenv("S3K_SS_PRIO")) {static const unsigned pts[][2]={{10,12},{160,12},{300,30},{20,120},{160,150},{300,200},{0,100}};
            for (unsigned i=0;i<7;i++){unsigned ap,bp,x=pts[i][0],y=pts[i][1];const uint8_t *vs=line_vsram(v,split,y);
                unsigned a=plane_pixel(v,vs,0,x,y,cells[hx],cells[vy],&ap),b=plane_pixel(v,vs,1,x,y,cells[hx],cells[vy],&bp);
                fprintf(stderr,"prio %u,%u A=%02X/%u B=%02X/%u\n",x,y,a,ap,b,bp);}
            {unsigned bp,x=(unsigned)-20;const uint8_t *vs=line_vsram(v,split,12);unsigned b=plane_pixel(v,vs,1,x,12,cells[hx],cells[vy],&bp);fprintf(stderr,"margin B=%02X/%u\n",b,bp);}}
    }
#endif
    for (unsigned y=0;y<*height;y++) {
        const uint8_t *vsram=line_vsram(v,split,y);unsigned shadow=shadow_mode(v,y);
        for (unsigned x=0;x<*width;x++) {
            unsigned color=v->registers[7]&63u;
            if (v->registers[1]&64u) {
                unsigned ap,bp;
                unsigned a=plane_pixel(v,vsram,0,x-margin,y,cells[hx],cells[vy],&ap);
                unsigned b=plane_pixel(v,vsram,1,x-margin,y,cells[hx],cells[vy],&bp);
                if (b) color=b;
                if (a && (!b || ap>=bp)) color=a;
                /* Shadow/highlight mode (register 12 bit 3): a pixel is shadowed unless a priority-1 plane pixel covers it. */
#if DCRSDK_FIX_SHADOW_PRIORITY
                /* TONGARA-EXTRAS: shadow priority fix. A priority-1 tile counts even where it is transparent. */
                if (shadow) {if (!(ap||bp)) color|=PIXEL_SHADOW;}
#else
                if (shadow) {if (!((a && ap)||(b && bp))) color|=PIXEL_SHADOW;}
#endif
            } else if (shadow) color|=PIXEL_SHADOW;
            pixels[(size_t)y*(*width)+x]=(uint8_t)color;
        }
    }
    return S3K_OK;
}
S3kResult s3k_vdp_preview_planes(const S3kVdp *v,uint8_t *pixels,size_t capacity,
                                unsigned *width,unsigned *height) {
    return preview_planes(v,NULL,pixels,capacity,width,height);
}
/* Colour 0-63 (plus the S/H bits) to 8-bit RGB, straight from a raw CRAM image.
 * Split out of s3k_vdp_preview_rgb so a host can colour a raster-split scanline
 * from split->cram without materialising a whole S3kVdp (64 KiB VRAM) local. */
void s3k_vdp_preview_cram_rgb(const uint8_t *cram,uint8_t index,uint8_t rgb[3]) {
    if (!cram || !rgb) return;
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
    if ((index&DCRSDK_LABEL_PIXEL)==DCRSDK_LABEL_PIXEL) {dcrsdk_title_back_rgb(index&15u,rgb);return;}   /* TONGARA-EXTRAS: the B label */
#endif
    uint16_t color=s3k_be16(cram+2*(index&63u));
    /* Normal intensity is level 2*c of 14, shadow c, highlight 7+c (Mega Drive S/H mode). */
    unsigned base=(index&PIXEL_SHADOW)?0u:(index&PIXEL_HIGHLIGHT)?7u:0u,mul=(index&(PIXEL_SHADOW|PIXEL_HIGHLIGHT))?1u:2u;
    rgb[0]=(uint8_t)((base+mul*((color>>1)&7u))*255u/14u);
    rgb[1]=(uint8_t)((base+mul*((color>>5)&7u))*255u/14u);
    rgb[2]=(uint8_t)((base+mul*((color>>9)&7u))*255u/14u);
}
void s3k_vdp_preview_rgb(const S3kVdp *v,uint8_t index,uint8_t rgb[3]) {
    if (!v || !rgb) return;
    s3k_vdp_preview_cram_rgb(v->cram,index,rgb);
}
S3kResult s3k_vdp_preview_scene(const S3kVdp *v,uint8_t *pixels,size_t capacity,
                               unsigned *width,unsigned *height) {
    return s3k_vdp_preview_scene_split(v,NULL,pixels,capacity,width,height);
}
S3kResult s3k_vdp_preview_scene_split(const S3kVdp *v,const S3kRasterSplit *split,uint8_t *pixels,size_t capacity,
                                     unsigned *width,unsigned *height) {
    if (!v) return S3K_BAD_ARGUMENT;
    S3kResult e=preview_planes(v,split,pixels,capacity,width,height);
    if (e!=S3K_OK || !(v->registers[1]&64u)) return e;
    unsigned maximum=(v->registers[12]&1u)?80:64,margin=view_margin(v);

    unsigned base=(unsigned)(v->registers[5]&(maximum==80?126u:127u))<<9;
    static const unsigned cells[4]={32,64,0,128};
    unsigned cx=cells[v->registers[16]&3u],cy=cells[(v->registers[16]>>4)&3u];
    for (unsigned y=0;y<*height;y++) {
        const uint8_t *sat=split && split->sprite_split && y<split->line?split->sprites:v->vram+base;
        unsigned links[80],count=0,index=0;uint8_t visited[80]={0};
        do {if(index>=maximum || visited[index])return S3K_BAD_STREAM;visited[index]=1;links[count++]=index;index=s3k_be16(sat+index*8+2)&127u;}while(index);
        uint8_t occupied[DCRSDK_WIDE_WIDTH]={0};const uint8_t *vsram=line_vsram(v,split,y);unsigned shadow=shadow_mode(v,y);
        int sprite_seen=0;
        for (unsigned entry=0;entry<count;entry++) {
            unsigned address=links[entry]*8;
            int sy=(int)(s3k_be16(sat+address)&511u)-128;
            unsigned size=s3k_be16(sat+address+2)>>8,h=(size&3u)+1,w=((size>>2)&3u)+1;
            if ((int)y<sy || (int)y>=sy+(int)h*8) continue;
            unsigned raw_x=s3k_be16(sat+address+6)&511u;
            /* X=0 masks later sprites on this scanline once a nonzero-X
             * sprite has been encountered. The gumball machine uses this
             * VDP feature to contain its capsules. */
            if (!raw_x) {if (sprite_seen) break; else continue;}
            sprite_seen=1;
            int sx=(int)raw_x-128+(int)margin;
            uint16_t attr=s3k_be16(sat+address+4);
            unsigned ty=(unsigned)((int)y-sy);
            if (attr&0x1000u) ty=h*8-1-ty;
            for (unsigned x=0;x<w*8;x++) {
                int screen=sx+(int)x;if (screen<0 || screen>=(int)*width || occupied[screen]) continue;
                unsigned tx=(attr&0x800u)?w*8-1-x:x;
                unsigned tile=((attr&0x7ffu)+(tx/8)*h+ty/8)&0x7ffu;
                unsigned byte=v->vram[tile*32+(ty&7u)*4+(tx&7u)/2];
                unsigned pixel=(byte>>((tx&1u)?0:4))&15u;
                if (!pixel) continue;
                occupied[screen]=1;
                uint8_t *out=&pixels[(size_t)y*(*width)+(unsigned)screen];
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
                if (s3k_be16(sat+address)&DCRSDK_LABEL_SPRITE) {*out=(uint8_t)(DCRSDK_LABEL_PIXEL|pixel);continue;}   /* TONGARA-EXTRAS: the B label's own palette line, in front */
#endif
                if (shadow && ((attr>>13)&3u)==3u && pixel>=14u) {   /* palette 3 colours 14/15 are operators */
                    if (pixel==14u) {if (*out&PIXEL_SHADOW) *out&=(uint8_t)~PIXEL_SHADOW; else *out|=PIXEL_HIGHLIGHT;}
                    else {*out|=PIXEL_SHADOW;*out&=(uint8_t)~PIXEL_HIGHLIGHT;}
                    continue;
                }
                unsigned ap,bp,a=plane_pixel(v,vsram,0,(unsigned)screen-margin,y,cx,cy,&ap);
                unsigned b=plane_pixel(v,vsram,1,(unsigned)screen-margin,y,cx,cy,&bp);
                if ((attr&0x8000u) || !((a && ap)||(b && bp))) {
                    uint8_t color=(uint8_t)(pixel+((attr>>9)&48u));
#if DCRSDK_FIX_SHADOW_PRIORITY
                    if (shadow && !(attr&0x8000u) && !(ap||bp)) color|=PIXEL_SHADOW;   /* TONGARA-EXTRAS: shadow priority fix */
#else
                    if (shadow && !(attr&0x8000u) && !((a && ap)||(b && bp))) color|=PIXEL_SHADOW;   /* low-priority sprite over a shadowed area */
#endif
                    pixels[(size_t)y*(*width)+(unsigned)screen]=color;
                }
            }
        }
    }
    return S3K_OK;
}
S3kResult s3k_preview_logo(S3kVdp *v,int japanese) {
    if (!v || !v->memory) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    S3kResult e=s3k_init_vdp(v);if (e!=S3K_OK) return e;
    e=s3k_vdp_control_write(v,0x8b03);if (e!=S3K_OK) return e;
    s3k_dma_queue_init(m);
    const uint8_t *art,*map,*palette;
    e=s3k_rom_slice(&m->rom,S3K_ROM_LOGO_ART,m->rom.size-S3K_ROM_LOGO_ART,&art);
    if (e!=S3K_OK) return e;
    size_t used,bytes,map_bytes;
    e=s3k_kosinski(art,m->rom.size-S3K_ROM_LOGO_ART,m->ram,0x8000,&used,&bytes);
    if (e!=S3K_OK) return e;
    int queued;
    e=s3k_dma_queue_add(m,0xff0000,0,(uint16_t)(bytes/2),&queued);
    if (e!=S3K_OK) return e;
    e=s3k_rom_slice(&m->rom,S3K_ROM_LOGO_MAP,m->rom.size-S3K_ROM_LOGO_MAP,&map);
    if (e!=S3K_OK) return e;
    e=s3k_enigma(map,m->rom.size-S3K_ROM_LOGO_MAP,0,m->ram+0x8000,0x4000,&used,&map_bytes);
    if (e!=S3K_OK) return e;
    if (japanese) memset(m->ram+0x83ac,0,4);
    e=s3k_plane_map_to_vram(v,m->ram+0x8000,map_bytes,0x40000003,39,27,&used);
    if (e!=S3K_OK) return e;
    e=s3k_vdp_dma_queue(v);if (e!=S3K_OK) return e;
    e=s3k_rom_slice(&m->rom,S3K_ROM_LOGO_PALETTE,32,&palette);
    if (e!=S3K_OK) return e;
    e=s3k_vdp_control_write(v,0xc000);
    if (e==S3K_OK) e=s3k_vdp_control_write(v,0);
    for (unsigned i=0;i<16 && e==S3K_OK;i++) e=s3k_vdp_data_write(v,s3k_be16(palette+i*2));
    if (e!=S3K_OK) return e;
    return s3k_vdp_control_write(v,0x8174);
}

/* Static level view adapter. Source block flips follow sub_4EA4A; this is
 * not LevelSetup, deformation, scrolling, or the original plane buffer loop. */
S3kResult s3k_preview_level_plane(S3kVdp *v,uint16_t world_x,uint16_t world_y,int background) {
    if (!v || !v->memory || background<0 || background>1) return S3K_BAD_ARGUMENT;
    static const unsigned cells[4]={32,64,0,128};
    unsigned width=cells[v->registers[16]&3u],height=cells[(v->registers[16]>>4)&3u];
    if (!width || !height || width*height>4096u) return S3K_UNMAPPED;
    unsigned base=background?((unsigned)(v->registers[4]&7u)<<13):((unsigned)(v->registers[2]&56u)<<10);
    for (unsigned y=0;y<height;y++) for (unsigned x=0;x<width;x++) {
        uint16_t px=(uint16_t)(world_x+x*8u),py=(uint16_t)(world_y+y*8u);uint32_t address;
        S3kResult e=s3k_find_tile(v->memory,px,py,background,&address);if (e!=S3K_OK) return e;
        uint16_t block=s3k_be16(v->memory->ram+(address&65535u));
        unsigned column=(px>>3)&1u,row=(py>>3)&1u;
        if (block&1024u) column^=1u;
        if (block&2048u) row^=1u;
        address=S3K_RAM_BLOCK_TABLE+(block&1023u)*8u+row*4u+column*2u;
        uint16_t tile=s3k_be16(v->memory->ram+(address&65535u));
        if (block&1024u) tile^=2048u;
        if (block&2048u) tile^=4096u;
        unsigned destination=(base+2u*(y*width+x))&65535u;
        s3k_vdp_dirty_mark(v,destination);s3k_vdp_dirty_mark(v,destination+1u);
        v->vram[destination]=(uint8_t)(tile>>8);v->vram[(destination+1u)&65535u]=(uint8_t)tile;
    }
    return S3K_OK;
}
