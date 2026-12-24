/* Angel Island act 2 objects: Obj_BreakableWall (every zone variant, with the
 * Knuckles-only and MGZ $37-flag walls and the shared fragments loc_21692),
 * Obj_AIZSpikedLog (log and its harmful child), Obj_Button (normal, top-solid
 * and competition variants), Obj_AIZFlippingBridge (with its multi-sprite
 * child) and Obj_AIZDrawBridge (both child sprite strips, the burning collapse
 * and its fragments/explosion puffs loc_1E6EC). sonic3k.asm labels are kept
 * in comments; FixBugs=0 quirks are preserved. */
#include "s3k.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#include "s3k_aizsets.h"
#include "s3k_platforms.h"
#include "s3k_aiz2objs.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
enum { CODE=0,RENDER=4,ROUTINE=5,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,GVEL=0x1c,
       YRAD=0x1e,ANIM=0x20,FRAME=0x22,ANIM_FRAME=0x23,ANIM_TIMER=0x24,COLLISION=0x28,STATUS=0x2a,STATUS2=0x2b,SUBTYPE=0x2c,
       OBJCTRL=0x2e,DJUMP=0x2f,CHARACTER=0x38,RESPAWN=0x48,CHILDSPRITES=0x16,SUB2_X=0x18,SUB2_Y=0x1a,SUB2_FRAME=0x1d,NEXT_SUBSPR=6 };
