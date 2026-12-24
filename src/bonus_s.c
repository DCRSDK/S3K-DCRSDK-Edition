/* Slot machine bonus stage (zone $15), translated from sonic3k.asm: Slots_RenderLayout and its helpers
 * (98199..98644), the rotating bonus-stage player Obj_Sonic_RotatingSlotBonus with the exit fade
 * (loc_4BC54), the unused Bonus Cage (loc_4BF62/loc_4BF9A), Obj_SlotSpike, Obj_SlotRing, Slots_CycleOptions
 * and children (reels, sub_4C7A2 reward), Slots_ScreenInit/Event and Slots_BackgroundInit/Event
 * (119095..119340) with sub_4ECAA. Labels are kept in comments; FixBugs=0 behaviour is preserved.
 * Register model: A4 = SStage_scalar_result_0+2 ($ffe408) stays an explicit address; D registers are typed. */
#include "s3k_amy.h"
#include <string.h>
#include "dcrsdk_extras.h"
#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "s3k_bonus_s.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
/* object field offsets */
enum { RENDER=4,ROUTINE=5,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,GVEL=0x1c,
       YRAD=0x1e,XRAD=0x1f,ANIM=0x20,PREV_ANIM=0x21,FRAME=0x22,ANIM_FRAME=0x23,ANIM_TIMER=0x24,FLIP_ANGLE=0x27,ANGLE=0x26,
       STATUS=0x2a,STATUS2=0x2b,SUBTYPE=0x2c,FLIP_TYPE=0x2d,OBJCTRL=0x2e,CHARID=0x38 };
