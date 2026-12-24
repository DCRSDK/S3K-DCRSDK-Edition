/* Ending group ec, translated from skdisasm/sonic3k.asm (lines 125053-126393):
 *   Obj_5EA52 .. loc_5EB2E    ending plane (Tornado) carrying the players: setup, follow / bob / fly-out routines
 *   Obj_5EB32, loc_5EBB4      the passenger frame chosen by Player_mode
 *   Obj_5EBC6, loc_5EBE4      plane child using ObjDat3_7D450
 *   loc_5EBF0 .. loc_5ED7E    plane children: exhaust flame, propeller blur, rider frame (Player_mode / _unkFA88 / subtype table
 *                             byte_5ED0E), the passenger arm and the second exhaust
 *   loc_5EDAC .. loc_5EF5C    floating-island lift graphics (subtype $41..$47 jump table off_5EDF0) and their animations
 *   Obj_5EF68 .. locret_5F1AA end-of-credits controller: picks the logo / eyecatch pair from off_5EFB6 by Player_mode, SK_alone_flag and
 *                             _unkFA88 (no emeralds / 7 Chaos / 7 Super), fades to black and runs the selected routines
 *   loc_5F046 .. loc_5F126    the selection routines of off_5EFB6 (logo, eyecatch, Mecha Sonic, Master Emerald, Sega screen)
 *   loc_5F1AC .. loc_5F946    S&K / S3K logos, logo sparkles, Sonic & Tails / Tails / Knuckles poses, Knuckles end pose, Eggman,
 *                             Egg Robo and Mecha Sonic eyecatches with the START / timer exit to GameMode_SegaScreen, Master Emerald
 * Direct helpers that live in the following block (owned by group ed) are translated here as private static copies so this unit is
 * self-contained: sub_5FDA4 (126802), sub_5FE48 (126865), KnucklesEnding_Load_PLC (126913), sub_5FEFE (126952), sub_5FF1C (126972),
 * loc_5FFD4 (127041), sub_60000 (127061), sub_60038 (127090) with sub_86458 (181504), sub_6008A (127130).
 * Every table, palette and script is read from the supplied ROM at run time; labels are kept in comments. */
#include <string.h>
#include "s3k_dez_dd_util.h"
#include "s3k_ending_ec.h"
#include "s3k_amy.h"
#include "s3k_scenery.h"
#include "dcrsdk_extras.h"
#define E(name) S3K_ENDC_##name
enum { MAINSPR_CHILDSPRITES=0x16,SUB2_X=0x18,B2D=0x2d,ART_BIT7=0x80 };

/* ---- small helpers ------------------------------------------------------------------------------------- */
static uint16_t player_mode(S3kMemory *m) {return ram16(m,E(PLAYER_MODE));}
static uint8_t fa88(S3kMemory *m) {return *RAM(m,E(_UNKFA88));}
static uint8_t *fab8(S3kMemory *m) {return RAM(m,E(_UNKFAB8));}
static S3kResult delete_current(S3kMemory *m,uint32_t a0) {return s3k_delete_sprite(m,a0);}      /* Delete_Current_Sprite */
static S3kResult kos(S3kMemory *m,uint32_t source,uint32_t tile) {return s3k_queue_kos_module(m,source,(uint16_t)(tile*32u));}
/* lea table,a1 / lea dest,a2 / moveq #bytesToLcnt($20),d6 / move.l (a1)+,(a2)+ / dbf */
static void copy_palette(S3kMemory *m,uint32_t source,uint32_t destination) {
    cpu_time(20,10,20,10,20,10,20,10,20,10,20,10,20,10,20,14);                      /* TONGARA-EXTRAS: 68000 time: move.l, dbf eight times */
    for (unsigned i=0;i<32u;++i) *RAM(m,destination+i)=rd8(m,source+i);
}
/* jump table: move.w table(pc,dN.w),dM / jmp table(pc,dM.w) */
static uint32_t jump_target(S3kMemory *m,uint32_t table,uint16_t index) {
    uint32_t entry=table+(uint32_t)(int32_t)(int16_t)index;
    return table+(uint32_t)(int32_t)(int16_t)rd16(m,entry);
}
static void child_get_priority(S3kMemory *m,uint32_t a0) {                                       /* Child_GetPriority */
    uint8_t *o=RAM(m,a0),*p=RAM(m,parent3(m,a0));o[ART]&=0x7fu;
    cpu_time(12,20,16,(p[ART]&0x80u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: Child_GetPriority: movea.w, bclr, btst, beq.s */
    if (p[ART]&0x80u) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    if (p[ART]&0x80u) o[ART]|=0x80u;
    p16(o,PRIORITY,w16(p,PRIORITY));
}
static int start_held(S3kMemory *m) {                                                            /* btst #button_start */
    return (*RAM(m,E(CTRL_1_HELD))&0x80u) || (*RAM(m,E(CTRL_2_HELD))&0x80u);
}
static void sega_screen(S3kMemory *m) {*RAM(m,E(GAME_MODE))=(uint8_t)E(GAMEMODE_SEGASCREEN);}

static S3kResult routine_call(S3kMemory *m,uint32_t code,uint32_t a0,DezHost *h,int *handled);
static S3kResult anim_routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)counter;int handled=0;S3kResult r=routine_call(m,code,*address,(DezHost *)user,&handled);
    if (r!=S3K_OK) return r;
    return handled?S3K_OK:S3K_UNMAPPED;
}
static S3kResult animate_raw(S3kMemory *m,uint32_t a0,DezHost *h) {                               /* Animate_Raw */
    uint32_t a=a0;uint16_t c=0;return s3k_animate_raw(m,&a,&c,anim_routine,h);
}
static S3kResult animate_raw_no_sst(S3kMemory *m,uint32_t a0,uint32_t table,DezHost *h) {         /* Animate_RawNoSST */
    uint32_t a=a0;uint16_t c=0;return s3k_animate_raw_no_sst(m,&a,table,&c,anim_routine,h);
}
static S3kResult animate_no_sst_multi(S3kMemory *m,uint32_t a0,uint32_t table,DezHost *h) {       /* Animate_RawNoSSTMultiDelay */
    uint32_t a=a0;uint16_t c=0;int changed;return s3k_animate_raw_multi_delay(m,&a,table,0,&c,anim_routine,h,&changed);
}
static S3kResult animate_multi(S3kMemory *m,uint32_t a0,DezHost *h) {                             /* Animate_RawMultiDelay */
    uint32_t a=a0;uint16_t c=0;int changed;return s3k_animate_raw_multi_delay(m,&a,0,1,&c,anim_routine,h,&changed);
}
static S3kResult animate_raw2_multi(S3kMemory *m,uint32_t a0,uint32_t table,DezHost *h) {         /* Animate_Raw2NoSSTMultiDelay */
    uint16_t c=0;int changed;return s3k_animate_raw2_multi_delay(m,a0,table,&c,anim_routine,h,&changed);
}
static S3kResult pal_callback(void *user,S3kMemory *m,uint32_t code,uint32_t entry) {(void)user;(void)m;(void)code;(void)entry;return S3K_UNMAPPED;}

