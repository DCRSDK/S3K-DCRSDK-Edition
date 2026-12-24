/* Blue Sphere special stage, group B (sonic3k.asm 11342-11873): the "Get Blue Spheres" banner (Obj_SStage_8E40),
 * the special stage player objects for Sonic/Knuckles (Obj_SStage_8FAA) and Tails (Obj_SStage_9212), Tails' tails
 * (Obj_SStage_9444), the player art PLC loader (SStage_PLCLoad_91A2) and the Tails CPU subroutines
 * (sub_937C, sub_93E2, sub_9402).  Map_SSIcons / Map_GetBlueSpheres are mapping data read from the ROM at
 * S3K_SSB_ROM_MAP_*; byte_91E8 / byte_91F6 / byte_9204 are animation frame tables read from the ROM too.
 * Original labels are kept in comments; FixBugs=0 behaviour is preserved. */
#include "s3k_amy.h"
#include "s3k_metal.h"
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_ss_b.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
enum { RENDER=4,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,FRAME=0x22,ANIM_TIMER=0x24,STATUS=0x2a,
       W30=0x30,W32=0x32,W34=0x34,W36=0x36,W38=0x38,B3A=0x3a,L3C=0x3c,W3E=0x3e,L40=0x40,HIST44=0x44,
       SFX_JUMP=0x62,SFX_SPRING=0xb1,BTN_ABC=0x70,BTN_ALL=0x7f };
#define POS_TABLE 0xffffe500u
#define LAYOUT_BUFFER 0xfffff000u
static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static uint32_t l32(const uint8_t *o,unsigned off) {return s3k_be32(o+off);}
static void p32(uint8_t *o,unsigned off,uint32_t v) {s3k_put32(o+off,v);}
static uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static uint8_t ram8(S3kMemory *m,uint32_t a) {return *RAM(m,a);}
static uint32_t word_address(uint16_t w) {return 0xffff0000u|(uint32_t)(int32_t)(int16_t)w;}   /* movea.w / adda.w sign extension */
static uint16_t make_art_tile(unsigned tile,unsigned pal,unsigned pri) {return (uint16_t)((pri&1u)<<15|(pal&3u)<<13|(tile&0x7ffu));}
static S3kResult rom8(S3kMemory *m,uint32_t a,uint8_t *v) {return s3k_read8(m,a&0xffffffu,v);}
static S3kResult rom16(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t hi,lo;TRY(rom8(m,a,&hi));TRY(rom8(m,a+1u,&lo));*v=(uint16_t)(hi<<8|lo);return S3K_OK;
}
/* bsr/jsr into routines owned by other groups. */
static S3kResult call_a0(S3kMemory *m,uint32_t a0,S3kResult (*fn)(S3kMemory *,S3kSsRegs *),S3kSsRegs *r) {
    *r=(S3kSsRegs){{0},{0},0,0,0,0};r->a[0]=a0;return fn(m,r);
}
static S3kResult draw(S3kMemory *m,uint32_t a0) {return s3k_draw_sprite(m,a0);}                  /* jmp/jsr (Draw_Sprite) */

/* sub_93E2: clear the Tails position table */
S3kResult s3k_ss_sub_93e2(S3kMemory *m,S3kSsRegs *r) {
    unsigned i;
    cpu_time(8,8);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, move.w */
    for (i=0;i<0x100u;i+=4u) cpu_time(20,i<0xfcu?10:14);                            /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, rts */
    for (i=0;i<0x100u;i+=4u) s3k_put32(RAM(m,POS_TABLE+i),0);
    r->a[2]=POS_TABLE+0x100u;r->d[0]=(r->d[0]&0xffff0000u)|0xffffu;
    s3k_put16(RAM(m,S3K_SSB_RAM_POS_TABLE_INDEX),0);
    s3k_put16(RAM(m,S3K_SSB_RAM_TAILS_CPU_IDLE_TIMER),0);
    return S3K_OK;
}

