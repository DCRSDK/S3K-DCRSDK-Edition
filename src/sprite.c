#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "s3k_eggrobo.h"
#include "dcrsdk_extras.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#if S3K_TONGARA_EXTRAS
/* TONGARA-EXTRAS: a flipped piece's width (byte_1AFD8) or height (byte_1B028) comes from a 16 byte
 * table indexed by the piece's size byte. Mappings that are not what they should be (debug mode's
 * object shown with the player's frame, on the AIZ vines or in the ending) can give a size past 15;
 * the console then reads the ROM bytes after the table and draws a piece of garbage. Those same
 * bytes are read here, rather than the game stopping. */
#define FLIP_WIDTHS 0x1afd8u
#define FLIP_HEIGHTS 0x1b028u
static int flip_size(const S3kMemory *m,uint32_t table,unsigned size,int usual) {
    if (size<16u) return usual;
    return table+size<m->rom.size?m->rom.bytes[table+size]:0;
}
#endif
/* sub_1AF6C writes pieces without touching pre-initialized SAT link bytes.
 * The source stores Y as a full word and coerces masked X=0 to X=1. */
S3kResult s3k_render_sprite_pieces_at(S3kMemory *m,uint16_t destination,const uint8_t *pieces,size_t bytes,
    unsigned count,uint16_t art,uint16_t x,uint16_t y,unsigned flags,unsigned *drawn) {
    if (!m || !pieces || !drawn || destination>65536u-640u || *drawn>80 || !count) return S3K_BAD_ARGUMENT;
    unsigned available=80-*drawn,n=count<available?count:available;
    if (bytes<(size_t)n*6) return S3K_TRUNCATED;
    const int wide=(int)dcrsdk_view_margin(m);                                       /* TONGARA-EXTRAS: WIDESCREEN */
    cpu_time(8,(flags&1u)?10:8,8,(flags&2u)?10:((flags&1u)?8:12));                  /* TONGARA-EXTRAS: 68000 time: lsr.b, bcs.s, lsr.b, bcs */
    for (unsigned i=0;i<n;i++) {
        const uint8_t *p=pieces+6*i;unsigned size=p[1];
        int dy=p[0]<128?p[0]:(int)p[0]-256,dx=s3k_signed16(s3k_be16(p+4));
#if S3K_TONGARA_EXTRAS
        if (flags&1u) dx=-dx-flip_size(m,FLIP_WIDTHS,size,8*(1+(int)(size>>2)));      /* TONGARA-EXTRAS: sizes past 15 read on into the ROM */
        if (flags&2u) dy=-dy-flip_size(m,FLIP_HEIGHTS,size,8*(1+(int)(size&3u)));
#else
        if ((flags&3u) && size>15) return S3K_BAD_STREAM;
        if (flags&1u) dx=-dx-8*(1+(size>>2));
        if (flags&2u) dy=-dy-8*(1+(size&3u));
#endif
        if (wide) {
            /* TONGARA-EXTRAS: WIDESCREEN. The VDP keeps 9 bits of X, so a piece
             * far off one side wraps round to the strip just past x 320,
             * which the wider picture shows. Pieces wholly off the wide picture
             * are left out instead (X 0 masks are kept). */
            int px=s3k_signed16((uint16_t)(x+dx))-128,w=8*(1+(int)(size>>2));
            if ((uint16_t)(x+dx) && (px+w<=-wide || px>=320+wide)) continue;
        }
        uint8_t *sat=m->ram+destination+8*(*drawn);
        s3k_put16(sat,(uint16_t)(y+dy));sat[2]=(uint8_t)size;
        s3k_put16(sat+4,(uint16_t)((art+s3k_be16(p+2))^((flags&3u)<<11)));
        uint16_t sx=(uint16_t)(x+dx)&511u;s3k_put16(sat+6,sx?sx:1);
        if ((flags&3u)==0) cpu_time(8,4,4,8,12,8,8,4,8,8,4,8,sx?10:8);              /* TONGARA-EXTRAS: 68000 time: loc_1AF76 to the bne.s */
        else if ((flags&3u)==1) cpu_time(8,4,4,8,8,8,8,8,4,8,8,8,4,14,4,4,8,sx?10:8);/* TONGARA-EXTRAS: 68000 time: loc_1AFA2 to the bne.s */
        else if ((flags&3u)==2) cpu_time(8,4,4,8,12,14,4,4,8,8,8,4,8,8,8,4,8,sx?10:8);/* TONGARA-EXTRAS: 68000 time: loc_1B038 to the bne.s */
        else if ((flags&3u)==3) cpu_time(8,4,4,8,14,4,4,8,8,8,8,8,4,8,8,8,4,14,4,4,8,sx?10:8);/* TONGARA-EXTRAS: 68000 time: loc_1AFE8 to the bne.s */
        if (!sx) cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: addq.w */
        cpu_time(8,4);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, subq.w */
        (*drawn)++;
        cpu_time(*drawn==80?12:(i+1==n?14:10));                                     /* TONGARA-EXTRAS: 68000 time: dbmi */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* sub_1B070 clips each piece. Rejected X pieces leave Y/size/tile writes
 * behind; vertical-only flips even write size before testing Y. */
S3kResult s3k_render_sprite_pieces_clipped_at(S3kMemory *m,uint16_t destination,const uint8_t *pieces,size_t bytes,
    unsigned count,uint16_t art,uint16_t x,uint16_t y,unsigned flags,unsigned *drawn) {
    if (!m || !pieces || !drawn || destination>65536u-640u || *drawn>80) return S3K_BAD_ARGUMENT;
    const unsigned wide=dcrsdk_view_margin(m);
    cpu_time(8,(flags&1u)?10:8,8,(flags&2u)?10:((flags&1u)?8:12));                  /* TONGARA-EXTRAS: 68000 time: lsr.b, bcs.s, lsr.b, bcs */
    for (unsigned i=0;i<count && *drawn<80;i++) {
        if (bytes<6u*(i+1u)) return S3K_TRUNCATED;
        const uint8_t *p=pieces+6*i;unsigned size=p[1];
        if ((flags&3u) && size>15) return S3K_BAD_STREAM;
        uint8_t *sat=m->ram+destination+8*(*drawn);
        int dy=p[0]<128?p[0]:(int)p[0]-256,dx=s3k_signed16(s3k_be16(p+4));
        if (flags&1u) dx=-dx-8*(1+(size>>2));
        if (flags&2u) dy=-dy-8*(1+(size&3u));
        if ((flags&3u)==2) sat[2]=(uint8_t)size;
        uint16_t sy=(uint16_t)(y+dy);
        if ((flags&3u)==0) cpu_time(8,4,4,8,sy<=96?10:8);                           /* TONGARA-EXTRAS: 68000 time: loc_1B07A to the bls.s */
        else if ((flags&3u)==1) cpu_time(8,4,4,8,sy<=96?10:8);                      /* TONGARA-EXTRAS: 68000 time: loc_1B0C6 to the bls.s */
        else if ((flags&3u)==2) cpu_time(8,4,4,8,12,14,4,4,8,sy<=96?10:8);          /* TONGARA-EXTRAS: 68000 time: loc_1B19C to the bls.s */
        else if ((flags&3u)==3) cpu_time(8,4,4,8,14,4,4,8,sy<=96?10:8);             /* TONGARA-EXTRAS: 68000 time: loc_1B12C to the bls.s */
        if (sy>96) cpu_time(8,sy>=352?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (sy<=96 || sy>=352) cpu_time(8,i+1==count?14:10);                        /* TONGARA-EXTRAS: 68000 time: addq.w, dbf */
        if (sy<=96 || sy>=352) continue;
        s3k_put16(sat,sy);sat[2]=(uint8_t)size;
        s3k_put16(sat+4,(uint16_t)((art+s3k_be16(p+2))^((flags&3u)<<11)));
        uint16_t sx=(uint16_t)(x+dx);
        if ((flags&3u)==0) cpu_time(8,12,8,8,4,8,8,4,8,sx<=96?10:8);                /* TONGARA-EXTRAS: 68000 time: the piece from the move.w to the bls.s */
        else if ((flags&3u)==1) cpu_time(8,8,8,8,8,4,8,8,8,4,14,4,4,8,sx<=96?10:8); /* TONGARA-EXTRAS: 68000 time: the piece from the move.w to the bls.s */
        else if ((flags&3u)==2) cpu_time(8,8,8,4,8,8,8,4,8,sx<=96?10:8);            /* TONGARA-EXTRAS: 68000 time: the piece from the move.w to the bls.s */
        else if ((flags&3u)==3) cpu_time(8,8,8,8,8,4,8,8,8,4,14,4,4,8,sx<=96?10:8); /* TONGARA-EXTRAS: 68000 time: the piece from the move.w to the bls.s */
        if (sx>96) cpu_time(8,sx>=448?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (sx<=96 || sx>=448) cpu_time(8,i+1==count?14:10);                        /* TONGARA-EXTRAS: 68000 time: subq.w, dbf */
        if (sx<=96u-wide || sx>=448u+wide) continue;                                /* TONGARA-EXTRAS: WIDESCREEN margins */
        s3k_put16(sat+6,sx);(*drawn)++;
        cpu_time(8,4,*drawn==80?12:(i+1==count?14:10));                             /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, dbmi */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_render_sprite_pieces(S3kMemory *m,const uint8_t *pieces,size_t bytes,
    unsigned count,uint16_t art,uint16_t x,uint16_t y,unsigned flags,unsigned *drawn) {
    return s3k_render_sprite_pieces_at(m,(uint16_t)S3K_RAM_SPRITE_TABLE,pieces,bytes,count,art,x,y,flags,drawn);
}
S3kResult s3k_render_sprite_pieces_clipped(S3kMemory *m,const uint8_t *pieces,size_t bytes,
    unsigned count,uint16_t art,uint16_t x,uint16_t y,unsigned flags,unsigned *drawn) {
    return s3k_render_sprite_pieces_clipped_at(m,(uint16_t)S3K_RAM_SPRITE_TABLE,pieces,bytes,count,art,x,y,flags,drawn);
}
static S3kResult slice(S3kMemory *m,uint32_t a,size_t n,const uint8_t **p) {
    a&=0xffffffu;
    if (a>=0xff0000u) {
        if (n>65536u-(a&65535u)) return S3K_TRUNCATED;
        *p=RAM(m,a);return S3K_OK;
    }
    return s3k_rom_slice(&m->rom,a,n,p);
}
static int frame_called;                                                            /* TONGARA-EXTRAS: 68000 time: set when a frame calls sub_1B070 */
static S3kResult multidraw_frame(S3kMemory *m,uint32_t mapping,unsigned frame,
    uint16_t art,uint16_t x,uint16_t y,unsigned flags,unsigned *drawn,int child) {
    const uint8_t *p;S3kResult e=slice(m,mapping+2u*frame,2,&p);if (e!=S3K_OK) return e;
    uint32_t a=mapping+(uint32_t)s3k_signed16(s3k_be16(p));
    e=slice(m,a,2,&p);if (e!=S3K_OK) return e;unsigned count=s3k_be16(p);
    frame_called=count && count<=32768;                                             /* TONGARA-EXTRAS: 68000 time: whether the bmi.s below is not taken */
    cpu_time(4,4,18,8,4,frame_called?8:10);                                         /* TONGARA-EXTRAS: 68000 time: add.w, lea, adda.w, move.w, subq.w, bmi.s */
    if (!count || count>32768) return S3K_OK;
    e=slice(m,a+2,6u*count,&p);if (e!=S3K_OK) return e;
    (void)child;
    cpu_time(child?8:4,18);                                                         /* TONGARA-EXTRAS: 68000 time: move.w d6,d3 (a child: move.w d6,-(sp)), jsr sub_1B070 */
    return s3k_render_sprite_pieces_clipped(m,p,6u*count,count,art,x,y,flags,drawn);
}
/* Original single-player and competition queue dispatch. */
S3kResult s3k_render_sprite_queue(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,s3k_be16(RAM(m,S3K_RAM_COMPETITION))?10:12);                        /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (s3k_be16(RAM(m,S3K_RAM_COMPETITION))) return s3k_render_sprite_competition(m);
    const int wide=(int)dcrsdk_view_margin(m);                                       /* TONGARA-EXTRAS: WIDESCREEN */
    for (unsigned bucket=0;bucket<8;bucket++) {
        uint8_t *q=RAM(m,S3K_RAM_SPRITE_INPUT)+128*bucket;unsigned bytes=s3k_be16(q);
        if ((bytes&1u) || bytes>126) return S3K_BAD_STREAM;
        for (unsigned i=2;i<=bytes;i+=2) {
            unsigned a=s3k_be16(q+i);if (a<0x8000 || a>65536-0x4a) return S3K_BAD_STREAM;
            if ((m->ram[a+4]&64u) && (size_t)a+24u+6u*s3k_be16(m->ram+a+22)>65536u) return S3K_TRUNCATED;
        }
    }
    unsigned drawn=0;
    cpu_time(4,4,8,8,8,12,*RAM(m,S3K_RAM_LEVEL_STARTED)?8:10);                      /* TONGARA-EXTRAS: 68000 time: moveq, moveq, lea, lea, lea, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_LEVEL_STARTED)) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr */
        S3kResult e=s3k_render_hud(m,&drawn);if (e!=S3K_OK) return e;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr */
        e=s3k_render_rings(m,&drawn);if (e!=S3K_OK) return e;
    }
    for (unsigned bucket=0;bucket<8;bucket++) {
        uint8_t *q=RAM(m,S3K_RAM_SPRITE_INPUT)+128*bucket;unsigned bytes=s3k_be16(q);
        cpu_time(8,bytes?12:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
        if (bytes) cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: lea */
        for (unsigned i=2;i<=bytes;i+=2) {
            uint8_t *o=m->ram+s3k_be16(q+i);o[4]&=127;unsigned flags=o[4];
            cpu_time(8,20,12,12,12,10,(flags&64u)?10:12);                           /* TONGARA-EXTRAS: 68000 time: movea.w, andi.b, move.b, move.w, move.w, btst, bne.w */
            cpu_time(10,(flags&64u)?((flags&4u)?10:8):((flags&4u)?8:10));           /* TONGARA-EXTRAS: 68000 time: btst, bne.s or beq.s */
            uint16_t x=s3k_be16(o+16),y=s3k_be16(o+20);int visible=1;
            if ((flags&64u) && !(flags&4u)) {
                int sx=s3k_signed16((uint16_t)(x-128)),sy=s3k_signed16((uint16_t)(y-128));
                visible=s3k_signed16((uint16_t)(sx+o[7]))>=-wide && s3k_signed16((uint16_t)(sx-o[7]))<320+wide &&
                        s3k_signed16((uint16_t)(sy+o[6]))>=0 && s3k_signed16((uint16_t)(sy-o[6]))<224;
#if S3K_TONGARA_EXTRAS
                int in_left=s3k_signed16((uint16_t)(sx+o[7]))>=0,in_right=s3k_signed16((uint16_t)(sx-o[7]))<320; /* TONGARA-EXTRAS: 68000 time: for the costs */
                int in_top=s3k_signed16((uint16_t)(sy+o[6]))>=0;                    /* TONGARA-EXTRAS: 68000 time: for the costs */
                cpu_time(4,12,8,4,4,in_left?12:10);                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b, subi.w, move.w, add.w, bmi.w */
                if (in_left) cpu_time(4,4,8,in_right?12:10);                        /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmpi.w, bge.w */
                if (in_left && in_right) cpu_time(8,12,8,4,4,in_top?12:10);         /* TONGARA-EXTRAS: 68000 time: addi.w, move.b, subi.w, move.w, add.w, bmi.w */
                if (in_left && in_right && in_top) cpu_time(4,4,8,visible?12:10);   /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmpi.w, bge.w */
#endif
                if (visible) cpu_time(8,10);                                        /* TONGARA-EXTRAS: 68000 time: addi.w, bra.s */
            }
            if (flags&4u) {
                x=(uint16_t)(x-s3k_be16(RAM(m,S3K_RAM_CAMERA_COPY)));
                int left=s3k_signed16((uint16_t)(x-o[7])),right=s3k_signed16((uint16_t)(x+o[7]));
                cpu_time(4,12,8,4,4,right<0?10:((flags&64u)?12:8));                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b, sub.w, move.w, add.w, bmi */
                if (right>=0) cpu_time(4,4,8,left>=320?10:((flags&64u)?12:8));      /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmpi.w, bge */
                visible=right>=-wide && left<320+wide;   /* TONGARA-EXTRAS: WIDESCREEN margins count as on screen */x=(uint16_t)(x+128);
                y=(uint16_t)((y-s3k_be16(RAM(m,S3K_RAM_CAMERA_COPY)+4)+o[6])&s3k_be16(RAM(m,S3K_RAM_Y_WRAP)));
                if (visible) cpu_time(8,12,12,4,12,4,4,8,4,y>=224u+2u*o[6]?10:((flags&64u)?12:8));/* TONGARA-EXTRAS: 68000 time: addi.w to the cmp.w, bhs */
                visible=visible && y<224u+2u*o[6];y=(uint16_t)(y+128-o[6]);
                if (visible) cpu_time(8,4);                                         /* TONGARA-EXTRAS: 68000 time: addi.w, sub.w */
            }
            if (wide && dcrsdk_object_hidden(m,s3k_be16(q+i))) visible=0;              /* TONGARA-EXTRAS: WIDESCREEN */
            if (wide && visible && dcrsdk_ending_parked(m,s3k_be16(q+i),(int)s3k_signed16(x)-128,o[7])) visible=0;   /* TONGARA-EXTRAS: WIDESCREEN */
#if S3K_TONGARA_EXTRAS
            if (wide && visible && dcrsdk_ending_new_outside(m,s3k_be16(q+i),(int)s3k_signed16(x)-128,o[7])) visible=0;   /* TONGARA-EXTRAS: WIDESCREEN, before it counts as parked */
#endif
            if (visible) {
                cpu_time(20,4,drawn>=80?10:((flags&64u)?12:8));                     /* TONGARA-EXTRAS: 68000 time: ori.b, tst.w, bmi */
                o[4]|=128;
                if (drawn<80 && (flags&64u)) {
                    uint32_t mapping=s3k_be32(o+12);uint16_t art=s3k_be16(o+10);S3kResult e;
                    cpu_time(12,16,4,12,o[0x22]?8:10);                              /* TONGARA-EXTRAS: 68000 time: move.w, movea.l, moveq, move.b, beq.s */
                    if (o[0x22]) {
                        e=multidraw_frame(m,mapping,o[0x22],art,x,y,flags,&drawn,0);if (e!=S3K_OK) return e;
                        if (frame_called) cpu_time(4,4,drawn>=80?10:12);            /* TONGARA-EXTRAS: 68000 time: move.w d3,d6, tst.w, bmi.w */
                    }
                    unsigned children=s3k_be16(o+22);
                    if (!(o[0x22] && frame_called && drawn>=80)) cpu_time(12,4,children?12:10);/* TONGARA-EXTRAS: 68000 time: move.w, subq.w, bcs.w */
                    if (children && !(o[0x22] && frame_called && drawn>=80)) cpu_time(8);/* TONGARA-EXTRAS: 68000 time: lea */
                    for (unsigned child=0;child<children && drawn<80;child++) {
                        uint8_t *record=o+24+6*child;uint16_t cx=s3k_be16(record),cy=s3k_be16(record+2);
                        cpu_time(8,8,10,(flags&4u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, btst, beq.s */
                        if (flags&4u) cpu_time(8,8,12,8,12);                        /* TONGARA-EXTRAS: 68000 time: sub.w, addi.w, sub.w, addi.w, and.w */
                        if (flags&4u) {
                            cx=(uint16_t)(cx-s3k_be16(RAM(m,S3K_RAM_CAMERA_COPY))+128);
                            cy=(uint16_t)((cy-s3k_be16(RAM(m,S3K_RAM_CAMERA_COPY)+4)+128)&s3k_be16(RAM(m,S3K_RAM_Y_WRAP)));
                        }
                        cpu_time(8,4,8);                                            /* TONGARA-EXTRAS: 68000 time: addq.w, moveq, move.b */
                        e=multidraw_frame(m,mapping,record[5],art,cx,cy,flags,&drawn,1);if (e!=S3K_OK) return e;
                        if (frame_called) cpu_time(8);                              /* TONGARA-EXTRAS: 68000 time: move.w (sp)+,d6 */
                        cpu_time(4,drawn>=80?12:(child+1==children?14:10));         /* TONGARA-EXTRAS: 68000 time: tst.w, dbmi */
                    }
                    if (children && !(o[0x22] && frame_called && drawn>=80)) cpu_time(10);/* TONGARA-EXTRAS: 68000 time: bra.w */
                } else if (drawn<80) {
                    const uint8_t *p;uint32_t a=s3k_be32(o+12);unsigned count=1;
                    S3kResult e;
                    cpu_time(16,4,10,(flags&32u)?10:8);                             /* TONGARA-EXTRAS: 68000 time: movea.l, moveq, btst, bne.s */
                    int replacement=s3k_eggrobo_frame(m,o,&p,&count);
#if S3K_TONGARA_EXTRAS
                    if (!replacement) replacement=dcrsdk_sprite_pieces(m,o,&p,&count);      /* TONGARA-EXTRAS: extras art */
#endif
                    if (!replacement && !(flags&32u)) {
                        e=slice(m,a+2u*o[0x22],2,&p);if (e!=S3K_OK) return e;
                        a+=(uint32_t)s3k_signed16(s3k_be16(p));
                        e=slice(m,a,2,&p);if (e!=S3K_OK) return e;
                        count=s3k_be16(p);a+=2;
                        if (count>32768) count=0;
                        cpu_time(12,4,18,8,4,count?8:10);                           /* TONGARA-EXTRAS: 68000 time: move.b, add.w, adda.w, move.w, subq.w, bmi.s */
                    }
                    if (count) {
                        unsigned n=count<80-drawn?count:80-drawn;
                        if(!replacement){e=slice(m,a,6u*n,&p);if (e!=S3K_OK) return e;}
                        cpu_time(12,18);                                            /* TONGARA-EXTRAS: 68000 time: move.w, jsr */
                        e=s3k_render_sprite_pieces(m,p,6u*n,count,s3k_be16(o+10),x,y,flags,&drawn);
                        if (e!=S3K_OK) return e;
                    }
                }
            }
            s3k_put16(q,(uint16_t)(s3k_be16(q)-2));
            cpu_time(12,s3k_be16(q)?10:12);                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bne.w */
        }
        cpu_time(14,bucket?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: cmpa.l, bne.s */
        if (!bucket) cpu_time(16,*RAM(m,S3K_RAM_CURRENT_ZONE)==9?8:10);             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (!bucket && *RAM(m,S3K_RAM_CURRENT_ZONE)==9) {
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr */
            S3kResult e=s3k_render_lrz_rocks(m,&drawn);if (e!=S3K_OK) return e;
        }
        cpu_time(8,14,bucket<7?10:12);                                              /* TONGARA-EXTRAS: 68000 time: lea, cmpa.l, blo.w */
    }
    cpu_time(4,drawn>=80?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, bmi.s */
    if (drawn<80) cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: moveq */
    for (unsigned i=drawn;i<80;i++) {
        cpu_time(8,8,i==79?14:10);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, dbf */
        s3k_put16(RAM(m,S3K_RAM_SPRITE_TABLE)+8*i,0);
    }
    *RAM(m,S3K_RAM_SPRITES_DRAWN)=(uint8_t)drawn;
    cpu_time(8,4,12,12,s3k_be16(RAM(m,S3K_RAM_SPRITE_MASK))?8:10);                  /* TONGARA-EXTRAS: 68000 time: subi.w, neg.w, move.b, tst.w, beq.s */
    if (s3k_be16(RAM(m,S3K_RAM_SPRITE_MASK))) {
        cpu_time(16,RAM(m,S3K_RAM_PLAYER_1)[5]<6?8:10);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if (RAM(m,S3K_RAM_PLAYER_1)[5]<6) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: clr.w */
        if (RAM(m,S3K_RAM_PLAYER_1)[5]<6) s3k_put16(RAM(m,S3K_RAM_SPRITE_MASK),0);
        cpu_time(8,8,4);                                                            /* TONGARA-EXTRAS: 68000 time: lea, move.w, moveq */
        for (unsigned i=0;i<79;i++) {
            uint8_t *sat=RAM(m,S3K_RAM_SPRITE_TABLE)+8*i;
            cpu_time(8,8,s3k_be16(sat+4)==0x7c0?12:(i==78?14:10));                  /* TONGARA-EXTRAS: 68000 time: addq.w, cmp.w, dbeq */
            if (s3k_be16(sat+4)==0x7c0) cpu_time(8,16,16,4,i<78?10:8);              /* TONGARA-EXTRAS: 68000 time: bne.s, move.w, clr.w, subq.w, bpl.s */
            else if (i==78) cpu_time(10);                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
            if (s3k_be16(sat+4)==0x7c0) { s3k_put16(sat+6,1);s3k_put16(sat+14,0); }
        }
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_init_sprite_table2(S3kMemory *m,uint16_t destination) {
    if (!m || destination>65536u-640u) return S3K_BAD_ARGUMENT;
    cpu_time(4,4,4);                                                                /* TONGARA-EXTRAS: 68000 time: Init_SpriteTable2: moveq, moveq, moveq */
    for (unsigned i=0;i<80;i++) {
        cpu_time(8,12,4,8,i<79u?10:14);                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.b, addq.w, addq.w, dbf */
        uint8_t *sat=m->ram+destination+8*i;s3k_put16(sat,0);sat[3]=(uint8_t)(i==79?0:i+1);
    }
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    return S3K_OK;
}
S3kResult s3k_init_sprite_table_2player(S3kMemory *m,uint16_t destination) {
    if (!m || destination>65536u-16u) return S3K_BAD_ARGUMENT;
    uint8_t *p=m->ram+destination;
    cpu_time(8,20,20,20,20,16);                                                     /* TONGARA-EXTRAS: 68000 time: Init_SpriteTable_2Player: lea, move.l, move.l, move.l, move.l, rts */
    s3k_put32(p,0x00eb0301);s3k_put32(p+4,1);s3k_put32(p+8,0x00eb0302);s3k_put32(p+12,0);
    return S3K_OK;
}
S3kResult s3k_init_sprite_table(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    s3k_put16(RAM(m,S3K_RAM_SPRITE_MASK),0);s3k_put16(RAM(m,S3K_RAM_SPRITE_PAGE),0);
    s3k_put16(RAM(m,S3K_RAM_SPRITE_FLIP_PENDING),0);
    int two=s3k_be16(RAM(m,S3K_RAM_COMPETITION))!=0;                                /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(16,24,12,two?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: Init_SpriteTable: clr.w, clr.l, tst.w, beq.s */
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: lea */
    if (two) cpu_time(18);                                                          /* TONGARA-EXTRAS: 68000 time: bsr.s Init_SpriteTable2 */
    S3kResult e=s3k_init_sprite_table2(m,(uint16_t)S3K_RAM_SPRITE_TABLE);
    if (e!=S3K_OK || !s3k_be16(RAM(m,S3K_RAM_COMPETITION))) return e;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s Init_SpriteTable_2Player */
    e=s3k_init_sprite_table_2player(m,(uint16_t)S3K_RAM_SPRITE_TABLE);
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: lea, bsr.s Init_SpriteTable2 */
    if (e==S3K_OK) e=s3k_init_sprite_table2(m,(uint16_t)S3K_RAM_SPRITE_ALTERNATE);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s Init_SpriteTable_2Player */
    if (e==S3K_OK) e=s3k_init_sprite_table_2player(m,(uint16_t)S3K_RAM_SPRITE_ALTERNATE);
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: lea, bsr.s Init_SpriteTable2 */
    if (e==S3K_OK) e=s3k_init_sprite_table2(m,(uint16_t)S3K_RAM_SPRITE_P2);
    cpu_time(12,10);                                                                /* TONGARA-EXTRAS: 68000 time: lea, bra.s Init_SpriteTable2 */
    if (e==S3K_OK) e=s3k_init_sprite_table2(m,(uint16_t)S3K_RAM_SPRITE_P2_ALTERNATE);
    return e;
}