/* ---- helpers of the following block (private copies) ---------------------------------------------------- */
/* sub_5FDA4: Obj_FadeSelectedFromBlack over palette line 2 */
static S3kResult sub_5fda4(S3kMemory *m,uint32_t a0) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_5FDA4: jsr AllocateObject */
    uint32_t a1;int made;TRY(allocate(m,E(OBJ_FADESELECTEDFROMBLACK),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(12,20,4,12,12,16,16,16);                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.l, moveq, move.w, move.w, move.w, move.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!made) return S3K_OK;                                                                    /* locret_5FDD2 */
    p16(RAM(m,a0),W44,(uint16_t)a1);uint8_t *c=RAM(m,a1);
    p16(c,W3A,5);p16(c,TIMER,5);p16(c,W3C,0xf);
    p16(c,ANIMPTR,(uint16_t)E(NORMAL_PALETTE_LINE_2));p16(c,0x32,(uint16_t)E(TARGET_PALETTE_LINE_2));
    return S3K_OK;
}
/* sub_5FE48: world position ($3A,$3C) to screen position against _unkEE98 / _unkEE9C; $38 bit 6 = off screen */
static void sub_5fe48(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);o[F38]&=(uint8_t)~0x40u;
    uint16_t d0=(uint16_t)(w16(o,W3A)-ram16(m,E(_UNKEE98))+0x80u);p16(o,X,d0);
    cpu_time(20,12,12,8,12,8,d0>=0x200u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: sub_5FE48: bclr, move.w, sub.w, addi.w, move.w, cmpi.w, bhs.s */
    if (d0<0x200u) {
        d0=(uint16_t)(w16(o,W3C)-ram16(m,E(_UNKEE9C))+0x80u);p16(o,Y,d0);
        cpu_time(12,12,8,12,8,d0<0x200u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, move.w, cmpi.w, blo.s */
        if (d0<0x200u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
        if (d0<0x200u) return;                                                                   /* locret_5FE80 */
    }
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: bset, rts */
    o[F38]|=0x40u;                                                                               /* loc_5FE7A */
}
/* KnucklesEnding_Load_PLC: DMA the Knuckles art pieces of mapping_frame (PLC_Knuckles) when the frame changed */
static S3kResult knuckles_ending_load_plc(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint8_t d0=o[FRAME];
    cpu_time(4,12,12,d0==o[W3A]?10:8);                                              /* TONGARA-EXTRAS: 68000 time: KnucklesEnding_Load_PLC: moveq, move.b, cmp.b, beq.s */
    if (d0==o[W3A]) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0==o[W3A]) return S3K_OK;                                                               /* .end */
    o[W3A]=d0;
    uint32_t a2=E(PLC_KNUCKLES);a2+=(uint32_t)(int32_t)(int16_t)rd16(m,a2+(uint32_t)d0*2u);
    uint16_t d5=rd16(m,a2);a2+=2u;d5=(uint16_t)(d5-1u);
    cpu_time(12,12,4,18,8,4,(d5&0x8000u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.b, lea, add.w, adda.w, move.w, subq.w, bmi.s */
    if (d5&0x8000u) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (d5&0x8000u) return S3K_OK;
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.l */
    uint16_t d4=(uint16_t)(E(ARTTILE_ENDING_KNUCKLES)*32u);uint32_t d6=E(ARTUNC_KNUX);
    for (;;) {                                                                                   /* .loop */
        cpu_time(4,8,4,22,8,8,8,18,8,4,4,4,20);                                     /* TONGARA-EXTRAS: 68000 time: moveq, move.w, move.w, lsr.w, andi.w, addi.w, andi.w, lsl.l, add.l, move.w, add.w, add.w, jsr Add_To_DMA_Queue */
        uint16_t w=rd16(m,a2);a2+=2u;
        uint16_t d3=(uint16_t)(((w>>8)&0xf0u)+0x10u);
        uint32_t d1=((uint32_t)(w&0xfffu)<<5)+d6;
        uint16_t d2=d4;d4=(uint16_t)(d4+d3+d3);
        int queued;TRY(s3k_dma_queue_add(m,d1,d2,d3,&queued));
        cpu_time(d5!=0u?10:14);                                                     /* TONGARA-EXTRAS: 68000 time: dbf */
        if (d5--==0u) break;                                                                     /* dbf d5 */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* sub_5FEFE: per-Player_mode signed byte offsets added to the position */
static void sub_5fefe(S3kMemory *m,uint32_t a0,uint32_t table) {
    cpu_time(12,8,4,8,8,4,16,8,4,16,16);                                            /* TONGARA-EXTRAS: 68000 time: sub_5FEFE: move.w, andi.w, add.w, adda.w, move.b, ext.w, add.w, move.b, ext.w, add.w, rts */
    uint8_t *o=RAM(m,a0);uint32_t a1=table+(uint32_t)((player_mode(m)&3u)*2u);
    p16(o,X,(uint16_t)(w16(o,X)+(uint16_t)(int16_t)(int8_t)rd8(m,a1)));
    p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)(int16_t)(int8_t)rd8(m,a1+1u)));
}
/* sub_5FF1C: position from table[subtype], palette line 2 blacked out and a loc_5FF62 fade-in object */
static S3kResult sub_5ff1c(S3kMemory *m,uint32_t a0,uint32_t table) {
    cpu_time(4,12,8,16,16,20,8,4,4);                                                /* TONGARA-EXTRAS: 68000 time: sub_5FF1C: moveq, move.b, adda.w, move.w, move.w, bclr, lea, moveq, moveq */
    cpu_time(12,10,12,10,12,10,12,10,12,10,12,10,12,10,12,14);                      /* TONGARA-EXTRAS: 68000 time: move.l, dbf eight times */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    uint8_t *o=RAM(m,a0);uint32_t a1=table+o[SUBTYPE];
    p16(o,X,rd16(m,a1));p16(o,Y,rd16(m,a1+2u));o[RENDER]&=(uint8_t)~4u;
    memset(RAM(m,E(NORMAL_PALETTE_LINE_2)),0,32);                                                /* loc_5FF3A */
    uint32_t c;int made;TRY(allocate(m,E(LOC_5FF62),&c,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,16,16,16);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!made) return S3K_OK;                                                                    /* locret_5FF60 */
    uint8_t *p=RAM(m,c);p16(p,ANIMPTR,(uint16_t)E(NORMAL_PALETTE_LINE_2));p16(p,0x32,(uint16_t)E(TARGET_PALETTE_LINE_2));p16(p,W3A,0xf);
    return S3K_OK;
}
/* loc_5FFD4: position = parent3 position + signed byte pair table[subtype] */
static void loc_5ffd4(S3kMemory *m,uint32_t a0,uint32_t table) {
    cpu_time(4,12,12,12,8,4,12,4,12,8,4,12,4,12,16);                                /* TONGARA-EXTRAS: 68000 time: loc_5FFD4: moveq, move.b, lea, movea.w, move.b, ext.w, move.w, add.w, move.w, move.b, ext.w, move.w, add.w, move.w, rts */
    uint8_t *o=RAM(m,a0),*p=RAM(m,parent3(m,a0));uint32_t a1=table+o[SUBTYPE];
    p16(o,X,(uint16_t)(w16(p,X)+(uint16_t)(int16_t)(int8_t)rd8(m,a1)));
    p16(o,Y,(uint16_t)(w16(p,Y)+(uint16_t)(int16_t)(int8_t)rd8(m,a1+1u)));
}
/* sub_60000: bob y_pos around $3A with angle $3C += 4 */
static S3kResult sub_60000(S3kMemory *m,uint32_t a0) {
    cpu_time(12,4,12,20);                                                           /* TONGARA-EXTRAS: 68000 time: sub_60000: move.b, addq.b, move.b, jsr GetSineCosine */
    uint8_t *o=RAM(m,a0);o[W3C]=(uint8_t)(o[W3C]+4u);
    int16_t s,c;TRY(sine_cosine(m,o[W3C],&s,&c));
    cpu_time(18,12,4,12,16);                                                        /* TONGARA-EXTRAS: 68000 time: asr.w, move.w, add.w, move.w, rts */

    p16(o,Y,(uint16_t)(w16(o,W3A)+(uint16_t)(int16_t)(s>>6)));
    return S3K_OK;
}
/* sub_86458: multi-sprite child positions from signed byte pairs (x mirrored with render_flags bit 0) */
static void sub_86458(S3kMemory *m,uint32_t a0,uint32_t a1) {
    uint8_t *o=RAM(m,a0);uint32_t a2=a0+SUB2_X;uint16_t d0=(uint16_t)(w16(o,MAINSPR_CHILDSPRITES)-1u);
    uint16_t d2=w16(o,X),d3=w16(o,Y);
    cpu_time(8,12,4,12,12);                                                         /* TONGARA-EXTRAS: 68000 time: sub_86458: lea, move.w, subq.w, move.w, move.w */
    for (;;) {                                                                                   /* loc_8646A */
        cpu_time(8,4,16,(o[RENDER]&1u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, ext.w, btst, beq.s */
        if (o[RENDER]&1u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(4,8,8,4,4,8,8,d0!=0u?10:14);                                       /* TONGARA-EXTRAS: 68000 time: add.w, move.w, move.b, ext.w, add.w, move.w, addq.w, dbf */
        uint16_t d1=(uint16_t)(int16_t)(int8_t)rd8(m,a1);a1++;
        if (o[RENDER]&1u) d1=(uint16_t)(0u-d1);
        put_ram16(m,a2,(uint16_t)(d2+d1));a2+=2u;
        d1=(uint16_t)(int16_t)(int8_t)rd8(m,a1);a1++;
        put_ram16(m,a2,(uint16_t)(d3+d1));a2+=4u;
        if (d0--==0u) break;
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
}
/* sub_60038: plane child sprites, propeller frame cycle byte_60072 and the 6/7 blur frame */
static void sub_60038(S3kMemory *m,uint32_t a0) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: sub_60038: lea, jsr sub_86458 */
    sub_86458(m,a0,E(BYTE_6006E));
    uint8_t *o=RAM(m,a0);uint8_t d0=(uint8_t)(o[W44]+1u);
    cpu_time(4,12,4,8,d0>=6u?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addq.b, cmpi.b, blo.s */
    if (d0>=6u) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,22,4);                                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.b, moveq */
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,(vints&1u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (vints&1u) cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    if (d0>=6u) d0=0;
    o[W44]=d0;o[0x1d]=rd8(m,E(BYTE_60072)+d0);
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    o[ANIM_FRAME]=(vints&1u)?7u:6u;                                                 /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    o[ANIM_FRAME]=(frame_count(m)&1u)?7u:6u;
#endif
}
/* sub_6008A: child_dx/child_dy from the parent's mapping_frame (off_600B0), second pair for a non-zero subtype */
static void sub_6008a(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0),*p=RAM(m,parent3(m,a0));
    uint16_t d0=(uint16_t)((uint8_t)(p[FRAME]-1u)*2u);
    uint32_t a2=E(OFF_600B0)+(uint32_t)(int32_t)(int16_t)rd16(m,E(OFF_600B0)+d0);
    cpu_time(12,4,12,4,4,14,12,12,o[SUBTYPE]?8:10);                                 /* TONGARA-EXTRAS: 68000 time: sub_6008A: movea.w, moveq, move.b, subq.b, add.w, move.w, lea, tst.b, beq.s */
    if (o[SUBTYPE]) cpu_time(8);                                                    /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(8,12,16);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, rts */
    if (o[SUBTYPE]) a2+=2u;
    p16(o,CDX,rd16(m,a2));
}

/* ---- Obj_5EA52: the ending plane ------------------------------------------------------------------------ */
static S3kResult loc_5ea74(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,E(OBJDAT3_600CE),1));
    cpu_time(20,(o[F38]&4u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
    if (o[F38]&4u) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: bclr */
    cpu_time(12,o[SUBTYPE]?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[SUBTYPE]) cpu_time(16,16,8,12,12,12,(fa88(m)&0x80u)?10:8);                /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.w, move.w, tst.b, bmi.s */
    if (o[SUBTYPE] && !(fa88(m)&0x80u)) cpu_time(8,20);                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
    if (o[F38]&4u) {o[F38]&=(uint8_t)~4u;o[RENDER]&=(uint8_t)~4u;}                              /* bclr #2,$38 / beq loc_5EA8C */
    if (o[SUBTYPE]) {                                                                            /* loc_5EA8C */
        o[ROUTINE]=4;p16(o,X,0x40);p16(o,Y,0x10b);p16(o,W3A,0x10b);
        if (!(fa88(m)&0x80u)) TRY(child1(m,a0,E(CHILDOBJDAT_601E8)));
    }
    cpu_time(16,player_mode(m)==2u?8:10);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (player_mode(m)==2u) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: subq.b */
    cpu_time(20,16,8,12);                                                           /* TONGARA-EXTRAS: 68000 time: bset, move.w, lea, jmp CreateChild1_Normal */
    if (player_mode(m)==2u) o[CDY]=(uint8_t)(o[CDY]-4u);                                        /* loc_5EABA */
    o[RENDER]|=0x40u;p16(o,MAINSPR_CHILDSPRITES,2);                                              /* loc_5EAC6 */
    return child1(m,a0,E(CHILDOBJDAT_601C2));
}
static S3kResult loc_5eadc(S3kMemory *m,uint32_t a0) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Child_GetPriority */
    child_get_priority(m,a0);uint8_t *o=RAM(m,a0),*p=RAM(m,parent3(m,a0));
    cpu_time(12,16,(p[F38]&4u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
    if (p[F38]&4u) cpu_time(16,20,16);                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.w, rts */
    else cpu_time(12);                                                              /* TONGARA-EXTRAS: 68000 time: jmp Refresh_ChildPositionAdjusted */
    if (!(p[F38]&4u)) return s3k_refresh_child_position_adjusted(m,a0);
    o[ROUTINE]=8;p16(o,W3A,w16(o,Y));return S3K_OK;                                              /* loc_5EAF4 */
}
static S3kResult loc_5eb02(S3kMemory *m,uint32_t a0) {
    cpu_time(12,16,(RAM(m,parent3(m,a0))[F38]&8u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
    if (RAM(m,parent3(m,a0))[F38]&8u) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (RAM(m,parent3(m,a0))[F38]&8u) RAM(m,a0)[ROUTINE]=6;
#if DCRSDK_WIDESCREEN
    {   /* TONGARA-EXTRAS: WIDESCREEN. The plane waits at X $40, which shows its nose in the 16:9 margin, and sets off at
         * 2 a frame once Obj_5D86A's _unkEE9C count (+$8000 a frame) reaches $1000000. In 16:9 it sets off 26 frames
         * earlier from $0C, out of sight, so it is at $40 on the frame 4:3 sets off. */
        uint8_t *o=RAM(m,a0),*p=RAM(m,parent3(m,a0));
        if (dcrsdk_view_margin(m) && (s3k_be32(p)&0xffffffu)==0x5d86au) {
            if (o[ROUTINE]==6) {if (w16(o,X)<0x40u) p16(o,X,0x40);}
            else if (p[ROUTINE]==4) {
                uint32_t c=s3k_be32(RAM(m,E(_UNKEE9C)));
                uint32_t k=c>=0x1000000u?0u:(0x1000000u-c+0x7fffu)/0x8000u;
                p16(o,X,(uint16_t)(k<=26u?0x40u-2u*k:0x0cu));
            }
        }
    }
#endif
    return S3K_OK;                                                                               /* locret_5EB14 */
}
static S3kResult loc_5eb16(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(16,(*fab8(m)&1u)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (*fab8(m)&1u) cpu_time(16,16);                                               /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    else cpu_time(16,10);                                                           /* TONGARA-EXTRAS: 68000 time: addq.w, bra.w sub_60000 */
    if (*fab8(m)&1u) {o[ROUTINE]=2;return S3K_OK;}                                               /* loc_5EB26 */
    p16(o,X,(uint16_t)(w16(o,X)+2u));return sub_60000(m,a0);
}
static S3kResult obj_5ea52(S3kMemory *m,uint32_t a0) {
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_5EA52: moveq, move.b, move.w, jsr */
    uint32_t t=jump_target(m,E(OFF_5EA6A),RAM(m,a0)[ROUTINE]);
    if (t==E(LOC_5EB2E)) cpu_time(10);                                              /* TONGARA-EXTRAS: 68000 time: bra.w sub_60000 */
    if (t==E(LOC_5EA74)) TRY(loc_5ea74(m,a0));
    else if (t==E(LOC_5EADC)) TRY(loc_5eadc(m,a0));
    else if (t==E(LOC_5EB02)) TRY(loc_5eb02(m,a0));
    else if (t==E(LOC_5EB16)) TRY(loc_5eb16(m,a0));
    else if (t==E(LOC_5EB2E)) TRY(sub_60000(m,a0));
    else return S3K_UNMAPPED;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_60038 */
    sub_60038(m,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return s3k_child_draw_sprite(m,a0);
}
/* Obj_5EB32: passenger mappings by Player_mode */
static S3kResult obj_5eb32(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0),*p=RAM(m,parent3(m,a0));s3k_put32(o,E(LOC_5EBB4));
    cpu_time(20,12,20,16,16,16,(p[RENDER]&4u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: move.l, movea.w, move.w, move.b, move.b, btst, beq.s */
    if (p[RENDER]&4u) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(12,4,14,14,24,16,16,16);                                               /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, jmp, move.l, move.w, move.b, rts */
    p16(o,PRIORITY,w16(p,PRIORITY));o[WIDTH]=0x20;o[HEIGHT]=0x20;
    if (p[RENDER]&4u) o[RENDER]|=4u;                                                             /* loc_5EB5C */
    uint32_t t=jump_target(m,E(OFF_5EB6A),(uint16_t)(player_mode(m)*2u));
    if (t==E(LOC_5EB72)) {s3k_put32(o+MAP,E(MAP_SONICPLANE));p16(o,ART,(uint16_t)(0x8000u|E(ARTTILE_ENDING_PLANE)));o[FRAME]=0xc;}
    else if (t==E(LOC_5EB88)) {s3k_put32(o+MAP,E(MAP_SONICPLANEENDING));p16(o,ART,(uint16_t)(0x8000u|E(ARTTILE_ENDING_PLANEEXTRA)));o[FRAME]=0xb;}
    else if (t==E(LOC_5EB9E)) {s3k_put32(o+MAP,E(MAP_SONICPLANEENDING));p16(o,ART,(uint16_t)(0x8000u|E(ARTTILE_ENDING_PLANEEXTRA)));o[FRAME]=0x12;}
    else return S3K_UNMAPPED;
    return S3K_OK;
}
static S3kResult loc_5ebb4(S3kMemory *m,uint32_t a0) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Child_GetPriority */
    child_get_priority(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return s3k_child_draw_sprite(m,a0);
}
static S3kResult loc_5ebe4(S3kMemory *m,uint32_t a0) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return s3k_child_draw_sprite(m,a0);
}
static S3kResult obj_5ebc6(S3kMemory *m,uint32_t a0) {
    cpu_time(20,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, lea, jsr SetUp_ObjAttributes */
    uint8_t *o=RAM(m,a0);s3k_put32(o,E(LOC_5EBE4));TRY(setup(m,a0,E(OBJDAT3_7D450),1));
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: addi.w, move.b */
    p16(o,ART,(uint16_t)(w16(o,ART)+0x4000u));o[FRAME]=2;
    return loc_5ebe4(m,a0);
}
static void loc_5ec00(S3kMemory *m,uint32_t a0) {
    cpu_time(12,16,(RAM(m,parent3(m,a0))[RENDER]&4u)?10:8);                         /* TONGARA-EXTRAS: 68000 time: loc_5EC00: movea.w, btst, bne.s */
    if (!(RAM(m,parent3(m,a0))[RENDER]&4u)) cpu_time(20);                           /* TONGARA-EXTRAS: 68000 time: bclr */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(RAM(m,parent3(m,a0))[RENDER]&4u)) RAM(m,a0)[RENDER]&=(uint8_t)~4u;
}
static S3kResult loc_5ebf0(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
    TRY(setup(m,a0,E(WORD_600F2),3));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    s3k_put32(RAM(m,a0),E(LOC_5EC14));loc_5ec00(m,a0);return S3K_OK;
}
static S3kResult loc_5ec14(S3kMemory *m,uint32_t a0) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a0));
    cpu_time(12,16,(RAM(m,parent3(m,a0))[F38]&0x10u)?10:8);                         /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
    if (RAM(m,parent3(m,a0))[F38]&0x10u) cpu_time(12);                              /* TONGARA-EXTRAS: 68000 time: loc_5EC36: jmp Delete_Current_Sprite */
    if (RAM(m,parent3(m,a0))[F38]&0x10u) return delete_current(m,a0);                            /* loc_5EC36 */
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,(vints&2u)?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    cpu_time((vints&2u)?16:12);                                                     /* TONGARA-EXTRAS: 68000 time: locret_5FF1A: rts, or jmp Draw_Sprite */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (vints&2u) return S3K_OK;                                                        /* locret_5FF1A */ /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (frame_count(m)&2u) return S3K_OK;                                                        /* locret_5FF1A */
#endif
    return draw(m,a0);
}
static S3kResult loc_5ec3c(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
    TRY(setup(m,a0,E(WORD_600F8),3));
    cpu_time(20,10);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, bra.s */
    s3k_put32(RAM(m,a0),E(LOC_5EC4E));loc_5ec00(m,a0);return S3K_OK;
}
static S3kResult loc_5ec4e(S3kMemory *m,uint32_t a0) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o=RAM(m,a0);uint16_t d0=(uint16_t)(RAM(m,parent3(m,a0))[FRAME]-1u);d0=(uint16_t)(d0+d0);
    cpu_time(12,4,12,4,4,22,20);                                                    /* TONGARA-EXTRAS: 68000 time: movea.w, moveq, move.b, subq.w, add.w, move.w, jsr Refresh_ChildPositionAdjusted */
    p16(o,CDX,rd16(m,E(BYTE_5EC8E)+(uint32_t)(int32_t)(int16_t)d0));                             /* child_dx and child_dy */
    TRY(s3k_refresh_child_position_adjusted(m,a0));
    cpu_time(12,16,(RAM(m,parent3(m,a0))[F38]&0x10u)?10:8);                         /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
    if (RAM(m,parent3(m,a0))[F38]&0x10u) cpu_time(12);                              /* TONGARA-EXTRAS: 68000 time: loc_5EC36: jmp Delete_Current_Sprite */
    if (RAM(m,parent3(m,a0))[F38]&0x10u) return delete_current(m,a0);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,(vints&2u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (vints&2u) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    o[FRAME]=0x16;
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (vints&2u) o[FRAME]=0x17;                                                    /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (frame_count(m)&2u) o[FRAME]=0x17;
#endif
    return draw(m,a0);                                                                           /* loc_5EC88 */
}
static S3kResult loc_5ec94(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
    TRY(setup(m,a0,E(WORD_600FE),3));
    cpu_time(20,10);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, bra.w */
    s3k_put32(RAM(m,a0),E(LOC_5ECA8));loc_5ec00(m,a0);return S3K_OK;
}
static S3kResult loc_5eca8(S3kMemory *m,uint32_t a0) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
    return s3k_child_draw_sprite2(m,a0);
}
static S3kResult loc_5ecb4(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(setup(m,a0,E(OBJDAT3_600E6),1));uint8_t *o=RAM(m,a0),*p=RAM(m,parent3(m,a0));
    cpu_time(12,20,16,(p[ART]&0x80u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: movea.w, bclr, btst, beq.s */
    if (p[ART]&0x80u) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(16,(p[RENDER]&4u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(p[RENDER]&4u)) cpu_time(20);                                              /* TONGARA-EXTRAS: 68000 time: bclr */
    cpu_time(20,12,8,player_mode(m)==3u?8:10);                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w, cmpi.w, bne.s */
    if (player_mode(m)==3u) cpu_time(12,(fa88(m)&0x80u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if (player_mode(m)==3u && !(fa88(m)&0x80u)) cpu_time(4);                        /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(4,12,o[SUBTYPE]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: add.w, tst.b, beq.s */
    if (o[SUBTYPE]) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: addq.b */
    cpu_time(22,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    o[ART]&=0x7fu;
    if (p[ART]&0x80u) o[ART]|=0x80u;
    if (!(p[RENDER]&4u)) o[RENDER]&=(uint8_t)~4u;                                                /* loc_5ECD6 */
    s3k_put32(o,E(LOC_5ED18));                                                                   /* loc_5ECE4 */
    uint16_t d0=player_mode(m);
    if (d0==3u && !(fa88(m)&0x80u)) d0++;
    d0=(uint16_t)(d0+d0);                                                                        /* loc_5ECFC */
    if (o[SUBTYPE]) d0=(uint16_t)((d0&0xff00u)|(uint8_t)(d0+1u));                                /* addq.b #1,d0 */
    o[FRAME]=rd8(m,E(BYTE_5ED0E)+(uint32_t)(int32_t)(int16_t)d0);                               /* loc_5ED06 */
    return S3K_OK;
}
static S3kResult loc_5ed18(S3kMemory *m,uint32_t a0) {
    cpu_time(12,16,(RAM(m,parent3(m,a0))[F38]&0x10u)?10:12);                        /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.w */
    if (RAM(m,parent3(m,a0))[F38]&0x10u) cpu_time(12);                              /* TONGARA-EXTRAS: 68000 time: loc_5EC36: jmp Delete_Current_Sprite */
    if (RAM(m,parent3(m,a0))[F38]&0x10u) return delete_current(m,a0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6008A */
    sub_6008a(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
static S3kResult loc_5ed36(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes2 */
    TRY(setup(m,a0,E(WORD_60110),2));
    cpu_time(20,10);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, bra.w */
    s3k_put32(RAM(m,a0),E(LOC_5ED4A));loc_5ec00(m,a0);return S3K_OK;
}
static S3kResult loc_5ed4a(S3kMemory *m,uint32_t a0) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Child_GetPriority */
    child_get_priority(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a0));
    cpu_time(12,16,(RAM(m,parent3(m,a0))[F38]&0x20u)?10:12,12);                     /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.w, jmp Delete_Current_Sprite or Draw_Sprite */
    if (RAM(m,parent3(m,a0))[F38]&0x20u) return delete_current(m,a0);
    return draw(m,a0);
}
static S3kResult loc_5ed6a(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
    TRY(setup(m,a0,E(WORD_600F8),3));
    cpu_time(20,10);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, bra.w */
    s3k_put32(RAM(m,a0),E(LOC_5ED7E));loc_5ec00(m,a0);return S3K_OK;
}
static S3kResult loc_5ed7e(S3kMemory *m,uint32_t a0) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a0));
    cpu_time(12,16,(RAM(m,parent3(m,a0))[F38]&2u)?10:12);                           /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.w */
    if (RAM(m,parent3(m,a0))[F38]&2u) cpu_time(12);                                 /* TONGARA-EXTRAS: 68000 time: loc_5EC36: jmp Delete_Current_Sprite */
    if (RAM(m,parent3(m,a0))[F38]&2u) return delete_current(m,a0);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,(vints&2u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (vints&2u) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    uint8_t *o=RAM(m,a0);o[FRAME]=0x18;
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (vints&2u) o[FRAME]=0x19;                                                    /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (frame_count(m)&2u) o[FRAME]=0x19;
#endif
    return draw(m,a0);                                                                           /* loc_5EDA6 */
}

/* ---- loc_5EDAC: island lift graphics -------------------------------------------------------------------- */
static S3kResult loc_5edac(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(24,16,16,16,16,20,20,4,12,8,o[SUBTYPE]<0x41u?8:10);                    /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b, move.b, move.w, move.w, moveq, move.b, subi.b, bcc.s */
    if (o[SUBTYPE]<0x41u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(4,14,14);                                                              /* TONGARA-EXTRAS: 68000 time: add.w, move.w, jmp */
    s3k_put32(o+MAP,E(MAP_ISLANDLIFTGFX));
    p16(o,ART,(uint16_t)(0x8000u|(3u<<13)|E(ARTTILE_ENDING_ISLANDLIFTGFX)));
    p16(o,PRIORITY,0x300);o[WIDTH]=0x10;o[HEIGHT]=0x10;p16(o,W3A,w16(o,X));p16(o,W3C,w16(o,Y));
    uint16_t d0=(uint8_t)(o[SUBTYPE]-0x41u);
    if (o[SUBTYPE]<0x41u) d0=0;                                                                  /* bcc.s loc_5EDE6 */
    uint32_t t=jump_target(m,E(OFF_5EDF0),(uint16_t)(d0+d0));
    if (t==E(LOC_5EDFE)) cpu_time(20,20,20,20,16);                                  /* TONGARA-EXTRAS: 68000 time: move.l, bset, move.w, bclr, rts */
    if (t==E(LOC_5EE18)) cpu_time(20,16,12,12,16,player_mode(m)==3u?8:10);          /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b, move.b, cmpi.w, bne.s */
    if (t==E(LOC_5EE18) && player_mode(m)==3u) cpu_time(20);                        /* TONGARA-EXTRAS: 68000 time: bset */
    if (t==E(LOC_5EE3C)) cpu_time(20,16,24,12,o[B2D]?8:10);                         /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.l, tst.b, beq.s */
    if (t==E(LOC_5EE3C) && o[B2D]) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: move.b */
    if (t==E(LOC_5EE5E)) cpu_time(20,16,24,12,16,o[B2D]<8u?10:8);                   /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.l, tst.b, cmpi.b, blo.s */
    if (t==E(LOC_5EE5E) && o[B2D]>=8u) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: move.b */
    if (t==E(LOC_5EE86)) cpu_time(20,4,12,8,10,30,20,20,12,o[B2D]?8:10);            /* TONGARA-EXTRAS: 68000 time: bclr, moveq, move.b, subi.b, lsl.w, move.l, move.l, bset, tst.b, beq.s */
    if (t==E(LOC_5EE86) && o[B2D]) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: move.b */
    if (t!=E(LOC_5EDFE)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (t==E(LOC_5EDFE)) {
        s3k_put32(o,E(LOC_5EEC4));o[RENDER]|=4u;p16(o,W3A,ram16(m,E(CAMERA_Y_POS_COPY)));o[ART]&=0x7fu;
    } else if (t==E(LOC_5EE18)) {
        s3k_put32(o,E(LOC_5EF28));o[FRAME]=4;o[ANIM_TIMER]=o[B2D];
        if (player_mode(m)==3u) o[RENDER]|=4u;
    } else if (t==E(LOC_5EE3C)) {
        s3k_put32(o,E(LOC_5EF5C));o[FRAME]=0x1a;s3k_put32(o+ANIMPTR,E(ANIRAW_60281));
        if (o[B2D]) o[ANIM_TIMER]=0x18;
    } else if (t==E(LOC_5EE5E)) {
        s3k_put32(o,E(LOC_5EF5C));o[FRAME]=0x1a;s3k_put32(o+ANIMPTR,E(ANIRAW_60289));
        if (o[B2D]>=8u) o[ANIM_TIMER]=0x10;                                                      /* cmpi.b #8 / blo */
    } else if (t==E(LOC_5EE86)) {
        o[ART]&=0x7fu;uint16_t i=(uint16_t)((uint8_t)(o[SUBTYPE]-0x45u)<<2);
        s3k_put32(o+ANIMPTR,rd32(m,E(OFF_5EEB8)+(uint32_t)(int32_t)(int16_t)i));
        s3k_put32(o,E(LOC_5EF5C));o[RENDER]|=4u;
        if (o[B2D]) o[ANIM_TIMER]=0xc;
    } else return S3K_UNMAPPED;
    return S3K_OK;
}
static S3kResult loc_5ef0e(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSST */
    TRY(animate_raw_no_sst(m,a0,E(ANIRAW_60276),h));
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,(vints&1u)?10:12,(vints&1u)?16:12);                                 /* TONGARA-EXTRAS: 68000 time: btst, bne.w, rts or jmp Draw_Sprite */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (vints&1u) return S3K_OK;                                                        /* locret_5FF1A */ /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (frame_count(m)&1u) return S3K_OK;                                                        /* locret_5FF1A */
#endif
    return draw(m,a0);
}
static S3kResult loc_5eec4(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);uint16_t d0=(uint16_t)(ram16(m,E(CAMERA_Y_POS_COPY))-w16(o,W3A));
    cpu_time(12,12,8,(int16_t)d0>=0x10?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmpi.w, blt.s */
    if ((int16_t)d0>=0x10) cpu_time(20,20,16,12,12,8,12,12,12,8,12);                /* TONGARA-EXTRAS: 68000 time: move.l, bclr, move.w, move.w, sub.w, addi.w, move.w, move.w, sub.w, addi.w, move.w */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w */
    if ((int16_t)d0>=0x10) {
        s3k_put32(o,E(LOC_5EF08));o[RENDER]&=(uint8_t)~4u;p16(o,YVEL,0x10);
        p16(o,X,(uint16_t)(w16(o,X)-ram16(m,E(CAMERA_X_POS_COPY))+0x80u));
        p16(o,Y,(uint16_t)(w16(o,Y)-ram16(m,E(CAMERA_Y_POS_COPY))+0x80u));
    }
    return loc_5ef0e(m,a0,h);                                                                    /* loc_5EF04 */
}
static S3kResult loc_5ef08(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(m,a0);return loc_5ef0e(m,a0,h);}
static S3kResult loc_5ef28(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSST */
    TRY(animate_raw_no_sst(m,a0,E(ANIRAW_6027C),h));
    cpu_time(16,player_mode(m)==3u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
    if (player_mode(m)!=3u) cpu_time(18);                                           /* TONGARA-EXTRAS: 68000 time: bsr.w sub_5FE48 */
    if (player_mode(m)!=3u) sub_5fe48(m,a0);
    cpu_time(16,(*fab8(m)&8u)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (*fab8(m)&8u) cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if (*fab8(m)&8u) return delete_current(m,a0);                                                /* loc_5EF3E / loc_5EF56 */
    cpu_time(16,(RAM(m,a0)[F38]&0x40u)?10:12,(RAM(m,a0)[F38]&0x40u)?16:12);         /* TONGARA-EXTRAS: 68000 time: btst, bne.w, rts or jmp Draw_Sprite */
    if (RAM(m,a0)[F38]&0x40u) return S3K_OK;
    return draw(m,a0);
}
static S3kResult loc_5ef5c(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
    TRY(animate_raw(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);}

/* ---- Obj_5EF68: end-of-credits controller and its selection routines ------------------------------------ */
static S3kResult alloc_code(S3kMemory *m,uint32_t code,int set_subtype,uint8_t subtype,int *made) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    uint32_t a1=0;int ok;TRY(allocate(m,code,&a1,&ok));
    cpu_time(ok?8:10);                                                              /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (ok) cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: move.l */
    if (ok && set_subtype) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: move.b */
    if (ok && set_subtype) RAM(m,a1)[SUBTYPE]=subtype;
    if (made) *made=ok;
    return S3K_OK;
}
static S3kResult select_routine(S3kMemory *m,uint32_t code,int *handled) {
    *handled=1;
    switch (code) {
    case E(LOC_5F046):return alloc_code(m,E(LOC_5F1AC),1,4,NULL);
    case E(LOC_5F05C):return alloc_code(m,E(LOC_5F20A),1,4,NULL);
    case E(LOC_5F072):TRY(alloc_code(m,E(LOC_5F480),0,0,NULL));return alloc_code(m,E(LOC_5F1AC),0,0,NULL);   /* loc_5F080 */
    case E(LOC_5F090):return alloc_code(m,E(LOC_5F1AC),1,8,NULL);
    case E(LOC_5F0A6):TRY(alloc_code(m,E(LOC_5F480),0,0,NULL));return alloc_code(m,E(LOC_5F20A),0,0,NULL);   /* loc_5F0B4 */
    case E(LOC_5F0C4):return alloc_code(m,E(LOC_5F20A),1,8,NULL);
    case E(LOC_5F0DA):
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        sega_screen(m);return S3K_OK;
    case E(LOC_5F0E2):TRY(alloc_code(m,E(LOC_5F566),0,0,NULL));return alloc_code(m,E(LOC_5F8C6),1,4,NULL);   /* loc_5F0F0 */
    case E(LOC_5F106):return alloc_code(m,E(LOC_5F5C2),0,0,NULL);
    case E(LOC_5F116):return alloc_code(m,E(LOC_5FD5A),0,0,NULL);
    case E(LOC_5F126):TRY(alloc_code(m,E(LOC_5F71E),0,0,NULL));return alloc_code(m,E(LOC_5F8C6),0,0,NULL);   /* loc_5F134 */
    default:break;
    }
    *handled=0;return S3K_OK;
}
static S3kResult obj_5ef68(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);s3k_put32(o,E(LOC_5F144));p16(o,TIMER,0x1ff);*RAM(m,E(SUPER_PALETTE_STATUS))=0;
    uint16_t d0=(uint16_t)((player_mode(m)&3u)-2u),d1=0;
    cpu_time(20,16,16,12,4,8,4,(d0&0x8000u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.w, clr.b, move.w, moveq, andi.w, subq.w, bmi.s */
    if (!(d0&0x8000u)) {                                                            /* TONGARA-EXTRAS: 68000 time */
        cpu_time(d0?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: beq.s */
        if (d0) cpu_time(8);                                                        /* TONGARA-EXTRAS: 68000 time: addi.w */
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: addi.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,ram16(m,E(SK_ALONE_FLAG))?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!ram16(m,E(SK_ALONE_FLAG))) cpu_time(8);                                    /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(12,(fa88(m)&0x80u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if (!(fa88(m)&0x80u)) {                                                         /* TONGARA-EXTRAS: 68000 time */
        cpu_time(fa88(m)?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: beq.s */
        if (fa88(m)) cpu_time(8);                                                   /* TONGARA-EXTRAS: 68000 time: addi.w */
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: addi.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,24,8);                                                           /* TONGARA-EXTRAS: 68000 time: lea, movea.l, move.l, jmp (a2) */

    if (!(d0&0x8000u)) {                                                                         /* bmi.s loc_5EF90 */
        if (d0!=0u) d1=(uint16_t)(d1+0x30u);                                                     /* beq.s loc_5EF8C */
        d1=(uint16_t)(d1+0x30u);                                                                 /* loc_5EF8C */
    }
    if (ram16(m,E(SK_ALONE_FLAG))==0u) d1=(uint16_t)(d1+0x18u);                                  /* loc_5EF90 */
    uint8_t f=fa88(m);                                                                           /* loc_5EF9A */
    if (!(f&0x80u)) {
        if (f!=0u) d1=(uint16_t)(d1+8u);
        d1=(uint16_t)(d1+8u);                                                                    /* loc_5EFA6 */
    }
    uint32_t a1=E(OFF_5EFB6)+(uint32_t)(int32_t)(int16_t)d1;                                     /* loc_5EFAA */
    uint32_t a2=rd32(m,a1);s3k_put32(o+CALLBACK,rd32(m,a1+4u));
    int handled;TRY(select_routine(m,a2,&handled));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return handled?S3K_OK:S3K_UNMAPPED;
}
static S3kResult loc_5f144(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
    if (!(w16(o,TIMER)&0x8000u)) cpu_time(16,w16(o,TIMER)==0x40u?8:10);             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (w16(o,TIMER)==0x40u) cpu_time(20);                                          /* TONGARA-EXTRAS: 68000 time: bset */
    if (w16(o,TIMER)&0x8000u) cpu_time(20,16,20);                                   /* TONGARA-EXTRAS: 68000 time: move.l, st, jsr AllocateObject */
    else cpu_time(16);                                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(w16(o,TIMER)&0x8000u)) {
        if (w16(o,TIMER)==0x40u) *fab8(m)|=4u;
        return S3K_OK;                                                                           /* locret_5F158 */
    }
    s3k_put32(o,E(LOC_5F18A));*RAM(m,E(PALETTE_CYCLE_COUNTERS))=0xff;                           /* loc_5F15A */
    uint32_t a1;int made;TRY(allocate(m,E(OBJ_FADESELECTEDTOBLACK),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(12,20,16,16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.w, move.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!made) return S3K_OK;
    p16(o,W44,(uint16_t)a1);uint8_t *c=RAM(m,a1);
    p16(c,W3A,5);p16(c,W3C,0x3f);p16(c,ANIMPTR,(uint16_t)E(NORMAL_PALETTE));
    return S3K_OK;
}
static S3kResult loc_5f18a(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,16,(RAM(m,word44(m,a0))[STATUS]&0x80u)?12:10);                      /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.w */
    if (!(RAM(m,word44(m,a0))[STATUS]&0x80u)) cpu_time(16);                         /* TONGARA-EXTRAS: 68000 time: locret_5FF1A: rts */
    if (!(RAM(m,word44(m,a0))[STATUS]&0x80u)) return S3K_OK;                                     /* locret_5FF1A */
    cpu_time(20,20,16,8);                                                           /* TONGARA-EXTRAS: 68000 time: move.l, bset, movea.l, jmp (a1) */
    s3k_put32(o,E(LOCRET_5F1AA));*fab8(m)|=8u;
    int handled;TRY(select_routine(m,s3k_be32(o+CALLBACK),&handled));                            /* movea.l $34(a0),a1 / jmp (a1) */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */

    return handled?S3K_OK:S3K_UNMAPPED;
}

/* ---- logos ---------------------------------------------------------------------------------------------- */
static S3kResult alloc_parented(S3kMemory *m,uint32_t a0,uint32_t code,int set_subtype,uint8_t subtype) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    uint32_t a1;int made;TRY(allocate(m,code,&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,12);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    if (made && set_subtype) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.b */
    if (made) {p16(RAM(m,a1),PARENT3,(uint16_t)a0);if (set_subtype) RAM(m,a1)[SUBTYPE]=subtype;}
    return S3K_OK;
}
static S3kResult loc_5f1ac(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(setup(m,a0,E(OBJDAT3_60118),1));s3k_put32(RAM(m,a0),E(LOC_5F1F6));
    cpu_time(20,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: move.l, lea, bsr.w sub_5FF1C */
    TRY(sub_5ff1c(m,a0,E(WORD_5F1EA)));
    cpu_time(12,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    copy_palette(m,E(PAL_ENDINGSKLOGO),E(TARGET_PALETTE_LINE_2));                               /* loc_5F1D0 */
    TRY(alloc_parented(m,a0,E(LOC_5F4FA),0,0));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static S3kResult loc_5f1f6(S3kMemory *m,uint32_t a0) {
    cpu_time(16,(*fab8(m)&8u)?10:8,12);                                             /* TONGARA-EXTRAS: 68000 time: btst, bne.s, jmp Go_Delete_Sprite or Draw_Sprite */
    if (*fab8(m)&8u) return go_delete_sprite(m,a0);                                              /* loc_5F204 */
    return draw(m,a0);
}
static S3kResult loc_5f20a(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(setup(m,a0,E(OBJDAT3_60124),1));s3k_put32(RAM(m,a0),E(LOC_5F1F6));
    cpu_time(20,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: move.l, lea, bsr.w sub_5FF1C */
    TRY(sub_5ff1c(m,a0,E(WORD_5F260)));
    cpu_time(12,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    copy_palette(m,E(PAL_ENDINGS3KLOGO),E(TARGET_PALETTE_LINE_2));                              /* loc_5F22E */
    TRY(alloc_parented(m,a0,E(LOC_5F526),0,0));
    TRY(alloc_parented(m,a0,E(LOC_5F4FA),1,2));                                                  /* loc_5F246 */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static S3kResult loc_5f26c(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(setup(m,a0,E(OBJDAT3_60154),1));uint8_t *o=RAM(m,a0);s3k_put32(o,E(LOC_5F1F6));
    cpu_time(20,12,o[SUBTYPE]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.l, tst.b, beq.s */
    if (o[SUBTYPE]) cpu_time(20,16,20);                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, bclr */
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_5FF1C */
    if (o[SUBTYPE]) {s3k_put32(o,E(LOC_5F2EA));p16(o,TIMER,0x4af);*fab8(m)&=(uint8_t)~4u;}
    TRY(sub_5ff1c(m,a0,E(WORD_5F2E2)));
    cpu_time(12,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    copy_palette(m,E(PAL_ENDINGS3KLOGO),E(TARGET_PALETTE_LINE_2));                              /* loc_5F294 */
    TRY(alloc_parented(m,a0,E(LOC_5F4FA),1,4));
    TRY(alloc_parented(m,a0,E(LOC_5F546),0,0));                                                  /* loc_5F2C6 */
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
    return child1(m,a0,E(CHILDOBJDAT_601F0));                                                    /* loc_5F2D8 */
}
/* loc_5F2F8: START on either pad or the $2E timer running out ends the credits */
static S3kResult loc_5f2f8(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(16,(*RAM(m,E(CTRL_1_HELD))&0x80u)?10:8);                               /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(*RAM(m,E(CTRL_1_HELD))&0x80u)) cpu_time(16,(*RAM(m,E(CTRL_2_HELD))&0x80u)?10:8);/* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!start_held(m)) {
        p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
        cpu_time(16,(w16(o,TIMER)&0x8000u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
        if (!(w16(o,TIMER)&0x8000u)) cpu_time(12);                                  /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        if (!(w16(o,TIMER)&0x8000u)) return draw(m,a0);
    }
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    sega_screen(m);return S3K_OK;                                                                /* loc_5F314 */
}
static S3kResult loc_5f2ea(S3kMemory *m,uint32_t a0) {
    cpu_time(16,w16(RAM(m,a0),TIMER)==0x40u?8:10);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (w16(RAM(m,a0),TIMER)==0x40u) cpu_time(20);                                  /* TONGARA-EXTRAS: 68000 time: bset */
    if (w16(RAM(m,a0),TIMER)==0x40u) *fab8(m)|=4u;
    return loc_5f2f8(m,a0);
}

/* ---- character poses ------------------------------------------------------------------------------------ */
static S3kResult fade_in(S3kMemory *m,uint32_t normal,uint32_t target) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    uint32_t a1;int made;TRY(allocate(m,E(LOC_5FF62),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,16,16,16);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (made) {uint8_t *c=RAM(m,a1);p16(c,ANIMPTR,(uint16_t)normal);p16(c,0x32,(uint16_t)target);p16(c,W3A,0xe);}
    return S3K_OK;
}
static S3kResult loc_5f31c(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes2 */
    TRY(setup(m,a0,E(WORD_60160),2));uint8_t *o=RAM(m,a0);o[RENDER]&=(uint8_t)~4u;s3k_put32(o,E(LOC_5F376));
    cpu_time(20,20,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: bclr, move.l, lea, bsr.w sub_5FEFE */
    sub_5fefe(m,a0,E(BYTE_5F36E));
    cpu_time(12,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    copy_palette(m,E(PAL_SONICTAILS),E(TARGET_PALETTE));                                         /* loc_5F346 */
    dcrsdk_amy_logo(m,a0,1);                                                        /* AMY: her figure on the logo */
    return fade_in(m,E(NORMAL_PALETTE)+2u,E(TARGET_PALETTE)+2u);
}
static S3kResult loc_5f376(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSST */
    TRY(animate_raw_no_sst(m,a0,E(ANIRAW_6025C),h));
    cpu_time(16,(*fab8(m)&4u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (*fab8(m)&4u) cpu_time(20,8,20,16,16,16,16);                                 /* TONGARA-EXTRAS: 68000 time: move.l, lea, jsr Set_Raw_Animation, its move.l, clr.b, clr.b, rts */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (*fab8(m)&4u) {s3k_put32(RAM(m,a0),E(LOC_5F39E));set_raw_animation(m,a0,E(ANIRAW_60260));}
    dcrsdk_amy_logo(m,a0,0);                                                        /* AMY */
    return draw(m,a0);                                                                           /* loc_5F398 */
}
static S3kResult loc_5f39e(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
    TRY(animate_raw(m,a0,h));
    dcrsdk_amy_logo(m,a0,0);                                                        /* AMY */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);}
static S3kResult loc_5f3aa(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes2 */
    TRY(setup(m,a0,E(WORD_60168),2));uint8_t *o=RAM(m,a0);o[RENDER]&=(uint8_t)~4u;s3k_put32(o,E(LOC_5F3DA));
    cpu_time(20,20,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: bclr, move.l, lea, bsr.w sub_5FEFE */
    sub_5fefe(m,a0,E(BYTE_5F3D2));
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
    return child1(m,a0,E(CHILDOBJDAT_60204));
}
static S3kResult loc_5f3da(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSST */
    TRY(animate_raw_no_sst(m,a0,E(ANIRAW_6026B),h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);}
static S3kResult loc_5f400(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSST */
    TRY(animate_raw_no_sst(m,a0,E(ANIRAW_6026F),h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);}
static S3kResult loc_5f3ea(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
    TRY(setup(m,a0,E(WORD_60170),3));uint8_t *o=RAM(m,a0);o[RENDER]&=(uint8_t)~4u;s3k_put32(o,E(LOC_5F400));
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: bclr, move.l */

    return loc_5f400(m,a0,h);
}
static S3kResult loc_5f410(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(setup(m,a0,E(OBJDAT3_60176),1));uint8_t *o=RAM(m,a0);o[RENDER]&=(uint8_t)~4u;s3k_put32(o,E(LOC_5F46A));
    cpu_time(20,20,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: bclr, move.l, lea, bsr.w sub_5FEFE */
    sub_5fefe(m,a0,E(BYTE_5F462));
    cpu_time(12,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    copy_palette(m,E(PAL_ENDINGEYECATCHKNUCKLES),E(TARGET_PALETTE_LINE_3));                      /* loc_5F43A */
    return fade_in(m,E(NORMAL_PALETTE_LINE_3)+2u,E(TARGET_PALETTE_LINE_3)+2u);
}
static S3kResult loc_5f46a(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Raw2NoSSTMultiDelay */
    TRY(animate_raw2_multi(m,a0,E(BYTE_66771),h));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w KnucklesEnding_Load_PLC */
    TRY(knuckles_ending_load_plc(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
static S3kResult loc_5f480(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);s3k_put32(o,E(LOC_5F4E4));s3k_put32(o+MAP,E(MAP_KNUXENDPOSE));
    p16(o,ART,(uint16_t)E(ARTTILE_ENDING_KNUXENDPOSE));p16(o,PRIORITY,0x100);o[WIDTH]=0x40;o[HEIGHT]=0x40;
    p16(o,X,0x120);p16(o,Y,0x108);s3k_put32(o+ANIMPTR,E(ANIRAW_602CA));
    cpu_time(20,24,16,16,16,16,16,16,24);                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w x2, move.b x2, move.w x2, move.l */
    cpu_time(12,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    copy_palette(m,E(PAL_KNUXENDPOSE),E(NORMAL_PALETTE));                                        /* loc_5F4C6 */
    uint8_t f=fa88(m);
    cpu_time(12,f?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (f) cpu_time((f&0x80u)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: bmi.s */
    if (f==0u || (f&0x80u)) {
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;}                                                                          /* beq / bmi locret_5F4E2 */
    TRY(alloc_code(m,E(LOC_5FBA0),0,0,NULL));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static S3kResult loc_5f4e4(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(16,(*fab8(m)&8u)?10:12);                                               /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (*fab8(m)&8u) cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: loc_5F204: jmp Go_Delete_Sprite */
    if (*fab8(m)&8u) return go_delete_sprite(m,a0);                                              /* loc_5F204 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
    TRY(animate_raw(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
static S3kResult logo_piece(S3kMemory *m,uint32_t a0,uint32_t objdat,uint32_t table) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(setup(m,a0,objdat,1));uint8_t *o=RAM(m,a0);o[RENDER]&=(uint8_t)~4u;s3k_put32(o,E(CHILD_DRAW_SPRITE));
    cpu_time(20,20,8,10);                                                           /* TONGARA-EXTRAS: 68000 time: bclr, move.l, lea, bra.w loc_5FFD4 */
    loc_5ffd4(m,a0,table);return S3K_OK;
}
static S3kResult loc_5f4fa(S3kMemory *m,uint32_t a0) {
    cpu_time(12,(*RAM(m,E(GRAPHICS_FLAGS))&0x80u)?12:10);                           /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
    if (!(*RAM(m,E(GRAPHICS_FLAGS))&0x80u)) cpu_time(12);                           /* TONGARA-EXTRAS: 68000 time: loc_5EC36: jmp Delete_Current_Sprite */
    if (!(*RAM(m,E(GRAPHICS_FLAGS))&0x80u)) return delete_current(m,a0);                        /* bpl loc_5EC36 */
    return logo_piece(m,a0,E(OBJDAT3_60130),E(BYTE_5F520));
}

/* ---- eyecatches ----------------------------------------------------------------------------------------- */
static S3kResult loc_5f566(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(setup(m,a0,E(OBJDAT3_6018E),1));uint8_t *o=RAM(m,a0);s3k_put32(o,E(LOC_5F5B4));o[RENDER]&=(uint8_t)~4u;
    cpu_time(20,20,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, bclr, move.w, move.w, move.w */
    cpu_time(12,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    p16(o,X,0x110);p16(o,Y,0xf0);p16(o,TIMER,0x4af);
    copy_palette(m,E(PAL_ENDINGEYECATCHEGGMAN),E(TARGET_PALETTE_LINE_2));                       /* loc_5F59A */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_5FDA4 */
    TRY(sub_5fda4(m,a0));
    cpu_time(12,8,12);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jmp Queue_Kos_Module */
    return kos(m,E(ARTKOSM_ROBOTNIKSMUG),E(ARTTILE_ENDING_EYECATCHEGGMAN));
}
static S3kResult loc_5f5b4(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSST */
    TRY(animate_raw_no_sst(m,a0,E(ANIRAW_602C6),h));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_5F2F8 */
    return loc_5f2f8(m,a0);}
static S3kResult loc_5f5de(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(setup(m,a0,E(OBJDAT3_6019A),1));uint8_t *o=RAM(m,a0);o[RENDER]&=(uint8_t)~4u;
    cpu_time(20,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: bclr, move.w, move.w, move.w */
    cpu_time(12,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    p16(o,X,0x120);p16(o,Y,0x108);p16(o,TIMER,0xef);
    copy_palette(m,E(PAL_ENDINGEYECATCHEGGROBO),E(TARGET_PALETTE_LINE_2));                      /* loc_5F60C */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_5FDA4 */
    TRY(sub_5fda4(m,a0));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
    TRY(child1(m,a0,E(CHILDOBJDAT_60220)));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    uint32_t a1;int made;TRY(allocate_a1(m,&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(12,20,16,16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.w, move.w, move.b */
    cpu_time(12,8,12);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jmp Queue_Kos_Module */
    if (made) {
        uint8_t *c=RAM(m,a1);p16(c,PARENT3,(uint16_t)a1);s3k_put32(c,E(LOC_862B4));
        p16(c,X,0x120);p16(c,Y,0x124);c[SUBTYPE]=0x8a;
    }
    return kos(m,E(ARTKOSM_EGGROBOSKENDING),E(ARTTILE_ENDING_EYECATCHEGGROBO));                  /* loc_5F644 */
}
static S3kResult loc_5f5c2(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);uint32_t t=jump_target(m,E(OFF_5F5D6),o[ROUTINE]);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    if (t==E(LOC_5F5DE)) TRY(loc_5f5de(m,a0));
    else if (t==E(LOC_5F654)) {
        cpu_time(16,(o[F38]&4u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (o[F38]&4u) cpu_time(16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (o[F38]&4u) {o[ROUTINE]=4;p16(o,TIMER,0x1f);}
    } else if (t==E(LOC_5F66A)) {
        p16(o,Y,(uint16_t)(w16(o,Y)-1u));p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
        cpu_time(16,16,(w16(o,TIMER)&0x8000u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: subq.w, subq.w, bpl.s */
        if (w16(o,TIMER)&0x8000u) cpu_time(16,16);                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (w16(o,TIMER)&0x8000u) {o[ROUTINE]=6;p16(o,TIMER,0x4af);}
    } else if (t==E(LOC_5F682)) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSST */
        TRY(animate_raw_no_sst(m,a0,E(ANIRAW_602C2),h));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_5F2F8 */
        TRY(loc_5f2f8(m,a0));
    } else return S3K_UNMAPPED;
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
static S3kResult loc_5f690(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
    TRY(setup(m,a0,E(WORD_601A6),3));
    cpu_time(20,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, bclr, rts */
    uint8_t *o=RAM(m,a0);s3k_put32(o,E(DRAW_SPRITE));o[RENDER]&=(uint8_t)~4u;return S3K_OK;
}
static S3kResult loc_5f6c4(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (w16(o,TIMER)&0x8000u) cpu_time(20,24);                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(w16(o,TIMER)&0x8000u)) return S3K_OK;
    s3k_put32(o,E(LOC_5F6DA));s3k_put32(o+CALLBACK,E(LOC_5F6EA));return S3K_OK;
}
static S3kResult loc_5f6a8(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
    TRY(setup(m,a0,E(WORD_601AC),3));
    cpu_time(20,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: bclr, move.l, move.w */
    uint8_t *o=RAM(m,a0);o[RENDER]&=(uint8_t)~4u;s3k_put32(o,E(LOC_5F6C4));
    p16(o,TIMER,2u*60u-1u);return loc_5f6c4(m,a0);
}
static S3kResult loc_5f6da(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSSTMultiDelay */
    TRY(animate_no_sst_multi(m,a0,E(ANIRAW_602A7),h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);}
static S3kResult loc_5f6ea(S3kMemory *m,uint32_t a0) {
    cpu_time(20,12,20,16);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, movea.w, bset, rts */
    s3k_put32(RAM(m,a0),E(LOC_5F6FC));RAM(m,parent3(m,a0))[F38]|=4u;return S3K_OK;
}
static S3kResult loc_5f6fc(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);o[CDY]=(uint8_t)-0x14;
    cpu_time(16,12,12,RAM(m,parent3(m,a0))[FRAME]?8:10);                            /* TONGARA-EXTRAS: 68000 time: move.b, movea.w, tst.b, beq.s */
    if (RAM(m,parent3(m,a0))[FRAME]) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    if (RAM(m,parent3(m,a0))[FRAME]) o[CDY]=(uint8_t)-0x13;
    TRY(s3k_refresh_child_position(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);                                                                           /* loc_5F712 */
}

/* ---- loc_5F71E: Mecha Sonic eyecatch -------------------------------------------------------------------- */
static S3kResult loc_5f832(S3kMemory *m,uint32_t a0) {
    cpu_time(16,24,12,12);                                                          /* TONGARA-EXTRAS: 68000 time: loc_5F832: move.b, move.l, lea, jmp Set_Raw_Animation */
    cpu_time(16,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: Set_Raw_Animation: move.l, clr.b, clr.b, rts */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=8;s3k_put32(o+CALLBACK,E(LOC_5F84C));set_raw_animation(m,a0,E(BYTE_7D5F6));return S3K_OK;
}
static S3kResult loc_5f84c(S3kMemory *m,uint32_t a0) {
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_5F84C: move.b, move.w, rts */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=0xa;p16(o,YVEL,(uint16_t)-0x400);return S3K_OK;}
static S3kResult loc_5f89a(S3kMemory *m,uint32_t a0) {
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_5F89A: move.b, move.w, rts */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=0xe;p16(o,TIMER,0x4af);return S3K_OK;}
static S3kResult loc_5f71e(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);uint32_t t=jump_target(m,E(OFF_5F73E),o[ROUTINE]);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_5F71E: moveq, move.b, move.w, jsr */
    if (t==E(LOC_5F74E)) {
        cpu_time(16,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_5F74E: clr.w, lea, jsr SetUp_ObjAttributesSlotted */
        put_ram16(m,E(SLOTTED_OBJECT_BITS),0);
        uint32_t table=E(OBJSLOT_MECHASONIC);int allocated;TRY(s3k_set_up_obj_attributes_slotted(m,a0,&table,&allocated));
        if (!allocated) return S3K_OK;                                                           /* addq.w #8,sp / rts */
        cpu_time(20,20,16,16,16,16);                                                /* TONGARA-EXTRAS: 68000 time: bclr, bset, move.b, move.w, move.w, move.w */
        cpu_time(12,8,4);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
        o[RENDER]&=(uint8_t)~4u;o[ART]|=0x80u;o[FRAME]=0xf;p16(o,X,0x120);p16(o,Y,0xf8);p16(o,TIMER,0xef);
        copy_palette(m,E(PAL_SSZGHZMISC),E(TARGET_PALETTE_LINE_2));                             /* loc_5F78E */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_5FDA4 */
        TRY(sub_5fda4(m,a0));
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
        uint32_t a1;int made;TRY(child6_a1(m,a0,E(CHILDOBJDAT_7D48C),&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(12,8,20,20,12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_5F7AC: lea, lea, move.l, move.l, clr.w */
        cpu_time(12,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jmp Queue_Kos_Module */
        if (made) RAM(m,a1)[SUBTYPE]=0x80;
        for (unsigned i=0;i<8u;++i) *RAM(m,E(PALETTE_ROTATION_DATA)+i)=rd8(m,E(WORD_7D842)+i);  /* loc_5F7AC */
        put_ram16(m,E(PALETTE_ROTATION_DATA)+8u,0);
        TRY(kos(m,E(ARTKOSM_MECHASONICEXTRA),E(ARTTILE_MECHASONICEXTRA)));
    } else if (t==E(LOC_5F7CC)) {
        p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
        cpu_time(16,(w16(o,TIMER)&0x8000u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_5F7CC: subq.w, bmi.s */
        if (!(w16(o,TIMER)&0x8000u)) cpu_time(12);                                  /* TONGARA-EXTRAS: 68000 time: jmp Run_PalRotationScript */
        if (!(w16(o,TIMER)&0x8000u)) TRY(s3k_run_pal_rotation_script(m,pal_callback,NULL));
        else {                                                                                   /* loc_5F7D8 */
            cpu_time(16,12,8,4);                                                    /* TONGARA-EXTRAS: 68000 time: loc_5F7D8: move.b, lea, lea, moveq */
            cpu_time(20,12,12);                                                     /* TONGARA-EXTRAS: 68000 time: bset, lea, jmp CreateChild1_Normal */
            o[ROUTINE]=4;copy_palette(m,E(PAL_SSZGHZMISC),E(NORMAL_PALETTE_LINE_2));             /* loc_5F7EA */
            o[F38]|=0x40u;TRY(child1(m,a0,E(CHILDOBJDAT_7D492)));
        }
    } else if (t==E(LOC_5F802)) {
        cpu_time(16,(o[F38]&0x40u)?10:12);                                          /* TONGARA-EXTRAS: 68000 time: loc_5F802: btst, bne.w */
        if (o[F38]&0x40u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_5FF1A: rts */
        if (!(o[F38]&0x40u)) {
            cpu_time(16,16,24,12,12);                                               /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.l, lea, jmp Set_Raw_Animation */
            cpu_time(16,16,16,16);                                                  /* TONGARA-EXTRAS: 68000 time: Set_Raw_Animation: move.l, clr.b, clr.b, rts */
            o[ROUTINE]=6;o[FRAME]=0xe;s3k_put32(o+CALLBACK,E(LOC_5F832));set_raw_animation(m,a0,E(BYTE_7D5EF));
        }
    } else if (t==E(LOC_5F82C)) {
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_5F82C: jmp Animate_RawMultiDelay */
        TRY(animate_multi(m,a0,h));
    } else if (t==E(LOC_5F85A)) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_5F85A: jsr MoveSprite_LightGravity */
        move_sprite_light_gravity(m,a0);
        cpu_time(12,(w16(o,YVEL)&0x8000u)?10:12);                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w */
        if (!(w16(o,YVEL)&0x8000u)) cpu_time(16,w16(o,Y)<0xc8u?10:12);              /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
        if ((w16(o,YVEL)&0x8000u) || w16(o,Y)<0xc8u) cpu_time(16);                  /* TONGARA-EXTRAS: 68000 time: locret_5FF1A: rts */
        if (!(w16(o,YVEL)&0x8000u) && w16(o,Y)>=0xc8u) {
            cpu_time(16,16,24,4,20);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, moveq, jsr Play_SFX */
            o[ROUTINE]=0xc;p16(o,Y,0xcc);s3k_put32(o+CALLBACK,E(LOC_5F89A));
            TRY(sfx(m,h,E(SFX_MECHALAND)));
            cpu_time(12,12);                                                        /* TONGARA-EXTRAS: 68000 time: lea, jmp Set_Raw_Animation */
            cpu_time(16,16,16,16);                                                  /* TONGARA-EXTRAS: 68000 time: Set_Raw_Animation: move.l, clr.b, clr.b, rts */
            set_raw_animation(m,a0,E(BYTE_7D5AB));
        }
    } else if (t==E(LOC_5F8A8)) {
        cpu_time(16,(*RAM(m,E(CTRL_1_HELD))&0x80u)?10:8);                           /* TONGARA-EXTRAS: 68000 time: loc_5F8A8: btst, bne.s */
        if (!(*RAM(m,E(CTRL_1_HELD))&0x80u)) cpu_time(16,(*RAM(m,E(CTRL_2_HELD))&0x80u)?10:8);/* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (!start_held(m)) cpu_time(16,((uint16_t)(w16(o,TIMER)-1u)&0x8000u)?8:10);/* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if (start_held(m) || ((uint16_t)(w16(o,TIMER)-1u)&0x8000u)) cpu_time(16);   /* TONGARA-EXTRAS: 68000 time: loc_5F8BE: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_5F8C4: rts */
        if (start_held(m)) sega_screen(m);
        else {
            p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
            if (w16(o,TIMER)&0x8000u) sega_screen(m);                                            /* loc_5F8BE */
        }
    } else return S3K_UNMAPPED;
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
    uint32_t dplc=E(DPLCPTR_MECHASONIC);TRY(s3k_perform_dplc(m,a0,&dplc));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}

/* ---- loc_5F8C6: Master Emerald -------------------------------------------------------------------------- */
static S3kResult loc_5f8c6(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(setup(m,a0,E(OBJDAT3_60182),1));uint8_t *o=RAM(m,a0);o[RENDER]&=(uint8_t)~4u;s3k_put32(o,E(LOC_5F946));
    cpu_time(20,20,4,12,12,16,16);                                                  /* TONGARA-EXTRAS: 68000 time: bclr, move.l, moveq, move.b, lea, move.w, move.w */
    cpu_time(12,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    uint32_t a1=E(WORD_5F93E)+o[SUBTYPE];p16(o,X,rd16(m,a1));p16(o,Y,rd16(m,a1+2u));
    copy_palette(m,E(PAL_ENDINGMASTEREMERALD),E(TARGET_PALETTE));                                /* loc_5F8FA */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    uint32_t c;int made;TRY(allocate(m,E(OBJ_FADESELECTEDFROMBLACK),&c,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(12,20,4,12,12,16,16,16);                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.l, moveq, move.w, move.w, move.w, move.w, move.w */
    cpu_time(12,8,12);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jmp Queue_Kos_Module */
    if (made) {
        p16(o,W44,(uint16_t)c);uint8_t *p=RAM(m,c);p16(p,W3A,5);p16(p,TIMER,5);p16(p,W3C,0xf);
        p16(p,ANIMPTR,(uint16_t)E(NORMAL_PALETTE));p16(p,0x32,(uint16_t)E(TARGET_PALETTE));
    }
    return kos(m,E(ARTKOSM_ENDINGMASTEREMERALD),E(ARTTILE_ENDING_MASTEREMERALD));                /* loc_5F92E */
}

/* ---- dispatcher ----------------------------------------------------------------------------------------- */
static S3kResult routine_call(S3kMemory *m,uint32_t code,uint32_t a0,DezHost *h,int *handled) {
    *handled=1;
    switch (code) {
    case E(OBJ_5EA52):return obj_5ea52(m,a0);
    case E(OBJ_5EB32):return obj_5eb32(m,a0);
    case E(LOC_5EBB4):return loc_5ebb4(m,a0);
    case E(OBJ_5EBC6):return obj_5ebc6(m,a0);
    case E(LOC_5EBE4):return loc_5ebe4(m,a0);
    case E(LOC_5EBF0):return loc_5ebf0(m,a0);
    case E(LOC_5EC14):return loc_5ec14(m,a0);
    case E(LOC_5EC3C):return loc_5ec3c(m,a0);
    case E(LOC_5EC4E):return loc_5ec4e(m,a0);
    case E(LOC_5EC94):return loc_5ec94(m,a0);
    case E(LOC_5ECA8):return loc_5eca8(m,a0);
    case E(LOC_5ECB4):return loc_5ecb4(m,a0);
    case E(LOC_5ED18):return loc_5ed18(m,a0);
    case E(LOC_5ED36):return loc_5ed36(m,a0);
    case E(LOC_5ED4A):return loc_5ed4a(m,a0);
    case E(LOC_5ED6A):return loc_5ed6a(m,a0);
    case E(LOC_5ED7E):return loc_5ed7e(m,a0);
    case E(LOC_5EDAC):return loc_5edac(m,a0);
    case E(LOC_5EEC4):return loc_5eec4(m,a0,h);
    case E(LOC_5EF08):return loc_5ef08(m,a0,h);
    case E(LOC_5EF28):return loc_5ef28(m,a0,h);
    case E(LOC_5EF5C):return loc_5ef5c(m,a0,h);
    case E(OBJ_5EF68):return obj_5ef68(m,a0);
    case E(LOC_5F144):return loc_5f144(m,a0);
    case E(LOC_5F18A):return loc_5f18a(m,a0);
    case E(LOCRET_5F1AA):
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case E(LOC_5F1AC):return loc_5f1ac(m,a0);
    case E(LOC_5F1F6):return loc_5f1f6(m,a0);
    case E(LOC_5F20A):return loc_5f20a(m,a0);
    case E(LOC_5F26C):return loc_5f26c(m,a0);
    case E(LOC_5F2EA):return loc_5f2ea(m,a0);
    case E(LOC_5F31C):return loc_5f31c(m,a0);
    case E(LOC_5F376):return loc_5f376(m,a0,h);
    case E(LOC_5F39E):return loc_5f39e(m,a0,h);
    case E(LOC_5F3AA):return loc_5f3aa(m,a0);
    case E(LOC_5F3DA):return loc_5f3da(m,a0,h);
    case E(LOC_5F3EA):return loc_5f3ea(m,a0,h);
    case E(LOC_5F400):return loc_5f400(m,a0,h);
    case E(LOC_5F410):return loc_5f410(m,a0);
    case E(LOC_5F46A):return loc_5f46a(m,a0,h);
    case E(LOC_5F480):return loc_5f480(m,a0);
    case E(LOC_5F4E4):return loc_5f4e4(m,a0,h);
    case E(LOC_5F4FA):return loc_5f4fa(m,a0);
    case E(LOC_5F526):return logo_piece(m,a0,E(OBJDAT3_6013C),E(BYTE_5F544));
    case E(LOC_5F546):return logo_piece(m,a0,E(OBJDAT3_60148),E(BYTE_5F564));
    case E(LOC_5F566):return loc_5f566(m,a0);
    case E(LOC_5F5B4):return loc_5f5b4(m,a0,h);
    case E(LOC_5F5C2):return loc_5f5c2(m,a0,h);
    case E(LOC_5F690):return loc_5f690(m,a0);
    case E(LOC_5F6A8):return loc_5f6a8(m,a0);
    case E(LOC_5F6C4):return loc_5f6c4(m,a0);
    case E(LOC_5F6DA):return loc_5f6da(m,a0,h);
    case E(LOC_5F6EA):return loc_5f6ea(m,a0);
    case E(LOC_5F6FC):return loc_5f6fc(m,a0);
    case E(LOC_5F71E):return loc_5f71e(m,a0,h);
    case E(LOC_5F832):return loc_5f832(m,a0);
    case E(LOC_5F84C):return loc_5f84c(m,a0);
    case E(LOC_5F89A):return loc_5f89a(m,a0);
    case E(LOC_5F8C6):return loc_5f8c6(m,a0);
    case E(LOC_5F946):
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return draw(m,a0);
    default:break;
    }
    return select_routine(m,code,handled);                                                       /* off_5EFB6 routines (a0 unused) */
}
S3kResult s3k_ending_ec_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    DezHost host={bus,user};return routine_call(m,code,object,&host,handled);
}
