/* Blue Sphere special stage, group A (sonic3k.asm lines 10621-11341, plus VInt_1C):
 * SpecialStage (Game_mode $34) entry and main loop, sub_85B0 (layout/palette setup),
 * Rotate_SSPal, Update_SSMap, SS_Pal_Map_Ptrs users, Draw_SSNum,
 * AllocateObjectAfterCurrent_SpecialStage and Obj_SStage_8DF8.
 * Reads every table/art/palette from the supplied ROM; nothing is compiled in. */
#include "s3k.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_ss_a.h"
#include <string.h>

#define TRY(x) do {S3kResult try_e_=(x);if (try_e_!=S3K_OK) return try_e_;} while (0)
#define RAMP(m,a) ((m)->ram+((a)&65535u))
#define OBJECT_SIZE 0x4au

/* ---- bus-independent memory helpers (RAM at $FF0000+, otherwise ROM) ---------------- */
static S3kResult rd8(S3kMemory *m,uint32_t a,uint8_t *v) {
    a&=0xffffffu;if (a>=0xff0000u) {*v=*RAMP(m,a);return S3K_OK;}
    const uint8_t *p;TRY(s3k_rom_slice(&m->rom,a,1,&p));*v=*p;return S3K_OK;
}
static S3kResult rd16(S3kMemory *m,uint32_t a,uint16_t *v) {
    a&=0xffffffu;if (a>=0xff0000u) {*v=s3k_be16(RAMP(m,a));return S3K_OK;}
    const uint8_t *p;TRY(s3k_rom_slice(&m->rom,a,2,&p));*v=s3k_be16(p);return S3K_OK;
}
static S3kResult rd32(S3kMemory *m,uint32_t a,uint32_t *v) {
    a&=0xffffffu;if (a>=0xff0000u) {*v=s3k_be32(RAMP(m,a));return S3K_OK;}
    const uint8_t *p;TRY(s3k_rom_slice(&m->rom,a,4,&p));*v=s3k_be32(p);return S3K_OK;
}
static uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAMP(m,a));}
static void wr16(S3kMemory *m,uint32_t a,uint16_t v) {s3k_put16(RAMP(m,a),v);}
static void wr32(S3kMemory *m,uint32_t a,uint32_t v) {s3k_put32(RAMP(m,a),v);}
static int32_t sx16(uint32_t v) {return (int32_t)(int16_t)(uint16_t)v;}
static S3kResult kos_to_ram_start(S3kMemory *m,uint32_t src) {          /* Kos_Decomp to RAM_start */
    const uint8_t *p;size_t used,written;
    TRY(s3k_rom_slice(&m->rom,src,m->rom.size-src,&p));
    return s3k_kosinski(p,m->rom.size-src,m->ram,sizeof m->ram,&used,&written);
}
#define VDPCOMM_VRAM_WRITE(a) ((((uint32_t)(a)&0x3fffu)<<16)|((uint32_t)(a)>>14)|0x40000000u)
static S3kResult vdp_control_long(S3kVdp *v,uint32_t c) {
    TRY(s3k_vdp_control_write(v,(uint16_t)(c>>16)));return s3k_vdp_control_write(v,(uint16_t)c);
}
static S3kResult vdp_data_long(S3kVdp *v,uint32_t d) {
    TRY(s3k_vdp_data_write(v,(uint16_t)(d>>16)));return s3k_vdp_data_write(v,(uint16_t)d);
}