/* sub_937C: Tails CPU pad (record Sonic's input, return Tails' pad bits in d0) */
S3kResult s3k_ss_sub_937c(S3kMemory *m,S3kSsRegs *r) {
    uint16_t index=ram16(m,S3K_SSB_RAM_POS_TABLE_INDEX);
    uint32_t upper=r->d[0]&0xffff0000u;
    uint8_t *a1=RAM(m,POS_TABLE+(uint32_t)(int32_t)(int16_t)index);
    s3k_put16(a1,ram16(m,S3K_SSB_RAM_CTRL_1));
    a1[2]=ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_JUMPING);
    *RAM(m,S3K_SSB_RAM_POS_TABLE_INDEX+1u)=(uint8_t)(ram8(m,S3K_SSB_RAM_POS_TABLE_INDEX+1u)+4u);
    cpu_time(12,8,12,16,20,16,12,8,(ram8(m,S3K_SSB_RAM_CTRL_2)&BTN_ALL)!=0?8:10);   /* TONGARA-EXTRAS: 68000 time: move.w, lea, lea, move.w, move.b, addq.b, move.b, andi.b, beq.s */
    if ((ram8(m,S3K_SSB_RAM_CTRL_2)&BTN_ALL)!=0) cpu_time(16);                      /* TONGARA-EXTRAS: 68000 time: move.w */
    if ((ram8(m,S3K_SSB_RAM_CTRL_2)&BTN_ALL)!=0)                                  /* Ctrl_2_held */
        s3k_put16(RAM(m,S3K_SSB_RAM_TAILS_CPU_IDLE_TIMER),600);
    /* loc_93A6 */
    cpu_time(12,ram16(m,S3K_SSB_RAM_TAILS_CPU_IDLE_TIMER)!=0?8:10);                 /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (ram16(m,S3K_SSB_RAM_TAILS_CPU_IDLE_TIMER)!=0) cpu_time(16,12,16);           /* TONGARA-EXTRAS: 68000 time: subq.w, move.w, rts */
    if (ram16(m,S3K_SSB_RAM_TAILS_CPU_IDLE_TIMER)!=0) {
        s3k_put16(RAM(m,S3K_SSB_RAM_TAILS_CPU_IDLE_TIMER),(uint16_t)(ram16(m,S3K_SSB_RAM_TAILS_CPU_IDLE_TIMER)-1u));
        r->d[0]=upper|ram16(m,S3K_SSB_RAM_CTRL_2);return S3K_OK;
    }
    /* loc_93B6 */
    {
        uint16_t i=ram16(m,S3K_SSB_RAM_POS_TABLE_INDEX);
        uint8_t d2,d1;
        i=(uint16_t)((i&0xff00u)|(uint8_t)(i-16u));                                 /* sub.b d1,d0 (d1.b = 4<<2) */
        d2=RAM(m,POS_TABLE+2u+(uint32_t)(int32_t)(int16_t)i)[0];
        i=(uint16_t)((i&0xff00u)|(uint8_t)(i-4u));                                  /* subq.b #4,d0 */
        d1=RAM(m,POS_TABLE+2u+(uint32_t)(int32_t)(int16_t)i)[0];
        r->d[1]=(r->d[1]&0xffffff00u)|d1;r->d[2]=(r->d[2]&0xffffff00u)|d2;
        r->d[0]=0;
        cpu_time(8,8,10,12,4,14,4,14,4,8,d2==0x81u?10:8);                           /* TONGARA-EXTRAS: 68000 time: loc_93B6: lea, move.w, lsl.b, move.w, sub.b, move.b, subq.b, move.b, moveq, cmpi.b, beq.s */
        if (d2!=0x81u) {                                                            /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,d1&0x80u?8:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
            if (d1&0x80u) cpu_time(8);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (d2==0x81u) return S3K_OK;                                                /* cmpi.b #-$7F,d2 / beq */
        if (!(d1&0x80u)) return S3K_OK;                                              /* tst.b d1 / bpl */
        r->d[0]=0x70;
    }
    return S3K_OK;
}

/* sub_9402: remember the layout tile under Tails (4 byte history at $44) */
S3kResult s3k_ss_sub_9402(S3kMemory *m,S3kSsRegs *r) {
    uint8_t *o=obj(m,r->a[0]);uint16_t d0,d1;uint8_t *a2;
    cpu_time(8,12,8,22,8,12,8,22,8,16,4,12,8,16,20,20,16,16);                       /* TONGARA-EXTRAS: 68000 time: lea, move.w, addi.w, lsr.w, andi.w, move.w, addi.w, lsr.w, andi.w, lsl.w, or.b, lea, lea, four move.b, rts */
    d0=(uint16_t)((uint16_t)(ram16(m,S3K_SSB_RAM_SPECIAL_STAGE_X_POS)+0x80u)>>8)&0x1fu;
    d1=(uint16_t)((uint16_t)(ram16(m,S3K_SSB_RAM_SPECIAL_STAGE_Y_POS)+0x80u)>>8)&0x1fu;
    d1=(uint16_t)(d1<<5);d1=(uint16_t)((d1&0xff00u)|((d1|d0)&0xffu));
    a2=o+HIST44;
    a2[0]=a2[1];a2[1]=a2[2];a2[2]=a2[3];
    a2[3]=*RAM(m,LAYOUT_BUFFER+0x100u+(uint32_t)(int32_t)(int16_t)d1);
    r->d[0]=d0;r->d[1]=d1;r->a[1]=LAYOUT_BUFFER+0x100u+(uint32_t)(int32_t)(int16_t)d1;r->a[2]=r->a[0]+HIST44;
    return S3K_OK;
}

