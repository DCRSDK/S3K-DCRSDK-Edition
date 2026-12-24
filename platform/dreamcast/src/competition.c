#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
static S3kResult slice(S3kMemory *m,uint32_t a,size_t n,const uint8_t **p) {
    a&=0xffffffu;
    if (a>=0xff0000u) { if (n>65536u-(a&65535u)) return S3K_TRUNCATED;*p=RAM(m,a);return S3K_OK; }
    return s3k_rom_slice(&m->rom,a,n,p);
}
static S3kResult frame(S3kMemory *m,uint16_t destination,uint8_t *o,unsigned index,
    uint16_t x,uint16_t y,unsigned flags,int clipped,unsigned *drawn) {
    uint32_t a=s3k_be32(o+12);const uint8_t *p;unsigned count=1;S3kResult e;
    if (clipped || !(flags&32u)) {
        e=slice(m,a+2*index,2,&p);if (e!=S3K_OK) return e;
        a+=(uint32_t)s3k_signed16(s3k_be16(p));e=slice(m,a,2,&p);if (e!=S3K_OK) return e;
        count=s3k_be16(p);a+=2;if (!count || count>32768) return S3K_OK;
    }
    unsigned n=clipped?count:(count<80-*drawn?count:80-*drawn);
    e=slice(m,a,6u*n,&p);if (e!=S3K_OK) return e;
    return clipped?s3k_render_sprite_pieces_clipped_at(m,destination,p,6u*n,count,s3k_be16(o+10),x,y,flags,drawn):
                   s3k_render_sprite_pieces_at(m,destination,p,6u*n,count,s3k_be16(o+10),x,y,flags,drawn);
}
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
/* TONGARA-EXTRAS: 68000 time: the piece count a mapping frame gives (the subq.w, bmi.s on it) */
static unsigned cost_pieces(S3kMemory *m,const uint8_t *o,unsigned index) {         /* TONGARA-EXTRAS: 68000 time */
    uint32_t a=s3k_be32(o+12);const uint8_t *p;                                     /* TONGARA-EXTRAS: 68000 time */
    if (slice(m,a+2*index,2,&p)!=S3K_OK) return 0;                                  /* TONGARA-EXTRAS: 68000 time */
    a+=(uint32_t)s3k_signed16(s3k_be16(p));                                         /* TONGARA-EXTRAS: 68000 time */
    if (slice(m,a,2,&p)!=S3K_OK) return 0;                                          /* TONGARA-EXTRAS: 68000 time */
    unsigned count=s3k_be16(p);return count<=32768u?count:0;                        /* TONGARA-EXTRAS: 68000 time */
}                                                                                   /* TONGARA-EXTRAS: 68000 time */
#else
#define cost_pieces(m,o,index) 0u                                                   /* TONGARA-EXTRAS: nothing counts the 68000's time */
#endif
static S3kResult viewport(S3kMemory *m,uint16_t destination,unsigned player) {
    unsigned drawn=player?0:2;uint8_t *camera=RAM(m,player?S3K_RAM_CAMERA_P2_COPY:S3K_RAM_CAMERA_COPY);
    uint16_t cx=s3k_be16(camera),cy=s3k_be16(camera+4),xwrap=s3k_be16(RAM(m,S3K_RAM_X_WRAP)),ywrap=s3k_be16(RAM(m,S3K_RAM_Y_WRAP));
    int page=s3k_be16(RAM(m,S3K_RAM_SPRITE_PAGE))!=0,started=*RAM(m,S3K_RAM_LEVEL_STARTED)!=0,debug=s3k_be16(RAM(m,S3K_RAM_DEBUG_MODE))!=0; /* TONGARA-EXTRAS: 68000 time: for the costs */
    if (!player) cpu_time(4,4,8,8,8,12,page?8:10);                                  /* TONGARA-EXTRAS: 68000 time: moveq, moveq, lea, lea, lea, tst.w, beq.s */
    else cpu_time(4,8,8,12,12,page?8:10);                                           /* TONGARA-EXTRAS: 68000 time: moveq, lea, lea, lea, tst.w, beq.s */
    if (page) cpu_time(12);                                                         /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(12,started?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (started) cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: jsr Render_HUD_P1 or Render_HUD_P2 */
    if (started && !player) cpu_time(12,debug?10:8);                                /* TONGARA-EXTRAS: 68000 time: Render_HUD_P1: tst.w, bne.s */
    if (started && (player || !debug)) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: rts */
    if (!player && *RAM(m,S3K_RAM_LEVEL_STARTED) && s3k_be16(RAM(m,S3K_RAM_DEBUG_MODE))) {
        S3kResult e=s3k_render_hud_at(m,destination,&drawn);if (e!=S3K_OK) return e;
    }
    /* Render_HUD_P2 is an immediate RTS in the combined game's source. */
    for (unsigned bucket=0;bucket<8;bucket++) {
        uint8_t *q=RAM(m,S3K_RAM_SPRITE_INPUT)+128*bucket;
        if (!player) q[0]=q[1];
        unsigned count=q[player?1:0]/2u;
        cpu_time(player?12:16,count?12:10);                                         /* TONGARA-EXTRAS: 68000 time: move.b or tst.b, beq.w */
        if (count) cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: lea */
        for (unsigned i=0;i<count;i++) {
            uint8_t *o=RAM(m,s3k_be16(q+2+2*i));if (!player) o[4]&=127;
            unsigned flags=o[4];
            int skip=(flags&(player?8u:16u))!=0,multi=(flags&64u)!=0;(void)skip;    /* TONGARA-EXTRAS: 68000 time: for the costs */
            if (!player) cpu_time(8,20,12,10,skip?10:12);                           /* TONGARA-EXTRAS: 68000 time: movea.w, andi.b, move.b, btst, bne.w */
            else cpu_time(8,12,10,skip?10:12);                                      /* TONGARA-EXTRAS: 68000 time: movea.w, move.b, btst, bne.w */
            if (!(flags&(player?8u:16u))) {
                uint16_t x=s3k_be16(o+16),y=s3k_be16(o+20);int visible=1;
                cpu_time(12,12,10,multi?10:12);                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, btst, bne.w */
                if (!multi) cpu_time(10,(flags&4u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
                if ((flags&4u) || (flags&64u)) {
                    x=(uint16_t)((x-cx+o[7])&xwrap);y=(uint16_t)((y-cy+o[6])&ywrap);
                    visible=x<320u+2u*o[7] && y<112u+2u*o[6];
                    int in_x=x<320u+2u*o[7],in_y=y<112u+2u*o[6];(void)in_y;         /* TONGARA-EXTRAS: 68000 time: for the costs */
                    cpu_time(4,8,12,4,12,4,4,8,4,in_x?(multi?12:8):10);             /* TONGARA-EXTRAS: 68000 time: moveq, sub.w, move.b, add.w, and.w, move.w, add.w, addi.w, cmp.w, bhs */
                    if (in_x) cpu_time(8,4,4,12,12,4,12,4,4,8,4,in_y?(multi?12:8):10);/* TONGARA-EXTRAS: 68000 time: addi.w, sub.w, moveq, sub.w, move.b, add.w, and.w, move.w, add.w, addi.w, cmp.w, bhs */
                    if (visible) cpu_time(8,4);                                     /* TONGARA-EXTRAS: 68000 time: addi.w, sub.w */
                    x=(uint16_t)(x+128-o[7]);y=(uint16_t)(y+128-o[6]);
                }
                if (visible) {
                    o[4]|=128;if (player) y=(uint16_t)(y+112);
                    if (player && !multi) cpu_time(8);                              /* TONGARA-EXTRAS: 68000 time: addi.w */
                    cpu_time(20,4,drawn<80?(multi?12:8):10);                        /* TONGARA-EXTRAS: 68000 time: ori.b, tst.w, bmi */
                    if (drawn<80) {
                        S3kResult e;
                        if (flags&64u) {
                            unsigned main_pieces=o[0x22]?cost_pieces(m,o,o[0x22]):0; /* TONGARA-EXTRAS: 68000 time: for the costs */
                            cpu_time(12,16,4,12,o[0x22]?8:10);                      /* TONGARA-EXTRAS: 68000 time: move.w, movea.l, moveq, move.b, beq.s */
                            if (o[0x22]) cpu_time(4,4,18,8,4,main_pieces?8:10);     /* TONGARA-EXTRAS: 68000 time: add.w, lea, adda.w, move.w, subq.w, bmi.s */
                            if (main_pieces) cpu_time(4,18);                        /* TONGARA-EXTRAS: 68000 time: move.w, jsr sub_1B070 */
                            if (o[0x22]) { e=frame(m,destination,o,o[0x22],x,y,flags,1,&drawn);if (e!=S3K_OK) return e; }
                            if (main_pieces) cpu_time(4,4,drawn>=80?10:12);         /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, bmi.w */
                            unsigned children=s3k_be16(o+22);
                            int to_children=!main_pieces || drawn<80;               /* TONGARA-EXTRAS: 68000 time: for the costs */
                            if (to_children) cpu_time(12,4,children?12:10);         /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, bcs.w */
                            if (to_children && children) cpu_time(8);               /* TONGARA-EXTRAS: 68000 time: lea */
                            for (unsigned child=0;child<children && drawn<80;child++) {
                                uint8_t *r=o+24+6*child;
                                unsigned pieces=cost_pieces(m,o,r[5]);              /* TONGARA-EXTRAS: 68000 time: for the costs */
                                cpu_time(8,8,8,12,8,12,8,12);                       /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, and.w, move.w, sub.w, addi.w, and.w */
                                if (player) cpu_time(8);                            /* TONGARA-EXTRAS: 68000 time: addi.w */
                                cpu_time(8,4,8,4,4,18,8,4,pieces?8:10);             /* TONGARA-EXTRAS: 68000 time: addq.w, moveq, move.b, add.w, lea, adda.w, move.w, subq.w, bmi.s */
                                if (pieces) cpu_time(8,18);                         /* TONGARA-EXTRAS: 68000 time: move.w, jsr sub_1B070 */
                                uint16_t sx=(uint16_t)((s3k_be16(r)-cx+128)&xwrap);
                                uint16_t sy=(uint16_t)((s3k_be16(r+2)-cy+128)&ywrap);
                                if (player) sy=(uint16_t)(sy+112);
                                e=frame(m,destination,o,r[5],sx,sy,flags,1,&drawn);if (e!=S3K_OK) return e;
                                if (pieces) cpu_time(8);                            /* TONGARA-EXTRAS: 68000 time: move.w */
                                cpu_time(4,drawn>=80?12:(child+1u==children?14:10));/* TONGARA-EXTRAS: 68000 time: tst.w, dbmi */
                            }
                            if (to_children && children) cpu_time(10);              /* TONGARA-EXTRAS: 68000 time: bra.w */
                        } else {
                            unsigned pieces=(flags&32u)?1:cost_pieces(m,o,o[0x22]); /* TONGARA-EXTRAS: 68000 time: for the costs */
                            cpu_time(16,4,10,(flags&32u)?10:8);                     /* TONGARA-EXTRAS: 68000 time: movea.l, moveq, btst, bne.s */
                            if (!(flags&32u)) cpu_time(12,4,18,8,4,pieces?8:10);    /* TONGARA-EXTRAS: 68000 time: move.b, add.w, adda.w, move.w, subq.w, bmi.s */
                            if (pieces) cpu_time(12,18);                            /* TONGARA-EXTRAS: 68000 time: move.w, jsr sub_1AF6C */
                            e=frame(m,destination,o,o[0x22],x,y,flags,0,&drawn);if (e!=S3K_OK) return e;
                        }
                    }
                }
            }
            cpu_time(player?16:12,i+1u<count?10:12);                                /* TONGARA-EXTRAS: 68000 time: subq.b, bne.w */
            q[player?1:0]=(uint8_t)(q[player?1:0]-2);
        }
        cpu_time(8,14,bucket<7u?10:12);                                             /* TONGARA-EXTRAS: 68000 time: lea, cmpa.l, blo.w */
    }
    cpu_time(4,drawn>=80?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
    if (drawn<80) cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: moveq */
    for (unsigned i=drawn;i<80;i++) cpu_time(8,8,i==79u?14:10);                     /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, dbf */
    for (unsigned i=drawn;i<80;i++) s3k_put16(m->ram+destination+8*i,0);
    return S3K_OK;
}
S3kResult s3k_render_sprite_competition(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    for (unsigned bucket=0;bucket<8;bucket++) {
        uint8_t *q=RAM(m,S3K_RAM_SPRITE_INPUT)+128*bucket;unsigned bytes=s3k_be16(q);
        if ((bytes&1u) || bytes>126) return S3K_BAD_STREAM;
        for (unsigned i=2;i<=bytes;i+=2) {
            unsigned a=s3k_be16(q+i);if (a<0x8000 || a>65536-0x4a) return S3K_BAD_STREAM;
            if ((m->ram[a+4]&64u) && (size_t)a+24u+6u*s3k_be16(m->ram+a+22)>65536u) return S3K_TRUNCATED;
        }
    }
    int alternate=s3k_be16(RAM(m,S3K_RAM_SPRITE_PAGE))!=0;
    uint16_t first=(uint16_t)(alternate?S3K_RAM_SPRITE_ALTERNATE:S3K_RAM_SPRITE_TABLE);
    uint16_t second=(uint16_t)(alternate?S3K_RAM_SPRITE_P2_ALTERNATE:S3K_RAM_SPRITE_P2);
    S3kResult e=viewport(m,first,0);if (e!=S3K_OK) return e;
    uint8_t *pair=RAM(m,S3K_RAM_SPRITE_INPUT)+2+128*2;
    uint32_t players=((S3K_RAM_PLAYER_1&65535u)<<16)|(S3K_RAM_PLAYER_2&65535u);
    cpu_time(16,14,s3k_be32(pair)==players?8:10);                                   /* TONGARA-EXTRAS: 68000 time: move.l, cmpi.l, bne.s */
    if (s3k_be32(pair)==players) cpu_time(4,16);                                    /* TONGARA-EXTRAS: 68000 time: swap, move.l */
    if (s3k_be32(pair)==players) s3k_put32(pair,(players<<16)|(players>>16));
    e=viewport(m,second,1);if (e!=S3K_OK) return e;
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: st.b, rts */
    *RAM(m,S3K_RAM_SPRITE_FLIP_PENDING)=255;
    return S3K_OK;
}