/* ---- sub_85B0 ---------------------------------------------------------------------- */
/* Shared tail: copy the stage palette (a1 = ROM pointer) into Target_palette ($70/$50 areas). */
static S3kResult ss_set_palette(S3kMemory *m,uint32_t a1) {                       /* loc_86A6 */
    uint32_t x;
    cpu_time(16,24,24,24,24,28,20,16);                                              /* TONGARA-EXTRAS: 68000 time: move.l, four move.l, move.l, move.w, rts */
    wr32(m,S3K_SSA_RAM_SPECIAL_STAGE_PALETTE_ADDR,a1);
    for (unsigned i=0;i<4;i++,a1+=4) {TRY(rd32(m,a1,&x));wr32(m,S3K_SSA_RAM_TARGET_PALETTE+0x70u+4u*i,x);}
    TRY(rd32(m,a1+0x10u,&x));wr32(m,S3K_SSA_RAM_TARGET_PALETTE+0x50u,x);
    uint16_t w;TRY(rd16(m,a1+0x14u,&w));wr16(m,S3K_SSA_RAM_TARGET_PALETTE+0x54u,w);
    return S3K_OK;
}
S3kResult s3k_ss_sub_85b0(S3kMemory *m,S3kSsRegs *r) {
    uint32_t a1,a2,x;uint16_t d0,d1,w;uint8_t d2,d3,b;
    (void)r;
    cpu_time(12,*RAMP(m,S3K_SSA_RAM_BLUE_SPHERES_STAGE_FLAG)?10:12);                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if (*RAMP(m,S3K_SSA_RAM_BLUE_SPHERES_STAGE_FLAG)) goto loc_86C8;
    cpu_time(12,12,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, movea.l, lea, bsr.w Kos_Decomp */
    TRY(rd32(m,S3K_SSA_ROM_SSCOMPRESSEDLAYOUTPTRS,&x));TRY(kos_to_ram_start(m,x));   /* movea.l (a0),a0; Kos_Decomp */
    cpu_time(12,12,12,ram16(m,S3K_SSA_RAM_SK_ALONE_FLAG)?8:10);                     /* TONGARA-EXTRAS: 68000 time: lea, move.b, tst.w, beq.s */
    if (ram16(m,S3K_SSA_RAM_SK_ALONE_FLAG)) cpu_time(12,4,10);                      /* TONGARA-EXTRAS: 68000 time: lea, moveq, bra.s */
    a2=S3K_SSA_ROM_SSTAGELAYOUTPTRS;
    d3=*RAMP(m,S3K_SSA_RAM_CHAOS_EMERALD_COUNT);d2=0;
    if (ram16(m,S3K_SSA_RAM_SK_ALONE_FLAG)) {a2=S3K_SSA_ROM_SSLAYOUTOFFS_RAM;d2=0;goto loc_85F4;}
    d2=*RAMP(m,S3K_SSA_RAM_SK_SPECIAL_STAGE_FLAG);
    cpu_time(12,d2?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: loc_85E4: move.b, beq.s */
    if (d2) cpu_time(12,12);                                                        /* TONGARA-EXTRAS: 68000 time: lea, move.b */
    if (d2) {a2=S3K_SSA_ROM_SSLAYOUTOFFS_RAM;d3=*RAMP(m,S3K_SSA_RAM_SUPER_EMERALD_COUNT);}
loc_85F4:
    d0=0;
    cpu_time(12,*RAMP(m,S3K_SSA_RAM_DEBUG_CHEAT_FLAG)?8:10);                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (*RAMP(m,S3K_SSA_RAM_DEBUG_CHEAT_FLAG)) {
        cpu_time(12,16,*RAMP(m,S3K_SSA_RAM_CTRL_1)&0x40u?10:8);                     /* TONGARA-EXTRAS: 68000 time: move.w, btst, bne.s */
        d0=ram16(m,S3K_SSA_RAM_SOUND_TEST_SOUND);
        if (*RAMP(m,S3K_SSA_RAM_CTRL_1)&0x40u) goto loc_8630;                   /* btst #button_A,(Ctrl_1) */
    }
    cpu_time(4,12,8,d3>=7u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_8606: moveq, move.b, cmpi.b, bhs.s */
    d0=*RAMP(m,S3K_SSA_RAM_CURRENT_SPECIAL_STAGE);                               /* loc_8606 */
    if (d3>=7u) goto loc_8630;                                                   /* cmpi.b #7,d3; bhs */
    cpu_time(4,8,4);                                                                /* TONGARA-EXTRAS: 68000 time: moveq, lea, add.b */
    d1=5;d2=(uint8_t)(d2+d2);
    for (;;) {                                                                   /* loc_861A */
        TRY(rd8(m,S3K_SSA_RAM_COLLECTED_EMERALDS_ARRAY+(uint32_t)sx16(d0),&b));   /* (a1,d0.w): a 24-bit bus address, may wrap into ROM */
        cpu_time(14,b==d2?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: cmp.b, beq.s */
        if (b==d2) goto loc_8630;
        d0=(uint16_t)(d0+1u);
        cpu_time(4,8,d0<7u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: addq.w, cmpi.w, blo.s */
        if (d0<7u) continue;
        d0=0;d1=(uint16_t)(d1-1u);
        cpu_time(4,d1!=0xffffu?10:14);                                              /* TONGARA-EXTRAS: 68000 time: moveq, dbf */
        if (d1!=0xffffu) continue;
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: moveq */
        d0=7;break;
    }
loc_8630:
    cpu_time(8,12,4,10,18,12,ram16(m,S3K_SSA_RAM_SK_ALONE_FLAG)?10:8);              /* TONGARA-EXTRAS: 68000 time: andi.w, move.b, move.w, lsl.w, movea.l, tst.w, bne.s */
    if (!ram16(m,S3K_SSA_RAM_SK_ALONE_FLAG)) {                                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,*RAMP(m,S3K_SSA_RAM_SK_SPECIAL_STAGE_FLAG)?10:8);               /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!*RAMP(m,S3K_SSA_RAM_SK_SPECIAL_STAGE_FLAG)) cpu_time(16);              /* TONGARA-EXTRAS: 68000 time: adda.l */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    d0&=7u;*RAMP(m,S3K_SSA_RAM_CURRENT_SPECIAL_STAGE)=(uint8_t)d0;
    d1=d0;d0=(uint16_t)(d0<<2);
    TRY(rd32(m,a2+(uint32_t)sx16(d0),&a2));
    /* Sonic3_Complete=0 */
    if (!ram16(m,S3K_SSA_RAM_SK_ALONE_FLAG) && !*RAMP(m,S3K_SSA_RAM_SK_SPECIAL_STAGE_FLAG)) a2+=S3K_SSA_ROM_LOCKON_ROM_START;
    cpu_time(8,4,8);                                                                /* TONGARA-EXTRAS: 68000 time: loc_8652: lea, moveq, move.w */
    for (unsigned n=0;n<64u;n++) cpu_time(12,n<63u?10:14);                          /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    for (unsigned n=0;n<256u;n++) cpu_time(20,n<255u?10:14);                        /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    for (unsigned n=0;n<64u;n++) cpu_time(12,n<63u?10:14);                          /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    cpu_time(16,16,16,16,14,12,8,18,12,ram16(m,S3K_SSA_RAM_SK_ALONE_FLAG)?10:8);    /* TONGARA-EXTRAS: 68000 time: four move.w, lsl.w, lea, lea, movea.l, tst.w, bne.s */
    if (!ram16(m,S3K_SSA_RAM_SK_ALONE_FLAG)) cpu_time(12,*RAMP(m,S3K_SSA_RAM_SK_SPECIAL_STAGE_FLAG)?8:10);/* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (ram16(m,S3K_SSA_RAM_SK_ALONE_FLAG) || *RAMP(m,S3K_SSA_RAM_SK_SPECIAL_STAGE_FLAG)) cpu_time(8);/* TONGARA-EXTRAS: 68000 time: loc_86A2: lea */
    {   /* loc_8652 */
        uint32_t a3=S3K_SSA_RAM_SSTAGE_LAYOUT_BUFFER;
        memset(RAMP(m,a3),0,0x100);a3+=0x100u;
        for (unsigned i=0;i<0x100;i++) {TRY(rd32(m,a2,&x));wr32(m,a3,x);a2+=4u;a3+=4u;}   /* bytesToLcnt($400) */
        memset(RAMP(m,a3),0,0x100);
    }
    TRY(rd16(m,a2,&w));wr16(m,S3K_SSA_RAM_SPECIAL_STAGE_ANGLE,w);
    TRY(rd16(m,a2+2u,&w));wr16(m,S3K_SSA_RAM_SPECIAL_STAGE_X_POS,w);
    TRY(rd16(m,a2+4u,&w));wr16(m,S3K_SSA_RAM_SPECIAL_STAGE_Y_POS,w);
    TRY(rd16(m,a2+6u,&w));wr16(m,S3K_SSA_RAM_SPECIAL_STAGE_RINGS_LEFT,w);
    d1=(uint16_t)(d1<<4);
    TRY(rd32(m,S3K_SSA_ROM_SS_PAL_MAP_PTRS+4u+(uint32_t)sx16(d1),&a1));
    if (ram16(m,S3K_SSA_RAM_SK_ALONE_FLAG) || *RAMP(m,S3K_SSA_RAM_SK_SPECIAL_STAGE_FLAG)) a1+=0x130u;   /* loc_86A2 */
    return ss_set_palette(m,a1);

loc_86C8: {                                                                      /* Blue Spheres stage */
        uint32_t a4=S3K_SSA_RAM_BLUE_SPHERES_CURRENT_STAGE,t=S3K_SSA_ROM_WORD_87BA;
        cpu_time(12,16,12,18);                                                      /* TONGARA-EXTRAS: 68000 time: lea, movea.l, lea, bsr.w Kos_Decomp */
        TRY(rd32(m,S3K_SSA_ROM_SSCOMPRESSEDLAYOUTPTRS+4u,&x));TRY(kos_to_ram_start(m,x));
        cpu_time(8,4,8);                                                            /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.w */
        for (unsigned n=0;n<384u;n++) cpu_time(12,n<383u?10:14);                    /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        cpu_time(16,16,16,16,16,16,8,8,4);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.w, clr.w, clr.w, lea, lea, moveq */
        memset(RAMP(m,S3K_SSA_RAM_SSTAGE_LAYOUT_BUFFER),0,0x600);
        *RAMP(m,S3K_SSA_RAM_CURRENT_SPECIAL_STAGE)=0;
        wr16(m,S3K_SSA_RAM_SPECIAL_STAGE_ANGLE,0x4000);wr16(m,S3K_SSA_RAM_SPECIAL_STAGE_X_POS,0x1000);
        wr16(m,S3K_SSA_RAM_SPECIAL_STAGE_Y_POS,0x300);wr16(m,S3K_SSA_RAM_SPECIAL_STAGE_RINGS_LEFT,0);
        wr16(m,S3K_SSA_RAM_BLUE_SPHERES_DIFFICULTY,0);
        for (int d7=3;d7>=0;d7--) {                                              /* loc_8716 */
            uint32_t base=S3K_SSA_RAM_START;uint16_t c0,c3,c4,c5,c6;
            cpu_time(12,8,8,4,14,16,8,4,14,16,8,22,12,8,8,8,8,8,12,4);              /* TONGARA-EXTRAS: 68000 time: loc_8716: lea, move.b, andi.w, moveq, move.b, add.w, lea, moveq, move.b, add.w, lea, lsl.w, lea, four move.w, lea, lea, moveq */
            c0=(uint16_t)(*RAMP(m,a4)&0x7fu);a4++;
            wr16(m,S3K_SSA_RAM_SPECIAL_STAGE_RINGS_LEFT,(uint16_t)(ram16(m,S3K_SSA_RAM_SPECIAL_STAGE_RINGS_LEFT)+*RAMP(m,base+c0)));
            base+=0x80u;
            wr16(m,S3K_SSA_RAM_BLUE_SPHERES_DIFFICULTY,(uint16_t)(ram16(m,S3K_SSA_RAM_BLUE_SPHERES_DIFFICULTY)+*RAMP(m,base+c0)));
            base+=0x80u;
            c0=(uint16_t)(c0<<8);base+=(uint32_t)sx16(c0);
            TRY(rd16(m,t,&c3));TRY(rd16(m,t+2u,&c4));TRY(rd16(m,t+4u,&c5));TRY(rd16(m,t+6u,&c6));t+=8u;
            uint32_t a3=S3K_SSA_RAM_SSTAGE_LAYOUT_BUFFER+0x100u+(uint32_t)sx16(c6);
            for (int row=0xf;row>=0;row--) {                                     /* loc_8756 */
                uint16_t c2=c4;
                cpu_time(4,4);                                                      /* TONGARA-EXTRAS: 68000 time: loc_8756: move.w, moveq */
                for (int col=0;col<16;col++) {                                   /* loc_875A */
                    cpu_time(18,4,col<15?10:14);                                    /* TONGARA-EXTRAS: 68000 time: move.b, add.w, dbf */
                    *RAMP(m,a3)=*RAMP(m,base+(uint32_t)sx16(c2));a3++;
                    c2=(uint16_t)(c2+c3);
                }
                a3+=0x10u;c4=(uint16_t)(c4+c5);
                cpu_time(8,4,row?10:14);                                            /* TONGARA-EXTRAS: 68000 time: lea, add.w, dbf */
            }
            cpu_time(d7?10:14);                                                     /* TONGARA-EXTRAS: 68000 time: dbf */
        }
        cpu_time(4,12,4,8,14,12,8,18,8,*RAMP(m,S3K_SSA_RAM_BLUE_SPHERES_CURRENT_STAGE+2u)&8u?8:10);/* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, andi.w, lsl.w, lea, lea, movea.l, andi.w, beq.s */
        if (*RAMP(m,S3K_SSA_RAM_BLUE_SPHERES_CURRENT_STAGE+2u)&8u) cpu_time(8);     /* TONGARA-EXTRAS: 68000 time: lea */
        d1=*RAMP(m,S3K_SSA_RAM_BLUE_SPHERES_CURRENT_STAGE+2u);
        uint16_t e2=d1;d1&=7u;d1=(uint16_t)(d1<<4);
        TRY(rd32(m,S3K_SSA_ROM_SS_PAL_MAP_PTRS+4u+(uint32_t)d1,&a1));
        if (e2&8u) a1+=0x130u;
        return ss_set_palette(m,a1);
    }
}

/* ---- Rotate_SSPal ------------------------------------------------------------------ */
S3kResult s3k_ss_rotate_sspal(S3kMemory *m,S3kSsRegs *r) {
    (void)r;
#if S3K_TONGARA_EXTRAS
    if (*RAMP(m,S3K_SSA_RAM_SPECIAL_STAGE_FADE_TIMER)) {cpu_time(12,10,16);return S3K_OK;}   /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, rts */                         /* locret_8818 */
#else
    if (*RAMP(m,S3K_SSA_RAM_SPECIAL_STAGE_FADE_TIMER)) return S3K_OK;           /* locret_8818 */
#endif
    uint16_t d0=ram16(m,S3K_SSA_RAM_SPECIAL_STAGE_ANIM_FRAME);
    cpu_time(12,8,12,8,d0>=0x10u?8:10);                                          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, move.w, cmpi.w, blo.s */
    if (d0>=0x10u) {
#if S3K_TONGARA_EXTRAS
        if (!(*RAMP(m,S3K_SSA_RAM_SPECIAL_STAGE_TURNING)&0x80u)) {cpu_time(12,10,16);return S3K_OK;}  /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s, rts */  /* tst.b; bpl */
#else
        if (!(*RAMP(m,S3K_SSA_RAM_SPECIAL_STAGE_TURNING)&0x80u)) return S3K_OK;  /* tst.b; bpl */
#endif
        cpu_time(12,8,12,8);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s, move.b, andi.w */
        d0=(uint16_t)(*RAMP(m,S3K_SSA_RAM_SPECIAL_STAGE_PALETTE_FRAME)&0xfu);
    }
    cpu_time(8,4,8,16,12,8,8);                                                   /* TONGARA-EXTRAS: 68000 time: andi.w, neg.w, addi.w, movea.l, lea, lea, move.w */
    for (unsigned i=0;i<8u;i++) cpu_time(12,i<7u?10:14);                         /* TONGARA-EXTRAS: 68000 time: the copy loop */
    cpu_time(16);                                                                /* TONGARA-EXTRAS: 68000 time: rts */
    d0&=0xeu;d0=(uint16_t)(0u-d0);d0=(uint16_t)(d0+0x10u);                       /* loc_87F8 */
    uint32_t a1=s3k_be32(RAMP(m,S3K_SSA_RAM_SPECIAL_STAGE_PALETTE_ADDR))+(uint32_t)sx16(d0),w;
    for (unsigned i=0;i<8;i++,a1+=2u) {                                          /* loc_8812 */
        uint16_t c;TRY(rd16(m,a1,&c));w=c;wr16(m,S3K_SSA_RAM_NORMAL_PALETTE_LINE_4+0x10u+2u*i,(uint16_t)w);
    }
    return S3K_OK;
}

/* ---- Draw_SSNum -------------------------------------------------------------------- */
S3kResult s3k_ss_draw_ssnum(S3kVdp *v,S3kSsRegs *r) {
    S3kMemory *m=v->memory;uint32_t d0=r->d[0],a2=S3K_SSA_ROM_SSNUM_PRECISION,a1=S3K_SSA_ROM_MAPUNC_SSNUM,a3=0;
    uint16_t d1=(uint16_t)r->d[1],d2=0,d3=0;int d6=2;
    cpu_time(12,4,8);                                                               /* TONGARA-EXTRAS: 68000 time: lea, moveq, lea */
    for (;;) {                                                                   /* loc_8C6A */
        cpu_time(4,8);                                                              /* TONGARA-EXTRAS: 68000 time: moveq, move.w */
        d2=0;TRY(rd16(m,a2,&d3));a2+=2u;
        for (;;) {                                                               /* loc_8C6E */
            int borrow=d1<d3;d1=(uint16_t)(d1-d3);
            cpu_time(4,borrow?10:8);                                                /* TONGARA-EXTRAS: 68000 time: sub.w, bcs.s */
            if (borrow) break;
            cpu_time(4,10);                                                         /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
            d2=(uint16_t)(d2+1u);
        }
        cpu_time(4,16);                                                             /* TONGARA-EXTRAS: 68000 time: add.w, move.l to the VDP */
        d1=(uint16_t)(d1+d3);                                                    /* loc_8C76 */
        TRY(vdp_control_long(v,d0));
        cpu_time(4,4,12,20);                                                        /* TONGARA-EXTRAS: 68000 time: add.w, add.w, lea, move.l */
        d2=(uint16_t)(d2+d2);d2=(uint16_t)(d2+d2);
        a3=a1+(uint32_t)sx16(d2);
        {uint32_t x;TRY(rd32(m,a3,&x));TRY(vdp_data_long(v,x));}
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: addi.l, move.l to the VDP */
        d0+=0x80u<<16;TRY(vdp_control_long(v,d0));
        cpu_time(24);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        {uint32_t x;TRY(rd32(m,a3+0x28u,&x));TRY(vdp_data_long(v,x));}
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: addi.l, move.l to the VDP */
        d0+=0x80u<<16;TRY(vdp_control_long(v,d0));
        cpu_time(24);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        {uint32_t x;TRY(rd32(m,a3+0x50u,&x));TRY(vdp_data_long(v,x));}
        cpu_time(16,d6>0?10:14);                                                    /* TONGARA-EXTRAS: 68000 time: subi.l, dbf */
        d0-=0xfcu<<16;
        if (--d6<0) break;
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    (void)m;
    r->d[0]=d0;r->d[1]=(r->d[1]&0xffff0000u)|d1;r->d[2]=d2;r->d[3]=(r->d[3]&0xffff0000u)|d3;
    r->d[6]=(r->d[6]&0xffff0000u)|0xffffu;r->a[1]=a1;r->a[2]=a2;r->a[3]=a3;
    return S3K_OK;
}

/* ---- Update_SSMap ------------------------------------------------------------------ */
S3kResult s3k_ss_update_ssmap(S3kVdp *v,S3kSsRegs *r) {
    S3kMemory *m=v->memory;uint16_t d0=ram16(m,S3K_SSA_RAM_SPECIAL_STAGE_ANIM_FRAME),w;uint32_t a3,a1;
    (void)r;
    cpu_time(12,12,12,12,(uint8_t)d0!=*RAMP(m,S3K_SSA_RAM_SPECIAL_STAGE_PREV_ANIM_FRAME)?8:10);/* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, cmp.b, beq.s */
    if ((uint8_t)d0!=*RAMP(m,S3K_SSA_RAM_SPECIAL_STAGE_PREV_ANIM_FRAME)) {
        *RAMP(m,S3K_SSA_RAM_SPECIAL_STAGE_PREV_ANIM_FRAME)=(uint8_t)d0;
        d0=(uint16_t)(d0<<3);
        TRY(rd32(m,S3K_SSA_ROM_SS_PAL_MAP_PTRS+(uint32_t)sx16(d0),&a3));
        a1=a3+0x10eu;
        cpu_time(12,12,18,8,28);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, lsl.w, movea.l, lea, move.l to the VDP */
        TRY(vdp_control_long(v,VDPCOMM_VRAM_WRITE(0xc19eu)));
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: moveq */
        for (unsigned i=0;i<10;i++,a1+=2u) {
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
            TRY(rd16(m,a1,&w));TRY(s3k_vdp_data_write(v,w));
            cpu_time(i<9u?10:14);                                                   /* TONGARA-EXTRAS: 68000 time: dbf */
        }
        cpu_time(8,12,4,4,12);                                                      /* TONGARA-EXTRAS: 68000 time: lea, move.l, moveq, moveq, move.l */
        a3+=0x140u;
        uint32_t cmd=VDPCOMM_VRAM_WRITE(0xc200u);
        for (int row=0x17;row>=0;row--) {                                        /* loc_8864 */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
            TRY(vdp_control_long(v,cmd));
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: move.w */
            for (int col=0;col<0x28;col++,a3+=2u) {
                cpu_time(12);                                                       /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
                TRY(rd16(m,a3,&w));TRY(s3k_vdp_data_write(v,w));
                cpu_time(col<0x27?10:14);                                           /* TONGARA-EXTRAS: 68000 time: dbf */
            }
            cpu_time(8,row>0?10:14);                                                /* TONGARA-EXTRAS: 68000 time: add.l, dbf */
            cmd+=0x80u<<16;
        }
    }
    cpu_time(12,*RAMP(m,S3K_SSA_RAM_SPECIAL_STAGE_SPHERE_HUD_FLAG)?8:10);           /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (*RAMP(m,S3K_SSA_RAM_SPECIAL_STAGE_SPHERE_HUD_FLAG)) {                    /* loc_8876 */
        cpu_time(16,12,12,18);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.w, bsr.w Draw_SSNum */
        S3kSsRegs n;memset(&n,0,sizeof n);
        *RAMP(m,S3K_SSA_RAM_SPECIAL_STAGE_SPHERE_HUD_FLAG)=0;
        n.d[0]=VDPCOMM_VRAM_WRITE(0xc086u);n.d[1]=ram16(m,S3K_SSA_RAM_SPECIAL_STAGE_SPHERES_LEFT);
        TRY(s3k_ss_draw_ssnum(v,&n));
    }
    cpu_time(12,*RAMP(m,S3K_SSA_RAM_SPECIAL_STAGE_EXTRA_LIFE_FLAGS)&0x80u?8:10);    /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
    if (*RAMP(m,S3K_SSA_RAM_SPECIAL_STAGE_EXTRA_LIFE_FLAGS)&0x80u) {             /* loc_8890 */
        cpu_time(20,12,12,12,*RAMP(m,S3K_SSA_RAM_BLUE_SPHERES_STAGE_FLAG)?8:10);    /* TONGARA-EXTRAS: 68000 time: bclr, move.l, move.w, tst.b, beq.s */
        if (*RAMP(m,S3K_SSA_RAM_BLUE_SPHERES_STAGE_FLAG)) cpu_time(12);             /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Draw_SSNum */
        S3kSsRegs n;memset(&n,0,sizeof n);
        *RAMP(m,S3K_SSA_RAM_SPECIAL_STAGE_EXTRA_LIFE_FLAGS)&=0x7fu;
        n.d[0]=VDPCOMM_VRAM_WRITE(0xc0beu);n.d[1]=ram16(m,S3K_SSA_RAM_SPECIAL_STAGE_RING_COUNT);
        if (*RAMP(m,S3K_SSA_RAM_BLUE_SPHERES_STAGE_FLAG)) n.d[1]=ram16(m,S3K_SSA_RAM_SPECIAL_STAGE_RINGS_LEFT);
        TRY(s3k_ss_draw_ssnum(v,&n));
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

/* ---- VInt_1C ------------------------------------------------------------------------ */
S3kResult s3k_ss_vint_1c(S3kVdp *v,S3kZ80Bus bus,void *user) {
    S3kMemory *m=v->memory;S3kSsRegs r;memset(&r,0,sizeof r);
    cpu_time(18);                                                                /* TONGARA-EXTRAS: 68000 time: bsr.w */
    TRY(s3k_ss_rotate_sspal(m,&r));
    cpu_time(18);                                                                /* TONGARA-EXTRAS: 68000 time: bsr.w */
    TRY(s3k_do_controller_pal(v,bus,user));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Update_SSMap */
    TRY(s3k_ss_update_ssmap(v,&r));
    cpu_time(12,ram16(m,S3K_SSA_RAM_DEMO_TIMER)?12:10);                             /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
    if (ram16(m,S3K_SSA_RAM_DEMO_TIMER)) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: subq.w */
    if (ram16(m,S3K_SSA_RAM_DEMO_TIMER)) wr16(m,S3K_SSA_RAM_DEMO_TIMER,(uint16_t)(ram16(m,S3K_SSA_RAM_DEMO_TIMER)-1u));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Set_Kos_Bookmark */
    if (cpu_kos_bookmarked()) cpu_time(12,8,16,14,8,14,8,28,24,16);                 /* TONGARA-EXTRAS: 68000 time: Set_Kos_Bookmark, the bookmark */
    else if (ram16(m,0xffffff0eu)&0x8000u) cpu_time(12,8,16,14,8,14,10,16);         /* TONGARA-EXTRAS: 68000 time: Set_Kos_Bookmark with Kos_decomp_queue_count busy outside the queue */
    else cpu_time(12,10,16);                                                        /* TONGARA-EXTRAS: 68000 time: Set_Kos_Bookmark: tst.w, bpl.s, rts */
    return S3K_OK;                                                               /* jmp Set_Kos_Bookmark: no host effect */
}
/* VInt entry/exit around VInt_1C (VInt: VSRAM write, V_int_routine=0, H_int_flag=1 ... V_int_run_count++). */
S3kResult s3k_ss_vblank(S3kVdp *v,S3kZ80Bus bus,void *user) {
    S3kMemory *m=v->memory;
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    int paused=(*RAMP(m,S3K_SSA_RAM_V_INT_ROUTINE)&0x3eu)==0x10u;                 /* TONGARA-EXTRAS: 68000 time */
    dcrsdk_fm_mix_full_speed(!dcrsdk_console_speed(m));                         /* TONGARA-EXTRAS: FM MIX: no lag frames at full speed */
    dcrsdk_fm_mix_vint(0x1c);                                                    /* TONGARA-EXTRAS: FM MIX: the next hold is the V-int's */
#endif
    TRY(s3k_vdp_control_write(v,0x4000));TRY(s3k_vdp_control_write(v,0x10));
    for (unsigned i=0;i<2;i++) TRY(s3k_vdp_data_write(v,ram16(m,S3K_SSA_RAM_V_SCROLL_VALUE+2u*i)));
    cpu_time(28,32,16,10,12,16,16,8,14,22);                                      /* TONGARA-EXTRAS: 68000 time: VInt from the VSRAM write to the jsr */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (paused) cpu_time(16,10);                                                 /* TONGARA-EXTRAS: 68000 time: VInt_10's cmpi.b, beq.w */
#endif
    *RAMP(m,S3K_SSA_RAM_V_INT_ROUTINE)=0;wr16(m,S3K_SSA_RAM_H_INT_FLAG,1);
    TRY(s3k_ss_vint_1c(v,bus,user));
    wr32(m,S3K_SSA_RAM_V_INT_RUN_COUNT,s3k_be32(RAMP(m,S3K_SSA_RAM_V_INT_RUN_COUNT))+1u);
    cpu_time(24);                                                                   /* TONGARA-EXTRAS: 68000 time: VInt_Done: addq.l */
    cpu_movem_l(15,12);                                                             /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: rte */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    dcrsdk_fm_mix_vint(0);                                                       /* TONGARA-EXTRAS: FM MIX: the V-int is over */
#endif
    return S3K_OK;
}

/* ---- AllocateObjectAfterCurrent_SpecialStage ---------------------------------------- */
/* .lookup entry n (the assembler's rept): (($40*(n+1))-1)/object_size-1, as a signed byte. */
uint8_t s3k_ss_allocate_lookup(unsigned n) {
    return (uint8_t)(int8_t)((int)((0x40u*(n+1u)-1u)/OBJECT_SIZE)-1);
}
S3kResult s3k_ss_allocate_object_after_current_specialstage(S3kMemory *m,S3kSsRegs *r) {
    uint32_t a1=r->a[0];uint32_t d0=r->d[0];
    d0=(d0&0xffff0000u)|(uint16_t)(S3K_SSA_RAM_OBJECT_RAM_END-OBJECT_SIZE);
    d0=(d0&0xffff0000u)|(uint16_t)((uint16_t)d0-(uint16_t)r->a[0]);              /* sub.w a0,d0 */
    d0=(d0&0xffff0000u)|(uint16_t)((uint16_t)d0>>6);
    unsigned index=(uint16_t)d0;
    if (index>=0x80u) return S3K_BAD_ARGUMENT;                                    /* outside the 128-entry .lookup */
    uint8_t b=s3k_ss_allocate_lookup(index);
    d0=(d0&0xffffff00u)|b;
    cpu_time(4,8,4,18,14,b&0x80u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, sub.w, lsr.w, move.b, bmi.s */
    if (b&0x80u) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if (b&0x80u) {r->a[1]=a1;r->d[0]=d0;r->ccr_n=1;r->ccr_z=0;return S3K_OK;}    /* bmi.s .return */
    for (;;) {                                                                    /* .loop */
        a1+=OBJECT_SIZE;
        uint32_t x;TRY(rd32(m,a1,&x));
        cpu_time(8,12,!x?12:(uint16_t)d0?10:14);                                    /* TONGARA-EXTRAS: 68000 time: lea, tst.l, dbeq */
        if (!x) {r->ccr_z=1;break;}                                               /* dbeq: condition true */
        uint16_t c=(uint16_t)((uint16_t)d0-1u);d0=(d0&0xffff0000u)|c;
        if (c==0xffffu) {r->ccr_z=0;break;}
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    r->ccr_n=0;r->a[1]=a1;r->d[0]=d0;return S3K_OK;
}

/* ---- Obj_SStage_8DF8 ----------------------------------------------------------------- */
S3kResult s3k_ss_a_call(S3kMemory *m,uint32_t code,uint32_t a0,S3kZ80Bus bus,void *user,int *handled) {
    uint8_t *o=RAMP(m,a0);(void)bus;(void)user;*handled=1;
    if ((code&0xffffffu)==S3K_SSA_ROM_LOC_8E2A) cpu_time(12);                       /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    switch (code&0xffffffu) {
    case S3K_SSA_ROM_OBJ_SSTAGE_8DF8:
        cpu_time(16,16,16,24,16,16,16,20,12);                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.l, move.w, move.w, move.w, move.l, jmp Draw_Sprite */
        o[7]=0x80;o[6]=0x80;                                                      /* width_pixels / height_pixels */
        s3k_put16(o+8,0);                                                         /* priority */
        s3k_put32(o+0xc,S3K_SSA_ROM_MAP_SSICONS);
        s3k_put16(o+0xa,(uint16_t)(0x8000u|(2u<<13)|0x589u));                     /* make_art_tile(ArtTile_SStage_Icons,2,1) */
        s3k_put16(o+0x10,0x120);s3k_put16(o+0x14,0x94);
        s3k_put32(o,S3K_SSA_ROM_LOC_8E2A);
        return s3k_draw_sprite(m,a0);                                             /* falls into loc_8E2A */
    case S3K_SSA_ROM_LOC_8E2A:return s3k_draw_sprite(m,a0);                       /* jmp Draw_Sprite */
    default:*handled=0;return S3K_OK;
    }
}