/* SStage_PLCLoad_91A2: queue the DMA transfers for the player's current mapping frame */
S3kResult s3k_ss_sstage_plcload_91a2(S3kMemory *m,S3kSsRegs *r) {
    uint8_t *o=obj(m,r->a[0]);uint32_t d0=o[FRAME];uint16_t d5,w;uint32_t a2;
    r->d[0]=d0;
    cpu_time(4,12,12,(uint8_t)d0==o[B3A]?10:8);                                     /* TONGARA-EXTRAS: 68000 time: moveq, move.b, cmp.b, beq.s */
    if ((uint8_t)d0==o[B3A]) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if ((uint8_t)d0==o[B3A]) return S3K_OK;                                          /* cmp.b $3A(a0),d0 / beq */
    o[B3A]=(uint8_t)d0;
    d0=(d0+d0)&0xffffu;r->d[0]=d0;
    TRY(rom16(m,r->a[2]+d0,&w));
    a2=r->a[2]+(uint32_t)(int32_t)(int16_t)w;                                       /* adda.w (a2,d0.w),a2 */
    TRY(rom16(m,a2,&d5));a2+=2u;
    d5=(uint16_t)(d5-1u);
    r->a[2]=a2;r->d[5]=d5;
    cpu_time(12,4,18,8,4,d5&0x8000u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.b, add.w, adda.w, move.w, subq.w, bmi.s */
    if (d5&0x8000u) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (d5&0x8000u) return S3K_OK;                                                   /* subq.w #1,d5 / bmi */
    for (;;) {                                                                       /* loc_91BE */
        uint16_t entry,d3,d2;uint32_t d1;int queued;
        TRY(rom16(m,a2,&entry));a2+=2u;
        d3=(uint16_t)(((entry>>8)&0xf0u)+0x10u);
        d1=(uint32_t)(entry&0xfffu)<<5;d1+=r->d[6];
        d2=(uint16_t)r->d[4];
        r->d[4]=(r->d[4]&0xffff0000u)|(uint16_t)(r->d[4]+d3+d3);
        cpu_time(4,8,4,22,8,8,8,18,8,4,4,4,20);                                     /* TONGARA-EXTRAS: 68000 time: loc_91BE: moveq, move.w, move.w, lsr.w, andi.w, addi.w, andi.w, lsl.l, add.l, move.w, add.w, add.w, jsr Add_To_DMA_Queue */
        TRY(s3k_dma_queue_add(m,d1,d2,d3,&queued));
        r->d[1]=d1;r->d[2]=d2;r->d[3]=d3;r->a[2]=a2;
        cpu_time(d5?10:14);                                                         /* TONGARA-EXTRAS: 68000 time: dbf */
        d5=(uint16_t)(d5-1u);r->d[5]=d5;
        if (d5==0xffffu) break;
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

typedef struct { S3kMemory *m;S3kZ80Bus bus;void *user; } Ctx;

/* x for the banner: $120 -/+ $30(a0) according to the status x-flip bit */
static void banner_x(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint16_t d0=w16(o,W30);
    /* TONGARA-EXTRAS: WIDESCREEN. The halves part $C0 each way, which clears
     * the 320: they travel further in step, to clear the wider picture too. */
    d0=(uint16_t)(d0+(uint32_t)d0*dcrsdk_view_margin(m)/0xc0u);
    cpu_time(12,16,o[STATUS]&1u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.w, btst, bne.s */
    if (!(o[STATUS]&1u)) cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(8,12,12);                                                              /* TONGARA-EXTRAS: 68000 time: addi.w, move.w, jmp Draw_Sprite */
    if (!(o[STATUS]&1u)) d0=(uint16_t)(0u-d0);                                       /* btst #0,status / neg.w */
    p16(o,X,(uint16_t)(d0+0x120u));
}

static S3kResult loc_8e94(S3kMemory *m,uint32_t a0);
static S3kResult loc_8ea4(S3kMemory *m,uint32_t a0);
static S3kResult loc_8ef4(S3kMemory *m,uint32_t a0);
static S3kResult loc_8f34(S3kMemory *m,uint32_t a0);

/* loc_8E5C */
static S3kResult loc_8e5c(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(16,16,16,24,16,16,16,16,20);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.l, move.w, move.w, move.w, move.w, move.l */
    o[WIDTH]=0x80;o[HEIGHT]=0x80;p16(o,PRIORITY,0);
    p32(o,MAP,S3K_SSB_ROM_MAP_GETBLUESPHERES);
    p16(o,ART,make_art_tile(S3K_SSB_ARTTILE_SSTAGE_GETBLUESPHERES,1,1));
    p16(o,X,0x120);p16(o,Y,0xe8);p16(o,W32,3*60);
    p32(o,0,S3K_SSB_ROM_LOC_8E94);
    return loc_8e94(m,a0);
}
/* Obj_SStage_8E40 */
static S3kResult obj_sstage_8e40(S3kMemory *m,uint32_t a0) {
    S3kSsRegs r;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent_SpecialStage */
    TRY(call_a0(m,a0,s3k_ss_allocate_object_after_current_specialstage,&r));
    cpu_time(r.ccr_z?12:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.w */
    if (r.ccr_z) cpu_time(20,20,16);                                                /* TONGARA-EXTRAS: 68000 time: move.l, bset, move.b */
    if (r.ccr_z) {                                                                   /* bne.w loc_8E5C */
        uint8_t *a1=obj(m,r.a[1]);
        p32(a1,0,S3K_SSB_ROM_LOC_8E5C);
        a1[STATUS]|=1u;a1[FRAME]=1;
    }
    return loc_8e5c(m,a0);
}
/* loc_8E94 */
static S3kResult loc_8e94(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,w16(o,W32)==0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (w16(o,W32)==0) return loc_8ea4(m,a0);
    cpu_time(16,12);                                                                /* TONGARA-EXTRAS: 68000 time: subq.w, jmp Draw_Sprite */
    p16(o,W32,(uint16_t)(w16(o,W32)-1u));
    return draw(m,a0);
}
/* loc_8EA4 */
static S3kResult loc_8ea4(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(16,w16(o,W30)<0xc0u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (w16(o,W30)<0xc0u) {                                                         /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: addi.w */
    } else {                                                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20,16,12,ram16(m,S3K_SSB_RAM_SPECIAL_STAGE_VELOCITY)?10:8);        /* TONGARA-EXTRAS: 68000 time: move.l, addq.b, tst.w, bne.s */
        if (!ram16(m,S3K_SSB_RAM_SPECIAL_STAGE_VELOCITY)) cpu_time(16,16,10);       /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bra.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (w16(o,W30)<0xc0u) {                                                          /* cmpi.w #$C0 / blo.s loc_8ECA */
        p16(o,W30,(uint16_t)(w16(o,W30)+0x10u));                                     /* loc_8ECA */
    } else {
        p32(o,0,S3K_SSB_ROM_LOC_8EEC);
        o[FRAME]=(uint8_t)(o[FRAME]+2u);
        if (ram16(m,S3K_SSB_RAM_SPECIAL_STAGE_VELOCITY)==0) {
            *RAM(m,S3K_SSB_RAM_SPECIAL_STAGE_ADVANCING)=1;
            *RAM(m,S3K_SSB_RAM_SPECIAL_STAGE_STARTED)=1;
        }
    }
    banner_x(m,a0);                                                                  /* loc_8ED0 */
    return draw(m,a0);
}
/* loc_8EEC */
static S3kResult loc_8eec(S3kMemory *m,uint32_t a0) {
    cpu_time(12,ram16(m,S3K_SSB_RAM_SPECIAL_STAGE_RINGS_LEFT)!=0?8:10);             /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (ram16(m,S3K_SSB_RAM_SPECIAL_STAGE_RINGS_LEFT)!=0) cpu_time(16);             /* TONGARA-EXTRAS: 68000 time: rts */
    if (ram16(m,S3K_SSB_RAM_SPECIAL_STAGE_RINGS_LEFT)!=0) return S3K_OK;
    return loc_8ef4(m,a0);
}
/* loc_8EF4 */
static S3kResult loc_8ef4(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    p16(o,W30,(uint16_t)(w16(o,W30)-0x10u));
    cpu_time(20,w16(o,W30)!=0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: subi.w, bne.s */
    if (w16(o,W30)==0) cpu_time(20,16);                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    if (w16(o,W30)==0) {
        p32(o,0,S3K_SSB_ROM_LOC_8F24);
        p16(o,W32,180);
    }
    banner_x(m,a0);                                                                  /* loc_8F08 */
    return draw(m,a0);
}
/* loc_8F24 */
static S3kResult loc_8f24(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,w16(o,W32)==0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (w16(o,W32)==0) return loc_8f34(m,a0);
    cpu_time(16,12);                                                                /* TONGARA-EXTRAS: 68000 time: subq.w, jmp Draw_Sprite */
    p16(o,W32,(uint16_t)(w16(o,W32)-1u));
    return draw(m,a0);
}
/* loc_8F34 */
static S3kResult loc_8f34(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(16,w16(o,W30)<0xc0u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (w16(o,W30)<0xc0u) cpu_time(20);                                             /* TONGARA-EXTRAS: 68000 time: addi.w */
    if (w16(o,W30)<0xc0u) p16(o,W30,(uint16_t)(w16(o,W30)+0x10u));                   /* bhs.s loc_8F42 */
    banner_x(m,a0);                                                                  /* loc_8F42 */
    /* TONGARA-EXTRAS: WIDESCREEN. Parted all the way, the halves are off the
     * 320 but not clear of the wider picture's sides: they are left undrawn. */
    if (dcrsdk_view_margin(m) && w16(o,W30)>=0xc0u) return S3K_OK;
    return draw(m,a0);
}

/* shared running-animation frame selection (loc_907E / loc_927A): returns d0, the frame table index, and stores the timer byte */
static uint32_t run_anim(S3kMemory *m,uint8_t *o) {
    uint32_t d0=0xc;uint16_t d1=ram16(m,S3K_SSB_RAM_SPECIAL_STAGE_VELOCITY);
    cpu_time(4,12,d1!=0?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: moveq, move.w, beq.s */
    if (d1!=0) {
        int16_t s=(int16_t)d1;s=(int16_t)(s>>5);                                     /* asr.w #5,d1 */
        p16(o,ANIM_TIMER,(uint16_t)(w16(o,ANIM_TIMER)+(uint16_t)s));
        d0=o[ANIM_TIMER];
        cpu_time(16,16,4,12,d0&0x80u?8:10);                                         /* TONGARA-EXTRAS: 68000 time: asr.w, add.w, moveq, move.b, bpl.s */
        if (d0&0x80u) {                                                             /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,10);                                                         /* TONGARA-EXTRAS: 68000 time: addi.b, bra.s */
        } else {                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,d0>=0xcu?8:10);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
            if (d0>=0xcu) cpu_time(8);                                              /* TONGARA-EXTRAS: 68000 time: subi.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (d0&0x80u) d0=(uint8_t)(d0+0xcu);                                         /* bpl.s loc_909E not taken */
        else if (d0>=0xcu) d0=(uint8_t)(d0-0xcu);                                    /* loc_909E: cmpi.b #$C / blo */
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
    o[ANIM_TIMER]=(uint8_t)d0;                                                       /* loc_90A8 */
    return d0;
}
/* jump arc shared by Sonic (loc_911E) and Tails (loc_932A): returns after updating $3C/$40/$36 */
static void jump_arc(S3kMemory *m,uint8_t *o,uint32_t jumping_addr) {
    uint32_t d0;
    cpu_time(12,ram8(m,jumping_addr)&0x80u?8:10);                                   /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
    if (!(ram8(m,jumping_addr)&0x80u)) return;                                       /* tst.b / bpl */
    d0=l32(o,L3C)+l32(o,L40);
    cpu_time(16,18,d0&0x80000000u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.l, add.l, bmi.s */
    if (!(d0&0x80000000u)) cpu_time(4,16,12);                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.l, move.b */
    cpu_time(12,4,16,24,16,4,8,12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_9138: move.w, ext.l, lsl.l, add.l, move.l, swap, addi.w, move.w */
    if (!(d0&0x80000000u)) {                                                         /* bmi.s loc_9138 not taken */
        d0=0;p32(o,L40,0);*RAM(m,jumping_addr)=0;
    }
    {                                                                                /* loc_9138 */
        uint32_t d1=(uint32_t)(int32_t)(int16_t)ram16(m,S3K_SSB_RAM_SPECIAL_STAGE_RATE);
        d1<<=4;p32(o,L40,l32(o,L40)+d1);
        p32(o,L3C,d0);
        p16(o,W36,(uint16_t)((d0>>16)+0xf800u));                                     /* swap d0 / addi.w #-$800 */
    }
}

static S3kResult plcload(S3kMemory *m,uint32_t a0,uint32_t plc,uint32_t art,uint16_t dest) {
    S3kSsRegs r={{0},{0},0,0,0,0};r.a[0]=a0;r.a[2]=plc;r.d[6]=art;r.d[4]=dest;
    return s3k_ss_sstage_plcload_91a2(m,&r);
}

static S3kResult loc_903e(Ctx *c,uint32_t a0);
/* Obj_SStage_8FAA */
static S3kResult obj_sstage_8faa(Ctx *c,uint32_t a0) {
    S3kMemory *m=c->m;uint8_t *o=obj(m,a0);S3kSsRegs r;uint16_t mode=ram16(m,S3K_SSB_RAM_PLAYER_MODE);
    cpu_time(16,16,16,16,24,16,16,mode!=2?10:8);                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.w, move.l, move.w, cmpi.w, bne.s */
    if (mode==2) cpu_time(24,16,20);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.w, jsr AllocateObjectAfterCurrent_SpecialStage */
    o[RENDER]=4;o[WIDTH]=0x10;o[HEIGHT]=0x10;p16(o,PRIORITY,0x200);
    p32(o,MAP,m->amy?S3K_AMY_BS_MAP:m->metal?S3K_METAL_BS_MAP:S3K_SSB_ROM_MAP_SSTAGESONIC);   /* AMY, METAL SONIC */
    p16(o,ART,make_art_tile(S3K_SSB_ARTTILE_SSTAGE_PLAYER1,0,1));
#if S3K_TONGARA_EXTRAS
    if (mode==2 || dcrsdk_game_genie(m,DCRSDK_GG_SS_TWO_TAILS)) {   /* TONGARA-EXTRAS: Game Genie codes */
#else
    if (mode==2) {
#endif
        p32(o,MAP,S3K_SSB_ROM_MAP_SSTAGETAILS);
        p16(o,ART,make_art_tile(S3K_SSB_ARTTILE_SSTAGE_PLAYER2,1,1));
        TRY(call_a0(m,a0,s3k_ss_allocate_object_after_current_specialstage,&r));
        if (mode==2) {                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(r.ccr_z?12:10);                                                /* TONGARA-EXTRAS: 68000 time: bne.w */
            if (r.ccr_z) cpu_time(20,12);                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (r.ccr_z) {
            uint8_t *a1=obj(m,r.a[1]);
            p32(a1,0,S3K_SSB_ROM_OBJ_SSTAGE_9444);
            p16(a1,W3E,(uint16_t)a0);
        }
    }
    cpu_time(16,mode!=3?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: loc_8FFA: cmpi.w, bne.s */
    if (mode==3) cpu_time(24,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    cpu_time(16,16,16,16,16,18);                                                    /* TONGARA-EXTRAS: 68000 time: loc_9010: five move.w, bsr.w sub_950C */
    if (mode==3) {                                                                   /* loc_8FFA */
        p32(o,MAP,S3K_SSB_ROM_MAP_SSTAGEKNUCKLES);
        p16(o,ART,make_art_tile(S3K_SSB_ARTTILE_SSTAGE_PLAYER1,0,1));
    }
    p16(o,W30,0xa0);p16(o,W32,0x70);p16(o,W34,0);p16(o,W36,0xf800);p16(o,W38,0);     /* loc_9010 */
    TRY(call_a0(m,a0,s3k_ss_sub_950c,&r));
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.l */
    o[B3A]=0xff;
    p32(o,0,S3K_SSB_ROM_LOC_903E);
    return loc_903e(c,a0);
}
/* loc_903E */
static S3kResult loc_903e(Ctx *c,uint32_t a0) {
    S3kMemory *m=c->m;uint8_t *o=obj(m,a0);S3kSsRegs r;uint32_t d0,tbl;uint16_t mode;
    cpu_time(12,ram16(m,S3K_SSB_RAM_SPECIAL_STAGE_RATE_TIMER)!=0?8:10);             /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (ram16(m,S3K_SSB_RAM_SPECIAL_STAGE_RATE_TIMER)!=0) {
        uint16_t t=(uint16_t)(ram16(m,S3K_SSB_RAM_SPECIAL_STAGE_RATE_TIMER)-1u);
        s3k_put16(RAM(m,S3K_SSB_RAM_SPECIAL_STAGE_RATE_TIMER),t);
        cpu_time(16,t!=0?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
        if (t==0) {                                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,12,ram8(m,S3K_SSB_RAM_BLUE_SPHERES_STAGE_FLAG)!=0?8:10);    /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, beq.s */
            if (ram8(m,S3K_SSB_RAM_BLUE_SPHERES_STAGE_FLAG)!=0) cpu_time(16);       /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(16,ram16(m,S3K_SSB_RAM_SPECIAL_STAGE_RATE)==0x2000u?10:8);     /* TONGARA-EXTRAS: 68000 time: loc_905C: cmpi.w, beq.s */
            if (ram16(m,S3K_SSB_RAM_SPECIAL_STAGE_RATE)!=0x2000u) cpu_time(20,12,8,4,4,4,20); /* TONGARA-EXTRAS: 68000 time: addi.w, move.b, subi.b, neg.b, add.b, addq.b, jsr Change_Music_Tempo */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (t==0) {
            s3k_put16(RAM(m,S3K_SSB_RAM_SPECIAL_STAGE_RATE_TIMER),30*60);
            if (ram8(m,S3K_SSB_RAM_BLUE_SPHERES_STAGE_FLAG)!=0) s3k_put16(RAM(m,S3K_SSB_RAM_SPECIAL_STAGE_RATE_TIMER),45*60);
            if (ram16(m,S3K_SSB_RAM_SPECIAL_STAGE_RATE)!=0x2000u) {                  /* loc_905C */
                uint8_t t8;
                s3k_put16(RAM(m,S3K_SSB_RAM_SPECIAL_STAGE_RATE),(uint16_t)(ram16(m,S3K_SSB_RAM_SPECIAL_STAGE_RATE)+0x400u));
                t8=ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_RATE);                           /* high byte of the word */
                t8=(uint8_t)(t8-0x20u);t8=(uint8_t)(0u-t8);t8=(uint8_t)(t8+t8);t8=(uint8_t)(t8+8u);
                TRY(s3k_change_music_tempo(m,t8,c->bus,c->user));
            }
        }
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_9580 */
    TRY(call_a0(m,a0,s3k_ss_sub_9580,&r));                                           /* loc_907E */
    d0=run_anim(m,o);
    tbl=S3K_SSB_ROM_BYTE_91E8;
    cpu_time(12,12,ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_JUMPING)&0x80u?8:10);           /* TONGARA-EXTRAS: 68000 time: lea, tst.b, bpl.s */
    if (ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_JUMPING)&0x80u) {                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,ram16(m,S3K_SSB_RAM_SPECIAL_STAGE_VELOCITY)?10:8);           /* TONGARA-EXTRAS: 68000 time: lea, move.w, bne.s */
        if (!ram16(m,S3K_SSB_RAM_SPECIAL_STAGE_VELOCITY)) cpu_time(12,8);           /* TONGARA-EXTRAS: 68000 time: move.b, andi.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_JUMPING)&0x80u) {                           /* tst.b / bpl.s loc_90CC */
        tbl=S3K_SSB_ROM_BYTE_91F6;
        if (ram16(m,S3K_SSB_RAM_SPECIAL_STAGE_VELOCITY)==0) d0=ram8(m,S3K_SSB_RAM_LEVEL_FRAME_COUNTER+1u)&3u;
    }
    TRY(rom8(m,tbl+d0,&o[FRAME]));                                                   /* loc_90CC */
    cpu_time(22,12,ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_CLEAR_ROUTINE)?10:8);           /* TONGARA-EXTRAS: 68000 time: move.b, tst.b, bne.s */
    if (!ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_CLEAR_ROUTINE)) {                         /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,8,(ram16(m,S3K_SSB_RAM_CTRL_1)&BTN_ABC)?8:10);                  /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, beq.s */
        if (ram16(m,S3K_SSB_RAM_CTRL_1)&BTN_ABC) {                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_JUMPING)&0x80u?10:8);      /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
            if (!(ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_JUMPING)&0x80u)) cpu_time(16);   /* TONGARA-EXTRAS: 68000 time: move.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_CLEAR_ROUTINE)==0) {
        if ((ram16(m,S3K_SSB_RAM_CTRL_1)&BTN_ABC)!=0 && !(ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_JUMPING)&0x80u))
            *RAM(m,S3K_SSB_RAM_SPECIAL_STAGE_JUMPING)=1;
    }
    cpu_time(12,8,(ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_ANGLE)&0x3fu)?10:12);           /* TONGARA-EXTRAS: 68000 time: loc_90EE: move.b, andi.b, bne.w */
    if ((ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_ANGLE)&0x3fu)==0) {                        /* loc_90EE */
        cpu_time(16,ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_JUMPING)!=1?10:8);             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_JUMPING)==1) cpu_time(24,16,16,4,20);  /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b, moveq, jsr Play_SFX */
        if (ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_JUMPING)==1) {
            p32(o,L40,0xfff00000u);
            *RAM(m,S3K_SSB_RAM_SPECIAL_STAGE_JUMPING)=0x80;
            *RAM(m,S3K_SSB_RAM_SPECIAL_STAGE_TURNING)=0;
            TRY(s3k_play_sfx(m,SFX_JUMP,c->bus,c->user));
        }
        jump_arc(m,o,S3K_SSB_RAM_SPECIAL_STAGE_JUMPING);                             /* loc_911E */
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_950C */
    TRY(call_a0(m,a0,s3k_ss_sub_950c,&r));                                           /* loc_9152 */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_953E */
    TRY(call_a0(m,a0,s3k_ss_sub_953e,&r));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Draw_Sprite */
    TRY(draw(m,a0));
    mode=ram16(m,S3K_SSB_RAM_PLAYER_MODE);
    cpu_time(12,12,8,16,mode!=2?10:8);                                              /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.w, cmpi.w, bne.s */
    if (mode==2) cpu_time(12,12,8,10);                                              /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.w, bra.s */
    else cpu_time(16,mode!=3?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (mode==3) cpu_time(12,12,8);                                                 /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.w */
    if (mode==2) return plcload(m,a0,S3K_SSB_ROM_PLC_SSTAGETAILS,S3K_SSB_ROM_ARTUNC_SSTAGETAILS,(uint16_t)(S3K_SSB_ARTTILE_SSTAGE_PLAYER2*32u));
    if (mode==3) return plcload(m,a0,S3K_SSB_ROM_PLC_SSTAGEKNUCKLES,S3K_SSB_ROM_ARTUNC_SSTAGEKNUCKLES,(uint16_t)(S3K_SSB_ARTTILE_SSTAGE_PLAYER1*32u));
    if (m->amy || m->metal) return dcrsdk_amy_bs_load(m,a0,(uint16_t)(S3K_SSB_ARTTILE_SSTAGE_PLAYER1*32u));   /* AMY */
    return plcload(m,a0,S3K_SSB_ROM_PLC_SSTAGESONIC,S3K_SSB_ROM_ARTUNC_SSTAGESONIC,(uint16_t)(S3K_SSB_ARTTILE_SSTAGE_PLAYER1*32u));
}

static S3kResult loc_927a(Ctx *c,uint32_t a0);
/* Obj_SStage_9212 */
static S3kResult obj_sstage_9212(Ctx *c,uint32_t a0) {
    S3kMemory *m=c->m;uint8_t *o=obj(m,a0);S3kSsRegs r;
    cpu_time(16,16,16,16,24,16,16,16,16,16,16,16,18);                               /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.w, move.l, move.w, five move.w, move.b, bsr.w sub_93E2 */
    o[RENDER]=4;o[WIDTH]=0x10;o[HEIGHT]=0x10;p16(o,PRIORITY,0x180);
    p32(o,MAP,S3K_SSB_ROM_MAP_SSTAGETAILS);
    p16(o,ART,make_art_tile(S3K_SSB_ARTTILE_SSTAGE_PLAYER2,1,1));
    p16(o,W30,0xa0);p16(o,W32,0x70);p16(o,W34,0);p16(o,W36,0xf800);p16(o,W38,0xffe0);
    o[B3A]=0xff;
    TRY(call_a0(m,a0,s3k_ss_sub_93e2,&r));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent_SpecialStage */
    TRY(call_a0(m,a0,s3k_ss_allocate_object_after_current_specialstage,&r));
    cpu_time(r.ccr_z?12:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.w */
    if (r.ccr_z) cpu_time(20,12);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_9274: move.l */
    if (r.ccr_z) {                                                                   /* bne.w loc_9274 */
        uint8_t *a1=obj(m,r.a[1]);
        p32(a1,0,S3K_SSB_ROM_OBJ_SSTAGE_9444);
        p16(a1,W3E,(uint16_t)a0);
    }
    p32(o,0,S3K_SSB_ROM_LOC_927A);                                                   /* loc_9274 */
    return loc_927a(c,a0);
}
/* loc_927A */
static S3kResult loc_927a(Ctx *c,uint32_t a0) {
    S3kMemory *m=c->m;uint8_t *o=obj(m,a0);S3kSsRegs r;uint32_t d0,tbl;
    d0=run_anim(m,o);
    tbl=S3K_SSB_ROM_BYTE_91E8;
    cpu_time(12,12,ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_JUMPING_P2)?8:10);              /* TONGARA-EXTRAS: 68000 time: lea, tst.b, beq.s */
    if (ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_JUMPING_P2)) {                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,ram16(m,S3K_SSB_RAM_SPECIAL_STAGE_VELOCITY)?10:8);           /* TONGARA-EXTRAS: 68000 time: lea, move.w, bne.s */
        if (!ram16(m,S3K_SSB_RAM_SPECIAL_STAGE_VELOCITY)) cpu_time(12,8);           /* TONGARA-EXTRAS: 68000 time: move.b, andi.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_JUMPING_P2)!=0) {                           /* tst.b / beq.s loc_92C4 */
        tbl=S3K_SSB_ROM_BYTE_9204;
        if (ram16(m,S3K_SSB_RAM_SPECIAL_STAGE_VELOCITY)==0) d0=ram8(m,S3K_SSB_RAM_LEVEL_FRAME_COUNTER+1u)&3u;
    }
    TRY(rom8(m,tbl+d0,&o[FRAME]));                                                   /* loc_92C4 */
    cpu_time(22,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w sub_9402 */
    TRY(call_a0(m,a0,s3k_ss_sub_9402,&r));
    cpu_time(16,o[HIST44]!=5?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (o[HIST44]==5) {                                                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_CLEAR_ROUTINE)?10:8);          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_CLEAR_ROUTINE)) {                     /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_JUMPING_P2)&0x80u?10:8);   /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
            if (!(ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_JUMPING_P2)&0x80u)) {            /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,8,(ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_ANGLE)&0x3fu)?10:12); /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.w */
                if (!(ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_ANGLE)&0x3fu)) cpu_time(24,16,4,20); /* TONGARA-EXTRAS: 68000 time: move.l, move.b, moveq, jsr Play_SFX */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (o[HIST44]==5 && ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_CLEAR_ROUTINE)==0 &&
        !(ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_JUMPING_P2)&0x80u) && (ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_ANGLE)&0x3fu)==0) {
        p32(o,L40,0xffe80000u);
        *RAM(m,S3K_SSB_RAM_SPECIAL_STAGE_JUMPING_P2)=0x81;
        TRY(s3k_play_sfx(m,SFX_SPRING,c->bus,c->user));
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_9304: bsr.w sub_937C */
    r=(S3kSsRegs){{0},{0},0,0,0,0};r.a[0]=a0;                                        /* loc_9304 */
    TRY(s3k_ss_sub_937c(m,&r));
    cpu_time(8,(r.d[0]&BTN_ABC)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: andi.w, beq.s */
    if (r.d[0]&BTN_ABC) {                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_JUMPING_P2)?10:8);             /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_JUMPING_P2)) cpu_time(24,16,4,20);    /* TONGARA-EXTRAS: 68000 time: move.l, move.b, moveq, jsr Play_SFX */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (dcrsdk_game_genie(m,DCRSDK_GG_SS_TAILS_ALWAYS_JUMPS)) r.d[0]|=0x76u;   /* TONGARA-EXTRAS: Game Genie codes */
    if ((r.d[0]&BTN_ABC)!=0 && ram8(m,S3K_SSB_RAM_SPECIAL_STAGE_JUMPING_P2)==0) {
        p32(o,L40,0xfff00000u);
        *RAM(m,S3K_SSB_RAM_SPECIAL_STAGE_JUMPING_P2)=0x80;
        TRY(s3k_play_sfx(m,SFX_JUMP,c->bus,c->user));
    }
    jump_arc(m,o,S3K_SSB_RAM_SPECIAL_STAGE_JUMPING_P2);                              /* loc_932A */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_953E */
    TRY(call_a0(m,a0,s3k_ss_sub_953e,&r));                                           /* loc_935E */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Draw_Sprite */
    TRY(draw(m,a0));
    cpu_time(12,12,8,10);                                                           /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.w, bra.w */
    return plcload(m,a0,S3K_SSB_ROM_PLC_SSTAGETAILS,S3K_SSB_ROM_ARTUNC_SSTAGETAILS,(uint16_t)(S3K_SSB_ARTTILE_SSTAGE_PLAYER2*32u));
}