typedef struct { S3kZ80Bus bus;void *user; } Host;
static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static uint32_t wa(uint16_t w) {return 0xffff0000u|w;}                  /* movea.w (RAM half) */
static uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static S3kResult rom8(S3kMemory *m,uint32_t a,uint8_t *v) {return s3k_read8(m,a,v);}
static S3kResult sfx(S3kMemory *m,Host *h,uint8_t id) {return s3k_play_sfx(m,id,h->bus,h->user);}
static S3kResult draw(S3kMemory *m,uint32_t a0) {return s3k_draw_sprite(m,a0);}
static S3kResult del(S3kMemory *m,uint32_t a0) {return s3k_delete_sprite(m,a0);}
static S3kResult onscreen(S3kMemory *m,uint32_t a0) {return s3k_sprite_onscreen_test(m,a0);}
static S3kResult allocate_after(S3kMemory *m,uint32_t a0,uint32_t *a1,int *found) {
    uint16_t counter;return s3k_allocate_object_after(m,a0,a1,&counter,found);
}
static S3kResult solid_full(S3kMemory *m,uint32_t a0,uint16_t d1,uint16_t d2,uint16_t d3,int full2,Host *h,uint32_t *d6) {
    S3kSolidResult r;TRY(s3k_solid_object_full(m,a0,d1,d2,d3,w16(obj(m,a0),X),full2,h->bus,h->user,&r));
    if (d6) *d6=r.d6;
    return S3K_OK;
}
static S3kResult solid_full_size(S3kMemory *m,uint32_t a0,Host *h,uint32_t *d6) {   /* width+$B, height, height+1 */
    uint8_t *o=obj(m,a0);uint16_t d2=o[HEIGHT];
    return solid_full(m,a0,(uint16_t)(o[WIDTH]+0x0bu),d2,(uint16_t)(d2+1u),0,h,d6);
}
static int out_of_range(S3kMemory *m,uint16_t x) {
    return (uint16_t)((x&0xff80u)-ram16(m,S3K_RAM_CAMERA_COARSE_BACK))>0x280u;
}
static void clear_respawn(S3kMemory *m,uint8_t *o) {                       /* bclr #7,(respawn_addr) */
    uint16_t r=w16(o,RESPAWN);
    cpu_time(12,r?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if (r) cpu_time(4,16);                                                          /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    if (r) *RAM(m,wa(r))&=0x7fu;
}
static S3kResult delete_referenced(S3kMemory *m,uint16_t w) {              /* movea.w d0,a1 / Delete_Referenced_Sprite */
    cpu_time(12,w?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if (w) cpu_time(4,20);                                                          /* TONGARA-EXTRAS: 68000 time: movea.w, jsr Delete_Referenced_Sprite */
    if (!(w&0x8000u)) return S3K_OK;                                       /* sign-extends into ROM: nothing to clear */
    return s3k_delete_referenced_sprite(m,wa(w));
}

/* ---- Obj_BreakableWall --------------------------------------------------- */
/* loc_21692: wall fragments fall */
static S3kResult wall_fragment(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_21692: jsr MoveSprite2 */
    s3k_move_sprite2((S3kObject *)(void *)o);
    p16(o,YVEL,(uint16_t)(w16(o,YVEL)+0x70u));
    cpu_time(20,12,(o[RENDER]&0x80u)?8:10,12);                                      /* TONGARA-EXTRAS: 68000 time: addi.w, tst.b, bpl.s, jmp Draw_Sprite or Delete_Current_Sprite */
    return (o[RENDER]&0x80u)?draw(m,a0):del(m,a0);                        /* loc_216AA */
}
/* loc_21692 setup shared by sub_2165A / sub_217EE / sub_218CE (after a4 is chosen) */
static S3kResult wall_break(S3kMemory *m,uint32_t a0,uint32_t a4,Host *h) {
    uint8_t *o=obj(m,a0);unsigned created;
    cpu_time(20,16,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, addq.b, bsr BreakObjectToPieces */
    s3k_put32(o,S3K_ROM_LOC_21692);o[FRAME]=(uint8_t)(o[FRAME]+1u);
    TRY(s3k_break_object_to_pieces(m,a0,&a4,&created,1,h->bus,h->user));   /* BreakObjectToPieces */
    return wall_fragment(m,a0);
}
/* a4 = $34(a0), or $38(a0) after pulling the player back when the wall is not left of him */
static uint32_t wall_side(uint8_t *o,uint8_t *p) {
    uint32_t a4=s3k_be32(o+0x34);
    cpu_time(16,12,12,w16(o,X)<w16(p,X)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, cmp.w, blo.s */
    if (w16(o,X)>=w16(p,X)) cpu_time(20,16);                                        /* TONGARA-EXTRAS: 68000 time: subi.w, movea.l */
    if (w16(o,X)>=w16(p,X)) {p16(p,X,(uint16_t)(w16(p,X)-8u));a4=s3k_be32(o+0x38);}
    return a4;
}
/* sub_2165A */
static S3kResult wall_smash(S3kMemory *m,uint32_t a0,uint32_t a1,uint16_t d1,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: sub_2165A: move.w, addq.w */
    p16(p,XVEL,d1);p16(p,X,(uint16_t)(w16(p,X)+4u));
    uint32_t a4=wall_side(o,p);
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_2167A: move.w, bclr */
    p16(p,GVEL,w16(p,XVEL));p[STATUS]&=(uint8_t)~0x20u;                    /* loc_2167A */
    return wall_break(m,a0,a4,h);
}
/* sub_218CE */
static S3kResult wall_smash_knuckles(S3kMemory *m,uint32_t a0,uint32_t a1,uint16_t d1,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: sub_218CE: move.w, addq.w */
    p16(p,XVEL,d1);p16(p,X,(uint16_t)(w16(p,X)+4u));
    uint32_t a4=wall_side(o,p);
    cpu_time(20,20,16,p[CHARACTER]!=2u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_218EE: move.w, bclr, cmpi.b, bne.s */
    if (p[CHARACTER]==2u) {                                                         /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,p[DJUMP]!=1u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (p[DJUMP]==1u) cpu_time(16,16,20,12,(w16(p,XVEL)&0x8000u)?8:10);         /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bclr, tst.w, bpl.s */
        if (p[DJUMP]==1u && (w16(p,XVEL)&0x8000u)) cpu_time(20);                    /* TONGARA-EXTRAS: 68000 time: bset */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_21692 (counted before BreakObjectToPieces) */
    p16(p,GVEL,w16(p,XVEL));p[STATUS]&=(uint8_t)~0x20u;                    /* loc_218EE */
    if (p[CHARACTER]==2u && p[DJUMP]==1u) {
        p[DJUMP]=2;p[ANIM]=0x21;p[STATUS]&=(uint8_t)~1u;
        if (w16(p,XVEL)&0x8000u) p[STATUS]|=1u;
    }
    return wall_break(m,a0,a4,h);                                          /* loc_21928 */
}
static int fast_roll(uint8_t *p,uint16_t d1) {                            /* anim 2 and |x_vel| >= $480 */
    if (p[ANIM]!=2u) return 0;
    uint16_t d0=(d1&0x8000u)?(uint16_t)-d1:d1;return d0>=0x480u;
}
/* loc_21568 (knuckles=0) / loc_21818 (knuckles=1) */
static S3kResult wall_main(S3kMemory *m,uint32_t a0,int knuckles,Host *h) {
    uint8_t *o=obj(m,a0),*p1=obj(m,S3K_RAM_PLAYER_1),*p2=obj(m,S3K_RAM_PLAYER_2);
    cpu_time(20,20,4,12,8,4,12,4,4,12,20);                                          /* TONGARA-EXTRAS: 68000 time: loc_21568 or loc_21818: move.w, move.w, moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull */
    p16(o,0x30,w16(p1,XVEL));p16(o,0x32,w16(p2,XVEL));
    uint32_t d6;TRY(solid_full_size(m,a0,h,&d6));
    cpu_time(12,(o[SUBTYPE]&0x80u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
    if (o[SUBTYPE]&0x80u) cpu_time(12,*RAM(m,S3K_RAM_LEVEL_TRIGGERS)?8:10,12);      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s, jmp Delete_Current_Sprite or Sprite_OnScreen_Test */
    if (o[SUBTYPE]&0x80u) {
        if (*RAM(m,S3K_RAM_LEVEL_TRIGGERS)) return del(m,a0);
        return onscreen(m,a0);                                             /* loc_215AC / loc_2185C */
    }
    uint16_t d6w=(uint16_t)((d6>>16)&3u);                                  /* loc_215A4 / loc_21854 */
    cpu_time(4,8,d6w?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: swap, andi.w, bne.s */
    if (!d6w) cpu_time(12);                                                         /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    if (!d6w) return onscreen(m,a0);
    uint16_t d1=w16(o,0x30);int p1break=0;                                 /* loc_215B2 / loc_21862 */
    int super=*RAM(m,S3K_RAM_SUPER_FLAG)!=0,knux1=p1[CHARACTER]==2u,fire=(p1[STATUS2]&0x10u)!=0,pushed=(o[STATUS]&0x20u)!=0; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,12,4,8,(d6w&1u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, andi.w, beq.s */
    if (d6w&1u) {                                                                   /* TONGARA-EXTRAS: 68000 time */
        if (knuckles) cpu_time(16,knux1?8:10);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        else {                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,super?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if (!super) {                                                           /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,knux1?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
                if (!knux1) {                                                       /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(16,fire?10:8);                                         /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
                    if (!fire) cpu_time(16,pushed?8:10);                            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
                    if (fire || pushed) {                                           /* TONGARA-EXTRAS: 68000 time */
                        cpu_time(16,p1[ANIM]!=2u?10:8);                             /* TONGARA-EXTRAS: 68000 time: loc_215E0: cmpi.b, bne.s */
                        if (p1[ANIM]==2u) {                                         /* TONGARA-EXTRAS: 68000 time */
                            cpu_time(4,(d1&0x8000u)?8:10);                          /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
                            if (d1&0x8000u) cpu_time(4);                            /* TONGARA-EXTRAS: 68000 time: neg.w */
                            cpu_time(8,fast_roll(p1,d1)?8:10);                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
                        }                                                           /* TONGARA-EXTRAS: 68000 time */
                    }                                                               /* TONGARA-EXTRAS: 68000 time */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (d6w&1u) {
        if (knuckles) p1break=p1[CHARACTER]==2u;
        else if (*RAM(m,S3K_RAM_SUPER_FLAG) || p1[CHARACTER]==2u) p1break=1;
        else if ((p1[STATUS2]&0x10u) || (o[STATUS]&0x20u)) p1break=fast_roll(p1,d1);   /* loc_215E0 */
    }
    if (p1break) {                                                         /* loc_215F4 */
        cpu_time(20,18);                                                            /* TONGARA-EXTRAS: 68000 time: loc_215F4: bclr, bsr.s sub_2165A or sub_218CE */
        o[STATUS]&=(uint8_t)~0x20u;
        TRY(knuckles?wall_smash_knuckles(m,a0,S3K_RAM_PLAYER_1,d1,h):wall_smash(m,a0,S3K_RAM_PLAYER_1,d1,h));
        o=obj(m,a0);
        cpu_time(16,(o[STATUS]&0x40u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (o[STATUS]&0x40u) cpu_time(8,16,(knuckles?p2[CHARACTER]!=2u:p2[ANIM]!=2u)?10:8);/* TONGARA-EXTRAS: 68000 time: lea, cmpi.b, bne.s */
        if ((o[STATUS]&0x40u) && !(knuckles?p2[CHARACTER]!=2u:p2[ANIM]!=2u)) cpu_time(20,20,20,20,10);/* TONGARA-EXTRAS: 68000 time: move.w, move.w, bclr, bclr, bra.s */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        if (!(o[STATUS]&0x40u)) return onscreen(m,a0);
        if (knuckles?p2[CHARACTER]!=2u:p2[ANIM]!=2u) return onscreen(m,a0);
        p16(p2,XVEL,w16(o,0x32));p16(p2,GVEL,w16(p2,XVEL));
        o[STATUS]&=(uint8_t)~0x40u;p2[STATUS]&=(uint8_t)~0x20u;return onscreen(m,a0);
    }
    d1=w16(o,0x32);                                                        /* loc_2162A / loc_218B0 */
    int pushed2=(o[STATUS]&0x40u)!=0;                                               /* TONGARA-EXTRAS: 68000 time */
    if (!knuckles) {                                                                /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,12,16,pushed2?12:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_2162A: lea, move.w, btst, beq.w */
        if (pushed2) {                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,p2[ANIM]!=2u?10:12);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.w */
            if (p2[ANIM]==2u) {                                                     /* TONGARA-EXTRAS: 68000 time */
                cpu_time(4,(d1&0x8000u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
                if (d1&0x8000u) cpu_time(4);                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
                cpu_time(8,fast_roll(p2,d1)?12:10);                                 /* TONGARA-EXTRAS: 68000 time: loc_2164C: cmpi.w, blo.w */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    } else cpu_time(8,12,16,pushed2?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_218B0: lea, move.w, btst, beq.s */
    if (knuckles && pushed2) cpu_time(16,p2[CHARACTER]!=2u?10:8);                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (!pushed2 || (knuckles?p2[CHARACTER]!=2u:!fast_roll(p2,d1))) cpu_time(12);   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    if (pushed2 && (knuckles?p2[CHARACTER]==2u:fast_roll(p2,d1))) cpu_time(20);     /* TONGARA-EXTRAS: 68000 time: bclr */
    if (!(o[STATUS]&0x40u)) return onscreen(m,a0);
    if (knuckles) {if (p2[CHARACTER]!=2u) return onscreen(m,a0);}
    else if (!fast_roll(p2,d1)) return onscreen(m,a0);                     /* loc_2164C */
    o[STATUS]&=(uint8_t)~0x40u;
    return knuckles?wall_smash_knuckles(m,a0,S3K_RAM_PLAYER_2,d1,h):wall_smash(m,a0,S3K_RAM_PLAYER_2,d1,h);
}
/* sub_217EE */
static S3kResult wall_smash_flag(S3kMemory *m,uint32_t a0,uint32_t a1,Host *h) {
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_21692, counted with sub_217EE before BreakObjectToPieces */
    return wall_break(m,a0,wall_side(obj(m,a0),obj(m,a1)),h);              /* loc_21806 */
}
/* loc_2172E: MGZ wall broken by a player whose $37 bit 6 is set */
static S3kResult wall_flag(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0),*p1=obj(m,S3K_RAM_PLAYER_1),*p2=obj(m,S3K_RAM_PLAYER_2);
    cpu_time(20,20,4,12,8,4,12,4,4,12,20);                                          /* TONGARA-EXTRAS: 68000 time: loc_2172E: move.w, move.w, moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull */
    p16(o,0x30,w16(p1,XVEL));p16(o,0x32,w16(p2,XVEL));
    uint32_t d6;TRY(solid_full_size(m,a0,h,&d6));
    uint8_t d=(uint8_t)((d6>>16)&3u);
    cpu_time(4,8,d?12:10);                                                          /* TONGARA-EXTRAS: 68000 time: swap, andi.b, beq.w */
    if (!d) cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_217E8: jmp Sprite_OnScreen_Test */
    if (!d) return onscreen(m,a0);
    cpu_time(4,8,(d&1u)?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
    if (d&1u) cpu_time(8,20,(p1[0x37]&0x40u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: lea, bclr, beq.s */
    if (d&1u) {
        uint8_t bit=p1[0x37]&0x40u;p1[0x37]&=(uint8_t)~0x40u;
        if (bit) {
            cpu_time(20,20,20,20,18);                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bclr, bclr, bsr.s sub_217EE */
            p16(p1,XVEL,w16(o,0x30));p16(p1,GVEL,w16(p1,XVEL));p1[STATUS]&=(uint8_t)~0x20u;o[STATUS]&=(uint8_t)~0x20u;
            TRY(wall_smash_flag(m,a0,S3K_RAM_PLAYER_1,h));
            cpu_time(8,(d&2u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: andi.b, beq.s */
            if (d&2u) cpu_time(8,20,(p2[0x37]&0x40u)?8:10);                         /* TONGARA-EXTRAS: 68000 time: lea, bclr, beq.s */
            if ((d&2u) && (p2[0x37]&0x40u)) cpu_time(20,20,20,20,10);               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bclr, bclr, bra.s */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_217E8: jmp Sprite_OnScreen_Test */
            if (!(d&2u)) return onscreen(m,a0);
            bit=p2[0x37]&0x40u;p2[0x37]&=(uint8_t)~0x40u;
            if (!bit) return onscreen(m,a0);
            o=obj(m,a0);p16(p2,XVEL,w16(o,0x32));p16(p2,GVEL,w16(p2,XVEL));
            p2[STATUS]&=(uint8_t)~0x20u;o[STATUS]&=(uint8_t)~0x40u;return onscreen(m,a0);
        }
    }
    cpu_time(8,(d&2u)?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_217BC: andi.b, beq.s */
    if (d&2u) cpu_time(8,20,(p2[0x37]&0x40u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: lea, bclr, beq.s */
    if ((d&2u) && (p2[0x37]&0x40u)) cpu_time(20,20,20,20,18);                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bclr, bclr, bsr.s sub_217EE */
    if (!(d&2u)) cpu_time(12);                                                      /* TONGARA-EXTRAS: 68000 time: loc_217E8: jmp Sprite_OnScreen_Test */
    if (!(d&2u)) return onscreen(m,a0);                                    /* loc_217BC */
    uint8_t bit=p2[0x37]&0x40u;p2[0x37]&=(uint8_t)~0x40u;
    if (!bit) cpu_time(12);                                                         /* TONGARA-EXTRAS: 68000 time: loc_217E8: jmp Sprite_OnScreen_Test */
    if (!bit) return onscreen(m,a0);
    p16(p2,XVEL,w16(o,0x32));p16(p2,GVEL,w16(p2,XVEL));p2[STATUS]&=(uint8_t)~0x20u;o[STATUS]&=(uint8_t)~0x40u;
    TRY(wall_smash_flag(m,a0,S3K_RAM_PLAYER_2,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_217E8: jmp Sprite_OnScreen_Test */
    return onscreen(m,a0);                                                 /* loc_217E8 */
}
static void wall_setup(uint8_t *o,uint32_t map,uint16_t art,uint8_t w,uint8_t hgt,uint32_t right,uint32_t left) {
    s3k_put32(o+MAP,map);p16(o,ART,art);o[WIDTH]=w;o[HEIGHT]=hgt;s3k_put32(o+0x34,right);s3k_put32(o+0x38,left);
}
/* Obj_BreakableWall */
static S3kResult wall_init(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    o[RENDER]=4;p16(o,PRIORITY,0x280);s3k_put32(o,S3K_ROM_LOC_21568);
    uint8_t d0=o[SUBTYPE];
    cpu_time(16,16,20,12,(d0&0x80u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: Obj_BreakableWall: move.b, move.w, move.l, move.b, bpl.s */
    if (d0&0x80u) cpu_time(12,*RAM(m,S3K_RAM_LEVEL_TRIGGERS)?8:10);                 /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if ((d0&0x80u) && *RAM(m,S3K_RAM_LEVEL_TRIGGERS)) cpu_time(12);                 /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if ((d0&0x80u) && *RAM(m,S3K_RAM_LEVEL_TRIGGERS)) return del(m,a0);
    o[FRAME]=(uint8_t)(d0&0x0fu);                                          /* loc_21340 */
    wall_setup(o,S3K_ROM_MAP_AIZBREAKABLEWALL,0x4001,0x10,0x28,S3K_ROM_WORD_2193A,S3K_ROM_WORD_2196A);
    uint8_t zone=*RAM(m,S3K_RAM_CURRENT_ZONE);
    cpu_time(8,12,24,16,16,16,24,24,16,zone!=1u?10:8);                              /* TONGARA-EXTRAS: 68000 time: loc_21340: andi.b, move.b, move.l, move.w, move.b, move.b, move.l, move.l, cmpi.b, bne.s */
    if (zone==1u) cpu_time(24,16,16,16,24,24,16,o[FRAME]!=2u?10:8);                 /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, move.b, move.l, move.l, cmpi.b, bne.s */
    if (zone==1u && o[FRAME]==2u) cpu_time(16,16,16,24,24,20,16);                   /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, move.l, move.l, move.l, rts */
    else cpu_time(16,zone!=2u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_213D6: cmpi.b, bne.s */
    if (zone==1u) {
        wall_setup(o,S3K_ROM_MAP_HCZBREAKABLEWALL,0x6001,0x10,0x20,S3K_ROM_WORD_2199A,S3K_ROM_WORD_219BA);
        if (o[FRAME]==2u) {
            wall_setup(o,S3K_ROM_MAP_HCZBREAKABLEWALL,(uint16_t)(0x4000u|S3K_ROM_ARTTILE_HCZ2KNUXWALL),0x18,0x20,S3K_ROM_WORD_2199A,S3K_ROM_WORD_219BA);
            s3k_put32(o,S3K_ROM_LOC_21818);return S3K_OK;
        }
    }
    if (zone==2u) {                                                        /* loc_213D6 */
        wall_setup(o,S3K_ROM_MAP_MGZBREAKABLEWALL,0x4001,0x20,0x28,S3K_ROM_WORD_21A2A,S3K_ROM_WORD_219DA);
        cpu_time(24,16,16,16,24,24,16,(o[SUBTYPE]&0x10u)?8:10);                     /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, move.b, move.l, move.l, btst, beq.s */
        if (o[SUBTYPE]&0x10u) cpu_time(20,16);                                      /* TONGARA-EXTRAS: 68000 time: move.l, rts */
        else cpu_time(16,o[FRAME]!=2u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_21418: cmpi.b, bne.s */
        if (!(o[SUBTYPE]&0x10u) && o[FRAME]==2u) cpu_time(20,16);                   /* TONGARA-EXTRAS: 68000 time: move.l, rts */
        if (o[SUBTYPE]&0x10u) {s3k_put32(o,S3K_ROM_LOC_21818);return S3K_OK;}
        if (o[FRAME]==2u) {s3k_put32(o,S3K_ROM_LOC_2172E);return S3K_OK;}   /* loc_21418 */
    }
    cpu_time(16,zone!=3u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_21428: cmpi.b, bne.s */
    if (zone==3u) {                                                        /* loc_21428 */
        wall_setup(o,S3K_ROM_MAP_CNZSOZBREAKABLEWALL,(uint16_t)(0x4000u|(S3K_ROM_ARTTILE_CNZMISC+0xcfu)),0x10,0x20,S3K_ROM_WORD_21A7A,S3K_ROM_WORD_21A9A);
        cpu_time(24,16,16,16,24,24,16,o[FRAME]!=2u?10:8);                           /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, move.b, move.l, move.l, cmpi.b, bne.s */
        if (o[FRAME]==2u) cpu_time(20,16);                                          /* TONGARA-EXTRAS: 68000 time: move.l, rts */
        if (o[FRAME]==2u) {s3k_put32(o,S3K_ROM_LOC_21818);return S3K_OK;}
    }
    cpu_time(16,zone!=6u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_2146A: cmpi.b, bne.s */
    if (zone==6u) {                                                        /* loc_2146A */
        cpu_time(24,16,16,16,24,24,20,16);                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, move.b, move.l, move.l, move.l, rts */
        wall_setup(o,S3K_ROM_MAP_LBZBREAKABLEWALL,(uint16_t)(0x2000u|S3K_ROM_ARTTILE_LBZ2MISC),0x10,0x20,S3K_ROM_WORD_2199A,S3K_ROM_WORD_219BA);
        s3k_put32(o,S3K_ROM_LOC_21818);return S3K_OK;
    }
    cpu_time(16,zone!=7u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_214A4: cmpi.b, bne.s */
    if (zone==7u) {                                                        /* loc_214A4 */
        cpu_time(24,16,16,16,24,24,20,16);                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, move.b, move.l, move.l, move.l, rts */
        wall_setup(o,S3K_ROM_MAP_MHZBREAKABLEWALL,(uint16_t)(0x4000u|(S3K_ROM_ARTTILE_MHZMISC+4u)),0x10,0x20,S3K_ROM_WORD_21A7A,S3K_ROM_WORD_21A9A);
        s3k_put32(o,S3K_ROM_LOC_21818);return S3K_OK;
    }
    cpu_time(16,zone!=8u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_214DE: cmpi.b, bne.s */
    if (zone==8u) {                                                        /* loc_214DE */
        cpu_time(24,16,16,16,24,24,20,16,o[FRAME]!=4u?10:8);                        /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, move.b, move.l, move.l, move.l, cmpi.b, bne.s */
        if (o[FRAME]==4u) cpu_time(16,24,24);                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_21534: rts */
        wall_setup(o,S3K_ROM_MAP_CNZSOZBREAKABLEWALL,(uint16_t)(0x4000u|(S3K_ROM_ARTTILE_SOZMISC+0xc3u)),0x10,0x20,S3K_ROM_WORD_21A7A,S3K_ROM_WORD_21A9A);
        s3k_put32(o,S3K_ROM_LOC_21818);
        if (o[FRAME]==4u) {o[HEIGHT]=0x30;s3k_put32(o+0x34,S3K_ROM_WORD_2193A);s3k_put32(o+0x38,S3K_ROM_WORD_2196A);}
        return S3K_OK;                                                     /* locret_21534 */
    }
    cpu_time(16,zone!=9u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_21536: cmpi.b, bne.s */
    if (zone==9u) cpu_time(24,16,16,16,24,24);                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, move.b, move.l, move.l */
    if (zone==9u)                                                          /* loc_21536 */
        wall_setup(o,S3K_ROM_MAP_LRZBREAKABLEWALL,(uint16_t)(0x6000u|S3K_ROM_ARTTILE_LRZ2MISC),0x10,0x20,S3K_ROM_WORD_21A7A,S3K_ROM_WORD_21A9A);
    return wall_main(m,a0,0,h);                                            /* loc_21568 */
}

/* ---- Obj_AIZFlippingBridge ----------------------------------------------- */
/* sub_2AA7E: rotate every plank's frame */
static S3kResult flip_animate(S3kMemory *m,uint32_t a0,uint32_t a3,Host *h) {
    uint8_t *o=obj(m,a0);
    o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
    cpu_time(16,(o[ANIM_TIMER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: sub_2AA7E: subq.b, bpl.s */
    if (!(o[ANIM_TIMER]&0x80u)) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_2AAC8: rts */
    if (!(o[ANIM_TIMER]&0x80u)) return S3K_OK;
    o[ANIM_TIMER]=o[0x25];
    uint8_t *c=obj(m,a3);uint32_t a2=a3+SUB2_FRAME;uint16_t d6=(uint16_t)(w16(c,CHILDSPRITES)-1u);
    uint8_t d2=o[0x37],d1=o[0x36];
    cpu_time(20,8,12,4,12,12,(d1&0x80u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: move.b, lea, move.w, subq.w, move.b, move.b, bmi.s */
    do {
        uint8_t *b=RAM(m,a2);
        if (!(d1&0x80u)) {                                                 /* loc_2AA9E */
            *b=(uint8_t)(*b+d1);
            cpu_time(12,8,(d2>*b)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_2AA9E: add.b, cmp.b, bhi.s */
            if (!(d2>*b)) cpu_time(12);                                             /* TONGARA-EXTRAS: 68000 time: move.b */
            if (!(d2>*b)) *b=0;
        } else {                                                           /* loc_2AACA */
            unsigned sum=(unsigned)*b+d1;*b=(uint8_t)sum;
            cpu_time(12,(sum&0x100u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_2AACA: add.b, bcs.s */
            if (!(sum&0x100u)) cpu_time(8);                                         /* TONGARA-EXTRAS: 68000 time: move.b */
            if (!(sum&0x100u)) *b=d2;                                      /* bcs */
        }
        cpu_time(8,d6?10:14);                                                       /* TONGARA-EXTRAS: 68000 time: loc_2AAA8 or loc_2AAD0: addq.w, dbf */
        a2+=NEXT_SUBSPR;d6=(uint16_t)(d6-1u);
    } while (d6!=0xffffu);
    cpu_time(12,(obj(m,a3)[RENDER]&0x80u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
    uint8_t tick=(uint8_t)(*RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER+1u)+3u)&7u;           /* TONGARA-EXTRAS: 68000 time */
    if (obj(m,a3)[RENDER]&0x80u) cpu_time(12,4,8,tick?10:8);                        /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, andi.b, bne.s */
    if ((obj(m,a3)[RENDER]&0x80u) && !tick) cpu_time(4,20);                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if (!(obj(m,a3)[RENDER]&0x80u) || tick) cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: locret_2AAC8 or locret_2AAF0: rts */
    if (!(obj(m,a3)[RENDER]&0x80u)) return S3K_OK;
    if ((uint8_t)(*RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER+1u)+3u)&7u) return S3K_OK;
    S3kResult e=sfx(m,h,(uint8_t)S3K_ROM_SFX_GLIDELAND);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_2AAC8 or locret_2AAF0: rts */
    return e;
}
/* SolidObjSloped2: d1 half width, d2 previous x, a2 height table */
static S3kResult solid_obj_sloped2(S3kMemory *m,uint32_t a0,uint32_t a1,uint16_t d1,uint16_t d2,uint32_t a2) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(16,(p[STATUS]&0x08u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: SolidObjSloped2: btst, beq.s */
    if (!(p[STATUS]&0x08u)) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: locret_1E280: rts */
    if (!(p[STATUS]&0x08u)) return S3K_OK;
    uint16_t d0=(uint16_t)((uint16_t)(w16(p,X)-w16(o,X)+d1)>>1);
    cpu_time(12,12,4,8,16,(o[RENDER]&1u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, lsr.w, btst, beq.s */
    if (o[RENDER]&1u) cpu_time(4,4);                                                /* TONGARA-EXTRAS: 68000 time: not.w, add.w */
    cpu_time(14,4,12,4,4,12,4,12,12,16,16);                                         /* TONGARA-EXTRAS: 68000 time: loc_1E260: move.b, ext.w, move.w, sub.w, moveq, move.b, sub.w, move.w, sub.w, sub.w, rts */
    if (o[RENDER]&1u) d0=(uint16_t)(~d0+d1);
    uint8_t hgt;TRY(rom8(m,a2+(uint32_t)(int32_t)(int16_t)d0,&hgt));      /* loc_1E260 */
    uint16_t y=(uint16_t)(w16(o,Y)-(uint16_t)(int16_t)(int8_t)hgt);
    p16(p,Y,(uint16_t)(y-p[YRAD]));
    p16(p,X,(uint16_t)(w16(p,X)-(uint16_t)(d2-w16(o,X))));
    return S3K_OK;
}
static void flip_release(uint8_t *o,uint8_t *p,unsigned bit) {            /* loc_2AC2A */
    cpu_time(20,20,16,4,16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_2AC2A: bclr, bset, bclr, moveq, rts */
    p[STATUS]&=(uint8_t)~8u;p[STATUS]|=2u;o[STATUS]&=(uint8_t)~(1u<<bit);
}
/* sub_2AC08 */
static S3kResult flip_player(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned bit,uint16_t d1,uint32_t a2,uint16_t d4,uint32_t a3,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(12,(o[STATUS]&(1u<<bit))?8:10);                                        /* TONGARA-EXTRAS: 68000 time: sub_2AC08: btst, beq.s */
    if (o[STATUS]&(1u<<bit)) {
        uint16_t d2=(uint16_t)(d1+d1);
        uint16_t d0=(uint16_t)(w16(p,X)-w16(o,X)+d1);
        cpu_time(4,4,16,(p[STATUS]&2u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.w, add.w, btst, bne.s */
        if (!(p[STATUS]&2u)) cpu_time(12,12,4,(d0&0x8000u)?10:8);                   /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, bmi.s */
        if (!(p[STATUS]&2u) && !(d0&0x8000u)) cpu_time(4,d0>=d2?8:10);              /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
        if ((p[STATUS]&2u) || (d0&0x8000u) || d0>=d2) {flip_release(o,p,bit);return S3K_OK;}
        d0=(uint16_t)((d0>>5)*6u);                                         /* loc_2AC3E */
        cpu_time(16,4,4,4,4,14,8,(*RAM(m,a3+SUB2_FRAME+d0)<5u)?10:8);               /* TONGARA-EXTRAS: 68000 time: loc_2AC3E: lsr.w, add.w, move.w, add.w, add.w, move.b, cmpi.b, blo.s */
        if (*RAM(m,a3+SUB2_FRAME+d0)<5u) {flip_release(o,p,bit);return S3K_OK;}
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jsr SolidObjSloped2 */
        S3kResult e=solid_obj_sloped2(m,a0,a1,d1,d4,a2);
        cpu_time(4,16);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, rts */
        return e;
    }
    cpu_time(12,(w16(p,YVEL)&0x8000u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_2AC5E: tst.w, bmi.s */
    if (w16(p,YVEL)&0x8000u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_2ACDA: rts */
    if (w16(p,YVEL)&0x8000u) return S3K_OK;                                /* loc_2AC5E */
    uint16_t d0=(uint16_t)(w16(p,X)-w16(o,X)+d1);
    cpu_time(12,12,4,(d0&0x8000u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, bmi.s */
    if (d0&0x8000u) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_2ACDA: rts */
    if (d0&0x8000u) return S3K_OK;
    d1=(uint16_t)(d1+d1);
    cpu_time(4,4,d0>=d1?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bhs.s */
    if (d0>=d1) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_2ACDA: rts */
    if (d0>=d1) return S3K_OK;
    cpu_time(16,(o[RENDER]&1u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (o[RENDER]&1u) cpu_time(4,4);                                                /* TONGARA-EXTRAS: 68000 time: not.w, add.w */
    if (o[RENDER]&1u) d0=(uint16_t)(~d0+d1);
    uint16_t d4b=d0;d0>>=1;                                                /* loc_2AC82 */
    uint8_t t;TRY(rom8(m,a2+d0,&t));
    d0=(uint16_t)(w16(o,Y)-(uint16_t)(int16_t)(int8_t)t);
    uint16_t d2=w16(p,Y);
    uint16_t d1b=(uint16_t)((uint16_t)(int16_t)(int8_t)p[YRAD]+d2+4u);
    cpu_time(4,8,14,4,12,4,12,12,4,4,4,4,d0>d1b?10:8);                              /* TONGARA-EXTRAS: 68000 time: loc_2AC82: move.w, lsr.w, move.b, ext.w, move.w, sub.w, move.w, move.b, ext.w, add.w, addq.w, sub.w, bhi.s */
    if (d0>d1b) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_2ACDA: rts */
    if (d0>d1b) return S3K_OK;                                             /* bhi */
    d0=(uint16_t)(d0-d1b);
    cpu_time(8,d0<0xfff0u?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (d0<0xfff0u) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_2ACDA: rts */
    if (d0<0xfff0u) return S3K_OK;
    cpu_time(12,p[OBJCTRL]?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!p[OBJCTRL]) cpu_time(16,p[ROUTINE]>=6u?10:8);                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (p[OBJCTRL] || p[ROUTINE]>=6u) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: locret_2ACDA: rts */
    if (p[OBJCTRL] || p[ROUTINE]>=6u) return S3K_OK;
    d4b=(uint16_t)((d4b>>5)*6u);
    cpu_time(16,4,4,4,4,14,8,(*RAM(m,a3+SUB2_FRAME+d4b)<5u)?10:8);                  /* TONGARA-EXTRAS: 68000 time: lsr.w, add.w, move.w, add.w, add.w, move.b, cmpi.b, blo.s */
    if (*RAM(m,a3+SUB2_FRAME+d4b)<5u) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: locret_2ACDA: rts */
    if (*RAM(m,a3+SUB2_FRAME+d4b)<5u) return S3K_OK;
    cpu_time(4,4,12,12);                                                            /* TONGARA-EXTRAS: 68000 time: add.w, addq.w, move.w, jmp RideObject_SetRide */
    p16(p,Y,(uint16_t)(d2+d0+3u));
    return s3k_ride_object_set_ride(m,a0,a1,bit,h->bus,h->user);           /* RideObject_SetRide */
}
/* loc_2AA56 */
static S3kResult flip_main(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);uint32_t a3=wa(w16(o,0x3c));
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_2AA56: movea.w, bsr.w sub_2AA7E */
    TRY(flip_animate(m,a0,a3,h));
    o=obj(m,a0);uint16_t d1=o[WIDTH],d4=w16(o,X);uint32_t a2=s3k_be32(o+0x32);
    cpu_time(4,12,16,12,20);                                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.b, movea.l, move.w, jsr sub_2ABF2 */
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: sub_2ABF2: lea, moveq */
    cpu_movem_l(4,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s sub_2AC08 */
    TRY(flip_player(m,a0,S3K_RAM_PLAYER_1,3,d1,a2,d4,a3,h));               /* sub_2ABF2 */
    cpu_movem_l(4,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, addq.b */
    TRY(flip_player(m,a0,S3K_RAM_PLAYER_2,4,d1,a2,d4,a3,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,a0);
}
/* Obj_AIZFlippingBridge */
static S3kResult flip_init(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    s3k_put32(o+MAP,S3K_ROM_MAP_AIZFLIPPINGBRIDGE);p16(o,ART,(uint16_t)(0x4000u|S3K_ROM_ARTTILE_AIZMISC2));
    o[WIDTH]=0x80;o[HEIGHT]=4;o[RENDER]=4;p16(o,PRIORITY,0x200);p16(o,0x30,w16(o,Y));
    s3k_put32(o+0x32,S3K_ROM_WORD_2AAF2);
    uint8_t d0=o[SUBTYPE];
    cpu_time(24,16,16,16,16,16,20,24,12,(d0&0x80u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: Obj_AIZFlippingBridge: move.l, move.w, move.b, move.b, move.b, move.w, move.w, move.l, move.b, bpl.s */
    if (d0&0x80u) cpu_time(24);                                                     /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(4,8,8,12,14,8,12,4,16,(o[STATUS]&1u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: loc_2A98E: move.b, andi.w, addi.w, move.b, lsr.b, andi.w, move.b, moveq, btst, beq.s */
    if (o[STATUS]&1u) cpu_time(4,16);                                               /* TONGARA-EXTRAS: 68000 time: moveq, subq.b */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_2A9B6: move.b, jsr AllocateObjectAfterCurrent */
    if (d0&0x80u) s3k_put32(o+0x32,S3K_ROM_WORD_2AB72);
    o[0x37]=(uint8_t)((d0&0x0fu)+0x10u);o[0x25]=(uint8_t)((d0>>4)&7u);    /* loc_2A98E */
    uint8_t d1=1;
    if (o[STATUS]&1u) {d1=0xff;o[0x37]=(uint8_t)(o[0x37]-1u);}
    o[0x36]=d1;                                                            /* loc_2A9B6 */
    uint32_t a1;int found;TRY(allocate_after(m,a0,&a1,&found));
    cpu_time(found?12:10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.w */
    if (found) {
        uint8_t *c=obj(m,a1);
        cpu_time(20,24,16,16,16,16,16,20,20,20,16,12,12,8,8,8,12,(o[SUBTYPE]&0x80u)?8:10);/* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, move.b, move.b, move.b, move.w, move.w, move.w, bset, move.w, move.w, move.w, subi.w, addi.w, move.w, tst.b, bpl.s */
        if (o[SUBTYPE]&0x80u) cpu_time(8,8);                                        /* TONGARA-EXTRAS: 68000 time: subi.w, move.w */
        cpu_time(4,8,12,4);                                                         /* TONGARA-EXTRAS: 68000 time: loc_2AA2A: moveq, lea, move.w, subq.w */
        s3k_put32(c,S3K_ROM_LOC_2AA78);s3k_put32(c+MAP,S3K_ROM_MAP_AIZFLIPPINGBRIDGE);
        p16(c,ART,(uint16_t)(0x4000u|S3K_ROM_ARTTILE_AIZMISC2));c[RENDER]=4;c[WIDTH]=0x80;c[HEIGHT]=0x40;
        p16(c,PRIORITY,0x200);p16(c,X,w16(o,X));p16(c,Y,w16(o,Y));c[RENDER]|=0x40u;p16(c,CHILDSPRITES,8);
        uint16_t d2=(uint16_t)(w16(o,Y)+0x20u),d3=(uint16_t)(w16(o,X)-0x70u),d4=8,d=0;
        if (o[SUBTYPE]&0x80u) {d2=(uint16_t)(d2-0x10u);d4=4;}
        unsigned off=SUB2_X;                                               /* loc_2AA2A */
        for (unsigned i=0;i<8u;i++) {                                      /* loc_2AA36 */
            p16(c,off,d3);p16(c,off+2u,d2);p16(c,off+4u,d);off+=6u;
            cpu_time(8,8,8,4,8,8,4,i<7u?10:14);                                     /* TONGARA-EXTRAS: 68000 time: loc_2AA36: move.w, move.w, move.w, addq.w, andi.w, addi.w, sub.w, dbf */
            d=(uint16_t)((d+2u)&0x0fu);d3=(uint16_t)(d3+0x20u);d2=(uint16_t)(d2-d4);
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        p16(o,0x3c,(uint16_t)a1);
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2AA50: move.l */
    s3k_put32(o,S3K_ROM_LOC_2AA56);                                        /* loc_2AA50 */
    return flip_main(m,a0,h);
}

/* ---- Obj_AIZDrawBridge ---------------------------------------------------- */
static void bridge_strip(uint8_t *o,uint8_t *c) {                         /* common child set-up */
    s3k_put32(c,S3K_ROM_LOC_2B380);s3k_put32(c+MAP,s3k_be32(o+MAP));p16(c,ART,w16(o,ART));p16(c,PRIORITY,w16(o,PRIORITY));
    c[RENDER]=4;c[RENDER]|=0x40u;c[WIDTH]=0x40;c[HEIGHT]=0x40;
}
/* sub_2B386: place both strips along the bridge angle */
static S3kResult bridge_strips(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,o[0x36]?12:10);                                                     /* TONGARA-EXTRAS: 68000 time: sub_2B386: tst.b, beq.w */
    if (!o[0x36]) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: locret_2B428: rts */
    if (!o[0x36]) return S3K_OK;
    cpu_time(4,4,12,20);                                                            /* TONGARA-EXTRAS: 68000 time: moveq, moveq, move.b, jsr GetSineCosine */
    int32_t s,c;TRY(s3k_sine_cosine(&m->rom,o[0x38],&s,&c));
    uint16_t d2=w16(o,0x32),d3=w16(o,0x30);
    uint32_t d0=(uint32_t)((int32_t)((uint32_t)(uint16_t)s<<16)>>4),d1=(uint32_t)((int32_t)((uint32_t)(uint16_t)c<<16)>>4);
    uint32_t d4=d0,d5=d1;
    for (int strip=0;strip<2;strip++) {
        uint8_t *a1=obj(m,wa(w16(o,strip?0x3e:0x3c)));
        uint16_t d6=w16(a1,CHILDSPRITES);
        if (strip) cpu_time(4,12,12,4,d6?8:10);                                     /* TONGARA-EXTRAS: 68000 time: moveq, movea.w, move.w, subq.w, bcs.s */
        else cpu_time(12,12,4,12,12,4,d6?8:10);                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, movea.w, move.w, subq.w, bcs.s */
        if (!d6) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: locret_2B428: rts */
        if (!d6) return S3K_OK;                                            /* bcs locret_2B428 */
        if (strip) cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: lea */
        else cpu_time(4,4,16,16,4,4,8);                                             /* TONGARA-EXTRAS: 68000 time: swap, swap, asr.l, asr.l, move.l, move.l, lea */
        d6=(uint16_t)(d6-1u);uint32_t a2=wa(w16(o,strip?0x3e:0x3c))+SUB2_X;
        do {                                                               /* loc_2B3C2 / loc_2B3FE */
            cpu_movem_l(2,8);                                                       /* TONGARA-EXTRAS: 68000 time: loc_2B3C2 or loc_2B3FE: movem.l */
            cpu_time(4,4,4,4,8,8);                                                  /* TONGARA-EXTRAS: 68000 time: swap, swap, add.w, add.w, move.w, move.w */
            cpu_movem_l(2,12);                                                      /* TONGARA-EXTRAS: 68000 time: movem.l */
            cpu_time(8,8,8,d6?10:14);                                               /* TONGARA-EXTRAS: 68000 time: add.l, add.l, addq.w, dbf */
            s3k_put16(RAM(m,a2),(uint16_t)((uint16_t)(d5>>16)+d3));s3k_put16(RAM(m,a2+2u),(uint16_t)((uint16_t)(d4>>16)+d2));
            d4+=d0;d5+=d1;a2+=6u;d6=(uint16_t)(d6-1u);
        } while (d6!=0xffffu);
        a1=obj(m,wa(w16(o,strip?0x3e:0x3c)));
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
        if (strip) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_2B428: rts */
        if (!strip) {p16(a1,X,w16(a1,0x30));p16(a1,Y,w16(a1,0x32));}
        else {p16(a1,X,w16(a1,SUB2_X));p16(a1,Y,w16(a1,SUB2_Y));}
    }
    return S3K_OK;
}
/* loc_2B304: solid while up/down or flat, draw/delete by range */
static S3kResult bridge_solid(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);uint16_t d1=0x13,d2=0x60,d3=0x61;uint8_t d0=o[0x38];
    cpu_time(8,8,8,12,d0?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_2B304: move.w, move.w, move.w, move.b, beq.s */
    if (d0) cpu_time(8,d0==0x40u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (d0 && d0!=0x40u) cpu_time(8,d0==0xc0u?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (!(d0==0x40u || d0==0xc0u)) cpu_time(8,8,8);                                 /* TONGARA-EXTRAS: 68000 time: loc_2B322: move.w, move.w, move.w */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_2B32E: move.w, jsr SolidObjectFull2 */
    if (!(d0==0x40u || d0==0xc0u)) {d1=0x6b;d2=8;d3=8;}                     /* loc_2B322 */
    TRY(solid_full(m,a0,d1,d2,d3,1,h,NULL));                               /* loc_2B32E: SolidObjectFull2 */
    o=obj(m,a0);
    cpu_time(12,8,12,8,out_of_range(m,w16(o,0x30))?10:12);                          /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if (!out_of_range(m,w16(o,0x30))) cpu_time(12);                                 /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (!out_of_range(m,w16(o,0x30))) return draw(m,a0);
    TRY(delete_referenced(m,w16(o,0x3c)));                                 /* loc_2B352 */
    TRY(delete_referenced(m,w16(obj(m,a0),0x3e)));                         /* loc_2B360 */
    clear_respawn(m,obj(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2B37A: jmp Delete_Current_Sprite */
    return del(m,a0);                                                      /* loc_2B36E */
}
/* loc_2B26C */
static S3kResult bridge_main(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,*RAM(m,S3K_ROM__UNKFAA3)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_2B26C: tst.b, beq.s */
    if (*RAM(m,S3K_ROM__UNKFAA3)) cpu_time(12,o[0x36]?10:8);                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (*RAM(m,S3K_ROM__UNKFAA3) && !o[0x36]) cpu_time(16,4,20);                    /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
    if (*RAM(m,S3K_ROM__UNKFAA3) && !o[0x36]) {
        o[0x36]=1;TRY(sfx(m,h,(uint8_t)S3K_ROM_SFX_FLIPBRIDGE));
        cpu_time(8,16,(o[STATUS]&1u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
        if (o[STATUS]&1u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(20,20,16,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_2B294: move.w, move.w, add.w, move.b, move.b */
        uint16_t d1=0x68;if (o[STATUS]&1u) d1=(uint16_t)-d1;
        p16(o,X,w16(o,0x30));p16(o,Y,w16(o,0x32));p16(o,X,(uint16_t)(w16(o,X)+d1));   /* loc_2B294 */
        o[WIDTH]=0x60;o[HEIGHT]=8;
    }
    cpu_time(12,o[0x36]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_2B2B0: tst.b, beq.s */
    if (o[0x36]) {                                                         /* loc_2B2B0 */
        cpu_time(12,o[0x38]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (o[0x38]) cpu_time(16,o[0x38]!=0x80u?10:8);                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (!o[0x38] || o[0x38]==0x80u) cpu_time(16,4,20);                          /* TONGARA-EXTRAS: 68000 time: loc_2B2C4: move.b, moveq, jsr Play_SFX */
        if (o[0x38] && o[0x38]!=0x80u) cpu_time(12,16);                             /* TONGARA-EXTRAS: 68000 time: loc_2B2DA: move.w, add.w */
        if (!o[0x38] || o[0x38]==0x80u) {                                  /* loc_2B2C4 */
            o[0x36]=0;TRY(sfx(m,h,(uint8_t)S3K_ROM_SFX_FLIPBRIDGE));
            cpu_time(20,10);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, bra.s */
            s3k_put32(o,S3K_ROM_LOC_2B2E8);
        } else p16(o,0x38,(uint16_t)(w16(o,0x38)+w16(o,0x34)));            /* loc_2B2DA */
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2B2E2: bsr.w sub_2B386 */
    TRY(bridge_strips(m,a0));                                              /* loc_2B2E2 */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.s loc_2B304 */
    return bridge_solid(m,a0,h);
}
/* loc_2B4AE: break one strip into falling planks and explosion puffs (d4 plank code) */
static S3kResult bridge_burn_strip(S3kMemory *m,uint32_t a0,uint32_t a3,uint32_t d4) {
    uint32_t a4=S3K_ROM_BYTE_2B548,a2=a3+SUB2_X;uint8_t *s=obj(m,a3);
    uint16_t d6=(uint16_t)(w16(s,CHILDSPRITES)-1u);s[RENDER]&=(uint8_t)~0x40u;
    cpu_time(12,8,12,4,20,4,10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_2B4AE: lea, lea, move.w, subq.w, bclr, movea.l, bra.s */
    uint32_t a1=a3;int found;
    for (;;) {
        uint8_t *p=obj(m,a1);s=obj(m,a3);                                  /* loc_2B4D0 */
        s3k_put32(p,d4);s3k_put32(p+MAP,s3k_be32(s+MAP));p[RENDER]=s[RENDER];p16(p,ART,w16(s,ART));
        p16(p,PRIORITY,w16(s,PRIORITY));p[WIDTH]=s[WIDTH];p[HEIGHT]=s[HEIGHT];p16(p,PRIORITY,w16(s,PRIORITY));
        p16(p,X,ram16(m,a2));a2+=2u;p16(p,Y,ram16(m,a2));a2+=2u;p[FRAME]=(uint8_t)ram16(m,a2);a2+=2u;
        uint8_t b;TRY(rom8(m,a4,&b));a4++;p[0x34]=b;
        cpu_time(12,28,20,20,20,20,20,20,16,16,8,12,16,4,20);                       /* TONGARA-EXTRAS: 68000 time: loc_2B4D0: move.l, move.l, move.b, move.w, move.w, move.b, move.b, move.w, move.w, move.w, move.w, move.b, move.b, movea.l, jsr AllocateObjectAfterCurrent */
        uint32_t a5=a1;
        TRY(allocate_after(m,a0,&a1,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) break;
        p=obj(m,a1);uint8_t *q=obj(m,a5);
        s3k_put32(p,S3K_ROM_LOC_1E6EC);p16(p,X,w16(q,X));p16(p,Y,w16(q,Y));
        TRY(rom8(m,a4-1u,&b));p[ANIM_TIMER]=b;
        cpu_time(20,20,20,20,d6?10:14);                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b, dbf */
        d6=(uint16_t)(d6-1u);
        if (d6==0xffffu) break;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_2B4C8: jsr AllocateObjectAfterCurrent */
        TRY(allocate_after(m,a0,&a1,&found));                              /* loc_2B4C8 */
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) break;
    }
    cpu_time(16,16,4,12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_2B534: move.w, move.w, moveq, jmp Play_SFX */
    s=obj(m,a3);p16(s,SUB2_X,0);p16(s,SUB2_Y,0);                           /* loc_2B534 */
    return S3K_OK;
}
/* loc_2B2E8: burns once _unkFAA9 is set */
static S3kResult bridge_wait_burn(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,*RAM(m,S3K_ROM__UNKFAA9)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_2B2E8: tst.b, beq.s */
    if (!*RAM(m,S3K_ROM__UNKFAA9)) return bridge_solid(m,a0,h);
    cpu_time(20,16,12,10);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.l, bra.w loc_2B498 */
    s3k_put32(o,S3K_ROM_LOC_2B452);o[0x34]=0x0e;
    uint16_t w=w16(o,0x3c);                                                /* loc_2B498 */
    cpu_time(12,w?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_2B498: move.w, beq.s */
    if (w) {
        cpu_time(4,18);                                                             /* TONGARA-EXTRAS: 68000 time: movea.w, bsr.s loc_2B4AE */
        TRY(bridge_burn_strip(m,a0,wa(w),S3K_ROM_LOC_2B42A));
        TRY(sfx(m,h,(uint8_t)S3K_ROM_SFX_BRIDGECOLLAPSE));
    }
    w=w16(obj(m,a0),0x3e);                                                 /* loc_2B4A2 */
    cpu_time(12,w?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_2B4A2: move.w, beq.s */
    if (w) {
        cpu_time(4,18);                                                             /* TONGARA-EXTRAS: 68000 time: movea.w, bsr.s loc_2B4AE */
        TRY(bridge_burn_strip(m,a0,wa(w),S3K_ROM_LOC_2B42A));
        TRY(sfx(m,h,(uint8_t)S3K_ROM_SFX_BRIDGECOLLAPSE));
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_2B4AC: rts */
    return S3K_OK;
}
/* loc_2B42A: planks wait, then fall */
static S3kResult bridge_plank(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,o[0x34]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_2B42A: tst.b, beq.s */
    if (o[0x34]) cpu_time(16,12);                                                   /* TONGARA-EXTRAS: 68000 time: subq.b, jmp Draw_Sprite */
    if (o[0x34]) {o[0x34]=(uint8_t)(o[0x34]-1u);return draw(m,a0);}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2B43A: jsr MoveSprite */
    s3k_move_sprite((S3kObject *)(void *)o);                               /* loc_2B43A */
    cpu_time(12,(o[RENDER]&0x80u)?8:10,12);                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s, jmp Draw_Sprite or Delete_Current_Sprite */
    return (o[RENDER]&0x80u)?draw(m,a0):del(m,a0);                        /* loc_2B44C */
}
/* loc_2B452: the burnt bridge drops its riders */
static S3kResult bridge_end(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,o[0x34]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_2B452: tst.b, beq.s */
    if (o[0x34]) cpu_time(16,16);                                                   /* TONGARA-EXTRAS: 68000 time: subq.b, rts */
    if (o[0x34]) {o[0x34]=(uint8_t)(o[0x34]-1u);return S3K_OK;}
    for (unsigned bit=3;bit<=4u;bit++) {                                   /* loc_2B45E / loc_2B478 */
        cpu_time(20,(o[STATUS]&(1u<<bit))?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_2B45E or loc_2B478: bclr, beq.s */
        if (o[STATUS]&(1u<<bit)) cpu_time(20,20,16);                                /* TONGARA-EXTRAS: 68000 time: bclr, bset, move.b */
        if (!(o[STATUS]&(1u<<bit))) continue;
        o[STATUS]&=(uint8_t)~(1u<<bit);
        uint8_t *p=obj(m,bit==3u?S3K_RAM_PLAYER_1:S3K_RAM_PLAYER_2);
        p[STATUS]&=(uint8_t)~8u;p[STATUS]|=2u;p[ANIM]=0x1b;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2B492: jmp Delete_Current_Sprite */
    return del(m,a0);                                                      /* loc_2B492 */
}
/* Obj_AIZDrawBridge */
static S3kResult bridge_init(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(24,16,16,16,16,16,20,20,20,20,16,4,16,(o[STATUS]&2u)?8:10);            /* TONGARA-EXTRAS: 68000 time: Obj_AIZDrawBridge: move.l, move.w, move.b, move.w, move.b, move.b, ori.b, move.w, move.w, subi.w, move.b, moveq, btst, beq.s */
    if (o[STATUS]&2u) cpu_time(20,16,4);                                            /* TONGARA-EXTRAS: 68000 time: addi.w, move.b, neg.w */
    cpu_time(8,16,(o[STATUS]&1u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_2B186: move.w, btst, beq.s */
    if (o[STATUS]&1u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_2B194: move.w, jsr AllocateObjectAfterCurrent */
    s3k_put32(o+MAP,S3K_ROM_MAP_AIZDRAWBRIDGE);p16(o,ART,(uint16_t)(0xc000u|S3K_ROM_ARTTILE_AIZMISC2));
    o[RENDER]=4;p16(o,PRIORITY,0x280);o[WIDTH]=8;o[HEIGHT]=0x60;o[STATUS]|=0x80u;
    p16(o,0x30,w16(o,X));p16(o,0x32,w16(o,Y));p16(o,Y,(uint16_t)(w16(o,Y)-0x68u));o[0x38]=0xc0;
    uint16_t d4=(uint16_t)-0x10;
    if (o[STATUS]&2u) {p16(o,Y,(uint16_t)(w16(o,Y)+0xd0u));o[0x38]=0x40;d4=0x10;}
    uint16_t d1=0x200;                                                     /* loc_2B186 */
    if (o[STATUS]&1u) d1=(uint16_t)-d1;
    p16(o,0x34,d1);                                                        /* loc_2B194 */
    uint32_t a1;int found;TRY(allocate_after(m,a0,&a1,&found));
    cpu_time(found?12:10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.w */
    if (found) {
        cpu_time(20,28,20,20,16,20,16,16,12,12,4,12,4,8);                           /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, move.w, move.b, bset, move.b, move.b, move.w, move.w, moveq, move.w, subq.w, lea */
        for (unsigned i=0;i<8u;i++) cpu_time(4,8,8,12,i<7u?10:14);                  /* TONGARA-EXTRAS: 68000 time: loc_2B1E6: add.w, move.w, move.w, move.w, dbf */
        cpu_time(20,20,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, jsr AllocateObjectAfterCurrent */
        uint8_t *c=obj(m,a1);bridge_strip(o,c);
        uint16_t d2=w16(o,0x30),d3=w16(o,0x32);p16(c,CHILDSPRITES,8);unsigned off=SUB2_X;
        for (unsigned i=0;i<8u;i++) {d3=(uint16_t)(d3+d4);p16(c,off,d2);p16(c,off+2u,d3);p16(c,off+4u,1);off+=6u;}   /* loc_2B1E6 */
        p16(c,X,w16(c,0x30));p16(c,Y,w16(c,0x32));p16(o,0x3c,(uint16_t)a1);
        TRY(allocate_after(m,a0,&a1,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (found) {
            cpu_time(20,28,20,20,16,20,16,16,4,12,4,8);                             /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, move.w, move.b, bset, move.b, move.b, moveq, move.w, subq.w, lea */
            for (unsigned i=0;i<4u;i++) cpu_time(4,8,8,12,i<3u?10:14);              /* TONGARA-EXTRAS: 68000 time: loc_2B248: add.w, move.w, move.w, move.w, dbf */
            cpu_time(20,20,12);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w */
            c=obj(m,a1);bridge_strip(o,c);p16(c,CHILDSPRITES,4);off=SUB2_X;
            for (unsigned i=0;i<4u;i++) {d3=(uint16_t)(d3+d4);p16(c,off,d2);p16(c,off+2u,d3);p16(c,off+4u,1);off+=6u;}   /* loc_2B248 */
            p16(c,X,w16(c,SUB2_X));p16(c,Y,w16(c,SUB2_Y));p16(o,0x3e,(uint16_t)a1);
        }
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2B266: move.l */
    s3k_put32(o,S3K_ROM_LOC_2B26C);                                        /* loc_2B266 */
    return bridge_main(m,a0,h);
}
/* loc_1E6EC: explosion puff left by a burning plank */
static S3kResult puff_run(S3kMemory *m,uint32_t a0) {                     /* loc_1E732 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_1E732: jsr MoveSprite2 */
    uint8_t *o=obj(m,a0);s3k_move_sprite2((S3kObject *)(void *)o);
    o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
    cpu_time(16,(o[ANIM_TIMER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if (o[ANIM_TIMER]&0x80u) {
        o[ANIM_TIMER]=7;o[FRAME]=(uint8_t)(o[FRAME]+1u);
        cpu_time(16,16,16,o[FRAME]==5u?10:12);                                      /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, beq.w Delete_Current_Sprite */
        if (o[FRAME]==5u) return del(m,a0);
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_1E752: jmp Draw_Sprite */
    return draw(m,a0);                                                     /* loc_1E752 */
}
static S3kResult puff_wait(S3kMemory *m,uint32_t a0) {                    /* loc_1E71E */
    uint8_t *o=obj(m,a0);o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
    cpu_time(16,(o[ANIM_TIMER]&0x80u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_1E71E: subq.b, bmi.s */
    if (!(o[ANIM_TIMER]&0x80u)) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(o[ANIM_TIMER]&0x80u)) return S3K_OK;
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_1E726: move.b, move.l */
    o[ANIM_TIMER]=3;s3k_put32(o,S3K_ROM_LOC_1E732);return puff_run(m,a0);   /* loc_1E726 */
}
static S3kResult puff_init(S3kMemory *m,uint32_t a0) {
    cpu_time(24,16,16,16,16,16,16,20);                                              /* TONGARA-EXTRAS: 68000 time: loc_1E6EC: move.l, move.w, move.b, move.w, move.b, move.b, move.b, move.l */
    uint8_t *o=obj(m,a0);
    s3k_put32(o+MAP,S3K_ROM_EXPLOSION_MAP);p16(o,ART,(uint16_t)(0x8000u|S3K_TILE_EXPLOSION));o[RENDER]=4;
    p16(o,PRIORITY,0x100);o[WIDTH]=0x0c;o[HEIGHT]=0x0c;o[FRAME]=0;s3k_put32(o,S3K_ROM_LOC_1E71E);
    return puff_wait(m,a0);
}

/* ---- Obj_AIZSpikedLog ----------------------------------------------------- */
/* loc_2B7B4 */
static S3kResult log_main(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);uint8_t wec=*RAM(m,S3K_RAM_WATER_ENTERED_COUNTER);int sink=1;
    cpu_time(12,(o[0x34]&0x80u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_2B7B4: tst.b, bmi.s */
    if (!(o[0x34]&0x80u)) {                                                         /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,o[0x36]!=wec?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.b, cmp.b, beq.s */
        if (o[0x36]!=wec) cpu_time(20,16,10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bra.s */
        else {                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,8,(o[STATUS]&0x18u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: loc_2B7D2: move.b, andi.b, bne.s */
            if (!(o[STATUS]&0x18u)) cpu_time(12,o[0x32]?8:10);                      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
            if (!(o[STATUS]&0x18u) && o[0x32]) cpu_time(16,10);                     /* TONGARA-EXTRAS: 68000 time: subq.b, bra.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (!(o[0x34]&0x80u)) {
        if (o[0x36]!=wec) {o[0x36]=wec;o[0x34]=0x81;}
        else if (!(o[STATUS]&0x18u)) {                                     /* loc_2B7D2 */
            sink=0;if (o[0x32]) o[0x32]=(uint8_t)(o[0x32]-4u);
        }
    }
    if (sink) {                                                            /* loc_2B7E8 */
        cpu_time(12,o[0x34]?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_2B7E8: tst.b, bne.s */
        if (!o[0x34]) cpu_time(20,16,16,16);                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.b */
        if (!o[0x34]) {o[0x35]=o[ANIM_FRAME];o[ANIM_FRAME]=0;o[ANIM_TIMER]=0;o[0x34]=1;}
        cpu_time(16,o[0x32]==0x40u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_2B806: cmpi.b, beq.s */
        if (o[0x32]==0x40u) cpu_time(20);                                           /* TONGARA-EXTRAS: 68000 time: loc_2B814: andi.b */
        else cpu_time(16,10);                                                       /* TONGARA-EXTRAS: 68000 time: addq.b, bra.s */
        if (o[0x32]==0x40u) o[0x34]&=0x7fu;                                /* loc_2B806 / loc_2B814 */
        else o[0x32]=(uint8_t)(o[0x32]+4u);
    }
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_2B81A: move.b, jsr GetSineCosine */
    int32_t s,c;TRY(s3k_sine_cosine(&m->rom,o[0x32],&s,&c));                /* loc_2B81A */
    p16(o,Y,(uint16_t)((uint16_t)((int16_t)s>>5)+w16(o,0x30)));
    cpu_time(16,12,12,12,o[0x34]?8:10);                                             /* TONGARA-EXTRAS: 68000 time: asr.w, add.w, move.w, tst.b, beq.s */
    if (o[0x34]) {                                                         /* rolling over */
        o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
        cpu_time(16,(o[ANIM_TIMER]&0x80u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
        if (o[ANIM_TIMER]&0x80u) {
            o[ANIM_TIMER]=3;o[FRAME]=(uint8_t)((o[FRAME]-1u)&0x0fu);o[ANIM_FRAME]=(uint8_t)(o[ANIM_FRAME]+1u);
            cpu_time(16,16,20,16,16,o[ANIM_FRAME]>=0x10u?8:10);                     /* TONGARA-EXTRAS: 68000 time: move.b, subq.b, andi.b, addq.b, cmpi.b, blo.s */
            if (o[ANIM_FRAME]>=0x10u) cpu_time(20,16,10);                           /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bra.s */
            if (o[ANIM_FRAME]>=0x10u) {o[ANIM_FRAME]=o[0x35];o[0x34]=0;}
        }
    } else {                                                               /* loc_2B864 */
        o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
        cpu_time(16,(o[ANIM_TIMER]&0x80u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_2B864: subq.b, bpl.s */
        if (o[ANIM_TIMER]&0x80u) {
            o[ANIM_TIMER]=0x17;uint8_t d0=o[ANIM_FRAME],b;o[ANIM_FRAME]=(uint8_t)(d0+1u);
            TRY(rom8(m,S3K_ROM_BYTE_2B88E+d0,&b));o[FRAME]=b;
            TRY(rom8(m,S3K_ROM_BYTE_2B88E+d0+1u,&b));
            cpu_time(16,4,12,16,22,14,(b&0x80u)?8:10);                              /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, addq.b, move.b, move.b, bpl.s */
            if (b&0x80u) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: loc_2B88C: bra.s */
            if (b&0x80u) o[ANIM_FRAME]=0;
        }
    }
    cpu_time(4,12,8,4,12,4,4,12,20);                                                /* TONGARA-EXTRAS: 68000 time: loc_2B896: moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull */
    TRY(solid_full_size(m,a0,h,NULL));                                     /* loc_2B896 */
    o=obj(m,a0);
    cpu_time(12,8,12,8,out_of_range(m,w16(o,X))?10:12);                             /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if (!out_of_range(m,w16(o,X))) cpu_time(12);                                    /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (!out_of_range(m,w16(o,X))) return draw(m,a0);
    TRY(delete_referenced(m,w16(o,0x3c)));                                 /* loc_2B8CE */
    clear_respawn(m,obj(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2B8E8: jmp Delete_Current_Sprite */
    return del(m,a0);                                                      /* loc_2B8DC */
}
static S3kResult log_spikes(S3kMemory *m,uint32_t a0) {                   /* loc_2B8EE */
    uint8_t *o=obj(m,a0),*p=obj(m,wa(w16(o,0x3c)));
    p16(o,X,w16(p,X));p16(o,Y,w16(p,Y));
    uint8_t b;TRY(rom8(m,S3K_ROM_BYTE_2B918+p[FRAME],&b));
    cpu_time(12,20,20,4,12,14,b?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_2B8EE: movea.w, move.w, move.w, moveq, move.b, move.b, beq.s */
    if (b) cpu_time(4,16,12);                                                       /* TONGARA-EXTRAS: 68000 time: ext.w, add.w, jmp Add_SpriteToCollisionResponseList */
    else cpu_time(16);                                                              /* TONGARA-EXTRAS: 68000 time: locret_2B916: rts */
    if (!b) return S3K_OK;                                                 /* locret_2B916 */
    p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)(int16_t)(int8_t)b));
    return s3k_add_sprite_to_collision_list(m,a0);
}
static S3kResult log_init(S3kMemory *m,uint32_t a0,Host *h) {             /* Obj_AIZSpikedLog */
    uint8_t *o=obj(m,a0);
    s3k_put32(o+MAP,S3K_ROM_MAP_AIZSPIKEDLOG);p16(o,ART,(uint16_t)(0x4000u|S3K_ROM_ARTTILE_AIZMISC2));
    o[WIDTH]=0x18;o[HEIGHT]=8;o[RENDER]=4;p16(o,PRIORITY,0x200);p16(o,0x30,w16(o,Y));
    o[0x36]=*RAM(m,S3K_RAM_WATER_ENTERED_COUNTER);
    cpu_time(24,16,16,16,16,16,20,20,20);                                           /* TONGARA-EXTRAS: 68000 time: Obj_AIZSpikedLog: move.l, move.w, move.b, move.b, move.b, move.w, move.w, move.b, jsr AllocateObjectAfterCurrent */
    uint32_t a1;int found;TRY(allocate_after(m,a0,&a1,&found));
    cpu_time(found?12:10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.w */
    if (found) cpu_time(20,16,16,12,12);                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b, move.w, move.w */
    if (found) {
        uint8_t *c=obj(m,a1);s3k_put32(c,S3K_ROM_LOC_2B8EE);c[RENDER]=4;c[COLLISION]=0x9c;
        p16(c,0x3c,(uint16_t)a0);p16(o,0x3c,(uint16_t)a1);
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2B7AE: move.l */
    s3k_put32(o,S3K_ROM_LOC_2B7B4);                                        /* loc_2B7AE */
    return log_main(m,a0,h);
}

/* ---- Obj_Button ------------------------------------------------------------ */
/* trigger update shared by loc_2C5BE / loc_2C62C / loc_2C6C0 (bit7=subtype bit 6 selects bit 7) */
static S3kResult button_trigger(S3kMemory *m,uint32_t a0,int bit7,Host *h) {
    uint8_t *o=obj(m,a0);o[FRAME]=0;
    uint8_t *a3=RAM(m,S3K_RAM_LEVEL_TRIGGERS+(o[SUBTYPE]&0x0fu));
    unsigned d3=(bit7 && (o[SUBTYPE]&0x40u))?7u:0u;
    cpu_time(16,12,8,8,12,4);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.b, andi.w, lea, lea, moveq */
    if (bit7) cpu_time(16,(o[SUBTYPE]&0x40u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (bit7 && (o[SUBTYPE]&0x40u)) cpu_time(4);                                    /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,8,(o[STATUS]&0x18u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (!(o[STATUS]&0x18u)) cpu_time(16,(o[SUBTYPE]&0x10u)?10:8);                   /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(o[STATUS]&0x18u) && !(o[SUBTYPE]&0x10u)) cpu_time(12,10);                 /* TONGARA-EXTRAS: 68000 time: bclr, bra.s */
    if (!(o[STATUS]&0x18u)) {
        if (o[SUBTYPE]&0x10u) return S3K_OK;
        *a3&=(uint8_t)~(1u<<d3);return S3K_OK;
    }
    cpu_time(8,*a3?10:8);                                                           /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!*a3) cpu_time(4,20);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if (!*a3) TRY(sfx(m,h,(uint8_t)S3K_SOUND_SWITCH));                    /* loc_2C612 */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: bset, move.b */
    *a3|=(uint8_t)(1u<<d3);o[FRAME]=1;return S3K_OK;                       /* loc_2C61E */
}
static S3kResult button_main(S3kMemory *m,uint32_t a0,Host *h) {          /* loc_2C5BE */
    cpu_time(12,(obj(m,a0)[RENDER]&0x80u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_2C5BE: tst.b, bpl.s */
    if (obj(m,a0)[RENDER]&0x80u) cpu_time(8,8,8,12,20);                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, jsr SolidObjectFull */
    if (obj(m,a0)[RENDER]&0x80u) {
        TRY(solid_full(m,a0,0x1b,4,5,0,h,NULL));TRY(button_trigger(m,a0,1,h));
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2C626: jmp Sprite_OnScreen_Test */
    return onscreen(m,a0);                                                 /* loc_2C626 */
}
static S3kResult button_top(S3kMemory *m,uint32_t a0,Host *h) {           /* loc_2C62C */
    cpu_time(12,(obj(m,a0)[RENDER]&0x80u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_2C62C: tst.b, bpl.s */
    if (obj(m,a0)[RENDER]&0x80u) cpu_time(8,8,12,20);                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, jsr SolidObjectTop */
    if (obj(m,a0)[RENDER]&0x80u) {
        TRY(s3k_solid_object_top(m,a0,0x10,6,w16(obj(m,a0),X),h->bus,h->user));   /* SolidObjectTop */
        TRY(button_trigger(m,a0,1,h));
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2C690: jmp Sprite_OnScreen_Test */
    return onscreen(m,a0);                                                 /* loc_2C690 */
}
static S3kResult button_2p(S3kMemory *m,uint32_t a0,Host *h) {            /* loc_2C6C0 */
    cpu_time(8,8,8,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_2C6C0: move.w, move.w, move.w, move.w, jsr SolidObjectFull */
    TRY(solid_full(m,a0,0x13,4,5,0,h,NULL));TRY(button_trigger(m,a0,0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2C718: jmp Draw_Sprite */
    return draw(m,a0);                                                     /* loc_2C718 */
}
static S3kResult button_init(S3kMemory *m,uint32_t a0,Host *h) {          /* Obj_Button */
    uint8_t *o=obj(m,a0);
    cpu_time(12,ram16(m,S3K_RAM_COMPETITION)?10:12);                                /* TONGARA-EXTRAS: 68000 time: Obj_Button: tst.w, bne.w */
    if (ram16(m,S3K_RAM_COMPETITION)) cpu_time(24,16,16,16,16,16,20);               /* TONGARA-EXTRAS: 68000 time: loc_2C696: move.l, move.w, move.b, move.b, move.w, addq.w, move.l */
    if (ram16(m,S3K_RAM_COMPETITION)) {                                    /* loc_2C696 */
        s3k_put32(o+MAP,S3K_ROM_MAP_2PBUTTON);p16(o,ART,(uint16_t)S3K_ART_TILE_2P_ART_1);o[RENDER]=4;o[WIDTH]=0x0c;
        p16(o,PRIORITY,0x200);p16(o,Y,(uint16_t)(w16(o,Y)+4u));s3k_put32(o,S3K_ROM_LOC_2C6C0);return button_2p(m,a0,h);
    }
    s3k_put32(o+MAP,S3K_ROM_MAP_BUTTON);p16(o,ART,(uint16_t)S3K_ROM_ARTTILE_GRAYBUTTON);
    uint8_t zone=*RAM(m,S3K_RAM_CURRENT_ZONE);
    cpu_time(24,16,16,zone!=1u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, cmpi.b, bne.s */
    if (zone==1u) cpu_time(24,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    cpu_time(16,zone!=3u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_2C544: cmpi.b, bne.s */
    if (zone==3u) cpu_time(24,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    cpu_time(16,zone!=4u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_2C55A: cmpi.b, bne.s */
    if (zone==4u) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16,zone!=9u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_2C568: cmpi.b, bne.s */
    if (zone==9u) cpu_time(24,16,12,*RAM(m,S3K_LEVEL_CURRENT_ACT)?8:10);            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, tst.b, beq.s */
    if (zone==9u && *RAM(m,S3K_LEVEL_CURRENT_ACT)) cpu_time(16);                    /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16,16,16,16,16,16,(o[SUBTYPE]&0x20u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: loc_2C58A: move.b, move.b, move.b, move.w, addq.w, btst, beq.s */
    if (o[SUBTYPE]&0x20u) cpu_time(20,10);                                          /* TONGARA-EXTRAS: 68000 time: move.l, bra.w loc_2C62C */
    else cpu_time(20);                                                              /* TONGARA-EXTRAS: 68000 time: loc_2C5B8: move.l */
    if (zone==1u) {s3k_put32(o+MAP,S3K_ROM_MAP_HCZBUTTON);p16(o,ART,(uint16_t)(0x2000u|S3K_ROM_ARTTILE_HCZBUTTON));}
    if (zone==3u) {s3k_put32(o+MAP,S3K_ROM_MAP_CNZBUTTON);p16(o,ART,(uint16_t)(0x4000u|(S3K_ROM_ARTTILE_CNZMISC+0xc9u)));}   /* loc_2C544 */
    if (zone==4u) p16(o,ART,(uint16_t)S3K_ROM_ARTTILE_FBZBUTTON);          /* loc_2C55A */
    if (zone==9u) {                                                        /* loc_2C568 */
        s3k_put32(o+MAP,S3K_ROM_MAP_LRZBUTTON);p16(o,ART,(uint16_t)(0x6000u|S3K_ROM_ARTTILE_LRZMISC));
        if (*RAM(m,S3K_LEVEL_CURRENT_ACT)) p16(o,ART,(uint16_t)(0x2000u|(S3K_ROM_ARTTILE_LRZ2MISC+0x1cu)));
    }
    o[RENDER]=4;o[WIDTH]=0x10;o[HEIGHT]=8;p16(o,PRIORITY,0x200);p16(o,Y,(uint16_t)(w16(o,Y)+4u));   /* loc_2C58A */
    if (o[SUBTYPE]&0x20u) {s3k_put32(o,S3K_ROM_LOC_2C62C);return button_top(m,a0,h);}
    s3k_put32(o,S3K_ROM_LOC_2C5BE);return button_main(m,a0,h);             /* loc_2C5B8 */
}

/* ---- Dispatcher ---------------------------------------------------------------- */
S3kResult s3k_aiz2objs_objects_call(S3kMemory *m,uint32_t code,uint32_t a0,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    Host h={bus,user};*handled=1;
    switch (code) {
    case S3K_ROM_OBJ_BREAKABLEWALL:return wall_init(m,a0,&h);
    case S3K_ROM_LOC_21568:return wall_main(m,a0,0,&h);
    case S3K_ROM_LOC_21818:return wall_main(m,a0,1,&h);
    case S3K_ROM_LOC_2172E:return wall_flag(m,a0,&h);
    case S3K_ROM_LOC_21692:return wall_fragment(m,a0);
    case S3K_ROM_OBJ_AIZFLIPPINGBRIDGE:return flip_init(m,a0,&h);
    case S3K_ROM_LOC_2AA56:return flip_main(m,a0,&h);
    case S3K_ROM_LOC_2AA78:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_2AA78: jmp Sprite_OnScreen_Test */
        return onscreen(m,a0);
    case S3K_ROM_OBJ_AIZDRAWBRIDGE:return bridge_init(m,a0,&h);
    case S3K_ROM_LOC_2B26C:return bridge_main(m,a0,&h);
    case S3K_ROM_LOC_2B2E8:return bridge_wait_burn(m,a0,&h);
    case S3K_ROM_LOC_2B380:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_2B380: jmp Draw_Sprite */
        return draw(m,a0);
    case S3K_ROM_LOC_2B42A:return bridge_plank(m,a0);
    case S3K_ROM_LOC_2B452:return bridge_end(m,a0);
    case S3K_ROM_LOC_1E6EC:return puff_init(m,a0);
    case S3K_ROM_LOC_1E71E:return puff_wait(m,a0);
    case S3K_ROM_LOC_1E732:return puff_run(m,a0);
    case S3K_ROM_OBJ_AIZSPIKEDLOG:return log_init(m,a0,&h);
    case S3K_ROM_LOC_2B7B4:return log_main(m,a0,&h);
    case S3K_ROM_LOC_2B8EE:return log_spikes(m,a0);
    case S3K_ROM_OBJ_BUTTON:return button_init(m,a0,&h);
    case S3K_ROM_LOC_2C5BE:return button_main(m,a0,&h);
    case S3K_ROM_LOC_2C62C:return button_top(m,a0,&h);
    case S3K_ROM_LOC_2C6C0:return button_2p(m,a0,&h);
    }
    *handled=0;return S3K_OK;
}