#define A4 0xffffe408u
#define EFFECTS 0xffff7400u
#define TILEMAP 0xffff7000u
#define LAYOUT 0xffff3000u
#define POSTAB 0xffff7800u
#define ARTBUF 0xffff7c00u
typedef struct { S3kZ80Bus bus;void *user; } Host;
static uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static uint32_t ram32(S3kMemory *m,uint32_t a) {return s3k_be32(RAM(m,a));}
static void put16(S3kMemory *m,uint32_t a,uint16_t v) {s3k_put16(RAM(m,a),v);}
static void put32(S3kMemory *m,uint32_t a,uint32_t v) {s3k_put32(RAM(m,a),v);}
static uint8_t *ob(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static uint32_t w32(const uint8_t *o,unsigned off) {return s3k_be32(o+off);}
static void p32(uint8_t *o,unsigned off,uint32_t v) {s3k_put32(o+off,v);}
/* a 24-bit address as the 68000 sees it (the top byte of a stored pointer is ignored) */
static S3kResult rom8(S3kMemory *m,uint32_t a,uint8_t *v) {return s3k_read8(m,a&0xffffffu,v);}
static S3kResult rom16(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t h,l;TRY(rom8(m,a,&h));TRY(rom8(m,a+1u,&l));*v=(uint16_t)(h<<8|l);return S3K_OK;
}
static S3kResult rom32(S3kMemory *m,uint32_t a,uint32_t *v) {
    uint16_t h,l;TRY(rom16(m,a,&h));TRY(rom16(m,a+2u,&l));*v=(uint32_t)h<<16|l;return S3K_OK;
}
/* GetSineCosine: d0.w = sine, d1.w = cosine (both x256) */
static S3kResult sincos(S3kMemory *m,uint16_t angle,int16_t *sn,int16_t *cs) {
    int32_t s,c;TRY(s3k_sine_cosine(&m->rom,(uint16_t)(angle&0xffu),&s,&c));*sn=(int16_t)s;*cs=(int16_t)c;return S3K_OK;
}
static uint8_t ror8(uint8_t v,unsigned n) {return (uint8_t)((v>>n)|(v<<(8u-n)));}
static uint16_t ror16(uint16_t v,unsigned n) {return (uint16_t)((v>>n)|(v<<(16u-n)));}
static uint16_t rol16(uint16_t v,unsigned n) {n&=15u;return n?(uint16_t)((v<<n)|(v>>(16u-n))):v;}
static int32_t asr32(int32_t v,unsigned n) {return v>=0?(int32_t)((uint32_t)v>>n):~(int32_t)(~(uint32_t)v>>n);}
static int16_t asr16(int16_t v,unsigned n) {return (int16_t)asr32(v,n);}
static uint8_t *a4p(S3kMemory *m,unsigned off) {return RAM(m,A4+off);}

/* ---- sub_4B57C: first free 8-byte effect slot at Chunk_table+$7400 (Z set when found) --------------- */
static int find_effect(S3kMemory *m,uint32_t *slot) {
    cpu_time(12,8);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, move.w */
    for (unsigned i=0;i<0x20u;i++) {
        *slot=EFFECTS+8u*i;
        cpu_time(8,*RAM(m,*slot)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (!*RAM(m,*slot)) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(8,i<0x1fu?10:14);                                             /* TONGARA-EXTRAS: 68000 time: addq.w, dbf */
        if (!*RAM(m,*slot)) return 1;
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    *slot=EFFECTS+0x100u;return 0;
}
/* ---- sub_4B4C4: animated block frames ------------------------------------------------------------------ */
static void animate_blocks(S3kMemory *m) {
    uint16_t d0=(uint16_t)((*RAM(m,S3KS_RAM_STAT_TABLE)>>2)&0xfu);
    cpu_time(12,4,12,10,8,4);                                                       /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.b, lsr.b, andi.w, moveq */
    for (unsigned i=0;i<3u;i++) cpu_time(8,8,i<2u?10:14);                           /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, dbf */
    cpu_time(12,4);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    for (unsigned i=0;i<3u;i++) cpu_time(8,8,i<2u?10:14);                           /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, dbf */
    for (unsigned i=0;i<3u;i++) {put16(m,0xffff700cu+8u*i,d0);put16(m,0xffff706cu+8u*i,d0);}
    uint8_t *t=RAM(m,S3KS_RAM_GOAL_FRAME_TIMER);
    *t=(uint8_t)(*t-1u);
    cpu_time(12,16,(*t&0x80u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: lea, subq.b, bpl.s */
    if (*t&0x80u) {                                                            /* bpl.s loc_4B526 */
        *t=1;
        uint8_t *g=RAM(m,0xffff7025u);*g=(uint8_t)(*g+1u);
        cpu_time(16,16,16,*g>=3u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, blo.s */
        if (*g>=3u) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
        if (*g>=3u) *g=0;
        uint8_t *f=RAM(m,S3KS_RAM_GOAL_FRAME);*f=(uint8_t)(*f+1u);
        cpu_time(16,16,*f>=6u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, blo.s */
        if (*f>=6u) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
        if (*f>=6u) *f=0;
    }
    *RAM(m,0xffff704du)=*RAM(m,S3KS_RAM_GOAL_FRAME);                          /* loc_4B526 */
    *RAM(m,0xffff7045u)=*RAM(m,S3KS_RAM_RINGS_FRAME);
    uint8_t *p=RAM(m,S3KS_RAM_PEPPERMINT_TIMER);
    *p=(uint8_t)(*p-1u);
    cpu_time(20,20,16,(*p&0x80u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, subq.b, bpl.s */
    if (*p&0x80u) cpu_time(16,16,20);                                               /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, andi.b */
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    if (*p&0x80u) {
        *p=3;uint8_t *f=RAM(m,S3KS_RAM_PEPPERMINT_FRAME);*f=(uint8_t)((*f+1u)&3u);
    }
    *RAM(m,0xffff703du)=*RAM(m,S3KS_RAM_PEPPERMINT_FRAME);                    /* loc_4B548 */
}
/* ---- sub_4B592: tile effect animations (ring sparkle, bumper, flipper, launcher) ----------------------- */
static S3kResult effect_step(S3kMemory *m,uint32_t e) {
    uint8_t *o=RAM(m,e);uint8_t kind=o[0];
    static const uint8_t reload[5]={0,5,1,1,7};
    if (kind<1u || kind>4u) return S3K_UNMAPPED;                               /* off_4B5B2 has four entries */
    o[2]=(uint8_t)(o[2]-1u);
    cpu_time(16,(o[2]&0x80u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if (!(o[2]&0x80u)) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(o[2]&0x80u)) return S3K_OK;                                          /* bpl.s locret */
    cpu_time(16,4,12,16,16,14);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, addq.b, movea.l, move.b */
    o[2]=reload[kind];
    unsigned index=o[3];o[3]=(uint8_t)(o[3]+1u);
    uint8_t *tile=RAM(m,w32(o,4));
    uint32_t table=kind==1u?S3KS_ROM_BYTE_4B5EC:kind==2u?S3KS_ROM_BYTE_4B622:kind==3u?S3KS_ROM_BYTE_4B688:S3KS_ROM_BYTE_4B656;
    uint8_t d0;TRY(rom8(m,table+index,&d0));
    if (kind==3u) {                                                            /* loc_4B65A */
        cpu_time(8,d0?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, bne.s */
        if (!d0) cpu_time(16,20,24);                                                /* TONGARA-EXTRAS: 68000 time: move.b, clr.l, clr.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        *tile=d0;if (d0) return S3K_OK;
        *tile=o[4];p32(o,0,0);p32(o,4,0);return S3K_OK;
    }
    if (kind==1u) {                                                            /* loc_4B5C2 */
        cpu_time(8,d0?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, bne.s */
        if (!d0) cpu_time(20,24);                                                   /* TONGARA-EXTRAS: 68000 time: clr.l, clr.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        *tile=d0;if (d0) return S3K_OK;
        p32(o,0,0);p32(o,4,0);return S3K_OK;
    }
    cpu_time(d0?10:8);                                                              /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (d0) cpu_time(8,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    else cpu_time(20,24,12,16);                                                     /* TONGARA-EXTRAS: 68000 time: clr.l, clr.l, move.b, rts */
    if (d0) {*tile=d0;return S3K_OK;}                                          /* loc_4B5F2 / loc_4B626 -> loc_4B61E / loc_4B652 */
    p32(o,0,0);p32(o,4,0);*tile=kind==2u?5u:6u;return S3K_OK;
}
static S3kResult effects(S3kMemory *m) {
    cpu_time(12,8);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, move.w */
    for (unsigned i=0;i<0x20u;i++) {
        uint32_t e=EFFECTS+8u*i;
        cpu_time(4,8,*RAM(m,e)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: moveq, move.b, beq.s */
        if (*RAM(m,e)) cpu_time(10,18,16);                                          /* TONGARA-EXTRAS: 68000 time: lsl.w, movea.l, jsr */
        if (*RAM(m,e)) TRY(effect_step(m,e));                                  /* loc_4B59C */
        cpu_time(8,i<0x1fu?10:14);                                                  /* TONGARA-EXTRAS: 68000 time: addq.w, dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* ---- sub_4B490: one mapping's pieces into the sprite table ---------------------------------------------- */
static S3kResult pieces(S3kMemory *m,uint32_t *a1,uint32_t *a2,uint8_t *d5,uint16_t d1,uint16_t d2,uint16_t d3,uint16_t a3) {
    for (;;) {
        cpu_time(8,*d5==0x50u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (*d5==0x50u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (*d5==0x50u) return S3K_OK;                                         /* cmpi.b #$50,d5 / beq.s locret_4B4C2 */
        uint8_t b;TRY(rom8(m,(*a1)++,&b));
        put16(m,*a2,(uint16_t)((uint16_t)(int16_t)(int8_t)b+d2));*a2+=2u;
        TRY(rom8(m,(*a1)++,RAM(m,*a2)));*a2+=1u;                               /* size */
        *d5=(uint8_t)(*d5+1u);*a2+=1u;                                         /* link byte stays */
        uint8_t hi,lo;TRY(rom8(m,(*a1)++,&hi));TRY(rom8(m,(*a1)++,&lo));
        put16(m,*a2,(uint16_t)((uint16_t)(hi<<8|lo)+a3));*a2+=2u;
        TRY(rom8(m,(*a1)++,&b));
        uint16_t x=(uint16_t)(((uint16_t)(int16_t)(int8_t)b+d3)&0x1ffu);
        cpu_time(8,4,4,8,12,4,8,8,22,8,4,8,8,4,4,8,x?10:8);                         /* TONGARA-EXTRAS: 68000 time: move.b, ext.w, add.w, move.w, move.b, addq.b, addq.w, move.b, lsl.w, move.b, add.w, move.w, move.b, ext.w, add.w, andi.w, bne.s */
        if (!x) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: addq.w */
        cpu_time(8,d1?10:14);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
        if (!d1) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if (!x) x=1;
        put16(m,*a2,x);*a2+=2u;
        d1=(uint16_t)(d1-1u);if (d1==0xffffu) return S3K_OK;                    /* dbf d1,sub_4B490 */
    }
}
/* ---- Slots_RenderLayout -------------------------------------------------------------------------------- */
S3kResult s3k_bonus_s_render_layout(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4B4C4 */
    animate_blocks(m);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4B592 */
    TRY(effects(m));
    cpu_time(12,12,8,20);                                                           /* TONGARA-EXTRAS: 68000 time: lea, move.b, andi.b, jsr GetSineCosine */
    int16_t sn,cs;TRY(sincos(m,*RAM(m,S3KS_RAM_STAT_TABLE)&0xfcu,&sn,&cs));
    cpu_time(4,4);                                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    cpu_muls(0x18,4);                                                               /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_muls(0x18,4);                                                               /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.w */
    cpu_divu(ram16(m,S3KS_RAM_CAMERA_X),0x18,4);                                    /* TONGARA-EXTRAS: 68000 time: divu.w */
    cpu_time(4,4,8,4,12);                                                           /* TONGARA-EXTRAS: 68000 time: swap, neg.w, addi.w, moveq, move.w */
    cpu_divu(ram16(m,S3KS_RAM_CAMERA_Y),0x18,4);                                    /* TONGARA-EXTRAS: 68000 time: divu.w */
    cpu_time(4,4,8,8);                                                              /* TONGARA-EXTRAS: 68000 time: swap, neg.w, addi.w, move.w */
    int32_t d4=(int32_t)sn*0x18,d5=(int32_t)cs*0x18;                          /* muls.w #$18 */
    uint16_t d2=(uint16_t)(0u-(uint16_t)(ram16(m,S3KS_RAM_CAMERA_X)%0x18u)-0xb4u);
    uint16_t d3=(uint16_t)(0u-(uint16_t)(ram16(m,S3KS_RAM_CAMERA_Y)%0x18u)-0xb4u);
    uint32_t a1=POSTAB;
    for (unsigned row=0;row<0x10u;row++) {                                     /* loc_4B3A6 */
        cpu_time(20,16,4);                                                          /* TONGARA-EXTRAS: 68000 time: movem.w, movem.w, neg.w */
        cpu_muls((int16_t)d2,0);                                                    /* TONGARA-EXTRAS: 68000 time: muls.w */
        cpu_muls((int16_t)d3,0);                                                    /* TONGARA-EXTRAS: 68000 time: muls.w */
        cpu_time(4,8,20);                                                           /* TONGARA-EXTRAS: 68000 time: move.l, add.l, movem.w */
        cpu_muls((int16_t)d2,0);                                                    /* TONGARA-EXTRAS: 68000 time: muls.w */
        cpu_muls((int16_t)d3,0);                                                    /* TONGARA-EXTRAS: 68000 time: muls.w */
        cpu_time(8,4,8);                                                            /* TONGARA-EXTRAS: 68000 time: add.l, move.l, move.w */
        int32_t d6=(int32_t)(int16_t)(0-sn)*(int16_t)d3+(int32_t)cs*(int16_t)d2;
        int32_t d1=(int32_t)sn*(int16_t)d2+(int32_t)cs*(int16_t)d3;
        int32_t col=d6;
        for (unsigned c=0;c<0x10u;c++) {                                       /* loc_4B3C8 */
            cpu_time(4,24,8,4,24,8,8,8,c<0xfu?10:14);                               /* TONGARA-EXTRAS: 68000 time: move.l, asr.l, move.w, move.l, asr.l, move.w, add.l, add.l, dbf */
            put16(m,a1,(uint16_t)asr32(col,8));a1+=2u;
            put16(m,a1,(uint16_t)asr32(d1,8));a1+=2u;
            col=(int32_t)((uint32_t)col+(uint32_t)d5);d1=(int32_t)((uint32_t)d1+(uint32_t)d4);
        }
        cpu_time(24,8,row<0xfu?10:14);                                              /* TONGARA-EXTRAS: 68000 time: movem.w, addi.w, dbf */
        d3=(uint16_t)(d3+0x18u);
    }
    cpu_time(12,4,12);                                                              /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.w */
    cpu_divu(ram16(m,S3KS_RAM_CAMERA_Y),0x18,4);                                    /* TONGARA-EXTRAS: 68000 time: divu.w */
    cpu_mulu(0x80,4);                                                               /* TONGARA-EXTRAS: 68000 time: mulu.w */
    cpu_time(8,4,12);                                                               /* TONGARA-EXTRAS: 68000 time: adda.l, moveq, move.w */
    cpu_divu(ram16(m,S3KS_RAM_CAMERA_X),0x18,4);                                    /* TONGARA-EXTRAS: 68000 time: divu.w */
    cpu_time(8,12,8,4,12,4,12,8,8);                                                 /* TONGARA-EXTRAS: 68000 time: adda.w, lea, lea, moveq, move.b, move.w, lsl.w, adda.w, move.w */
    uint32_t a0=LAYOUT+(uint32_t)(ram16(m,S3KS_RAM_CAMERA_Y)/0x18u)*0x80u;
    a0+=(uint32_t)(int32_t)(int16_t)(ram16(m,S3KS_RAM_CAMERA_X)/0x18u);
    uint32_t a4=POSTAB,a2=S3KS_RAM_SPRITE_TABLE;
    uint8_t n=*RAM(m,S3KS_RAM_SPRITES_DRAWN);
    a2+=(uint32_t)(uint16_t)(n<<3);
    for (unsigned row=0;row<0x10u;row++) {                                     /* loc_4B424 */
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: move.w */
        for (unsigned col=0;col<0x10u;col++) {                                 /* loc_4B428 */
            uint8_t id=*RAM(m,a0);a0++;
            cpu_time(4,8,id?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: moveq, move.b, beq.s */
            if (id) cpu_time(8,id>0x13u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhi.s */
            if (id && id<=0x13u) {
                uint16_t x=(uint16_t)(ram16(m,a4)+0x120u),y=(uint16_t)(ram16(m,a4+2u)+0xf0u);
                cpu_time(8,8,8,x<0x70u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmpi.w, blo.s */
                if (x>=0x70u) {                                                     /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(8,x>=0x1d0u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
                    if (x<0x1d0u) {                                                 /* TONGARA-EXTRAS: 68000 time */
                        cpu_time(12,8,8,y<0x70u?10:8);                              /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmpi.w, blo.s */
                        if (y>=0x70u) cpu_time(8,y>=0x170u?10:8);                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
                    }                                                               /* TONGARA-EXTRAS: 68000 time */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
                if (x>=0x70u && x<0x1d0u && y>=0x70u && y<0x170u) {
                    uint32_t a5=TILEMAP+(uint32_t)id*8u;
                    uint32_t a1m=ram32(m,a5);uint16_t frame=ram16(m,a5+4u);uint16_t art=ram16(m,a5+6u);
                    uint16_t off;TRY(rom16(m,(a1m&0xffffffu)+(uint32_t)(uint16_t)(frame*2u),&off));
                    a1m=(a1m&0xffffffu)+(uint32_t)(int32_t)(int16_t)off;
                    uint8_t count;TRY(rom8(m,a1m,&count));a1m++;
                    uint8_t d1=(uint8_t)(count-1u);
                    cpu_time(12,12,12,12,8,4,18,8,4,8,4,(d1&0x80u)?10:8);           /* TONGARA-EXTRAS: 68000 time: lea, lsl.w, lea, movea.l, move.w, add.w, adda.w, movea.w, moveq, move.b, subq.b, bmi.s */
                    if (!(d1&0x80u)) cpu_time(18);                                  /* TONGARA-EXTRAS: 68000 time: bsr.s sub_4B490 */
                    if (!(d1&0x80u)) TRY(pieces(m,&a1m,&a2,&n,d1,y,x,art));
                }
            }
            cpu_time(8,col<0xfu?10:14);                                             /* TONGARA-EXTRAS: 68000 time: addq.w, dbf */
            a4+=4u;
        }
        cpu_time(8,row<0xfu?10:14);                                                 /* TONGARA-EXTRAS: 68000 time: lea, dbf */
        a0+=0x70u;
    }
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    *RAM(m,S3KS_RAM_SPRITES_DRAWN)=n;
    return S3K_OK;
}
/* ---- Slots_CycleOptions ------------------------------------------------------------------------------ */
static uint16_t prize(S3kMemory *m,uint16_t d0,S3kResult *r) {                  /* sub_4C88E: d0 = word_4C8A4[d0] */
    cpu_time(4,12,14,16);                                                           /* TONGARA-EXTRAS: 68000 time: sub_4C88E: add.w, lea, move.w, rts */
    uint16_t v=0;*r=rom16(m,S3KS_ROM_WORD_4C8A4+2u*(uint32_t)d0,&v);return v;
}
/* sub_4C7A2: reward from the three reel symbols; the result replaces 4(a4) */
static S3kResult reward(S3kMemory *m) {
    uint8_t d5=*a4p(m,5),sym=*a4p(m,4);
    uint16_t d2=(uint16_t)((d5&0xf0u)>>4),d3=(uint16_t)(d5&0xfu),d0=0;
    S3kResult r;uint16_t v;
    cpu_time(12,4,8,14,8,4,12,(uint8_t)d2==sym?8:10);                               /* TONGARA-EXTRAS: 68000 time: move.b, move.b, andi.w, lsr.w, andi.w, moveq, cmp.b, bne.s */
    if ((uint8_t)d2==sym) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(12,(uint8_t)d3==sym?8:10);                                             /* TONGARA-EXTRAS: 68000 time: cmp.b, bne.s */
    if ((uint8_t)d3==sym) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(14);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp */
    if ((uint8_t)d2==sym) d0=(uint16_t)(d0+4u);
    if ((uint8_t)d3==sym) d0=(uint16_t)(d0+8u);
    switch (d0) {
    case 0:
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_4C838 */
        goto loc_4c838;
    case 4:                                                                    /* loc_4C80E */
        cpu_time(10,8,d2?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: bra.w, cmpi.b, bne.s */
        if (d2) {                                                              /* loc_4C822 */
            cpu_time(8,d3?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.w */
            if (d3) goto loc_4c838;
            cpu_time(4,18);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, bsr.s sub_4C88E */
            v=prize(m,d2,&r);TRY(r);
            cpu_time(18,4,16,12,16);                                                /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4C8A0, add.w, rts, move.w, rts */
            put16(m,A4+4u,(uint16_t)(v+v));return S3K_OK;                           /* sub_4C8A0 */
        }
        cpu_time(4,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, bsr.s sub_4C88E */
        v=prize(m,d3,&r);TRY(r);
        cpu_time(18,10,16,12,16);                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4C89C, asl.w, rts, move.w, rts */
        put16(m,A4+4u,(uint16_t)(v<<2));return S3K_OK;                             /* sub_4C89C */
    case 8:                                                                    /* loc_4C7E0 */
        cpu_time(10,8,d3?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: bra.w, cmpi.b, bne.s */
        if (!d3) {                                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,18);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w sub_4C88E */
        } else {                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,d2?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.w */
            if (!d2) cpu_time(4,18);                                                /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w sub_4C88E */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (!d3) {v=prize(m,d2,&r);TRY(r);
            cpu_time(18,10,16,12,16);                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4C89C, asl.w, rts, move.w, rts */
            put16(m,A4+4u,(uint16_t)(v<<2));return S3K_OK;}
        if (d2) goto loc_4c838;                                                /* loc_4C7F6 */
        v=prize(m,d3,&r);TRY(r);
        cpu_time(18,4,16,12,16);                                                    /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4C8A0, add.w, rts, move.w, rts */
        put16(m,A4+4u,(uint16_t)(v+v));return S3K_OK;
    default:                                                                   /* all three match */
        cpu_time(4,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w sub_4C88E */
        v=prize(m,d2,&r);TRY(r);
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        put16(m,A4+4u,v);return S3K_OK;
    }
loc_4c838:
    cpu_time(4,(uint8_t)d2!=(uint8_t)d3?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmp.b, bne.s */
    if ((uint8_t)d2==(uint8_t)d3) {                                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,*a4p(m,4)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (!*a4p(m,4)) {                                                           /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,18);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, bsr.s sub_4C88E */
        } else {                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,d2?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
            if (!d2) cpu_time(12,8,18);                                             /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, bsr.s sub_4C88E */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if ((uint8_t)d2==(uint8_t)d3) {
        if (!*a4p(m,4)) {v=prize(m,d2,&r);TRY(r);
            cpu_time(18,4,16,12,16);                                                /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4C8A0, add.w, rts, move.w, rts */
            put16(m,A4+4u,(uint16_t)(v+v));return S3K_OK;}
        if (!d2) {                                                             /* loc_4C852 */
            v=prize(m,(uint16_t)(*a4p(m,4)&0xfu),&r);TRY(r);
            cpu_time(18,10,16,12,16);                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4C89C, asl.w, rts, move.w, rts */
            put16(m,A4+4u,(uint16_t)(v<<2));return S3K_OK;
        }
    }
    cpu_time(4,4,16,*a4p(m,4)==6u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: moveq, moveq, cmpi.b, bne.s */
    if (*a4p(m,4)==6u) cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: add.w */
    cpu_time(8,(uint8_t)d2==6u?8:10);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if ((uint8_t)d2==6u) cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: add.w */
    cpu_time(8,(uint8_t)d3==6u?8:10);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if ((uint8_t)d3==6u) cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: add.w */
    cpu_time(12,4,12,14,16);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, then sub_4C88E: add.w, lea, move.w, rts */
    d0=0;                                                                      /* loc_4C86C: each 6 is worth 2 */
    if (*a4p(m,4)==6u) d0=(uint16_t)(d0+2u);
    if ((uint8_t)d2==6u) d0=(uint16_t)(d0+2u);
    if ((uint8_t)d3==6u) d0=(uint16_t)(d0+2u);
    put16(m,A4+4u,d0);return S3K_OK;
}
/* sub_4C5C4: wanted symbol of the current reel */
static uint8_t wanted(S3kMemory *m) {
    uint16_t d1=ram16(m,A4+4u);uint8_t d0=*a4p(m,3);
    cpu_time(12,12,d0?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.b, beq.s */
    if (d0) cpu_shift(d0&63u,6);                                                    /* TONGARA-EXTRAS: 68000 time: lsr.w */
    if (d0) d1=(d0&63u)>=16u?0u:(uint16_t)(d1>>(d0&63u));
    d1&=7u;
    cpu_time(8,8,d1>6u?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: andi.w, cmpi.b, bgt.s */
    if (d1>6u) cpu_time(4);                                                         /* TONGARA-EXTRAS: 68000 time: subq.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if ((int8_t)d1>6) d1=(uint16_t)(d1-2u);
    return (uint8_t)d1;
}
/* sub_4C5E0: store symbol d1 into the current reel's nibble of 4(a4) */
static void store_symbol(S3kMemory *m,uint16_t d1) {
    uint16_t d2=0xfff0u;d1&=0xfu;uint8_t d0=*a4p(m,3);
    cpu_time(8,8,12,d0?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, move.b, beq.s */
    if (d0) {                                                                       /* TONGARA-EXTRAS: 68000 time */
        cpu_shift(d0&63u,6);                                                        /* TONGARA-EXTRAS: 68000 time: lsl.w */
        cpu_shift(d0&63u,6);                                                        /* TONGARA-EXTRAS: 68000 time: rol.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,16,20,16);                                                          /* TONGARA-EXTRAS: 68000 time: and.w, or.w, andi.w, rts */
    if (d0) {d1=(d0&63u)>=16u?0u:(uint16_t)(d1<<(d0&63u));d2=rol16(d2,d0&63u);}
    uint16_t w=ram16(m,A4+4u);w&=d2;w|=d1;w&=0x777u;put16(m,A4+4u,w);
}
/* sub_4C77C: a2 = ArtUnc_SlotOptions + symbol*$200 + (pos&$F8)/2 for strip position d3 on reel table a3 */
static S3kResult strip_source(S3kMemory *m,uint32_t a3,uint16_t d3,uint32_t *a2) {
    cpu_time(4,22,8,14,8,20,12,8,4,8,8,8,16);                                       /* TONGARA-EXTRAS: 68000 time: sub_4C77C: move.w to rts */
    uint8_t sym;TRY(rom8(m,a3+((d3>>8)&7u),&sym));
    uint16_t d0=ror16((uint16_t)(sym&7u),7);
    *a2=S3KS_ROM_ARTUNC_SLOTOPTIONS+(uint32_t)(int32_t)(int16_t)d0+(uint32_t)((d3&0xf8u)>>1);
    *a2=dcrsdk_amy_slot_strip(m,sym,*a2,(uint16_t)((d3&0xf8u)>>1));   /* AMY, METAL SONIC: their face on the reels */
    return S3K_OK;
}
/* sub_4C6D6: spin one reel per call; when its strip moved by a row, DMA the new 32x32 strip art */
static S3kResult spin(S3kMemory *m) {
    unsigned idx=*a4p(m,3);uint32_t a1=A4+6u+idx,a3=S3KS_ROM_BYTE_4C8CC+2u*idx;uint16_t d2;
    cpu_time(4,12,8,8,12,8,8,14);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, move.b, lea, adda.w, lea, adda.w, adda.w, jmp */
    if (idx==0) cpu_time(10,16,8,10);                                               /* TONGARA-EXTRAS: 68000 time: bra.w, addq.b, move.w, bra.w */
    if (idx==4) cpu_time(10,16,8);                                                  /* TONGARA-EXTRAS: 68000 time: bra.w, addq.b, move.w */
    if (idx==8) cpu_time(16,16,8,10);                                               /* TONGARA-EXTRAS: 68000 time: clr.b, subq.b, move.w, bra.s */
    switch (idx) {
    case 0:*a4p(m,3)=(uint8_t)(*a4p(m,3)+4u);d2=0x4000;break;                  /* loc_4C706 */
    case 4:*a4p(m,3)=(uint8_t)(*a4p(m,3)+4u);d2=0x4200;break;                  /* loc_4C712 */
    case 8:*a4p(m,3)=0;*a4p(m,1)=(uint8_t)(*a4p(m,1)-1u);d2=0x4400;break;
    default:return S3K_UNMAPPED;                                               /* loc_4C6F0 has three entries */
    }
    uint16_t d0=ram16(m,a1);int16_t step=(int16_t)(int8_t)*RAM(m,a1+2u);        /* loc_4C71A */
    uint16_t pos=(uint16_t)(d0-(uint16_t)step);put16(m,a1,pos);
    uint16_t d3=pos;d0&=0x7f8u;d3&=0x7f8u;
    cpu_time(8,12,4,12,8,8,8,4,d0==d3?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.b, ext.w, sub.w, move.w, andi.w, andi.w, cmp.w, bne.s */
    if (d0==d3) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0==d3) return S3K_OK;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4C77C */
    uint32_t a2;TRY(strip_source(m,a3,d3,&a2));                                 /* loc_4C734 */
    cpu_time(12,8);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, move.w */
    uint32_t dst=ARTBUF;
    for (unsigned i=0;i<0x20u;i++) {                                           /* loc_4C742 */
        cpu_time(28,28,28,20,4,(uint8_t)(d3+8u)?10:8);                              /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.l, move.l, addq.b, bne.s */
        if (!(uint8_t)(d3+8u)) cpu_time(8,8,18);                                    /* TONGARA-EXTRAS: 68000 time: addi.w, andi.w, bsr.w sub_4C77C */
        uint32_t v;
        TRY(rom32(m,a2+0x80u,&v));put32(m,dst+0x80u,v);
        TRY(rom32(m,a2+0x100u,&v));put32(m,dst+0x100u,v);
        TRY(rom32(m,a2+0x180u,&v));put32(m,dst+0x180u,v);
        TRY(rom32(m,a2,&v));put32(m,dst,v);dst+=4u;a2+=4u;
        d3=(uint16_t)((d3&0xff00u)|(uint8_t)(d3+8u));                          /* addq.b #8,d3 */
        if (!(d3&0xffu)) {d3=(uint16_t)((d3+0x100u)&0x700u);TRY(strip_source(m,a3,d3,&a2));}
        cpu_time(i<0x1fu?10:14);                                                    /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: move.l, move.w, jsr Add_To_DMA_Queue */
    int queued;TRY(s3k_dma_queue_add(m,ARTBUF&0xffffffu,d2,0x100,&queued));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* loc_4C6BC */
static S3kResult reels_done(S3kMemory *m) {
    cpu_time(16,16,16,16,18);                                                       /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, clr.w, clr.b, bsr.w sub_4C7A2 */
    put16(m,A4+8u,0);put16(m,A4+0xcu,0);put16(m,A4+0x10u,0);*a4p(m,1)=0;
    TRY(reward(m));
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    *a4p(m,0)=0x18;return S3K_OK;
}
/* loc_4C576: stop the reels one after the other */
static S3kResult stop_reels(S3kMemory *m) {
    TRY(spin(m));
    cpu_time(16,*a4p(m,9)!=0xcu?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (*a4p(m,9)==0xcu) {                                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,*a4p(m,0xd)!=0xcu?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (*a4p(m,0xd)==0xcu) cpu_time(16,*a4p(m,0x11)==0xcu?10:12);               /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (*a4p(m,9)==0xcu && *a4p(m,0xd)==0xcu && *a4p(m,0x11)==0xcu) return reels_done(m);
    unsigned idx=*a4p(m,3);uint32_t a1=A4+6u+idx,a3=S3KS_ROM_BYTE_4C8CC+2u*idx;
    uint8_t *r=RAM(m,a1);uint8_t sym;
    cpu_time(4,12,8,8,12,4,8,4,12,14,10);                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, lea, adda.w, lea, add.w, adda.w, moveq, move.b, jmp, bra.w */
    switch (r[3]) {
    case 0:                                                                    /* loc_4C602 */
        cpu_time(12,idx?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!idx) cpu_time(12,(*a4p(m,1)&0x80u)?10:8);                              /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
        else cpu_time(16,(int8_t)*RAM(m,a1-1u)>=8?10:8);                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, bge.s */
        if (idx?(int8_t)*RAM(m,a1-1u)<8:!(*a4p(m,1)&0x80u)) cpu_time(16);           /* TONGARA-EXTRAS: 68000 time: rts */
        if (!idx) {if (!(*a4p(m,1)&0x80u)) return S3K_OK;}
        else if ((int8_t)*RAM(m,a1-1u)<8) return S3K_OK;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.s sub_4C5C4 */
        TRY(rom8(m,a3+(((uint16_t)(ram16(m,a1)-0xa0u)>>8)&7u),&sym));          /* loc_4C61A */
        int same=sym==wanted(m);
        cpu_time(8,8,22,8,14,4,same?10:8,16);                                       /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, lsr.w, andi.w, move.b, cmp.b, beq.s, rts or addq.b */
        if (same) cpu_time(16,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, rts */
        if (!same) return S3K_OK;
        r[3]=(uint8_t)(r[3]+4u);r[2]=0x60;return S3K_OK;
    case 4: {                                                                  /* loc_4C63E */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.s sub_4C5C4 */
        uint8_t want=wanted(m);
        TRY(rom8(m,a3+((((uint16_t)(ram16(m,a1)+0xf0u))&0x700u)>>8),&sym));
        cpu_time(8,8,8,22,14,4,want==sym?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, andi.w, lsr.w, move.b, cmp.b, beq.s */
        if (want==sym) {                                                       /* loc_4C67C */
            cpu_time(8,8,4,8,8,8,22,8,14,18);                                       /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, move.w, andi.w, subi.w, move.w, lsr.w, andi.w, move.b, bsr.w sub_4C5E0 */
            uint16_t d0=(uint16_t)(ram16(m,a1)+0x80u),d1=(uint16_t)((d0&0x700u)-0x10u);
            put16(m,a1,d1);TRY(rom8(m,a3+((d0>>8)&7u),&sym));
            store_symbol(m,(uint16_t)((d1&0xff00u)|sym));
            cpu_time(16,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, rts */
            r[2]=0xf8;r[3]=(uint8_t)(r[3]+4u);return S3K_OK;
        }
        cpu_time(16,r[2]<=0x20u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, bls.s */
        if (r[2]>0x20u) cpu_time(20);                                               /* TONGARA-EXTRAS: 68000 time: subi.b */
        if (r[2]>0x20u) r[2]=(uint8_t)(r[2]-0xcu);
        cpu_time(16,(int8_t)r[2]>0x18?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, bgt.s */
        if ((int8_t)r[2]>0x18) {                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,r[1]<=0x80u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, bls.s */
            if (r[1]<=0x80u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: subq.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if ((int8_t)r[2]>0x18 && r[1]<=0x80u) r[2]=(uint8_t)(r[2]-2u);        /* loc_4C66C / loc_4C676 */
        return S3K_OK;
    }
    case 8:                                                                    /* loc_4C6A8 */
        cpu_time(12,r[1]?8:10,16);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s, rts or clr.b */
        if (!r[1]) cpu_time(16,16);                                                 /* TONGARA-EXTRAS: 68000 time: addq.b, rts */
        if (r[1]) return S3K_OK;
        r[2]=0;r[3]=(uint8_t)(r[3]+4u);return S3K_OK;
    case 0xc:
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;                                                    /* locret_4C6BA */
    default:return S3K_UNMAPPED;
    }
}
S3kResult s3k_bonus_s_cycle_options(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t v3=RAM(m,S3KS_RAM_VINT_RUN_COUNT)[3];
    cpu_time(8,4,8,14);                                                             /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.b, jmp */
    if (*a4p(m,0)<0x18u) cpu_time(10);                                              /* TONGARA-EXTRAS: 68000 time: bra.w */
    switch (*a4p(m,0)) {
    case 0:                                                                    /* loc_4C416 */
        cpu_time(4,4);                                                              /* TONGARA-EXTRAS: 68000 time: movea.l, moveq */
        for (unsigned i=0;i<9u;i++) cpu_time(12,i<8u?10:14);                        /* TONGARA-EXTRAS: 68000 time: clr.w, dbf */
        cpu_time(12,12,12,12,12,12,16,16,16,16,16,16,16,12,16);                     /* TONGARA-EXTRAS: 68000 time: move.b to addq.b, rts */
        memset(a4p(m,0),0,18);
        *a4p(m,6)=v3;*a4p(m,0xa)=ror8(v3,3);*a4p(m,0xe)=ror8(ror8(v3,3),3);
        *a4p(m,7)=8;*a4p(m,0xb)=8;*a4p(m,0xf)=8;*a4p(m,8)=8;*a4p(m,0xc)=8;*a4p(m,0x10)=8;
        *a4p(m,1)=1;*a4p(m,0)=(uint8_t)(*a4p(m,0)+4u);return S3K_OK;
    case 4:                                                                    /* loc_4C462 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4C6D6 */
        TRY(spin(m));
        cpu_time(12,*a4p(m,1)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (*a4p(m,1)) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(12,16,16,16,16);                                              /* TONGARA-EXTRAS: 68000 time: move.b, clr.w, clr.w, clr.w, rts */
        if (*a4p(m,1)) return S3K_OK;
        *a4p(m,0)=0x18;put16(m,A4+8u,0);put16(m,A4+0xcu,0);put16(m,A4+0x10u,0);return S3K_OK;
    case 8: {                                                                  /* loc_4C480 */
        cpu_time(12,8,4,8,12,12,14,8,4,8,12,12,8,4,8,12);                           /* TONGARA-EXTRAS: 68000 time: move.b to move.b */
        cpu_time(16,16,16,16,16,12,12,12,12);                                       /* TONGARA-EXTRAS: 68000 time: move.b, clr.b, clr.b, clr.b, clr.b, addq.b, move.b, ror.b, lea */
        *a4p(m,8)=(uint8_t)(((v3&7u)-4u)+0x30u);
        *a4p(m,0xc)=(uint8_t)(((((v3<<4)|(v3>>4))&7u)-4u)+0x30u);
        *a4p(m,0x10)=(uint8_t)((((RAM(m,S3KS_RAM_VINT_RUN_COUNT)[2])&7u)-4u)+0x30u);
        *a4p(m,1)=2;*a4p(m,3)=0;*a4p(m,9)=0;*a4p(m,0xd)=0;*a4p(m,0x11)=0;*a4p(m,0)=(uint8_t)(*a4p(m,0)+4u);
        uint8_t d0=ror8(v3,3);uint32_t a2=S3KS_ROM_BYTE_4C8B4;uint8_t t;
        for (;;) {                                                             /* loc_4C4DC */
            TRY(rom8(m,a2,&t));
            cpu_time(8,d0<t?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: sub.b, bcs.s */
            if (d0>=t) cpu_time(8,10);                                              /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
            if (d0<t) break;
            d0=(uint8_t)(d0-t);a2+=3u;
        }
        TRY(rom8(m,a2,&t));
        cpu_time(12,t==0xffu?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (t!=0xffu) cpu_time(20,20,16);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.b, rts */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: jsr Random_Number */
        if (t!=0xffu) {                                                        /* loc_4C4E4 */
            TRY(rom8(m,a2+1u,a4p(m,4)));TRY(rom8(m,a2+2u,a4p(m,5)));return S3K_OK;
        }
        uint32_t seed=ram32(m,S3KS_RAM_RNG_SEED);                              /* loc_4C4F8 */
        uint32_t rnd=s3k_random_number(&seed);put32(m,S3KS_RAM_RNG_SEED,seed);
        cpu_time(12,14,4,8,12,22,12,4,8,12,14,14,12,8,12,14,12,16);                 /* TONGARA-EXTRAS: 68000 time: add.w to rts */
        uint16_t w=(uint16_t)((rnd&0xffffu)+ram16(m,S3KS_RAM_VINT_RUN_COUNT+2u));
        w=ror16(w,4);
        uint8_t sym;
        TRY(rom8(m,S3KS_ROM_BYTE_4C8CC+(w&7u),a4p(m,4)));
        w=(uint16_t)(w>>3);
        TRY(rom8(m,S3KS_ROM_BYTE_4C8D4+(w&7u),&sym));
        uint8_t d2=(uint8_t)(sym<<4);w=(uint16_t)(w>>3);
        TRY(rom8(m,S3KS_ROM_BYTE_4C8DC+(w&7u),&sym));
        *a4p(m,5)=(uint8_t)(d2|sym);return S3K_OK;
    }
    case 0xc:                                                                  /* loc_4C540 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4C6D6 */
        TRY(spin(m));
        cpu_time(12,*a4p(m,1)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (*a4p(m,1)) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(20,20,20,12,8,8,12,16,12,16);                                 /* TONGARA-EXTRAS: 68000 time: addi.b to rts */
        if (*a4p(m,1)) return S3K_OK;
        *a4p(m,8)=(uint8_t)(*a4p(m,8)+0x30u);*a4p(m,0xc)=(uint8_t)(*a4p(m,0xc)+0x30u);*a4p(m,0x10)=(uint8_t)(*a4p(m,0x10)+0x30u);
        *a4p(m,1)=(uint8_t)((v3&0xfu)+0xcu);*a4p(m,2)=0;*a4p(m,0)=(uint8_t)(*a4p(m,0)+4u);return S3K_OK;
    case 0x10:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4C6D6 */
        return stop_reels(m);
    case 0x14:return reels_done(m);
    case 0x18:
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    default:return S3K_UNMAPPED;
    }
}
/* ---- Animate_Knuckles (sonic3k.asm 33069): AniKnuckles scripts, rolling/walking tables ---------------------- */
static uint16_t magnitude(uint16_t v) {return (v&0x8000u)?(uint16_t)(0u-v):v;}
/* loc_17D7E: next frame of the script at a1 (commands $FC..$FF are in the byte stream) */
static S3kResult knux_frame(S3kMemory *m,uint8_t *o,uint32_t a1) {
    uint8_t d1=o[ANIM_FRAME],d0;TRY(rom8(m,a1+1u+d1,&d0));
    cpu_time(4,12,14,8,d0>=0xfcu?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_17D7E: moveq, move.b, move.b, cmpi.b, bhs.s */
    if (d0>=0xfcu) cpu_time(4,d0==0xffu?8:10);                                      /* TONGARA-EXTRAS: 68000 time: addq.b, bne.s */
    if (d0==0xffu) cpu_time(16,12,10);                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bra.s */
    if (d0>=0xfcu && d0!=0xffu) cpu_time(4,d0==0xfeu?8:10);                         /* TONGARA-EXTRAS: 68000 time: addq.b, bne.s */
    if (d0==0xfeu) cpu_time(14,16,4,14,10);                                         /* TONGARA-EXTRAS: 68000 time: move.b, sub.b, sub.b, move.b, bra.s */
    if (d0==0xfdu || d0==0xfcu) cpu_time(4,d0==0xfdu?8:10);                         /* TONGARA-EXTRAS: 68000 time: addq.b, bne.s */
    if (d0==0xfdu) cpu_time(22);                                                    /* TONGARA-EXTRAS: 68000 time: move.b */
    if (d0==0xfdu || d0==0xfcu) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(12,16,16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_17D8E: move.b, addq.b, rts */
    if (d0<0xfcu) {o[FRAME]=d0;o[ANIM_FRAME]=(uint8_t)(o[ANIM_FRAME]+1u);return S3K_OK;}     /* loc_17D8E */
    d0=(uint8_t)(d0+1u);                                                       /* loc_17D98 */
    if (!d0) {o[ANIM_FRAME]=0;TRY(rom8(m,a1+1u,&d0));o[FRAME]=d0;o[ANIM_FRAME]=(uint8_t)(o[ANIM_FRAME]+1u);return S3K_OK;}
    d0=(uint8_t)(d0+1u);
    if (!d0) {                                                                 /* loc_17DA8 */
        TRY(rom8(m,a1+2u+d1,&d0));
        o[ANIM_FRAME]=(uint8_t)(o[ANIM_FRAME]-d0);d1=(uint8_t)(d1-d0);
        TRY(rom8(m,a1+1u+d1,&d0));o[FRAME]=d0;o[ANIM_FRAME]=(uint8_t)(o[ANIM_FRAME]+1u);return S3K_OK;
    }
    d0=(uint8_t)(d0+1u);
    if (!d0) return rom8(m,a1+2u+d1,&o[ANIM]);                                 /* loc_17DBC */
    return S3K_OK;
}
S3kResult s3k_bonus_s_animate_knuckles(S3kMemory *m,uint32_t object) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *o=ob(m,object);
    uint8_t d0=o[ANIM];uint32_t a1=S3KS_ROM_ANIKNUCKLES;
    cpu_time(12,4,12,12,d0!=o[PREV_ANIM]?8:10);                                     /* TONGARA-EXTRAS: 68000 time: Animate_Knuckles: lea, moveq, move.b, cmp.b, beq.s */
    if (d0!=o[PREV_ANIM]) cpu_time(12,16,16,20);                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, bclr */
    if (d0!=o[PREV_ANIM]) {o[PREV_ANIM]=d0;o[ANIM_FRAME]=0;o[ANIM_TIMER]=0;o[STATUS]&=(uint8_t)~0x20u;}
    uint16_t off;TRY(rom16(m,a1+2u*d0,&off));a1+=(uint32_t)(int32_t)(int16_t)off;    /* loc_17D58 */
    uint8_t first;TRY(rom8(m,a1,&first));
    int expired=((uint8_t)(o[ANIM_TIMER]-1u)&0x80u)!=0;                             /* TONGARA-EXTRAS: 68000 time: the frame timer runs out, for the costs */
    cpu_time(4,18,8,(first&0x80u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_17D58: add.w, adda.w, move.b, bmi.s */
    if (!(first&0x80u)) {
        cpu_time(12,8,20,16,16,expired?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, andi.b, or.b, subq.b, bpl.s */
        if (!expired) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: move.b */
        o[RENDER]=(uint8_t)((o[RENDER]&0xfcu)|(o[STATUS]&1u));
        o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
        if (!(o[ANIM_TIMER]&0x80u)) return S3K_OK;                             /* bpl.s locret_17D96 */
        o[ANIM_TIMER]=first;return knux_frame(m,o,a1);
    }
    (void)expired;                                                                  /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,first!=0xffu?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_17DC8: addq.b, bne.w */
    if (first!=0xffu) {                                                        /* loc_17E84 */
        cpu_time(12,8,20,16,16,expired?12:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_17E84: move.b, andi.b, andi.b, or.b, subq.b, bpl.w */
        if (!expired) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
        o[RENDER]=(uint8_t)((o[RENDER]&0xfcu)|(o[STATUS]&1u));
        o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
        if (!(o[ANIM_TIMER]&0x80u)) return S3K_OK;
        uint16_t speed=magnitude(w16(o,GVEL));
        cpu_time(12,(w16(o,GVEL)&0x8000u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
        if (w16(o,GVEL)&0x8000u) cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,8,speed>=0x600u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: lea, cmpi.w, bhs.s */
        if (speed<0x600u) cpu_time(12);                                             /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(4,8,((uint16_t)(0x400u-speed)&0x8000u)?8:10);                      /* TONGARA-EXTRAS: 68000 time: loc_17EB8: neg.w, addi.w, bpl.s */
        if ((uint16_t)(0x400u-speed)&0x8000u) cpu_time(4);                          /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(22,12,10);                                                         /* TONGARA-EXTRAS: 68000 time: lsr.w, move.b, bra.w loc_17D7E */
        a1=speed>=0x600u?S3KS_ROM_ANIKNUCKLES03:S3KS_ROM_ANIKNUCKLES02;
        uint16_t t=(uint16_t)(0x400u-speed);if (t&0x8000u) t=0;
        o[ANIM_TIMER]=(uint8_t)(t>>8);return knux_frame(m,o,a1);
    }
    cpu_time(4,12,(o[FLIP_TYPE]&0x80u)?10:12);                                      /* TONGARA-EXTRAS: 68000 time: moveq, tst.b, bmi.w Anim_Tumble */
    if (!(o[FLIP_TYPE]&0x80u)) cpu_time(12,o[FLIP_ANGLE]?10:12);                    /* TONGARA-EXTRAS: 68000 time: move.b, bne.w Anim_Tumble */
    if ((o[FLIP_TYPE]&0x80u) || o[FLIP_ANGLE]) return s3k_sonic_animate_tumble(m,object);   /* loc_17DC8 -> Anim_Tumble */
    uint8_t angle=o[ANGLE],d1=0,d2=(uint8_t)(o[STATUS]&1u);
    cpu_time(4,12,(angle&0x80u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: moveq, move.b, bmi.s */
    if (!(angle&0x80u)) cpu_time(angle?8:10);                                       /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (angle && !(angle&0x80u)) cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: subq.b */
    if (angle && !(angle&0x80u)) angle=(uint8_t)(angle-1u);
    cpu_time(12,8,d2?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: loc_17DEC: move.b, andi.b, bne.s */
    if (!d2) cpu_time(4);                                                           /* TONGARA-EXTRAS: 68000 time: not.b */
    if (!d2) angle=(uint8_t)~angle;
    angle=(uint8_t)(angle+0x10u);
    cpu_time(8,(angle&0x80u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: addi.b, bpl.s */
    if (angle&0x80u) cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(20,4,16,16,(o[STATUS]&0x20u)?10:12);                                   /* TONGARA-EXTRAS: 68000 time: andi.b, eor.b, or.b, btst, bne.w */
    if (angle&0x80u) d1=3;
    d2=(uint8_t)(d2^d1);o[RENDER]=(uint8_t)((o[RENDER]&0xfcu)|d2);
    if (o[STATUS]&0x20u) {                                                     /* loc_17ECC */
        cpu_time(16,expired?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_17ECC: subq.b, bpl.w */
        if (!expired) {                                                             /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
        } else {                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,(w16(o,GVEL)&0x8000u)?10:8);                                /* TONGARA-EXTRAS: 68000 time: move.w, bmi.s */
            if (!(w16(o,GVEL)&0x8000u)) cpu_time(4);                                /* TONGARA-EXTRAS: 68000 time: neg.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
        if (!(o[ANIM_TIMER]&0x80u)) return S3K_OK;
        uint16_t gv=w16(o,GVEL),t=(gv&0x8000u)?gv:(uint16_t)(0u-gv);
        cpu_time(8,((uint16_t)(t+0x800u)&0x8000u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: addi.w, bpl.s */
        if ((uint16_t)(t+0x800u)&0x8000u) cpu_time(4);                              /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(22,12,12,10);                                                      /* TONGARA-EXTRAS: 68000 time: lsr.w, move.b, lea, bra.w loc_17D7E */
        t=(uint16_t)(t+0x800u);if (t&0x8000u) t=0;
        o[ANIM_TIMER]=(uint8_t)(t>>8);return knux_frame(m,o,S3KS_ROM_ANIKNUCKLES04);
    }
    uint8_t row=(uint8_t)((angle>>4)&6u);
    uint16_t speed=magnitude(w16(o,GVEL));
    cpu_time(14,8,12,(w16(o,GVEL)&0x8000u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: lsr.b, andi.b, move.w, bpl.s */
    if (w16(o,GVEL)&0x8000u) cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,(o[STATUS2]&0x80u)?12:10);                                          /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
    if (o[STATUS2]&0x80u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: add.w */
    if (o[STATUS2]&0x80u) speed=(uint16_t)(speed+speed);
    a1=S3KS_ROM_ANIKNUCKLES01;
    cpu_time(12,8,speed>=0x600u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_17E2E: lea, cmpi.w, bhs.s */
    if (speed<0x600u) cpu_time(12,4);                                               /* TONGARA-EXTRAS: 68000 time: lea, add.b */
    if (speed<0x600u) {a1=S3KS_ROM_ANIKNUCKLES00;row=(uint8_t)(row+row);}
    row=(uint8_t)(row+row);
    uint8_t f;TRY(rom8(m,a1+1u+o[ANIM_FRAME],&f));
    cpu_time(4,4,4,12,14,8,f==0xffu?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_17E42: add.b, move.b, moveq, move.b, move.b, cmpi.b, bne.s */
    if (f==0xffu) cpu_time(16,12);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(12,16,16,expired?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_17E60: move.b, add.b, subq.b, bpl.s */
    if (!expired) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
    if (f==0xffu) {o[ANIM_FRAME]=0;TRY(rom8(m,a1+1u,&f));}
    o[FRAME]=(uint8_t)(f+row);                                                 /* loc_17E60 */
    o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
    if (!(o[ANIM_TIMER]&0x80u)) return S3K_OK;
    cpu_time(4,8,((uint16_t)(0x800u-speed)&0x8000u)?8:10);                          /* TONGARA-EXTRAS: 68000 time: neg.w, addi.w, bpl.s */
    if ((uint16_t)(0x800u-speed)&0x8000u) cpu_time(4);                              /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(22,12,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: lsr.w, move.b, addq.b, rts */
    uint16_t t=(uint16_t)(0x800u-speed);if (t&0x8000u) t=0;
    o[ANIM_TIMER]=(uint8_t)(t>>8);o[ANIM_FRAME]=(uint8_t)(o[ANIM_FRAME]+1u);return S3K_OK;
}
/* ---- Obj_Sonic_RotatingSlotBonus ----------------------------------------------------------------------- */
/* sub_4BD5A helper sub_4BDA2: solidity of one layout cell (t) whose address after the read is a1 */
static void cell_reaction(S3kMemory *m,uint32_t a0,uint8_t t,uint32_t a1,uint8_t *d5) {
    cpu_time(t?8:10);                                                               /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (t) {                                                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,t==8u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (t!=8u) cpu_time(8,t<0x10u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (!t || t==8u || t>=0x10u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if (!t || t==8u || t>=0x10u) return;                                       /* beq / cmpi.b #8 / cmpi.b #$10,blo */
    uint8_t *o=ob(m,a0);
    cpu_time(8,t==7u?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (t!=7u) {                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,t>=9u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if (t<9u) cpu_time(12,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.l */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    if (t!=7u && t<9u) {o[0x30]=t;p32(o,0x32,a1);}                             /* loc_4BDB2 */
    *d5=0xffu;                                                                 /* loc_4BDC6 */
}
/* sub_4BD5A: probe the four layout cells under (d3 = x long, d2 = y long); returns d5 != 0 when blocked */
static int probe(S3kMemory *m,uint32_t a0,uint32_t d2,uint32_t d3) {
    uint32_t a1=LAYOUT;
    uint16_t y=(uint16_t)((d2>>16)+0x44u),x=(uint16_t)((d3>>16)+0x14u);
    cpu_time(12,4,4,4,4,8);                                                         /* TONGARA-EXTRAS: 68000 time: lea, moveq, swap, move.w, swap, addi.w */
    cpu_divu(y,0x18,4);                                                             /* TONGARA-EXTRAS: 68000 time: divu.w */
    cpu_mulu(0x80,4);                                                               /* TONGARA-EXTRAS: 68000 time: mulu.w */
    cpu_time(8,4,4,4,4,8);                                                          /* TONGARA-EXTRAS: 68000 time: adda.l, moveq, swap, move.w, swap, addi.w */
    cpu_divu(x,0x18,4);                                                             /* TONGARA-EXTRAS: 68000 time: divu.w */
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: adda.w, moveq */
    a1+=(uint32_t)(y/0x18u)*0x80u;a1+=(uint32_t)(int32_t)(int16_t)(x/0x18u);
    uint8_t d5=0,t;
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: move.b, bsr.s sub_4BDA2 */
    t=*RAM(m,a1);a1++;cell_reaction(m,a0,t,a1,&d5);
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: move.b, bsr.s sub_4BDA2 */
    t=*RAM(m,a1);a1++;cell_reaction(m,a0,t,a1,&d5);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: adda.w */
    a1+=0x7eu;
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: move.b, bsr.s sub_4BDA2 */
    t=*RAM(m,a1);a1++;cell_reaction(m,a0,t,a1,&d5);
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: move.b, bsr.s sub_4BDA2 */
    t=*RAM(m,a1);a1++;cell_reaction(m,a0,t,a1,&d5);
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, rts */
    return d5!=0;
}
/* sub_4BBF4: camera follows the player */
static void follow(S3kMemory *m,uint32_t a0) {
    uint8_t *o=ob(m,a0);
    uint16_t d2=w16(o,Y),d3=w16(o,X),d0=ram16(m,S3KS_RAM_CAMERA_X);
    cpu_time(12,12,12,8,d3<0xa0u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, subi.w, bcs.s */
    if (d3>=0xa0u) cpu_time(4,16);                                                  /* TONGARA-EXTRAS: 68000 time: sub.w, sub.w */
    cpu_time(12,8,d2<0x70u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, bcs.s */
    if (d2>=0x70u) cpu_time(4,16);                                                  /* TONGARA-EXTRAS: 68000 time: sub.w, sub.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (d3>=0xa0u) {d3=(uint16_t)(d3-0xa0u);d0=(uint16_t)(d0-d3);put16(m,S3KS_RAM_CAMERA_X,(uint16_t)(ram16(m,S3KS_RAM_CAMERA_X)-d0));}
    d0=ram16(m,S3KS_RAM_CAMERA_Y);
    if (d2>=0x70u) {d2=(uint16_t)(d2-0x70u);d0=(uint16_t)(d0-d2);put16(m,S3KS_RAM_CAMERA_Y,(uint16_t)(ram16(m,S3KS_RAM_CAMERA_Y)-d0));}
}
/* sub_4B99E: Animate_Sonic / Animate_Tails / Animate_Knuckles by character_id */
static S3kResult animate(S3kMemory *m,uint32_t a0) {
    uint8_t c=ob(m,a0)[CHARID];
    cpu_time(12,c?10:8);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, bne.s */
    if (c) cpu_time(8,c==1u?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Animate_Sonic, Animate_Tails or Animate_Knuckles */
    if (!c) return s3k_sonic_animate(m,a0);
    if (c==1u) return s3k_tails_animate(m,a0);
    return s3k_bonus_s_animate_knuckles(m,a0);
}
/* loc_4B97C: animation, DPLC, camera and display */
static S3kResult player_finish(S3kMemory *m,uint32_t a0) {
    ob(m,a0)[ANIM]=2;
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, bsr.s sub_4B99E */
    TRY(animate(m,a0));
    cpu_time(8,4,12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.b, jsr Perform_Player_DPLC */
    TRY(s3k_perform_player_dplc(m,S3KS_RAM_PLAYER_1,ob(m,S3KS_RAM_PLAYER_1)[FRAME]));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4BBF4 */
    follow(m,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* sub_4BB54 / sub_4BB84: steer left / right */
static void steer_left(S3kMemory *m,uint32_t a0) {
    uint8_t *o=ob(m,a0);o[STATUS]|=1u;
    uint16_t d0=w16(o,GVEL);
    cpu_time(20,12,d0?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bset, move.w, beq.s */
    if (d0) {                                                                       /* TONGARA-EXTRAS: 68000 time */
        cpu_time((d0&0x8000u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if (!(d0&0x8000u)) {                                                        /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,d0<0x40u?8:10);                                              /* TONGARA-EXTRAS: 68000 time: subi.w, bcc.s */
            if (d0<0x40u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: nop */
            cpu_time(12,16);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (!d0 || (d0&0x8000u)) {                                                 /* loc_4BB62 */
        d0=(uint16_t)(d0-0xcu);
        cpu_time(8,8,(int16_t)d0>-0x800?10:8);                                      /* TONGARA-EXTRAS: 68000 time: subi.w, cmpi.w, bgt.s */
        if ((int16_t)d0<=-0x800) cpu_time(8);                                       /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        if ((int16_t)d0<=-0x800) d0=(uint16_t)-0x800;
    } else d0=(uint16_t)(d0-0x40u);                                            /* loc_4BB76 */
    p16(o,GVEL,d0);
}
static void steer_right(S3kMemory *m,uint32_t a0) {
    uint8_t *o=ob(m,a0);o[STATUS]&=(uint8_t)~1u;
    uint16_t d0=w16(o,GVEL);
    cpu_time(20,12,(d0&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: bclr, move.w, bmi.s */
    if (d0&0x8000u) {                                                               /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,(uint32_t)d0+0x40u>0xffffu?8:10);                                /* TONGARA-EXTRAS: 68000 time: addi.w, bcc.s */
        if ((uint32_t)d0+0x40u>0xffffu) cpu_time(4);                                /* TONGARA-EXTRAS: 68000 time: nop */
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (!(d0&0x8000u)) {
        d0=(uint16_t)(d0+0xcu);
        cpu_time(8,8,(int16_t)d0<0x800?10:8);                                       /* TONGARA-EXTRAS: 68000 time: addi.w, cmpi.w, blt.s */
        if ((int16_t)d0>=0x800) cpu_time(8);                                        /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,10,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, bra.s, rts */
        if ((int16_t)d0>=0x800) d0=0x800;
    } else d0=(uint16_t)(d0+0x40u);                                            /* loc_4BBA4 */
    p16(o,GVEL,d0);
}
/* sub_4BABC: ground movement */
static S3kResult ground_move(S3kMemory *m,uint32_t a0) {
    uint8_t *o=ob(m,a0);uint8_t held=*RAM(m,S3KS_RAM_CTRL_1_LOGICAL);
    cpu_time(16,(held&4u)?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (held&4u) cpu_time(18);                                                      /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4BB54 */
    if (held&4u) steer_left(m,a0);
    cpu_time(16,(held&8u)?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (held&8u) cpu_time(18);                                                      /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4BB84 */
    if (held&8u) steer_right(m,a0);
    cpu_time(12,8,(*RAM(m,S3KS_RAM_CTRL_1_LOGICAL)&0xcu)?10:8);                     /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (!(*RAM(m,S3KS_RAM_CTRL_1_LOGICAL)&0xcu)) {
        uint16_t d0=w16(o,GVEL);
        cpu_time(12,d0?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if (d0) {                                                                   /* TONGARA-EXTRAS: 68000 time */
            cpu_time((d0&0x8000u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: bmi.s */
            if (!(d0&0x8000u)) {                                                    /* TONGARA-EXTRAS: 68000 time */
                cpu_time(8,d0<0xcu?8:10);                                           /* TONGARA-EXTRAS: 68000 time: subi.w, bcc.s */
                if (d0<0xcu) cpu_time(8);                                           /* TONGARA-EXTRAS: 68000 time: move.w */
                cpu_time(12,10);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (d0&0x8000u) {                                                           /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,(uint32_t)d0+0xcu>0xffffu?8:10);                             /* TONGARA-EXTRAS: 68000 time: addi.w, bcc.s */
            if ((uint32_t)d0+0xcu>0xffffu) cpu_time(8);                             /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (d0) {
            if (!(d0&0x8000u)) {uint32_t r=(uint32_t)d0-0xcu;d0=(r&0x10000u)?0u:(uint16_t)r;}   /* subi.w #$C / bcc */
            else {uint32_t r=(uint32_t)d0+0xcu;d0=(r&0x10000u)?0u:(uint16_t)r;}
            p16(o,GVEL,d0);
        }
    }
    int16_t sn,cs;
    cpu_time(12,8,8,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, andi.b, neg.b, jsr GetSineCosine */
    TRY(sincos(m,(uint16_t)(uint8_t)(0u-((*RAM(m,S3KS_RAM_STAT_TABLE)+0x20u)&0xc0u)),&sn,&cs));
    int32_t gv=(int16_t)w16(o,GVEL);
    cpu_muls((int16_t)gv,8);                                                        /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24);                                                                   /* TONGARA-EXTRAS: 68000 time: add.l */
    cpu_muls((int16_t)gv,8);                                                        /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24);                                                                   /* TONGARA-EXTRAS: 68000 time: add.l */
    cpu_movem_l(2,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(16,16,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.l, bsr.w sub_4BD5A */
    int32_t d1=(int32_t)cs*gv,d0=(int32_t)sn*gv;
    p32(o,X,w32(o,X)+(uint32_t)d1);p32(o,Y,w32(o,Y)+(uint32_t)d0);
    int blocked=probe(m,a0,w32(o,Y),w32(o,X));
    cpu_time(blocked?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: beq.s */
    cpu_movem_l(2,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    if (blocked) cpu_time(24,24,16,16);                                             /* TONGARA-EXTRAS: 68000 time: sub.l, sub.l, move.w, rts */
    else cpu_time(16);                                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (blocked) {
        p32(o,X,w32(o,X)-(uint32_t)d1);p32(o,Y,w32(o,Y)-(uint32_t)d0);p16(o,GVEL,0);
    }
    return S3K_OK;
}
/* sub_4BBB2: jump */
static S3kResult jump(S3kMemory *m,uint32_t a0,Host *h) {
    cpu_time(12,8,(*RAM(m,S3KS_RAM_CTRL_1_PRESSED_LOGICAL)&0x70u)?8:10);            /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
    if (!(*RAM(m,S3KS_RAM_CTRL_1_PRESSED_LOGICAL)&0x70u)) cpu_time(16);             /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(*RAM(m,S3KS_RAM_CTRL_1_PRESSED_LOGICAL)&0x70u)) return S3K_OK;
    int16_t sn,cs;
    cpu_time(12,8,4,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, neg.b, subi.b, jsr GetSineCosine */
    TRY(sincos(m,(uint16_t)(uint8_t)(0u-(*RAM(m,S3KS_RAM_STAT_TABLE)&0xfcu)-0x40u),&sn,&cs));
    cpu_muls(0x680,4);                                                              /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12);                                                                /* TONGARA-EXTRAS: 68000 time: asr.l, move.w */
    cpu_muls(0x680,4);                                                              /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12,20,4,20);                                                        /* TONGARA-EXTRAS: 68000 time: asr.l, move.w, bset, moveq, jsr Play_SFX */
    uint8_t *o=ob(m,a0);
    p16(o,XVEL,(uint16_t)asr32((int32_t)cs*0x680,8));
    p16(o,YVEL,(uint16_t)asr32((int32_t)sn*0x680,8));
    o[STATUS]|=2u;
    TRY(s3k_play_sfx(m,0x62,h->bus,h->user));                                  /* sfx_Jump */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* sub_4BCB0: air movement and collision with the rotating layout */
static S3kResult air_move(S3kMemory *m,uint32_t a0) {
    uint8_t *o=ob(m,a0);uint32_t d2=w32(o,Y),d3=w32(o,X);
    cpu_time(16,16,12,8,20);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.b, andi.b, jsr GetSineCosine */
    int16_t sn,cs;TRY(sincos(m,*RAM(m,S3KS_RAM_STAT_TABLE)&0xfcu,&sn,&cs));
    cpu_time(12,4,24);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, ext.l, asl.l */
    cpu_muls(0x2a,4);                                                               /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(8,12,4,24);                                                            /* TONGARA-EXTRAS: 68000 time: add.l, move.w, ext.l, asl.l */
    cpu_muls(0x2a,4);                                                               /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(8,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: add.l, add.l, bsr.w sub_4BD5A */
    int32_t d0=(int32_t)sn*0x2a+(int32_t)((uint32_t)(int32_t)(int16_t)w16(o,XVEL)<<8);
    int32_t d1=(int32_t)cs*0x2a+(int32_t)((uint32_t)(int32_t)(int16_t)w16(o,YVEL)<<8);
    d3+=(uint32_t)d0;
    int hit=probe(m,a0,d2,d3);
    if (hit) {                                                   /* sideways hit */
        cpu_time(8,8,4,12,20,16,8,18);                                              /* TONGARA-EXTRAS: 68000 time: beq.s, sub.l, moveq, move.w, bclr, move.b, add.l, bsr.w sub_4BD5A */
        d3-=(uint32_t)d0;d0=0;p16(o,XVEL,0);
        o[STATUS]&=(uint8_t)~2u;o[0x3a]=4;
        d2+=(uint32_t)d1;
        int hit2=probe(m,a0,d2,d3);
        cpu_time(hit2?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: beq.s */
        if (hit2) cpu_time(8,4,12,16);                                              /* TONGARA-EXTRAS: 68000 time: sub.l, moveq, move.w, rts */
        if (!hit2) goto loc_4bd2c;
        d2-=(uint32_t)d1;d1=0;p16(o,YVEL,0);return S3K_OK;
    }
    cpu_time(10,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: beq.s, add.l, bsr.w sub_4BD5A */
    d2+=(uint32_t)d1;                                                          /* loc_4BD10 */
    int hit3=probe(m,a0,d2,d3);
    cpu_time(hit3?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (!hit3) {                                                  /* loc_4BD3A */
        cpu_time(24,24,12,12,12,o[0x3a]?10:8);                                      /* TONGARA-EXTRAS: 68000 time: asr.l, asr.l, move.w, move.w, tst.b, bne.s */
        if (!o[0x3a]) cpu_time(20,16);                                              /* TONGARA-EXTRAS: 68000 time: bset, rts */
        else cpu_time(16,16);                                                       /* TONGARA-EXTRAS: 68000 time: subq.b, rts */
        p16(o,XVEL,(uint16_t)asr32(d0,8));p16(o,YVEL,(uint16_t)asr32(d1,8));
        if (!o[0x3a]) o[STATUS]|=2u; else o[0x3a]=(uint8_t)(o[0x3a]-1u);
        return S3K_OK;
    }
    cpu_time(8,4,12,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: sub.l, moveq, move.w, bclr, move.b */
    d2-=(uint32_t)d1;d1=0;p16(o,YVEL,0);o[STATUS]&=(uint8_t)~2u;o[0x3a]=4;
loc_4bd2c:
    cpu_time(24,24,12,12,16);                                                       /* TONGARA-EXTRAS: 68000 time: asr.l, asr.l, move.w, move.w, rts */
    p16(o,XVEL,(uint16_t)asr32(d0,8));p16(o,YVEL,(uint16_t)asr32(d1,8));
    return S3K_OK;
}
/* sub_4BDCA: the cell under the player: rings are collected */
static S3kResult pickup(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=ob(m,a0);
    uint32_t a1=LAYOUT+(uint32_t)((uint16_t)(w16(o,Y)+0x50u)/0x18u)*0x80u;
    a1+=(uint32_t)(int32_t)(int16_t)((uint16_t)(w16(o,X)+0x20u)/0x18u);
    cpu_time(12,4,12,8);                                                            /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.w, addi.w */
    cpu_divu((uint16_t)(w16(o,Y)+0x50u),0x18,4);                                    /* TONGARA-EXTRAS: 68000 time: divu.w */
    cpu_mulu(0x80,4);                                                               /* TONGARA-EXTRAS: 68000 time: mulu.w */
    cpu_time(8,4,12,8);                                                             /* TONGARA-EXTRAS: 68000 time: adda.l, moveq, move.w, addi.w */
    cpu_divu((uint16_t)(w16(o,X)+0x20u),0x18,4);                                    /* TONGARA-EXTRAS: 68000 time: divu.w */
    cpu_time(8,8,*RAM(m,a1)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: adda.w, move.b, bne.s */
    if (!*RAM(m,a1)) {                                                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,16);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    } else {                                                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,*RAM(m,a1)!=8u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (*RAM(m,a1)!=8u) cpu_time(4,16);                                         /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (*RAM(m,a1)!=8u) return S3K_OK;                                         /* only the ring tile reacts here */
    uint32_t slot;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4B57C */
    if (find_effect(m,&slot)) {*RAM(m,slot)=1;put32(m,slot+4u,a1);}
    cpu_time(slot!=EFFECTS+0x100u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (slot!=EFFECTS+0x100u) cpu_time(12,16);                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.l */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr GiveRing */
    TRY(s3k_give_ring(m,h->bus,h->user));
    cpu_time(16,ram16(m,S3KS_RAM_RING_COUNT)<50u?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (ram16(m,S3KS_RAM_RING_COUNT)>=50u) {                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20,(*RAM(m,S3KS_RAM_EXTRA_LIFE_FLAGS)&1u)?10:8);                   /* TONGARA-EXTRAS: 68000 time: bset, bne.s */
        if (!(*RAM(m,S3KS_RAM_EXTRA_LIFE_FLAGS)&1u)) cpu_time(16,4,20);             /* TONGARA-EXTRAS: 68000 time: addq.b, moveq, jsr Play_Music */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (ram16(m,S3KS_RAM_RING_COUNT)>=50u) {
        uint8_t *f=RAM(m,S3KS_RAM_EXTRA_LIFE_FLAGS);
        if (!(*f&1u)) {
            *f|=1u;uint8_t *c=RAM(m,S3KS_RAM_CONTINUE_COUNT);*c=(uint8_t)(*c+1u);
            TRY(s3k_play_music(m,0xac,h->bus,h->user));                        /* sfx_Continue via Play_Music */
        }
    }
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    return S3K_OK;
}
/* sub_4BE3A: reaction to the solid cell recorded in $30(a0) */
static S3kResult react(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=ob(m,a0);uint8_t t=o[0x30];
    cpu_time(12,t?10:8);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, bne.s */
    if (!t) {                                                                  /* timers run down to zero */
        cpu_time(16,((uint8_t)(o[0x36]-1u)&0x80u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
        if ((uint8_t)(o[0x36]-1u)&0x80u) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: move.b */
        o[0x36]=(uint8_t)(o[0x36]-1u);if (o[0x36]&0x80u) o[0x36]=0;
        cpu_time(16,((uint8_t)(o[0x37]-1u)&0x80u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
        if ((uint8_t)(o[0x37]-1u)&0x80u) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        o[0x37]=(uint8_t)(o[0x37]-1u);if (o[0x37]&0x80u) o[0x37]=0;
        return S3K_OK;
    }
    uint32_t slot;
    cpu_time(8,t==5u?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (t==5u) {                                                               /* bumper */
        cpu_time(16,16,4,8);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, subi.l, move.w, andi.w */
        cpu_mulu(0x18,4);                                                           /* TONGARA-EXTRAS: 68000 time: mulu.w */
        cpu_time(8,20,8);                                                           /* TONGARA-EXTRAS: 68000 time: subi.w, lsr.w, andi.w */
        cpu_mulu(0x18,4);                                                           /* TONGARA-EXTRAS: 68000 time: mulu.w */
        cpu_time(8,12,12,20);                                                       /* TONGARA-EXTRAS: 68000 time: subi.w, sub.w, sub.w, jsr GetArcTan */
        uint32_t d1=w32(o,0x32)+0xcfffu;uint16_t d2=(uint16_t)d1;
        uint16_t d1w=(uint16_t)(((d1&0x7fu)*0x18u)-0x14u);
        uint16_t d2w=(uint16_t)((((d2>>7)&0x7fu)*0x18u)-0x44u);
        d1w=(uint16_t)(d1w-w16(o,X));d2w=(uint16_t)(d2w-w16(o,Y));
        uint16_t angle;TRY(s3k_arctan(&m->rom,d1w,d2w,&angle));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr GetSineCosine */
        int16_t sn,cs;TRY(sincos(m,angle,&sn,&cs));
        cpu_muls(-0x700,4);                                                         /* TONGARA-EXTRAS: 68000 time: muls.w */
        cpu_time(24,12);                                                            /* TONGARA-EXTRAS: 68000 time: asr.l, move.w */
        cpu_muls(-0x700,4);                                                         /* TONGARA-EXTRAS: 68000 time: muls.w */
        cpu_time(24,12,20,18);                                                      /* TONGARA-EXTRAS: 68000 time: asr.l, move.w, bset, bsr.w sub_4B57C */
        p16(o,XVEL,(uint16_t)asr32((int32_t)cs*-0x700,8));
        p16(o,YVEL,(uint16_t)asr32((int32_t)sn*-0x700,8));
        o[STATUS]|=2u;
        if (find_effect(m,&slot)) {*RAM(m,slot)=2;put32(m,slot+4u,w32(o,0x32)-1u);}
        cpu_time(slot!=EFFECTS+0x100u?8:10);                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (slot!=EFFECTS+0x100u) cpu_time(12,16,8,16);                             /* TONGARA-EXTRAS: 68000 time: move.b, move.l, subq.l, move.l */
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jmp Play_SFX */
        return s3k_play_sfx(m,0xaa,h->bus,h->user);                            /* sfx_Bumper */
    }
    cpu_time(8,t==4u?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (t==4u) {                                                               /* goal */
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: addq.b, moveq, jsr Play_SFX */
        o[ROUTINE]=(uint8_t)(o[ROUTINE]+2u);
        TRY(s3k_play_sfx(m,0x6a,h->bus,h->user));                              /* sfx_Goal */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    }
    cpu_time(8,t==6u?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (t==6u) {                                                               /* launcher */
        cpu_time(12,o[0x37]?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
        if (o[0x37]) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if (o[0x37]) return S3K_OK;
        cpu_time(16,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w sub_4B57C */
        o[0x37]=0x1e;
        if (find_effect(m,&slot)) {*RAM(m,slot)=4;put32(m,slot+4u,w32(o,0x32)-1u);}
        cpu_time(slot!=EFFECTS+0x100u?8:10);                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (slot!=EFFECTS+0x100u) cpu_time(12,16,8,16);                             /* TONGARA-EXTRAS: 68000 time: move.b, move.l, subq.l, move.l */
        cpu_time(16,4,12);                                                          /* TONGARA-EXTRAS: 68000 time: neg.w, moveq, jmp Play_SFX */
        put16(m,S3KS_RAM_SSTAGE_INDEX_1,(uint16_t)(0u-ram16(m,S3KS_RAM_SSTAGE_INDEX_1)));
        return s3k_play_sfx(m,0xad,h->bus,h->user);                            /* sfx_LaunchGo */
    }
    cpu_time(8,t==1u?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (t!=1u) {                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,t==2u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (t!=2u) {                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,t==3u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
            if (t!=3u) cpu_time(8,10,16);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s, rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (t>=1u && t<=3u) cpu_time(18);                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4B57C */
    if (t>=1u && t<=4u) {                                                      /* colored walls (flippers) */
        if (find_effect(m,&slot)) {
            *RAM(m,slot)=3;uint32_t a1=w32(o,0x32)-1u;put32(m,slot+4u,a1);
            uint8_t d0=(uint8_t)(*RAM(m,a1)+1u);
            cpu_time(8,12,16,8,16,8,4,8,d0<=4u?10:8);                               /* TONGARA-EXTRAS: 68000 time: bne.s, move.b, movea.l, subq.l, move.l, move.b, addq.b, cmpi.b, bls.s */
            if (d0>4u) cpu_time(4,8);                                               /* TONGARA-EXTRAS: 68000 time: clr.b, move.b */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.b */
            if (d0>4u) d0=4u;
            *RAM(m,slot+4u)=d0;
        }
        if (slot==EFFECTS+0x100u) cpu_time(10);                                     /* TONGARA-EXTRAS: 68000 time: bne.s */
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jmp Play_SFX */
        return s3k_play_sfx(m,0xae,h->bus,h->user);                            /* sfx_Flipper */
    }
    return S3K_OK;
}
static void move_sprite2(S3kMemory *m,uint32_t a) {
    uint8_t *p=RAM(m,a);S3kObject o;memcpy(o.bytes,p,sizeof o.bytes);s3k_move_sprite2(&o);memcpy(p,o.bytes,sizeof o.bytes);
}
/* loc_4BC54: exit fade, then restart the level */
static S3kResult exit_fade(S3kMemory *m,uint32_t a0) {
    uint8_t *o=ob(m,a0);
    uint16_t d=(uint16_t)(ram16(m,S3KS_RAM_PAL_FADE_DELAY)-1u);put16(m,S3KS_RAM_PAL_FADE_DELAY,d);
    cpu_time(16,(d&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (d&0x8000u) cpu_time(16,12,20);                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.l, jsr Pal_ToBlack */
    if (d&0x8000u) {put16(m,S3KS_RAM_PAL_FADE_DELAY,2);TRY(s3k_pal_step(m,S3K_FADE_TO_BLACK));}   /* Pal_ToBlack */
    if (d&0x8000u) cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: movea.l */
    put16(m,S3KS_RAM_SSTAGE_INDEX_1,(uint16_t)(ram16(m,S3KS_RAM_SSTAGE_INDEX_1)+0x40u));    /* loc_4BC6A */
    put16(m,S3KS_RAM_STAT_TABLE,(uint16_t)(ram16(m,S3KS_RAM_STAT_TABLE)+ram16(m,S3KS_RAM_SSTAGE_INDEX_1)));
    uint16_t t=(uint16_t)(w16(o,CHARID)-1u);p16(o,CHARID,t);
    cpu_time(20,12,12,12,16,t?10:8);                                                /* TONGARA-EXTRAS: 68000 time: addi.w, move.w, add.w, move.w, subq.w, bne.s */
    if (!t) cpu_time(20,20,20,16,16,20,20);                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.b, move.b, move.b, move.w, move.b */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_4B97C */
    if (!t) {
        put16(m,S3KS_RAM_ZONE_AND_ACT,ram16(m,S3KS_RAM_SAVED_ZONE_AND_ACT));
        put16(m,S3KS_RAM_APPARENT_ZONE,ram16(m,S3KS_RAM_SAVED_APPARENT_ZONE));
        *RAM(m,S3KS_RAM_LAST_STAR_POST)=*RAM(m,S3KS_RAM_SAVED_LAST_STAR_POST);
        *RAM(m,S3KS_RAM_SPECIAL_BONUS_ENTRY)=0;*RAM(m,S3KS_RAM_RESTART_LEVEL)=1;
        put16(m,S3KS_RAM_SAVED_RING_COUNT,ram16(m,S3KS_RAM_RING_COUNT));
        *RAM(m,S3KS_RAM_SAVED_EXTRA_LIFE_FLAGS)=*RAM(m,S3KS_RAM_EXTRA_LIFE_FLAGS);
    }
    return player_finish(m,a0);                                                /* loc_4BCAC */
}
/* Obj_Sonic_RotatingSlotBonus (code address S3KS_ROM_OBJ_PLAYER) and its routine 0/2/4 */
static S3kResult player_routines(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=ob(m,a0);
    memcpy(RAM(m,S3KS_RAM_CTRL_1_LOGICAL),RAM(m,S3KS_RAM_CTRL_1),2);
    cpu_time(20,12,ram16(m,S3KS_RAM_DEBUG_PLACEMENT)?8:10);                         /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, beq.s */
    if (ram16(m,S3KS_RAM_DEBUG_PLACEMENT)) cpu_time(20);                            /* TONGARA-EXTRAS: 68000 time: jsr DebugMode */
    if (ram16(m,S3KS_RAM_DEBUG_PLACEMENT)) {TRY(s3k_debug_mode(m,a0,h->bus,h->user));   /* jsr DebugMode; bra.w sub_4BBF4 */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w sub_4BBF4 */
        follow(m,a0);return S3K_OK;}
    uint8_t routine=o[ROUTINE];
    if (routine>4u || (routine&1u)) return S3K_UNMAPPED;
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    if (routine==0u) {                                                         /* loc_4B9CE */
        o[ROUTINE]=2;o[YRAD]=0xe;o[XRAD]=7;
        uint16_t mode=ram16(m,S3KS_RAM_PLAYER_MODE);
        cpu_time(16,16,16,12,4,mode?10:8);                                          /* TONGARA-EXTRAS: 68000 time: addq.b, move.b, move.b, move.w, subq.w, bcc.s */
        if (!mode) cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(12,10,30,16,16,16,16,20,20,16,mode==2u?8:10);                      /* TONGARA-EXTRAS: 68000 time: move.b, lsl.w, move.l, move.w, move.b, move.w, move.b, bset, bset, cmpi.w, bne.s */
        if (mode==2u) cpu_time(16,24,12);                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.w */
        cpu_time(16,16,20,20,16);                                                   /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, move.w, move.b, move.b */
        int d0=(int)mode-1;if (d0<0) d0=0;                                     /* subq.w #1 / bcc */
        o[CHARID]=(uint8_t)d0;
        if ((unsigned)d0>2u) return S3K_UNMAPPED;
        static const uint32_t maps[3]={S3KS_ROM_MAP_SONIC,S3KS_ROM_MAP_TAILS,S3KS_ROM_MAP_KNUCKLES};
        p32(o,MAP,maps[d0]);p16(o,ART,S3KS_ART_PLAYER_1);o[RENDER]=4;p16(o,PRIORITY,0x100);o[ANIM]=2;
        o[STATUS]|=0x04u;o[STATUS]|=0x02u;                                     /* Status_Roll, Status_InAir */
        if (mode==2u) {
            p16(o,ART,S3KS_ART_PLAYER_2);
            put32(m,S3KS_RAM_TAILS_TAILS,S3KS_ROM_OBJ_TAILS_TAIL);put16(m,S3KS_RAM_TAILS_TAILS+0x30u,(uint16_t)a0);
        }
        put16(m,S3KS_RAM_STAT_TABLE,0);put16(m,S3KS_RAM_SSTAGE_INDEX_1,0x40);  /* loc_4BA32 */
        put16(m,S3KS_RAM_RING_COUNT,ram16(m,S3KS_RAM_SAVED_RING_COUNT));
        *RAM(m,S3KS_RAM_EXTRA_LIFE_FLAGS)=*RAM(m,S3KS_RAM_SAVED_EXTRA_LIFE_FLAGS);
        *RAM(m,S3KS_RAM_UPDATE_HUD_RING)=1;routine=2;
    }
    if (routine==2u) {                                                         /* loc_4BA4E */
        int flag=ram16(m,S3KS_RAM_DEBUG_MODE_FLAG)!=0,pressed=(*RAM(m,S3KS_RAM_CTRL_1_PRESSED)&0x10u)!=0; /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,flag?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (flag) {                                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,pressed?8:10);                                              /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if (pressed) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,12,o[OBJCTRL]?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.b, tst.b, bne.s */
        if (o[OBJCTRL]) cpu_time(12,14,12,12,16);                                   /* TONGARA-EXTRAS: 68000 time: move.w, asl.w, add.w, move.w, rts */
        else cpu_time(4,12,8,14,14);                                                /* TONGARA-EXTRAS: 68000 time: moveq, move.b, andi.w, move.w, jmp */
        if (ram16(m,S3KS_RAM_DEBUG_MODE_FLAG) && (*RAM(m,S3KS_RAM_CTRL_1_PRESSED)&0x10u)) put16(m,S3KS_RAM_DEBUG_PLACEMENT,1);
        o[0x30]=0;                                                             /* loc_4BA62 */
        if (o[OBJCTRL]) {                                                      /* loc_4BA80 */
            put16(m,S3KS_RAM_STAT_TABLE,(uint16_t)((ram16(m,S3KS_RAM_SSTAGE_INDEX_1)<<4)+ram16(m,S3KS_RAM_STAT_TABLE)));
            return S3K_OK;                                                     /* rts: no loc_4B97C */
        }
        if (!(o[STATUS]&2u)) cpu_time(18);                                          /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4BBB2 */
        if (!(o[STATUS]&2u)) TRY(jump(m,a0,h));                                /* loc_4BA94 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4BABC */
        TRY(ground_move(m,a0));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4BCB0 */
        TRY(air_move(m,a0));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4BDCA */
        TRY(pickup(m,a0,h));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4BE3A */
        TRY(react(m,a0,h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12,12,12,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, rts */
        put16(m,S3KS_RAM_STAT_TABLE,(uint16_t)(ram16(m,S3KS_RAM_STAT_TABLE)+ram16(m,S3KS_RAM_SSTAGE_INDEX_1)));
        return S3K_OK;
    }
    /* routine 4: loc_4BC1E */
    uint16_t idx=(uint16_t)(ram16(m,S3KS_RAM_SSTAGE_INDEX_1)+0x40u);put16(m,S3KS_RAM_SSTAGE_INDEX_1,idx);
    cpu_time(20,16,idx==0x1800u?8:10);                                              /* TONGARA-EXTRAS: 68000 time: addi.w, cmpi.w, bne.s */
    if (idx==0x1800u) cpu_time(16,16,20,16,16);                                     /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, move.l, move.w, st */
    cpu_time(12,12,12,16);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, rts */
    if (idx==0x1800u) {
        put16(m,S3KS_RAM_PALETTE_FADE_INFO,0x3f);put16(m,S3KS_RAM_PAL_FADE_DELAY,0);
        put32(m,a0,S3KS_ROM_LOC_4BC54);p16(o,CHARID,60);*RAM(m,S3KS_RAM_PALETTE_CYCLE_COUNTERS)=0xff;
    }
    put16(m,S3KS_RAM_STAT_TABLE,(uint16_t)(ram16(m,S3KS_RAM_STAT_TABLE)+ram16(m,S3KS_RAM_SSTAGE_INDEX_1)));
    return S3K_OK;
}
/* ---- Bonus Cage (unused), Obj_SlotSpike, Obj_SlotRing ------------------------------------------------- */
/* shared child set-up of loc_4C0AA / loc_4C172: position on the circle around the cage, link to the counter at $30(a0) */
static S3kResult spawn_child(S3kMemory *m,uint32_t a0,uint32_t code,uint32_t map,uint16_t art,uint8_t width,uint16_t prio,
                             uint16_t life,uint16_t step,int *spawned) {
    uint32_t a1;uint16_t counter;int found;
    *spawned=0;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    TRY(s3k_allocate_object(m,&a1,&counter,&found));
    cpu_time(found?12:10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.w */
    if (found) cpu_time(20,24,16,16,16,16,16,20,20,20,20,12,20);                    /* TONGARA-EXTRAS: 68000 time: move.l to jsr GetSineCosine */
    if (!found) return S3K_OK;                                                 /* bne -> caller's exit */
    uint8_t *o=ob(m,a0),*c=ob(m,a1);
    p32(c,0,code);p32(c,MAP,map);p16(c,ART,art);c[RENDER]=4;c[WIDTH]=width;p16(c,PRIORITY,prio);p16(c,0x40,life);
    p16(c,0x32,w16(o,0x32));p16(o,0x32,(uint16_t)(w16(o,0x32)+step));
    p16(c,0x3c,w16(o,X));p16(c,0x3e,w16(o,Y));
    int16_t sn,cs;TRY(sincos(m,w16(c,0x32),&sn,&cs));
    cpu_time(8,12,12,12,8,12,12,12,8,16,20,16,16);                                  /* TONGARA-EXTRAS: 68000 time: asr.w to subq.w */
    uint16_t d1=(uint16_t)((uint16_t)asr16(cs,1)+w16(c,0x3c));p16(c,0x34,d1);p16(c,X,d1);
    uint16_t d0=(uint16_t)((uint16_t)asr16(sn,1)+w16(c,0x3e));p16(c,0x38,d0);p16(c,Y,d0);
    p32(c,0x2e,a0+0x30u);p16(c,0x42,w16(o,0x42));
    p16(o,0x30,(uint16_t)(w16(o,0x30)+1u));
    *spawned=1;return S3K_OK;
}
/* loc_4C23E */
static void cage_release(S3kMemory *m,uint32_t a0,uint32_t a2) {
    cpu_time(16,12,12,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, move.w, clr.b, rts */
    p16(ob(m,a0),0x30,0);
    put16(m,a2,(uint16_t)(ram16(m,a2)+2u));put16(m,a2+2u,8);
    *RAM(m,S3KS_RAM_PALETTE_CYCLE_COUNTERS)=0;
}
/* loc_4C0AA: spawn spikes or rings while the reels have settled */
static S3kResult cage_spawn(S3kMemory *m,uint32_t a0,uint32_t a2,Host *h) {
    (void)h;
    uint8_t *o=ob(m,a0);int sp;
    uint16_t d0=ram16(m,S3KS_RAM_SSTAGE_RESULT_1+2u);
    cpu_time(12,(d0&0x8000u)?12:10);                                                /* TONGARA-EXTRAS: 68000 time: move.w, bpl.w */
    if (!(d0&0x8000u)) {                                                       /* loc_4C172 */
        int odd=(RAM(m,S3KS_RAM_LEVEL_FRAME_COUNTER)[1]&1u)!=0;                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(d0?12:10);                                                         /* TONGARA-EXTRAS: 68000 time: beq.w */
        if (d0) {                                                                   /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,odd?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: btst, beq.w */
            if (odd) cpu_time(16,w16(o,0x30)>=0x10u?10:12);                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w */
            if (!odd || w16(o,0x30)>=0x10u) cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (d0==0u) {                                                          /* loc_4C214 */
            cpu_time(12,w16(o,0x30)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
            if (w16(o,0x30)) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
            if (!w16(o,0x30)) cage_release(m,a0,a2);
            return S3K_OK;
        }
        if (!(RAM(m,S3KS_RAM_LEVEL_FRAME_COUNTER)[1]&1u)) return S3K_OK;
        if (w16(o,0x30)>=0x10u) return S3K_OK;
        TRY(spawn_child(m,a0,S3KS_ROM_OBJ_SLOTRING,S3KS_ROM_MAP_RING,(uint16_t)(S3KS_ART_RING|0x2000u),8,0x180,0x1a,0x89,&sp));
        if (!sp) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if (!sp) return S3K_OK;
        put16(m,S3KS_RAM_SSTAGE_RESULT_1+2u,(uint16_t)(d0-1u));
        cpu_time(12,w16(o,0x30)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (w16(o,0x30)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
        if (!w16(o,0x30)) cage_release(m,a0,a2);
        return S3K_OK;
    }
    cpu_time(12,(w16(o,0x2e)&0x8000u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (w16(o,0x2e)&0x8000u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.w */
    if (w16(o,0x2e)&0x8000u) p16(o,0x2e,0x64);
    cpu_time(12,w16(o,0x2e)?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
    if (w16(o,0x2e)) {
        int odd=(RAM(m,S3KS_RAM_LEVEL_FRAME_COUNTER)[1]&1u)!=0;                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,odd?12:10);                                                     /* TONGARA-EXTRAS: 68000 time: btst, beq.w */
        if (odd) cpu_time(16,w16(o,0x30)>=0x10u?10:12);                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w */
        if (!(RAM(m,S3KS_RAM_LEVEL_FRAME_COUNTER)[1]&1u)) goto idle;           /* loc_4C16C */
        if (w16(o,0x30)>=0x10u) goto idle;
        TRY(spawn_child(m,a0,S3KS_ROM_OBJ_SLOTSPIKE,S3KS_ROM_MAP_SLOTSPIKE,(uint16_t)((S3KS_ART_SLOTS_BLOCKS+0x155u)|0x2000u),0x10,0x200,0x1e,0x90,&sp));
        if (!sp) goto idle;
        p16(o,0x2e,(uint16_t)(w16(o,0x2e)-1u));
    }
    cpu_time(12,w16(o,0x30)?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
    if (!w16(o,0x30)) {cage_release(m,a0,a2);return S3K_OK;}                   /* loc_4C164 */
idle:
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: addq.w, rts */
    put16(m,S3KS_RAM_SSTAGE_INDEX_2,(uint16_t)(ram16(m,S3KS_RAM_SSTAGE_INDEX_2)+1u));
    return S3K_OK;
}
/* sub_4C014 */
static S3kResult cage_state(S3kMemory *m,uint32_t a0,Host *h) {
    uint32_t a2=a0+0x34u,a1=S3KS_RAM_PLAYER_1;
    uint8_t *o=ob(m,a0),*p=ob(m,a1);
    uint16_t s=ram16(m,a2);
    cpu_time(8,14,14);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jmp */
    if (s==0u) {                                                               /* loc_4C026 */
        int held=p[OBJCTRL]!=0,busy=ram16(m,S3KS_RAM_SSTAGE_RESULT_0)!=0;           /* TONGARA-EXTRAS: 68000 time */
        int far_x=(uint16_t)(w16(p,X)-w16(o,X)+0x18u)>=0x30u,far_y=(uint16_t)(w16(p,Y)-w16(o,Y)+0x18u)>=0x30u; /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,held?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!held) {                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,busy?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
            if (!busy) {                                                            /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,12,8,8,far_x?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
                if (!far_x) {                                                       /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(12,12,8,8,far_y?10:8);                                 /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
                    if (!far_y) {                                                   /* TONGARA-EXTRAS: 68000 time */
                        cpu_time(16,16,16,16,16,16,12,12,12,16,16,*a4p(m,0)!=0x18u?10:8); /* TONGARA-EXTRAS: 68000 time: move.w to cmpi.b, bne.s */
                        if (*a4p(m,0)==0x18u) cpu_time(16,16,16,16);                /* TONGARA-EXTRAS: 68000 time: move.b, clr.w, move.w, move.w */
                    }                                                               /* TONGARA-EXTRAS: 68000 time */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (p[OBJCTRL] || ram16(m,S3KS_RAM_SSTAGE_RESULT_0)) return S3K_OK;
        if ((uint16_t)(w16(p,X)-w16(o,X)+0x18u)>=0x30u) return S3K_OK;
        if ((uint16_t)(w16(p,Y)-w16(o,Y)+0x18u)>=0x30u) return S3K_OK;
        p16(p,X,0x460);p16(p,Y,0x430);p16(p,XVEL,0);p16(p,YVEL,0);p16(p,GVEL,0);p[OBJCTRL]=0x81;
        put16(m,a2,(uint16_t)(s+2u));put16(m,a2+2u,0x78);
        p16(o,0x42,(uint16_t)a1);*RAM(m,S3KS_RAM_PALETTE_CYCLE_COUNTERS)=1;
        if (*a4p(m,0)==0x18u) {
            *a4p(m,0)=8;p16(o,0x32,0);put16(m,S3KS_RAM_SSTAGE_RESULT_0,0xffff);p16(o,0x2e,0xffff);
        }
        return S3K_OK;
    }
    if (s==2u) {                                                               /* loc_4C21C */
        p16(o,0x42,(uint16_t)a1);
        cpu_time(12,16,*a4p(m,0)==0x18u?10:12);                                     /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.b, beq.w */
        if (*a4p(m,0)==0x18u) return cage_spawn(m,a0,a2,h);
        cpu_time(12,8,(RAM(m,S3KS_RAM_VINT_RUN_COUNT)[3]&0xfu)?10:8);               /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, bne.s */
        if (!(RAM(m,S3KS_RAM_VINT_RUN_COUNT)[3]&0xfu)) cpu_time(4,20);              /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if ((RAM(m,S3KS_RAM_VINT_RUN_COUNT)[3]&0xfu)==0u) TRY(s3k_play_sfx(m,0xb7,h->bus,h->user));   /* sfx_SlotMachine */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    }
    if (s==4u) {                                                               /* loc_4C250 */
        cpu_time(12,8,(*RAM(m,S3KS_RAM_STAT_TABLE)&0x3cu)?10:8);                    /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, bne.s */
        if (*RAM(m,S3KS_RAM_STAT_TABLE)&0x3cu) cpu_time(16);                        /* TONGARA-EXTRAS: 68000 time: rts */
        if (*RAM(m,S3KS_RAM_STAT_TABLE)&0x3cu) return S3K_OK;
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, jsr GetSineCosine */
        int16_t sn,cs;TRY(sincos(m,*RAM(m,S3KS_RAM_STAT_TABLE)&0xfcu,&sn,&cs));
        cpu_time(10,10,12,12,16,20,20,16,12,12,16);                                 /* TONGARA-EXTRAS: 68000 time: asl.w, asl.w, move.w, move.w, move.b, bclr, bset, neg.w, addq.w, move.w, rts */
        p16(p,XVEL,(uint16_t)(sn<<2));p16(p,YVEL,(uint16_t)(cs<<2));
        p[OBJCTRL]=0;p[STATUS]&=(uint8_t)~0x08u;p[STATUS]|=2u;                 /* Status_OnObj cleared, Status_InAir set */
        put16(m,S3KS_RAM_SSTAGE_INDEX_1,(uint16_t)(0u-ram16(m,S3KS_RAM_SSTAGE_INDEX_1)));
        put16(m,a2,(uint16_t)(s+2u));put16(m,a2+2u,8);
        return S3K_OK;
    }
    if (s==6u) {                                                               /* loc_4C292 */
        uint16_t t=(uint16_t)(ram16(m,a2+2u)-1u);put16(m,a2+2u,t);
        cpu_time(16,(t&0x8000u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if (t&0x8000u) cpu_time(12,16);                                             /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (t&0x8000u) {put16(m,a2,0);put16(m,S3KS_RAM_SSTAGE_RESULT_0,0);}
        return S3K_OK;
    }
    return S3K_UNMAPPED;                                                       /* off_4C01E has four entries */
}
/* loc_4BF62 / loc_4BF9A */
static S3kResult cage_object(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=ob(m,a0);
    if (code==S3KS_ROM_LOC_4BF62) cpu_time(16,16,24,16,20,16,16,16,20);             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.l, move.w, ori.b, move.b, move.b, move.w, move.l */
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, jsr GetSineCosine */
    if (code==S3KS_ROM_LOC_4BF62) {
        p16(o,X,0x460);p16(o,Y,0x430);p32(o,MAP,S3KS_ROM_MAP_SLOTBONUSCAGE);p16(o,ART,(uint16_t)(S3KS_ART_SLOTS_BLOCKS+0x146u));
        o[RENDER]|=4;o[WIDTH]=0x18;o[HEIGHT]=0x10;p16(o,PRIORITY,0x80);p32(o,0,S3KS_ROM_LOC_4BF9A);
    }
    int16_t sn,cs;TRY(sincos(m,*RAM(m,S3KS_RAM_STAT_TABLE)&0xfcu,&sn,&cs));
    uint8_t *p=ob(m,S3KS_RAM_PLAYER_1);
    int16_t d2=(int16_t)(0x460u-w16(p,X)),d3=(int16_t)(0x430u-w16(p,Y));
    cpu_time(8,8,12,4,8,12,4);                                                      /* TONGARA-EXTRAS: 68000 time: lea, move.w, sub.w, move.w, move.w, sub.w, move.w */
    cpu_muls(sn,0);                                                                 /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_muls(sn,0);                                                                 /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_muls(cs,0);                                                                 /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_muls(cs,0);                                                                 /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(8,24,8,24,12,12,12,12,12,12,8,8,18);                                   /* TONGARA-EXTRAS: 68000 time: add.l, asr.l, sub.l, asr.l, add.w, add.w, move.w, move.w, move.w, move.w, lea, lea, bsr.w sub_4C014 */
    int32_t d4=(int32_t)d2*sn,d5=(int32_t)d3*sn,l2=(int32_t)d2*cs,l3=(int32_t)d3*cs;
    l3=(int32_t)((uint32_t)l3+(uint32_t)d4);l3=asr32(l3,8);
    l2=(int32_t)((uint32_t)l2-(uint32_t)d5);l2=asr32(l2,8);
    uint16_t nx=(uint16_t)((uint16_t)l2+w16(p,X)),ny=(uint16_t)((uint16_t)l3+w16(p,Y));
    p16(o,X,nx);p16(o,Y,ny);put16(m,S3KS_RAM_EVENTS_BG,nx);put16(m,S3KS_RAM_EVENTS_BG+2u,ny);
    TRY(cage_state(m,a0,h));
    o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
    cpu_time(16,(o[ANIM_TIMER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if (o[ANIM_TIMER]&0x80u) {                                                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,16,(uint8_t)(o[FRAME]+1u)>=6u?8:10);                         /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, blo.s */
        if ((uint8_t)(o[FRAME]+1u)>=6u) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: move.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(o[ANIM_TIMER]&0x80u)) return S3K_OK;
    o[ANIM_TIMER]=1;o[FRAME]=(uint8_t)(o[FRAME]+1u);if (o[FRAME]>=6u) o[FRAME]=0;
    return S3K_OK;
}
/* the shared easing of Obj_SlotSpike / loc_1AA02: object slides to the cage centre */
static void ease_to_center(uint8_t *o) {
    cpu_time(4,12,4,16,8,16,24,20);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.w, swap, move.l, sub.l, asr.l, sub.l, move.w */
    cpu_time(4,12,4,16,8,16,24,20);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.w, swap, move.l, sub.l, asr.l, sub.l, move.w */
    int32_t d0=(int32_t)(w32(o,0x34)-((uint32_t)w16(o,0x3c)<<16));d0=asr32(d0,4);p32(o,0x34,w32(o,0x34)-(uint32_t)d0);
    p16(o,X,w16(o,0x34));
    d0=(int32_t)(w32(o,0x38)-((uint32_t)w16(o,0x3e)<<16));d0=asr32(d0,4);p32(o,0x38,w32(o,0x38)-(uint32_t)d0);
    p16(o,Y,w16(o,0x38));
}
static S3kResult spike_object(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=ob(m,a0);
    ease_to_center(o);
    uint16_t t=(uint16_t)(w16(o,0x40)-1u);p16(o,0x40,t);
    cpu_time(16,t?10:12);                                                           /* TONGARA-EXTRAS: 68000 time: subq.w, bne.w */
    if (t) cpu_time(12);                                                            /* TONGARA-EXTRAS: 68000 time: loc_4C3E0: jmp Draw_Sprite */
    if (t) return s3k_draw_sprite(m,a0);
    uint32_t a1=w32(o,0x2e);put16(m,a1,(uint16_t)(ram16(m,a1)-1u));
    cpu_time(16,12,16,ram16(m,S3KS_RAM_SSTAGE_INDEX_2)>=5u?8:10);                   /* TONGARA-EXTRAS: 68000 time: movea.l, subq.w, cmpi.w, blo.s */
    if (ram16(m,S3KS_RAM_SSTAGE_INDEX_2)>=5u) {
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: clr.w, moveq, jsr Play_SFX */
        put16(m,S3KS_RAM_SSTAGE_INDEX_2,0);TRY(s3k_play_sfx(m,0x37,h->bus,h->user));   /* sfx_SpikeHit */
    }
    cpu_time(12,ram16(m,S3KS_RAM_RING_COUNT)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: loc_4C3CA: tst.w, beq.s */
    if (ram16(m,S3KS_RAM_RING_COUNT)) cpu_time(16,20);                              /* TONGARA-EXTRAS: 68000 time: subq.w, ori.b */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_4C3DA: jmp Delete_Current_Sprite */
    if (ram16(m,S3KS_RAM_RING_COUNT)) {
        put16(m,S3KS_RAM_RING_COUNT,(uint16_t)(ram16(m,S3KS_RAM_RING_COUNT)-1u));
        *RAM(m,S3KS_RAM_UPDATE_HUD_RING)|=0x81u;
    }
    return s3k_delete_sprite(m,a0);
}
static S3kResult ring_animate(S3kMemory *m,uint32_t a0,uint32_t table) {
    uint8_t *p=ob(m,a0);S3kObject so;memcpy(so.bytes,p,sizeof so.bytes);
    S3kResult r=s3k_animate_sprite(&m->rom,&so,table,0);memcpy(p,so.bytes,sizeof so.bytes);return r;
}
static S3kResult ring_object(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=ob(m,a0);
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_SlotRing: moveq, move.b, move.w, jmp */
    if (o[ROUTINE]==4u) cpu_time(10);                                               /* TONGARA-EXTRAS: 68000 time: loc_1AA62: bra.w Delete_Current_Sprite */
    if (o[ROUTINE]==0u) {                                                      /* loc_1AA02 */
        ease_to_center(o);
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bsr.w Animate_Sprite */
        TRY(ring_animate(m,a0,S3KS_ROM_ANI_RING));
        uint16_t t=(uint16_t)(w16(o,0x40)-1u);p16(o,0x40,t);
        cpu_time(16,t?10:12);                                                       /* TONGARA-EXTRAS: 68000 time: subq.w, bne.w Draw_Sprite */
        if (t) return s3k_draw_sprite(m,a0);
        uint32_t a1=w32(o,0x2e);put16(m,a1,(uint16_t)(ram16(m,a1)-1u));
        cpu_time(16,12,18);                                                         /* TONGARA-EXTRAS: 68000 time: movea.l, subq.w, bsr.w GiveRing */
        TRY(s3k_give_ring(m,h->bus,h->user));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: addi.b */
        o[ROUTINE]=(uint8_t)(o[ROUTINE]+2u);
    } else if (o[ROUTINE]==4u) return s3k_delete_sprite(m,a0);                 /* loc_1AA62 */
    else if (o[ROUTINE]!=2u) return S3K_UNMAPPED;
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_1AA56: lea, bsr.w Animate_Sprite */
    TRY(ring_animate(m,a0,S3KS_ROM_ANI_RINGSPARKLE));                          /* loc_1AA56 */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* every routine of the index returns into loc_4B97C */
static S3kResult player_object(S3kMemory *m,uint32_t a0,Host *h) {
    TRY(player_routines(m,a0,h));
    return player_finish(m,a0);
}
/* ---- sub_4ECAA: row packet with explicit VRAM address and count --------------------------------------- */
S3kResult s3k_bonus_s_row_packet(S3kMemory *m,S3kTileDraw *draw,uint16_t y,uint16_t x,uint16_t vram,uint16_t count) {
    if (!m || !draw) return S3K_BAD_ARGUMENT;
    cpu_time(14,4,12,4,8,8,4,4,8,4,4,4,8,18);                                       /* TONGARA-EXTRAS: 68000 time: sub_4ECAA: asr.w to jsr Get_LevelAddrChunkRow */
    cpu_time(4,16,12,14,4,4,14,20,4,8,4,4,16,10);                                   /* TONGARA-EXTRAS: 68000 time: Get_LevelAddrChunkRow, Get_ChunkRow, bra.w loc_4EBF2 */
    uint16_t d1=(uint16_t)asr16((int16_t)x,4);
    uint16_t d2=(uint16_t)((d1<<1)&0xeu);
    d1=(uint16_t)asr16((int16_t)d1,3);
    uint32_t a0=draw->buffer;
    put16(m,a0,vram);a0+=2u;put16(m,a0,(uint16_t)(count-1u));a0+=2u;
    uint32_t a1=a0;a0+=(uint32_t)(uint16_t)(count*4u);
    uint16_t d6=(uint16_t)(count-1u);
    uint16_t row=(uint16_t)(asr16((int16_t)y,5)&(int16_t)ram16(m,S3KS_RAM_LAYOUT_ROW_MASK));
    uint16_t lp;
    {uint8_t hb,lb;TRY(s3k_read8(m,draw->layout+row,&hb));TRY(s3k_read8(m,draw->layout+row+1u,&lb));lp=(uint16_t)(hb<<8|lb);}
    uint32_t a4=(uint32_t)(int32_t)(int16_t)lp,a5=0;
    for (;;) {
        if (!a5) {                                                             /* Get_ChunkRow */
            uint8_t chunk;TRY(s3k_read8(m,a4+(uint32_t)(int32_t)(int16_t)d1,&chunk));
            a5=0xffff0000u+((uint32_t)chunk<<7)+(y&0x70u);
        }
        uint16_t blk;
        {uint8_t hb,lb;TRY(s3k_read8(m,a5+d2,&hb));TRY(s3k_read8(m,a5+d2+1u,&lb));blk=(uint16_t)(hb<<8|lb);}
        uint32_t t=draw->blocks+(uint32_t)(blk&0x3ffu)*8u,d5,d3;
        {uint16_t w[4];for (unsigned i=0;i<4u;i++) {uint8_t hb,lb;TRY(s3k_read8(m,t+2u*i,&hb));TRY(s3k_read8(m,t+2u*i+1u,&lb));w[i]=(uint16_t)(hb<<8|lb);}
         d5=(uint32_t)w[0]<<16|w[1];d3=(uint32_t)w[2]<<16|w[3];}
        cpu_time(14,4,8,12,18,18,10,(blk&0x800u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, andi.w, lsl.w, move.l, move.l, btst, beq.s */
        if (blk&0x800u) cpu_time(16,16,6);                                          /* TONGARA-EXTRAS: 68000 time: eori.l, eori.l, exg */
        cpu_time(10,(blk&0x400u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (blk&0x400u) cpu_time(16,16,4,4);                                        /* TONGARA-EXTRAS: 68000 time: eori.l, eori.l, swap, swap */
        cpu_time(12,12,4,8,((d2+2u)&0xeu)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.l, addq.w, andi.w, bne.s */
        if (!((d2+2u)&0xeu)) cpu_time(4,18,4,4,14,20,4,8,4,4,16);                   /* TONGARA-EXTRAS: 68000 time: addq.w, bsr.s Get_ChunkRow and its nine instructions */
        cpu_time(d6?10:14);                                                         /* TONGARA-EXTRAS: 68000 time: dbf */
        if (!d6) cpu_time(12,16);                                                   /* TONGARA-EXTRAS: 68000 time: clr.w, rts */
        if (blk&0x800u) {                                                      /* btst #$B */
            d5^=0x10001000u;d3^=0x10001000u;uint32_t tmp=d3;d3=d5;d5=tmp;
        }
        if (blk&0x400u) {                                                      /* btst #$A */
            d5^=0x08000800u;d3^=0x08000800u;d5=d5<<16|d5>>16;d3=d3<<16|d3>>16;
        }
        put32(m,a1,d5);a1+=4u;put32(m,a0,d3);a0+=4u;
        d2=(uint16_t)((d2+2u)&0xeu);
        if (!d2) {d1=(uint16_t)(d1+1u);a5=0;}
        if (d6==0u) break;                                                     /* dbf d6 */
        d6=(uint16_t)(d6-1u);
    }
    put16(m,a0,0);draw->buffer=a0;                                             /* clr.w (a0) */
    return S3K_OK;
}
/* ---- Slots_ScreenInit / Slots_ScreenEvent ---------------------------------------------------------------- */
S3kResult s3k_bonus_s_screen_init(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(16,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, rts */
    put16(m,S3KS_RAM_SCREEN_Y_WRAP,0x7ff);put16(m,S3KS_RAM_CAMERA_Y_MASK,0x7f0);put16(m,S3KS_RAM_LAYOUT_ROW_MASK,0x3c);
    return S3K_OK;
}
/* sub_59832: move *a1 toward d0 by at most d1 */
static void approach(S3kMemory *m,uint32_t a1,uint16_t d0,uint16_t d1) {
    d0=(uint16_t)(d0-ram16(m,a1));
    int neg=(d0&0x8000u)!=0;
    cpu_time(8,neg?6:4,neg?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: sub.w, smi, bpl.s */
    if (neg) cpu_time(4);                                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(4,(uint16_t)(neg?0u-d0:d0)<=d1?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmp.w, bls.s */
    if ((uint16_t)(neg?0u-d0:d0)>d1) cpu_time(4);                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(4,neg?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (neg) cpu_time(4);                                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: add.w, rts */
    if (neg) d0=(uint16_t)(0u-d0);
    if (d0>d1) d0=d1;
    if (neg) d0=(uint16_t)(0u-d0);
    put16(m,a1,(uint16_t)(ram16(m,a1)+d0));
}
S3kResult s3k_bonus_s_screen_event(S3kVdp *vdp,S3kTileDraw *draw,uint16_t inherited_d6) {
    if (!vdp || !vdp->memory || !draw) return S3K_BAD_ARGUMENT;
    S3kMemory *m=vdp->memory;
    uint16_t routine=ram16(m,S3KS_RAM_EVENTS_ROUTINE_FG);
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    if (routine==0u) {                                                         /* loc_597AA */
        cpu_time(16,8,12,12,12,8,12,8,12,12,12,12,12,12);                           /* TONGARA-EXTRAS: 68000 time: addq.w to jmp Refresh_PlaneDirect */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move #$2700,sr */
        cpu_mask(1);                                                                /* TONGARA-EXTRAS: 68000 time: interrupts masked */
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: moveq */
        put16(m,S3KS_RAM_EVENTS_ROUTINE_FG,4);
        uint16_t d1=(uint16_t)(0x400u-ram16(m,S3KS_RAM_EVENTS_BG)+ram16(m,S3KS_RAM_CAMERA_X_COPY));
        put16(m,S3KS_RAM_UNK_EE98,d1);put16(m,S3KS_RAM_UNK_EEA0,(uint16_t)(d1&0xfff0u));
        uint16_t d0=(uint16_t)(0x400u-ram16(m,S3KS_RAM_EVENTS_BG+2u)+ram16(m,S3KS_RAM_CAMERA_Y_COPY));
        put16(m,S3KS_RAM_UNK_EE9C,d0);d0=(uint16_t)(d0&ram16(m,S3KS_RAM_CAMERA_Y_MASK));put16(m,S3KS_RAM_UNK_EEA2,d0);
        for (unsigned i=0;i<15u;i++) {                                         /* Refresh_PlaneDirect */
            S3kTileDraw s=*draw;
            cpu_movem_l(5,8);                                                       /* TONGARA-EXTRAS: 68000 time: movem.l */
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Setup_TileRowDraw */
            TRY(s3k_setup_tile_row_draw(m,&s,(uint16_t)(d1&0xfff0u),d0,inherited_d6));
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr VInt_DrawLevel */
            TRY(s3k_vint_draw_level(vdp));d0=(uint16_t)(d0+0x10u);
            cpu_movem_l(5,12);                                                      /* TONGARA-EXTRAS: 68000 time: movem.l */
            cpu_time(8,i<14u?10:14);                                                /* TONGARA-EXTRAS: 68000 time: addi.w, dbf */
        }
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move #$2300,sr */
        cpu_mask(0);                                                                /* TONGARA-EXTRAS: 68000 time: interrupts unmasked */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    }
    if (routine!=4u) return S3K_UNMAPPED;
    cpu_time(4,8,12,12,8,18);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, add.w, lea, bsr.s sub_59832 */
    approach(m,S3KS_RAM_UNK_EE98,(uint16_t)(0x400u-ram16(m,S3KS_RAM_EVENTS_BG)+ram16(m,S3KS_RAM_CAMERA_X_COPY)),0x20);   /* loc_597E4 */
    cpu_time(8,12,12,8,18);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, lea, bsr.s sub_59832 */
    approach(m,S3KS_RAM_UNK_EE9C,(uint16_t)(0x400u-ram16(m,S3KS_RAM_EVENTS_BG+2u)+ram16(m,S3KS_RAM_CAMERA_Y_COPY)),0x20);
    cpu_time(8,8,12,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, moveq, jsr Draw_TileColumn */
    TRY(s3k_draw_tile_column(m,draw,S3KS_RAM_UNK_EE98,S3KS_RAM_UNK_EEA0,ram16(m,S3KS_RAM_UNK_EE9C),15));
    cpu_time(8,8,12,4,12);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, moveq, jmp Draw_TileRow */
    return s3k_draw_tile_row(m,draw,S3KS_RAM_UNK_EE9C,S3KS_RAM_UNK_EEA2,ram16(m,S3KS_RAM_UNK_EE98),21);
}
/* ---- Slots_BackgroundInit / Slots_BackgroundEvent --------------------------------------------------------- */
/* loc_59990 (ends with addq.w #4,sp / rts: the caller returns immediately) */
static S3kResult background_finish(S3kMemory *m) {
    S3kDeformation d={S3KS_ROM_BG_DEFORM_ARRAY,S3KS_RAM_HSCROLL_TABLE,S3KS_RAM_H_SCROLL_BUFFER,
                      ram16(m,S3KS_RAM_CAMERA_BG_Y_COPY),ram16(m,S3KS_RAM_UNK_EE98),0xe0-1};
    cpu_time(8,8,8,12,12,8,20);                                                     /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, move.w, move.w, move.w, jsr ApplyDeformation2 */
    TRY(s3k_apply_deformation2(m,&d));
    cpu_time(20,20,8,16);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, rts */
    put16(m,S3KS_RAM_V_SCROLL_VALUE,ram16(m,S3KS_RAM_UNK_EE9C));
    put16(m,S3KS_RAM_V_SCROLL_VALUE_BG,ram16(m,S3KS_RAM_CAMERA_BG_Y_COPY));
    return S3K_OK;
}
S3kResult s3k_bonus_s_background_init(S3kVdp *vdp,S3kTileDraw *draw) {
    if (!vdp || !vdp->memory || !draw) return S3K_BAD_ARGUMENT;
    S3kMemory *m=vdp->memory;
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    for (unsigned i=0;i<0x80u;i++) cpu_time(20,i<0x7fu?10:14);                      /* TONGARA-EXTRAS: 68000 time: clr.l, dbf */
    cpu_time(4,4,16,20);                                                            /* TONGARA-EXTRAS: 68000 time: moveq, moveq, move.l, jsr Refresh_PlaneFull */
    memset(RAM(m,S3KS_RAM_HSCROLL_TABLE),0,0x200);
    put32(m,S3KS_RAM_CAMERA_BG_Y_COPY,0);
    TRY(s3k_refresh_plane_full(vdp,draw,0,0));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp loc_59990 */
    return background_finish(m);
}
S3kResult s3k_bonus_s_background_event(S3kMemory *m,S3kTileDraw *draw) {
    if (!m || !draw) return S3K_BAD_ARGUMENT;
    int32_t d0=0x400;
    cpu_time(12,12,(ram16(m,S3KS_RAM_SSTAGE_INDEX_1)&0x8000u)?8:10);                /* TONGARA-EXTRAS: 68000 time: move.l, tst.w, bpl.s */
    if (ram16(m,S3KS_RAM_SSTAGE_INDEX_1)&0x8000u) cpu_time(6);                      /* TONGARA-EXTRAS: 68000 time: neg.l */
    if (ram16(m,S3KS_RAM_SSTAGE_INDEX_1)&0x8000u) d0=-d0;
    d0=(int32_t)((uint32_t)d0+ram32(m,S3KS_RAM_EVENTS_BG+6u));
    cpu_time(18,12,6,d0>0x8000?10:8);                                               /* TONGARA-EXTRAS: 68000 time: add.l, move.l, cmp.l, bgt.s */
    if (d0<=0x8000) cpu_time(6,6,d0>=-0x8000?10:8);                                 /* TONGARA-EXTRAS: 68000 time: neg.l, cmp.l, bge.s */
    if (d0>0x8000 || d0<-0x8000) cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16,24,20,12,16,12,16,8,8,4);                                           /* TONGARA-EXTRAS: 68000 time: move.l, add.l, andi.w, lea, move.l, clr.w, clr.w, lea, lea, moveq */
    if (d0>0x8000) d0=0x8000;
    else if (d0<-0x8000) d0=-0x8000;
    put32(m,S3KS_RAM_EVENTS_BG+6u,(uint32_t)d0);
    put32(m,S3KS_RAM_CAMERA_BG_Y_COPY,ram32(m,S3KS_RAM_CAMERA_BG_Y_COPY)+(uint32_t)d0);
    put16(m,S3KS_RAM_CAMERA_BG_Y_COPY,(uint16_t)(ram16(m,S3KS_RAM_CAMERA_BG_Y_COPY)&0xffu));
    S3kTileDraw sd=*draw;sd.buffer=0x00ff1000u;
    put32(m,S3KS_RAM_PLANE_BUFFER_2_ADDR,0x00ff1000u);put16(m,0xffff1000u,0);
    put16(m,S3KS_RAM_EVENTS_BG+4u,0);
    uint32_t a5=S3KS_ROM_WORD_599DE,a6=S3KS_RAM_HSCROLL_TABLE+0x20u;
    for (unsigned n=0;n<8u;n++,a5+=0x14u,a6+=0xcu) {                           /* loc_598B4 */
        uint16_t r[10];for (unsigned i=0;i<10u;i++) TRY(rom16(m,a5+2u*i,&r[i]));
        uint16_t d0w=r[0];uint32_t d1=(uint32_t)r[1]<<16|r[2];
        uint32_t sum=ram32(m,a6)+d1;int carry=sum<d1;put32(m,a6,sum);
        cpu_time(12,8,8,16,20,carry?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.l, add.l, bcc.s */
        if (carry) {                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,10,16);                                                     /* TONGARA-EXTRAS: 68000 time: add.w, bra.s, st */
        } else {                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,4,ram16(m,a6)<d0w?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, bcs.s */
            if (ram16(m,a6)>=d0w) cpu_time(8,16);                                   /* TONGARA-EXTRAS: 68000 time: move.w, st */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (carry) {put16(m,a6,(uint16_t)(ram16(m,a6)+d0w));*RAM(m,a6+0xau)=0xff;}
        else {
            uint16_t t=ram16(m,a6);
            if (t>=d0w) {put16(m,a6,(uint16_t)(t-d0w));*RAM(m,a6+0xau)=0xff;}   /* bcs skips the st */
        }
        uint16_t d5=r[5];                                                       /* loc_598D2: $A(a5) */
        int held=ram16(m,S3KS_RAM_EVENTS_BG+4u)!=0;                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,d5?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if (d5) {                                                                   /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,held?10:12);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
            if (held) cpu_time(8,12,8,8,n<7u?10:14);                                /* TONGARA-EXTRAS: 68000 time: move.w, movea.l, lea, lea, dbf */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (d5 && ram16(m,S3KS_RAM_EVENTS_BG+4u)) continue;
        uint16_t t4=(uint16_t)(ram16(m,a6+4u)-1u);put16(m,a6+4u,t4);
        cpu_time(16,(t4&0x8000u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
        if (!(t4&0x8000u)) {                                                        /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,ram16(m,a6+0xau)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
            if (ram16(m,a6+0xau)) cpu_time(10);                                     /* TONGARA-EXTRAS: 68000 time: bra.s */
            else cpu_time(8,12,8,8,n<7u?10:14);                                     /* TONGARA-EXTRAS: 68000 time: move.w, movea.l, lea, lea, dbf */
        } else {                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (t4&0x8000u) put16(m,a6+4u,r[3]);                                   /* loc_598EE */
        else if (!ram16(m,a6+0xau)) continue;
        uint16_t d0n=(uint16_t)(ram16(m,a6+6u)+1u);                            /* loc_598F4 */
        cpu_time(12,4,12,d0n<r[4]?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, cmp.w, blo.s */
        if (d0n>=r[4]) cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(12,16,16,4,d5?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, st, tst.w, bne.s */
        if (!d5) cpu_time(8,16,10,8,12,8,8,n<7u?10:14);                             /* TONGARA-EXTRAS: 68000 time: move.w, add.w, bra.s, move.w, movea.l, lea, lea, dbf */
        if (d0n>=r[4]) d0n=0;
        put16(m,a6+6u,d0n);put16(m,a6+0xau,0);*RAM(m,S3KS_RAM_EVENTS_BG+4u)=0xff;
        if (!d5) {put16(m,a6+8u,(uint16_t)(ram16(m,a6+8u)+r[0]));continue;}
        cpu_time(16,(*RAM(m,a6+7u)&1u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (*RAM(m,a6+7u)&1u) cpu_time(12);                                         /* TONGARA-EXTRAS: 68000 time: add.w */
        cpu_time(4,8,12,4,ram16(m,a6+6u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: moveq, move.w, move.w, subq.w, bcs.s */
        for (unsigned i=0;i<ram16(m,a6+6u);i++) cpu_time(4,i+1u<ram16(m,a6+6u)?10:14);/* TONGARA-EXTRAS: 68000 time: add.w, dbf */
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
        cpu_movem_l(4,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_4ECAA */
        if (*RAM(m,a6+7u)&1u) d5=(uint16_t)(d5+r[6]);                          /* loc_5991A */
        uint16_t d1w=(uint16_t)(r[0]*ram16(m,a6+6u));
        TRY(s3k_bonus_s_row_packet(m,&sd,r[8],d1w,d5,r[9]));
        cpu_movem_l(4,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(12,r[7]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (r[7]) cpu_time(8,8,20);                                                 /* TONGARA-EXTRAS: 68000 time: addi.w, addi.w, jsr sub_4ECAA */
        if (r[7]) TRY(s3k_bonus_s_row_packet(m,&sd,(uint16_t)(r[8]+0x10u),d1w,(uint16_t)(d5+0x100u),r[9]));
        cpu_time(8,12,8,8,n<7u?10:14);                                              /* TONGARA-EXTRAS: 68000 time: move.w, movea.l, lea, lea, dbf */
    }
    cpu_time(8,8,4);                                                                /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    uint32_t a1=S3KS_RAM_HSCROLL_TABLE;a5=S3KS_RAM_HSCROLL_TABLE+0x20u;
    for (unsigned i=0;i<8u;i++,a5+=0xcu) {                                     /* loc_5997C */
        cpu_time(8,12,8,12,8,i<7u?10:14);                                           /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, move.w, lea, dbf */
        uint16_t d1=(uint16_t)(ram16(m,a5)+ram16(m,a5+8u));
        put16(m,a1,d1);a1+=2u;put16(m,a1+0xeu,d1);
    }
    return background_finish(m);
}
/* ---- dispatcher ------------------------------------------------------------------------------------------------ */
S3kResult s3k_bonus_s_objects_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    Host h={bus,user};*handled=1;
    uint32_t a0=0xffff0000u|(object&0xffffu);
    switch (code) {
    case S3KS_ROM_OBJ_PLAYER: return player_object(m,a0,&h);
    case S3KS_ROM_LOC_4BC54: return exit_fade(m,a0);
    case S3KS_ROM_LOC_4BF62: case S3KS_ROM_LOC_4BF9A: return cage_object(m,a0,code,&h);
    case S3KS_ROM_OBJ_SLOTSPIKE: return spike_object(m,a0,&h);
    case S3KS_ROM_OBJ_SLOTRING: return ring_object(m,a0,&h);
    default: *handled=0;return S3K_OK;
    }
}