static S3kResult loc_9488(S3kMemory *m,uint32_t a0);
/* Obj_SStage_9444 */
static S3kResult obj_sstage_9444(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(16,16,16,16,24,16,16,16,16,16,20);                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.w, move.l, move.w, move.w, move.w, move.b, move.b, move.l */
    o[RENDER]=4;o[WIDTH]=0x10;o[HEIGHT]=0x10;p16(o,PRIORITY,0x100);
    p32(o,MAP,S3K_SSB_ROM_MAP_SSTAGETAILSTAILS);
    p16(o,ART,make_art_tile(S3K_SSB_ARTTILE_SSTAGE_PLAYER2_TAIL,1,1));
    p16(o,W30,0xa0);p16(o,W32,0x70);o[B3A]=0xff;o[FRAME]=1;
    p32(o,0,S3K_SSB_ROM_LOC_9488);
    return loc_9488(m,a0);
}
/* loc_9488 */
static S3kResult loc_9488(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint8_t *a1=obj(m,word_address(w16(o,W3E)));
    uint16_t d0=0x2aaa,d1=ram16(m,S3K_SSB_RAM_SPECIAL_STAGE_VELOCITY);uint32_t sum;
    p16(o,X,w16(a1,X));p16(o,Y,w16(a1,Y));
    cpu_time(12,20,20,8,12,d1&0x8000u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, move.w, move.w, move.w, bmi.s */
    if (!(d1&0x8000u)) cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: add.w */
    if (!(d1&0x8000u)) d0=(uint16_t)(d0+d1);                                         /* bmi.s loc_94A4 */
    sum=(uint32_t)w16(o,ANIM_TIMER)+d0;p16(o,ANIM_TIMER,(uint16_t)sum);
    cpu_time(16,sum>0xffffu?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: add.w, bcc.s */
    if (sum>0xffffu) {                                                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,4,8,(uint8_t)(o[FRAME]+1u)<0xfu?10:8);                          /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, blo.s */
        if ((uint8_t)(o[FRAME]+1u)>=0xfu) cpu_time(4);                              /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: move.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Draw_Sprite */
    if (sum>0xffffu) {                                                               /* bcc.s loc_94BC */
        uint8_t f=(uint8_t)(o[FRAME]+1u);
        if (f>=0xfu) f=1;
        o[FRAME]=f;
    }
    TRY(draw(m,a0));                                                                 /* loc_94BC */
    cpu_time(12,12,8,10);                                                           /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.w, bra.w */
    return plcload(m,a0,S3K_SSB_ROM_PLC_SSTAGETAILSTAILS,S3K_SSB_ROM_ARTUNC_SSTAGETAILSTAILS,(uint16_t)(S3K_SSB_ARTTILE_SSTAGE_PLAYER2_TAIL*32u));
}

S3kResult s3k_ss_b_call(S3kMemory *m,uint32_t code,uint32_t a0,S3kZ80Bus bus,void *user,int *handled) {
    Ctx c;c.m=m;c.bus=bus;c.user=user;
    if (!m||!handled) return S3K_BAD_ARGUMENT;
    *handled=1;
    switch (code&0xffffffu) {
    case S3K_SSB_ROM_OBJ_SSTAGE_8E40: return obj_sstage_8e40(m,a0);
    case S3K_SSB_ROM_LOC_8E5C: return loc_8e5c(m,a0);
    case S3K_SSB_ROM_LOC_8E94: return loc_8e94(m,a0);
    case S3K_SSB_ROM_LOC_8EA4: return loc_8ea4(m,a0);
    case S3K_SSB_ROM_LOC_8EEC: return loc_8eec(m,a0);
    case S3K_SSB_ROM_LOC_8EF4: return loc_8ef4(m,a0);
    case S3K_SSB_ROM_LOC_8F24: return loc_8f24(m,a0);
    case S3K_SSB_ROM_LOC_8F34: return loc_8f34(m,a0);
    case S3K_SSB_ROM_OBJ_SSTAGE_8FAA: return obj_sstage_8faa(&c,a0);
    case S3K_SSB_ROM_LOC_903E: return loc_903e(&c,a0);
    case S3K_SSB_ROM_OBJ_SSTAGE_9212: return obj_sstage_9212(&c,a0);
    case S3K_SSB_ROM_LOC_927A: return loc_927a(&c,a0);
    case S3K_SSB_ROM_OBJ_SSTAGE_9444: return obj_sstage_9444(m,a0);
    case S3K_SSB_ROM_LOC_9488: return loc_9488(m,a0);
    default: *handled=0;return S3K_OK;
    }
}
