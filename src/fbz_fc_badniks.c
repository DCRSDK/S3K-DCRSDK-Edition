/* Flying Battery Zone badniks and the retracting spring (group fc): Obj_RetractingSpring (sonic3k.asm 48450-48560),
 * Obj_Blaster (+ its hanging fuse loc_89626, the egg-prison animal loc_89650/loc_8969E and its shell/bullet children loc_86D4A
 * with MoveFall_AnimateRaw) and Obj_TechnoSqueek (+ its tail loc_899B4 and the egg-prison animal loc_89A5A/loc_89AB6),
 * sonic3k.asm 186499-187120. sonic3k.asm labels are kept in comments; original quirks are preserved (FixBugs=0).
 * Helpers that have no verified native yet (Find_SonicTails, Set_VelocityXTrackSonic, CreateChild5_ComplexAdjusted,
 * ObjHitFloor2_DoRoutine, Animate_RawMultiDelayFlipX/Y, Animate_RawAdjustFlipX/Y ...) are translated here. All tables
 * (object data, child tables, animation scripts, spring strengths) are read from the supplied ROM at run time. */
#include "s3k.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#include "s3k_fbz_fc.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
enum { RENDER=4,ROUTINE=5,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,YRAD=0x1e,
       FRAME=0x22,ANIM_FRAME=0x23,ANIM_TIMER=0x24,STATUS=0x2a,SHIELD=0x2b,SUBTYPE=0x2c,TIMER=0x2e,
       ANIM=0x30,CALLBACK=0x34,FLAGS38=0x38,COUNT39=0x39,O3A=0x3a,O3C=0x3c,O3D=0x3d,O3E=0x3e,O40=0x40,
       CHILD_DX=0x42,CHILD_DY=0x43,PARENT3=0x46,
       SP_30=0x30,SP_32=0x32,SP_34=0x34,SP_36=0x36,SP_38=0x38,SP_3A=0x3a };
typedef struct { S3kZ80Bus bus;void *user; } Host;
static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static uint32_t sext_address(uint16_t a) {return (uint32_t)(int32_t)(int16_t)a;}   /* movea.w */
static int is_ram(uint32_t a) {return a>=0xff0000u;}
/* Object a1 as the 68000 sees it: RAM, or (for a wild movea.w) a read-only ROM image. */
static const uint8_t *view(S3kMemory *m,uint32_t a,uint8_t buf[0x4a]) {
    if (is_ram(a)) return RAM(m,a);
    for (unsigned i=0;i<0x4au;i++) {uint8_t b=0;if (s3k_read8(m,a+i,&b)!=S3K_OK) b=0;buf[i]=b;}
    return buf;
}
static S3kResult rom8(S3kMemory *m,uint32_t a,uint8_t *v) {return s3k_read8(m,a,v);}
static S3kResult rom16(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t hi,lo;TRY(s3k_read8(m,a,&hi));TRY(s3k_read8(m,a+1u,&lo));*v=(uint16_t)(hi<<8|lo);return S3K_OK;
}
static S3kResult sfx(S3kMemory *m,Host *h,uint8_t id) {return s3k_play_sfx(m,id,h->bus,h->user);}
static void move2(S3kMemory *m,uint32_t a0) {s3k_move_sprite2((S3kObject *)(void *)obj(m,a0));}
static void move1(S3kMemory *m,uint32_t a0) {s3k_move_sprite((S3kObject *)(void *)obj(m,a0));}
static S3kResult setup(S3kMemory *m,uint32_t a0,uint32_t table,unsigned entry) {return s3k_set_up_obj_attributes(m,a0,&table,entry);}
static S3kResult badnik_routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter);
static S3kResult call34(S3kMemory *m,uint32_t a0,Host *h) {                 /* movea.l $34(a0),a1 / jsr (a1) */
    uint32_t a=a0;uint16_t c=0;return badnik_routine(h,m,s3k_be32(obj(m,a0)+CALLBACK),&a,&c);
}
static S3kResult obj_wait(S3kMemory *m,uint32_t a0,Host *h) {                /* Obj_Wait */
    uint32_t a=a0;uint16_t c=0;return s3k_object_wait(m,&a,&c,badnik_routine,h);
}
static S3kResult animate_raw_no_sst(S3kMemory *m,uint32_t a0,uint32_t table,Host *h) {   /* Animate_RawNoSST */
    uint32_t a=a0;uint16_t c=0;return s3k_animate_raw_no_sst(m,&a,table,&c,badnik_routine,h);
}
/* Animate_RawNoSSTMultiDelay (table in a1); *d2 = 1 on a frame change, -1 after a $F4 callback, 0 otherwise. */
static S3kResult animate_multi_table(S3kMemory *m,uint32_t a0,uint32_t table,Host *h,int *d2) {
    uint32_t a=a0;uint16_t c=0;int changed;
    TRY(s3k_animate_raw_multi_delay(m,&a,table,0,&c,badnik_routine,h,&changed));
    if (d2) *d2=changed;
    return S3K_OK;
}
/* Animate_RawMultiDelayFlipX / FlipY (table from $30): a $40 bit in the frame byte toggles render_flags bit flip */
S3kResult s3k_animate_raw_multi_delay_table_flip(S3kMemory *m,uint32_t a0,uint32_t table,unsigned flip,S3kObjectRoutineCall call,void *user,int *d2) {
    if(!m || !d2 || flip>1u)return S3K_BAD_ARGUMENT;
    uint8_t *o=obj(m,a0);uint8_t timer=(uint8_t)(o[ANIM_TIMER]-1u);uint8_t d1;
    if (!(timer&0x80u)) cpu_time(16,10,4,16);                                       /* TONGARA-EXTRAS: 68000 time: Animate_RawNoSSTMultiDelayFlipX or FlipY: subq.b, bpl.s, moveq, rts */
    if (!(timer&0x80u)) {o[ANIM_TIMER]=timer;*d2=0;return S3K_OK;}          /* bpl.s loc_84646 */
    uint16_t index=(uint16_t)(o[ANIM_FRAME]+2u);
    TRY(rom8(m,table+index,&d1));
    if (d1&0x80u) {                                                         /* bmi: the shared command handler of Animate_RawMultiDelay */
        uint32_t a=a0;uint16_t c=0;int changed;
        TRY(s3k_animate_raw_multi_delay(m,&a,table,0,&c,call,user,&changed));*d2=changed;return S3K_OK;
    }
    cpu_time(16,8,4,12,4,12,4,14,flip?12:8);                                        /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s, moveq, move.b, addq.w, move.b, moveq, move.b, bmi.s or bmi.w */
    cpu_time(12,(d1&0x40u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
    if (d1&0x40u) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: bchg */
    cpu_time(12,22,4,16);                                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.b, moveq, rts */
    o[ANIM_TIMER]=timer;o[ANIM_FRAME]=(uint8_t)index;
    if (d1&0x40u) {d1&=(uint8_t)~0x40u;o[RENDER]^=(uint8_t)(1u<<flip);}     /* bclr #6,d1 / bne -> bchg */
    o[FRAME]=d1;TRY(rom8(m,table+index+1u,&o[ANIM_TIMER]));*d2=1;
    return S3K_OK;
}
S3kResult s3k_animate_raw_multi_delay_flip(S3kMemory *m,uint32_t a0,unsigned flip,S3kObjectRoutineCall call,void *user,int *d2) {
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: Animate_RawMultiDelayFlipX or FlipY: movea.l */
    return s3k_animate_raw_multi_delay_table_flip(m,a0,s3k_be32(obj(m,a0)+ANIM),flip,call,user,d2);
}
static S3kResult animate_multi_flip(S3kMemory *m,uint32_t a0,unsigned flip,Host *h,int *d2) {
    return s3k_animate_raw_multi_delay_flip(m,a0,flip,badnik_routine,h,d2);
}
/* Animate_RawAdjustFlipX / FlipY (table from $30, one delay per script) */
static S3kResult animate_adjust_flip(S3kMemory *m,uint32_t a0,unsigned flip,Host *h) {
    uint8_t *o=obj(m,a0);uint8_t timer=(uint8_t)(o[ANIM_TIMER]-1u);uint32_t table=s3k_be32(o+ANIM);uint8_t d1;
    if (!(timer&0x80u)) cpu_time(16,16,10,16);                                      /* TONGARA-EXTRAS: 68000 time: Animate_RawAdjustFlipX or FlipY: movea.l, subq.b, bpl.s, rts */
    if (!(timer&0x80u)) {o[ANIM_TIMER]=timer;return S3K_OK;}                /* bpl.s locret */
    uint16_t index=(uint16_t)(o[ANIM_FRAME]+1u);
    TRY(rom8(m,table+1u+index,&d1));
    if (d1&0x80u) {uint32_t a=a0;uint16_t c=0;return s3k_animate_raw(m,&a,&c,badnik_routine,h);}   /* loc_84428 */
    cpu_time(16,16,8,4,12,4,12,4,14,flip?12:8);                                     /* TONGARA-EXTRAS: 68000 time: movea.l, subq.b, bpl.s, moveq, move.b, addq.w, move.b, moveq, move.b, bmi.s or bmi.w */
    cpu_time(12,(d1&0x40u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
    if (d1&0x40u) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: bchg */
    cpu_time(16,12,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, rts */
    o[ANIM_TIMER]=timer;o[ANIM_FRAME]=(uint8_t)index;
    if (d1&0x40u) {d1&=(uint8_t)~0x40u;o[RENDER]^=(uint8_t)(1u<<flip);}
    TRY(rom8(m,table,&o[ANIM_TIMER]));o[FRAME]=d1;
    return S3K_OK;
}
/* CreateChild1_Normal (child code, dx, dy per entry) */
static S3kResult child1(S3kMemory *m,uint32_t a0,uint32_t table) {
    unsigned n;return s3k_create_child1_normal(m,a0,&table,&n);
}
/* CreateChild5_ComplexAdjusted: like CreateChild2 but x offset and x velocity follow the parent's x flip. */
static S3kResult create_child5_complex_adjusted(S3kMemory *m,uint32_t a0,uint32_t table) {
    uint8_t *o=obj(m,a0);uint16_t d6;TRY(rom16(m,table,&d6));table+=2u;uint16_t d2=0;
    cpu_time(4,8);                                                                  /* TONGARA-EXTRAS: 68000 time: CreateChild5_ComplexAdjusted: moveq, move.w */
    do {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: .loop: jsr AllocateObjectAfterCurrent */
        uint32_t a1;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,a0,&a1,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: .end: rts */
        if (!found) return S3K_OK;                                          /* .end */
        cpu_time(12,28,20,20,24,24,24,12,12,8,12,4,16,(o[RENDER]&1u)?8:10);         /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.w, move.l, move.l, move.l, move.l, move.b, move.w, move.b, move.b, ext.w, btst, beq.s */
        if (o[RENDER]&1u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(4,12,12,8,12,4,4,12,8,16,(o[RENDER]&1u)?8:10);                     /* TONGARA-EXTRAS: 68000 time: .noflip: add.w, move.w, move.w, move.b, move.b, ext.w, add.w, move.w, move.w, btst, beq.s */
        if (o[RENDER]&1u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,16,4,d6?10:14);                                                 /* TONGARA-EXTRAS: 68000 time: .noflip2: move.w, move.w, addq.w, dbf */
        uint8_t *c=obj(m,a1);uint8_t b[22];
        for (unsigned i=0;i<22u;i++) TRY(s3k_read8(m,table+i,&b[i]));
        table+=22u;
        p16(c,PARENT3,(uint16_t)a0);s3k_put32(c+MAP,s3k_be32(o+MAP));p16(c,ART,w16(o,ART));
        s3k_put32(c,s3k_be32(b));s3k_put32(c+O3E,s3k_be32(b+4));s3k_put32(c+ANIM,s3k_be32(b+8));s3k_put32(c+CALLBACK,s3k_be32(b+12));
        c[SUBTYPE]=(uint8_t)d2;
        c[CHILD_DX]=b[16];int16_t d1=(int16_t)(int8_t)b[16];
        if (o[RENDER]&1u) d1=(int16_t)-d1;
        p16(c,X,(uint16_t)(w16(o,X)+(uint16_t)d1));
        c[CHILD_DY]=b[17];d1=(int16_t)(int8_t)b[17];
        p16(c,Y,(uint16_t)(w16(o,Y)+(uint16_t)d1));
        uint16_t xv=(uint16_t)(b[18]<<8|b[19]);
        if (o[RENDER]&1u) xv=(uint16_t)-xv;
        p16(c,XVEL,xv);p16(c,YVEL,(uint16_t)(b[20]<<8|b[21]));
        d2=(uint16_t)(d2+2u);
    } while (d6--);                                                         /* dbf d6 */
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    return S3K_OK;
}
/* Find_SonicTails: d0 = 0/2 player left/right, d1 = 0/2 above/below, d2 = |dx|, d3 = |dy|; *a1 = the closer player. */
static void find_sonic_tails(S3kMemory *m,uint32_t a0,uint16_t *d0,uint16_t *d1,uint16_t *d2,uint16_t *d3) {
    uint8_t *o=obj(m,a0),*p1=obj(m,S3K_RAM_PLAYER_1),*p2=obj(m,S3K_RAM_PLAYER_2),*q=p1;
    uint16_t r0=0,r1=0;
    uint16_t dx=(uint16_t)(w16(o,X)-w16(p1,X));
    cpu_time(4,4,8,12,12,(dx&0x8000u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: Find_SonicTails: moveq, moveq, lea, move.w, sub.w, bpl.s */
    if (dx&0x8000u) cpu_time(4,4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    if (dx&0x8000u) {dx=(uint16_t)-dx;r0=(uint16_t)(r0+2u);}               /* loc_84B2E */
    uint16_t dx2=(uint16_t)(w16(o,X)-w16(p2,X));
    cpu_time(8,12,12,(dx2&0x8000u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_84B2E: lea, move.w, sub.w, bpl.s */
    if (dx2&0x8000u) cpu_time(4,4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    if (dx2&0x8000u) {dx2=(uint16_t)-dx2;r1=(uint16_t)(r1+2u);}            /* loc_84B40 */
    cpu_time(4,dx>dx2?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_84B40: cmp.w, bls.s */
    if (dx>dx2) cpu_time(4,4,4);                                                    /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, move.w */
    if (dx>dx2) {q=p2;r0=r1;dx=dx2;}                                        /* cmp.w d3,d2 / bls */
    uint16_t dy=(uint16_t)(w16(o,Y)-w16(q,Y)),below=0;                      /* loc_84B4A */
    cpu_time(4,12,12,(dy&0x8000u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_84B4A: moveq, move.w, sub.w, bpl.s */
    if (dy&0x8000u) cpu_time(4,4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (dy&0x8000u) {dy=(uint16_t)-dy;below=2;}
    *d0=r0;*d1=below;*d2=dx;*d3=dy;
}
/* Find_OtherObject / Set_VelocityXTrackSonic: face and move towards Player_1 with speed d4 */
static void set_velocity_x_track_sonic(S3kMemory *m,uint32_t a0,int16_t d4) {
    uint8_t *o=obj(m,a0),*p=obj(m,S3K_RAM_PLAYER_1);
    uint16_t d2=(uint16_t)(w16(o,X)-w16(p,X)),d0=0;
    int below=((uint16_t)(w16(o,Y)-w16(p,Y))&0x8000u)!=0;                           /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: Set_VelocityXTrackSonic: lea, bsr.w Find_OtherObject */
    cpu_time(4,4,12,12,(d2&0x8000u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: Find_OtherObject: moveq, moveq, move.w, sub.w, bpl.s */
    if (d2&0x8000u) cpu_time(4,4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    cpu_time(4,12,12,below?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_84BAE: moveq, move.w, sub.w, bpl.s */
    if (below) cpu_time(4,4);                                                       /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (d2&0x8000u) d0=2;
    cpu_time(20,4,d0?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: bclr, tst.w, beq.s */
    if (d0) cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: neg.w, bset */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_85430: move.w, rts */
    o[RENDER]&=(uint8_t)~1u;
    if (d0) {d4=(int16_t)-d4;o[RENDER]|=1u;}                                /* loc_85430 */
    p16(o,XVEL,(uint16_t)d4);
}
/* ObjHitFloor_DoRoutine: land on the floor below, then call the $34 routine */
static S3kResult obj_hit_floor_do_routine(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);int16_t d1;uint8_t angle;
    cpu_time(12,(w16(o,YVEL)&0x8000u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: ObjHitFloor_DoRoutine: tst.w, bmi.s */
    if (w16(o,YVEL)&0x8000u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_848AA: rts */
    if (w16(o,YVEL)&0x8000u) return S3K_OK;                                 /* bmi.s locret_848AA */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
    TRY(s3k_object_floor_distance(m,a0,0,0,&d1,&angle));
    cpu_time(4,d1<0?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
    if (d1>=0) cpu_time(d1==0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (d1>0) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: locret_848AA: rts */
    if (d1>0) return S3K_OK;                                                /* bmi / beq loc_848AC */
    cpu_time(16,16,8);                                                              /* TONGARA-EXTRAS: 68000 time: loc_848AC: add.w, movea.l, jmp */
    p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)d1));                             /* loc_848AC */
    return call34(m,a0,h);
}
/* ObjHitFloor2_DoRoutine: probe the floor ahead of the x velocity, else call $34 */
static S3kResult obj_hit_floor2_do_routine(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    uint32_t d3=(uint32_t)((int32_t)(int16_t)w16(o,XVEL)*256)+s3k_be32(o+X);
    uint16_t x=(uint16_t)(d3>>16);
    int16_t d1;uint8_t angle;
    cpu_time(12,4,24,18,4,20);                                                      /* TONGARA-EXTRAS: 68000 time: ObjHitFloor2_DoRoutine: move.w, ext.l, lsl.l, add.l, swap, jsr ObjCheckFloorDist2 */
    TRY(s3k_object_floor_distance2(m,a0,x,&d1,&angle));                    /* ObjCheckFloorDist2 */
    cpu_time(8,d1<-1?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
    if (d1>=-1) cpu_time(8,d1>=0x0c?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
    if (d1>=-1 && d1<0x0c) cpu_time(16,4,16);                                       /* TONGARA-EXTRAS: 68000 time: add.w, moveq, rts */
    if (d1>=-1 && d1<0x0c) {p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)d1));return S3K_OK;}
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_848DE: movea.l, jsr */
    S3kResult e=call34(m,a0,h);                                             /* loc_848DE */
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    return e;
}
/* MoveSprite_LightGravity */
static void move_sprite_light_gravity(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,4,24,24,12,16,4,24,24,16);                                        /* TONGARA-EXTRAS: 68000 time: MoveSprite_LightGravity: moveq, move.w, ext.l, lsl.l, add.l, move.w, add.w, ext.l, lsl.l, add.l, rts */
    s3k_put32(o+X,s3k_be32(o+X)+(uint32_t)((int32_t)(int16_t)w16(o,XVEL)*256));
    int16_t v=(int16_t)w16(o,YVEL);p16(o,YVEL,(uint16_t)(v+0x20));
    s3k_put32(o+Y,s3k_be32(o+Y)+(uint32_t)((int32_t)v*256));
}
/* Change_FlipXWithVelocity */
static void change_flip_x_with_velocity(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);o[RENDER]&=(uint8_t)~1u;
    cpu_time(20,12,(w16(o,XVEL)&0x8000u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: Change_FlipXWithVelocity: bclr, tst.w, bmi.s */
    if (!(w16(o,XVEL)&0x8000u)) cpu_time(20);                                       /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: .return: rts */
    if (!(w16(o,XVEL)&0x8000u)) o[RENDER]|=1u;                              /* bmi.s .return */
}
static S3kResult check_delete_touch(S3kMemory *m,uint32_t a0) {return s3k_sprite_check_delete(m,a0,0,1,0);}
static S3kResult check_delete_touch_xy(S3kMemory *m,uint32_t a0) {return s3k_sprite_check_delete(m,a0,0,1,1);}

/* ======================= Obj_RetractingSpring =============================== */
/* sub_23AB8: extend / hold / retract */
static S3kResult retract_step(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);uint16_t v;
    cpu_time(12,w16(o,SP_3A)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: sub_23AB8: tst.w, beq.s */
    if (w16(o,SP_3A)) {                                                     /* tst.w $3A / beq.s loc_23AD4 */
        p16(o,SP_3A,(uint16_t)(w16(o,SP_3A)-1u));
        cpu_time(16,w16(o,SP_3A)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
        if (w16(o,SP_3A)) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_23B16: rts */
        if (w16(o,SP_3A)) return S3K_OK;                                    /* bne.s locret_23B16 */
        cpu_time(12,(o[RENDER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if (!(o[RENDER]&0x80u)) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_23B16: rts */
        if (!(o[RENDER]&0x80u)) return S3K_OK;                              /* bpl.s */
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        S3kResult e=sfx(m,h,FC_SFX_SPIKE_MOVE);
        cpu_time(10,16);                                                            /* TONGARA-EXTRAS: 68000 time: bra.s, rts */
        return e;
    }
    cpu_time(12,w16(o,SP_38)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_23AD4: tst.w, beq.s */
    if (w16(o,SP_38)) {                                                     /* loc_23AD4: beq.s loc_23AF6 */
        v=w16(o,SP_36);p16(o,SP_36,(uint16_t)(v-0x800u));
        cpu_time(20,v>=0x800u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: subi.w, bcc.s */
        if (v>=0x800u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_23B16: rts */
        if (v>=0x800u) return S3K_OK;                                       /* subi.w / bcc.s: no borrow */
        cpu_time(16,16,16,10,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, bra.s, rts */
        p16(o,SP_36,0);p16(o,SP_38,0);p16(o,SP_3A,60);
        return S3K_OK;
    }
    p16(o,SP_36,(uint16_t)(w16(o,SP_36)+0x800u));                           /* loc_23AF6 */
    cpu_time(20,16,w16(o,SP_36)<0x2000u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_23AF6: addi.w, cmpi.w, blo.s */
    if (w16(o,SP_36)<0x2000u) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_23B16: rts */
    if (w16(o,SP_36)<0x2000u) return S3K_OK;                                /* blo.s */
    cpu_time(16,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, rts */
    p16(o,SP_36,0x2000);p16(o,SP_38,1);p16(o,SP_3A,60);
    return S3K_OK;
}
static S3kResult retracting_spring(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);unsigned kind;uint16_t d0,d1;
    if (code==FC_Obj_RetractingSpring) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: Obj_RetractingSpring: bsr.w Obj_Spring */
        s3k_put32(o,S3K_ROM_SPRING_OBJECT);TRY(s3k_spring(m,a0,h->bus,h->user));   /* bsr.w Obj_Spring */
        kind=(unsigned)((o[SUBTYPE]>>3)&0x0eu);
        if (kind<=8u) cpu_time(12,12,8,14,14,20);                                   /* TONGARA-EXTRAS: 68000 time: move.b, lsr.w, andi.w, move.w, jmp, move.l */
        if (kind>8u) return S3K_UNMAPPED;                                   /* jmp past RetractingSpring_Index */
        static const uint32_t states[5]={FC_loc_23A0A,FC_loc_23A26,FC_loc_23A42,FC_loc_23A5E,FC_loc_23A8E};
        s3k_put32(o,states[kind>>1]);code=states[kind>>1];
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_23AB8 */
    TRY(retract_step(m,a0,h));
    d0=o[SP_36];
    switch (code) {
    case FC_loc_23A0A:                                                      /* up */
        cpu_time(4,12,12,12,10);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, move.b, add.w, move.w, bra.w Obj_Spring_Up */
        p16(o,Y,(uint16_t)(d0+w16(o,SP_34)));
        return s3k_spring_routine(m,a0,S3K_ROM_SPRING_UP,h->bus,h->user);
    case FC_loc_23A26:                                                      /* horizontal */
        cpu_time(4,12,12,12,10);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, move.b, add.w, move.w, bra.w Obj_Spring_Horizontal */
        p16(o,X,(uint16_t)(d0+w16(o,SP_32)));
        return s3k_spring_routine(m,a0,S3K_ROM_SPRING_HORIZONTAL,h->bus,h->user);
    case FC_loc_23A42:                                                      /* down */
        cpu_time(4,12,12,12,10);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, move.b, add.w, move.w, bra.w Obj_Spring_Down */
        p16(o,Y,(uint16_t)(d0+w16(o,SP_34)));
        return s3k_spring_routine(m,a0,S3K_ROM_SPRING_DOWN,h->bus,h->user);
    case FC_loc_23A5E:                                                      /* diagonal up */
        cpu_time(4,12,4,16,(o[STATUS]&1u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, btst, bne.s */
        if (!(o[STATUS]&1u)) cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,12,12,12,10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_23A74: add.w, move.w, add.w, move.w, bra.w Obj_Spring_UpDiag */
        d1=d0;
        if (!(o[STATUS]&1u)) d0=(uint16_t)-d0;                              /* bne.s loc_23A74 */
        p16(o,X,(uint16_t)(d0+w16(o,SP_32)));p16(o,Y,(uint16_t)(d1+w16(o,SP_34)));
        return s3k_spring_routine(m,a0,S3K_ROM_SPRING_UP_DIAG,h->bus,h->user);
    case FC_loc_23A8E:                                                      /* diagonal down */
        cpu_time(4,12,4,16,(o[STATUS]&1u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, btst, beq.s */
        if (o[STATUS]&1u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,12,12,12,10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_23AA4: add.w, move.w, add.w, move.w, bra.w Obj_Spring_DownDiag */
        d1=d0;
        if (o[STATUS]&1u) d0=(uint16_t)-d0;                                 /* beq.s loc_23AA4 */
        p16(o,X,(uint16_t)(d0+w16(o,SP_32)));p16(o,Y,(uint16_t)(d1+w16(o,SP_34)));
        return s3k_spring_routine(m,a0,S3K_ROM_SPRING_DOWN_DIAG,h->bus,h->user);
    }
    return S3K_UNMAPPED;
}

/* ======================= Obj_Blaster ======================================== */
/* sub_896D6: a ceiling Blaster freezes while _unkF7C1 is set; returns 1 when it unwound the routine (addq.w #4,sp) */
static int blaster_pause(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,o[O3C]?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: sub_896D6: tst.b, beq.s */
    if (!o[O3C]) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: locret_896FA: rts */
    if (!o[O3C]) return 0;                                                  /* beq.s locret_896FA */
    cpu_time(12,*RAM(m,FC_RAM__unkF7C1)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!*RAM(m,FC_RAM__unkF7C1)) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: locret_896FA: rts */
    if (!*RAM(m,FC_RAM__unkF7C1)) return 0;
    cpu_time(20,16,20,16,8,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, clr.w, addq.w, rts */
    o[O3D]=o[ROUTINE];o[ROUTINE]=0x0a;p16(o,O3E,w16(o,XVEL));p16(o,XVEL,0);
    return 1;
}
static S3kResult blaster_body(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);uint16_t d0,d1,d2,d3;int16_t dist;uint8_t angle;int changed;
    switch (o[ROUTINE]) {
    case 0x00:                                                              /* loc_894B6 */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_894B6: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,FC_ObjDat_Blaster,1));
        cpu_time(20,(o[RENDER]&2u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
        if (o[RENDER]&2u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: st */
        cpu_time(16,4,12,4,12,4,12,24,8,10);                                        /* TONGARA-EXTRAS: 68000 time: loc_894CA: move.b, moveq, move.b, add.w, move.w, add.w, move.w, move.l, move.w, jmp Set_VelocityXTrackSonic */
        if (o[RENDER]&2u) o[O3C]=0xff;                                      /* bclr #1 / beq.s loc_894CA / st $3C */
        o[RENDER]&=(uint8_t)~2u;
        o[YRAD]=0x0e;d0=o[SUBTYPE];d0=(uint16_t)(d0+d0);p16(o,TIMER,d0);d0=(uint16_t)(d0+d0);p16(o,O3A,d0);
        s3k_put32(o+CALLBACK,FC_loc_8953C);
        set_velocity_x_track_sonic(m,a0,-0x80);return S3K_OK;
    case 0x02:                                                              /* loc_894F2 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_894F2: bsr.w sub_896D6 */
        if (blaster_pause(m,a0)) return S3K_OK;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Find_SonicTails */
        find_sonic_tails(m,a0,&d0,&d1,&d2,&d3);
        cpu_time(4,d1?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!d1) cpu_time(8,d2>=0x80u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (d1==0 && d2<0x80u) {                                            /* bne.s / bhs.s loc_89512 */
            cpu_time(16,(o[RENDER]&1u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if (o[RENDER]&1u) cpu_time(4);                                          /* TONGARA-EXTRAS: 68000 time: subq.w */
            if (o[RENDER]&1u) d0=(uint16_t)(d0-2u);
            cpu_time(4,d0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_8950E: tst.w, beq.s */
            if (d0==0) {                                                    /* loc_89528 */
                cpu_time(16,16,16,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_89528: move.b, move.b, move.b, rts */
                o[ROUTINE]=6;o[FRAME]=0;o[COUNT39]=0x10;return S3K_OK;
            }
        }
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_89512: lea, jsr Animate_RawNoSSTMultiDelay */
        TRY(animate_multi_table(m,a0,FC_byte_8975E,h,&changed));            /* loc_89512 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(m,a0);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjHitFloor2_DoRoutine */
        TRY(obj_hit_floor2_do_routine(m,a0,h));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return obj_wait(m,a0,h);
    case 0x04:                                                              /* loc_89552 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_89552: bsr.w sub_896D6 */
        if (blaster_pause(m,a0)) return S3K_OK;
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return obj_wait(m,a0,h);
    case 0x06:                                                              /* loc_8957A */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8957A: bsr.w sub_896D6 */
        if (blaster_pause(m,a0)) return S3K_OK;
        o[COUNT39]=(uint8_t)(o[COUNT39]-1u);
        cpu_time(16,(o[COUNT39]&0x80u)?12:10);                                      /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.w */
        if (!(o[COUNT39]&0x80u)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_89550: rts */
        if (!(o[COUNT39]&0x80u)) return S3K_OK;                             /* bpl.w locret_89550 */
        cpu_time(16,24,8,18);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.l, lea, jsr CreateChild1_Normal */
        o[ROUTINE]=8;s3k_put32(o+CALLBACK,FC_loc_8956A);
        TRY(child1(m,a0,FC_ChildObjDat_89726));
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild5_ComplexAdjusted */
        return create_child5_complex_adjusted(m,a0,FC_ChildObjDat_8972E);
    case 0x08:                                                              /* loc_895A4 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_895A4: bsr.w sub_896D6 */
        if (blaster_pause(m,a0)) return S3K_OK;
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSSTMultiDelay */
        TRY(animate_multi_table(m,a0,FC_byte_89768,h,&changed));
        cpu_time(4,changed?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (changed==0) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_895C4: rts */
        if (changed==0) return S3K_OK;                                      /* tst.w d2 / beq.s */
        cpu_time(16,o[ANIM_FRAME]!=6u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (o[ANIM_FRAME]!=6u) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: locret_895C4: rts */
        if (o[ANIM_FRAME]!=6u) return S3K_OK;
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild5_ComplexAdjusted */
        S3kResult e=create_child5_complex_adjusted(m,a0,FC_ChildObjDat_89746);
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return e;
    case 0x0a:                                                              /* loc_895C6 */
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_895C6: addi.w, jsr MoveSprite2 */
        p16(o,YVEL,(uint16_t)(w16(o,YVEL)-0x20u));
        move2(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckCeilingDist */
        TRY(s3k_obj_check_ceiling_dist(m,a0,&dist,&angle));
        cpu_time(4,dist>=0?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if (dist>=0) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_895EA: rts */
        if (dist>=0) return S3K_OK;                                         /* bpl.s locret_895EA */
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: add.w, move.b, clr.w, rts */
        p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)dist));o[ROUTINE]=0x0c;p16(o,YVEL,0);
        return S3K_OK;
    case 0x0c:                                                              /* loc_895EC */
        cpu_time(12,*RAM(m,FC_RAM__unkF7C1)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: loc_895EC: tst.b, bne.s */
        if (!*RAM(m,FC_RAM__unkF7C1)) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_895F8: rts */
        if (!*RAM(m,FC_RAM__unkF7C1)) o[ROUTINE]=0x0e;
        return S3K_OK;
    case 0x0e:                                                              /* loc_895FA */
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_895FA: addi.w, jsr MoveSprite2 */
        p16(o,YVEL,(uint16_t)(w16(o,YVEL)+0x20u));
        move2(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        TRY(s3k_object_floor_distance(m,a0,0,0,&dist,&angle));
        cpu_time(4,dist>=0?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if (dist>=0) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_89624: rts */
        if (dist>=0) return S3K_OK;                                         /* bpl.s locret_89624 */
        cpu_time(16,20,20,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: add.w, move.b, move.w, clr.w, rts */
        p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)dist));o[ROUTINE]=o[O3D];p16(o,XVEL,w16(o,O3E));p16(o,YVEL,0);
        return S3K_OK;
    default:return S3K_UNMAPPED;                                            /* beyond Blaster_Index */
    }
}
/* loc_89626: the fuse / glint child */
static S3kResult blaster_child_init(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_89626: lea, jsr SetUp_ObjAttributes3 */
    TRY(setup(m,a0,FC_word_89708,3));
    cpu_time(20,24,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.l, rts */
    s3k_put32(o,FC_loc_8963E);s3k_put32(o+CALLBACK,FC_Go_Delete_Sprite);
    return S3K_OK;
}
static S3kResult blaster_child(S3kMemory *m,uint32_t a0,Host *h) {         /* loc_8963E */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_8963E: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a0));
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSST */
    TRY(animate_raw_no_sst(m,a0,FC_byte_89763,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* loc_89650: the Blaster freed from an egg prison */
static S3kResult blaster_animal(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_89650: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                 /* loc_89666 */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_89666: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,FC_ObjDat_Blaster,1));
        cpu_time(24,16,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.b, moveq, jsr Set_IndexedVelocity */
        s3k_put32(o+CALLBACK,FC_loc_8969E);o[YRAD]=0x0e;
        TRY(s3k_set_indexed_velocity(m,a0,8));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Change_FlipXWithVelocity */
        change_flip_x_with_velocity(m,a0);
        break;
    case 2:                                                                 /* loc_8968A */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8968A: jsr MoveSprite_LightGravity */
        move_sprite_light_gravity(m,a0);
        cpu_time(12,(w16(o,YVEL)&0x8000u)?10:12);                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w */
        cpu_time((w16(o,YVEL)&0x8000u)?16:12);                                      /* TONGARA-EXTRAS: 68000 time: locret_89550: rts, or jmp ObjHitFloor_DoRoutine */
        if (!(w16(o,YVEL)&0x8000u)) TRY(obj_hit_floor_do_routine(m,a0,h));  /* bmi.w locret_89550 */
        break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
    return check_delete_touch(m,a0);
}

/* ======================= Obj_TechnoSqueek =================================== */
static S3kResult squeek_reset_anim(uint8_t *o) {                           /* loc_8991C */
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8991C: clr.b, clr.b, rts */
    o[ANIM_FRAME]=0;o[ANIM_TIMER]=0;return S3K_OK;
}
static S3kResult squeek_restart(uint8_t *o) {                               /* loc_89940 */
    cpu_time(20,20,16,24,10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_89940: bclr, bset, move.w, move.l, bra.s */
    o[FLAGS38]&=(uint8_t)~2u;o[FLAGS38]|=0x20u;p16(o,TIMER,0x10);s3k_put32(o+CALLBACK,FC_loc_89926);
    return squeek_reset_anim(o);
}
static S3kResult squeek_body(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);int changed;
    switch (o[ROUTINE]) {
    case 0x00:                                                              /* loc_89842 */
        cpu_time(16,24,16,o[SUBTYPE]==4u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_89842: move.w, move.l, cmpi.b, beq.s */
        p16(o,TIMER,0x800);s3k_put32(o+CALLBACK,FC_loc_89926);
        if (o[SUBTYPE]==4u) {                                               /* beq.s loc_8989E */
            cpu_time(8,18);                                                         /* TONGARA-EXTRAS: 68000 time: loc_8989E: lea, jsr SetUp_ObjAttributes */
            TRY(setup(m,a0,FC_ObjDat3_89B12,1));
            cpu_time(16,24,20,8,18);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.l, bset, lea, jsr CreateChild1_Normal */
            o[ROUTINE]=6;s3k_put32(o+ANIM,FC_byte_89B52);o[RENDER]|=2u;
            TRY(child1(m,a0,FC_ChildObjDat_89B24));
            cpu_time(8,12,12,16,20,16);                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, bclr, rts */
            p16(o,O3E,0x400);p16(o,YVEL,0x400);p16(o,O40,0x20);o[FLAGS38]&=(uint8_t)~1u;
            return S3K_OK;
        }
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,FC_ObjDat_89B06,1));
        cpu_time(24,20,16,o[SUBTYPE]==2u?8:10);                                     /* TONGARA-EXTRAS: 68000 time: move.l, bset, cmpi.b, bne.s */
        if (o[SUBTYPE]==2u) cpu_time(20);                                           /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8987C: lea, jsr CreateChild1_Normal */
        s3k_put32(o+ANIM,FC_byte_89B2C);o[RENDER]|=1u;
        if (o[SUBTYPE]==2u) o[RENDER]|=2u;
        TRY(child1(m,a0,FC_ChildObjDat_89B24));
        cpu_time(8,12,12,16,20,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, bclr, rts */
        p16(o,O3A,0x400);p16(o,XVEL,0x400);p16(o,O3C,0x20);o[FLAGS38]&=(uint8_t)~8u;
        return S3K_OK;
    case 0x02:                                                              /* loc_898DC */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_898DC: jsr Animate_RawMultiDelayFlipX */
        TRY(animate_multi_flip(m,a0,0,h,&changed));
        cpu_time(4,changed?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (changed) cpu_time(16,o[ANIM_FRAME]!=6u?10:8);                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (changed && o[ANIM_FRAME]==6u) cpu_time(20);                             /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_898F2: jsr Swing_LeftAndRight */
        if (changed!=0 && o[ANIM_FRAME]==6u) o[FLAGS38]|=2u;                /* loc_898F2 */
        TRY(s3k_swing(m,a0,1,&changed));                                    /* Swing_LeftAndRight */
        cpu_time(12,w16(o,XVEL)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (w16(o,XVEL)) {                                                  /* beq.s loc_89906 */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
            move2(m,a0);
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
            return obj_wait(m,a0,h);
        }
        cpu_time(16,24,24);                                                         /* TONGARA-EXTRAS: 68000 time: loc_89906: move.b, move.l, move.l */
        o[ROUTINE]=4;s3k_put32(o+ANIM,FC_byte_89B42);s3k_put32(o+CALLBACK,FC_loc_89932);
        return squeek_reset_anim(o);
    case 0x04:
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8992E: jmp Animate_RawAdjustFlipX */
        return animate_adjust_flip(m,a0,0,h);                               /* loc_8992E */
    case 0x06:                                                              /* loc_8995C */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8995C: jsr Animate_RawMultiDelayFlipY */
        TRY(animate_multi_flip(m,a0,1,h,&changed));
        cpu_time(4,changed?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (changed) cpu_time(16,o[ANIM_FRAME]!=6u?10:8);                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (changed && o[ANIM_FRAME]==6u) cpu_time(20);                             /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_89972: jsr Swing_UpAndDown */
        if (changed!=0 && o[ANIM_FRAME]==6u) o[FLAGS38]|=2u;                /* loc_89972 */
        TRY(s3k_swing(m,a0,0,&changed));                                    /* Swing_UpAndDown */
        cpu_time(12,w16(o,YVEL)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (w16(o,YVEL)) {                                                  /* beq.s loc_89986 */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
            move2(m,a0);
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
            return obj_wait(m,a0,h);
        }
        cpu_time(16,24,24,10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_89986: move.b, move.l, move.l, bra.w */
        o[ROUTINE]=8;s3k_put32(o+ANIM,FC_byte_89B68);s3k_put32(o+CALLBACK,FC_loc_899A4);
        return squeek_reset_anim(o);
    case 0x08:
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_899A0: jmp Animate_RawAdjustFlipY */
        return animate_adjust_flip(m,a0,1,h);                               /* loc_899A0 */
    default:return S3K_UNMAPPED;                                            /* beyond Technosqueek_Index */
    }
}
/* loc_899B4: the tail child */
static S3kResult squeek_tail(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);uint8_t pbuf[0x4a];uint32_t pa=sext_address(w16(o,PARENT3));
    const uint8_t *pp=view(m,pa,pbuf);uint16_t d0,d1;
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_899B4: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                 /* loc_899CC */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_899CC: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,FC_word_89B1E,3));
        cpu_time(12,16,pp[SUBTYPE]==4u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: movea.w, cmpi.b, bne.s */
        if (pp[SUBTYPE]==4u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_899E6: rts */
        if (pp[SUBTYPE]==4u) o[ROUTINE]=4;
        break;
    case 2:                                                                 /* loc_899E8 */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_899E8: lea, jsr Animate_RawNoSST */
        TRY(animate_raw_no_sst(m,a0,FC_byte_89B4D,h));
        cpu_time(12,4,12,16,(pp[FLAGS38]&2u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: movea.w, moveq, move.b, btst, beq.s */
        if (pp[FLAGS38]&2u) cpu_time(4);                                            /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(4,22,16,(pp[FLAGS38]&0x20u)?10:12);                                /* TONGARA-EXTRAS: 68000 time: loc_89A04: add.w, move.w, btst, bne.w */
        cpu_time((pp[FLAGS38]&0x20u)?16:10);                                        /* TONGARA-EXTRAS: 68000 time: locret_8992C: rts, or jmp Refresh_ChildPositionAdjusted */
        d0=pp[FRAME];
        if (pp[FLAGS38]&2u) d0=2;
        d0=(uint16_t)(d0+d0);TRY(rom16(m,FC_byte_89A1A+d0,&d1));            /* move.w byte_89A1A(pc,d0.w),child_dx(a0) */
        p16(o,CHILD_DX,d1);
        if (!(pp[FLAGS38]&0x20u)) TRY(s3k_refresh_child_position_adjusted(m,a0));   /* bne.w locret_8992C */
        break;
    case 4:                                                                 /* loc_89A20 */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_89A20: lea, jsr Animate_RawNoSST */
        TRY(animate_raw_no_sst(m,a0,FC_byte_89B73,h));
        cpu_time(12,4,12,4,16,(pp[FLAGS38]&2u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: movea.w, moveq, move.b, subq.w, btst, beq.s */
        if (pp[FLAGS38]&2u) cpu_time(4);                                            /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(4,22,16,(pp[FLAGS38]&0x20u)?10:12);                                /* TONGARA-EXTRAS: 68000 time: loc_89A3E: add.w, move.w, btst, bne.w */
        cpu_time((pp[FLAGS38]&0x20u)?16:10);                                        /* TONGARA-EXTRAS: 68000 time: locret_8992C: rts, or jmp Refresh_ChildPositionAdjusted */
        d0=pp[FRAME];d0=(uint16_t)(d0-5u);
        if (pp[FLAGS38]&2u) d0=2;
        d0=(uint16_t)(d0+d0);TRY(rom16(m,(uint32_t)(FC_byte_89A54+(uint32_t)(int32_t)(int16_t)d0),&d1));
        p16(o,CHILD_DX,d1);
        if (!(pp[FLAGS38]&0x20u)) TRY(s3k_refresh_child_position_adjusted(m,a0));
        break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return s3k_child_draw_sprite(m,a0);                                     /* Child_Draw_Sprite */
}
/* loc_89A5A: the TechnoSqueek freed from an egg prison */
static S3kResult squeek_animal(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_89A5A: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                 /* loc_89A70 */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_89A70: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,FC_ObjDat_89B06,1));
        cpu_time(16,24,8,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.w, jsr Set_IndexedVelocity */
        o[YRAD]=7;s3k_put32(o+CALLBACK,FC_loc_89AB6);
        TRY(s3k_set_indexed_velocity(m,a0,0x90));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Change_FlipXWithVelocity */
        change_flip_x_with_velocity(m,a0);
        cpu_time(16,8,10);                                                          /* TONGARA-EXTRAS: 68000 time: clr.b, lea, jmp CreateChild1_Normal */
        o[SUBTYPE]=0;
        TRY(child1(m,a0,FC_ChildObjDat_89B24));                             /* jmp CreateChild1_Normal returns to the dispatcher */
        break;
    case 2:                                                                 /* loc_89AA2 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_89AA2: jsr MoveSprite_LightGravity */
        move_sprite_light_gravity(m,a0);
        cpu_time(12,(w16(o,YVEL)&0x8000u)?10:12);                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w */
        cpu_time((w16(o,YVEL)&0x8000u)?16:12);                                      /* TONGARA-EXTRAS: 68000 time: locret_8992C: rts, or jmp ObjHitFloor_DoRoutine */
        if (!(w16(o,YVEL)&0x8000u)) TRY(obj_hit_floor_do_routine(m,a0,h));
        break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
    return check_delete_touch(m,a0);
}

/* ======================= $34 callbacks ====================================== */
static S3kResult badnik_routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)counter;Host *h=(Host *)user;uint32_t a0=*address;uint8_t *o=obj(m,a0);(void)h;
    switch (code) {
    case FC_loc_8953C:                                                      /* Blaster: turn-around wait */
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_8953C: move.b, move.w, move.l, rts */
        o[ROUTINE]=4;p16(o,TIMER,0x20);s3k_put32(o+CALLBACK,FC_loc_8955A);return S3K_OK;
    case FC_loc_8955A:                                                      /* Blaster: turn round */
        cpu_time(16,20,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_8955A: neg.w, bchg, move.w */
        p16(o,XVEL,(uint16_t)-w16(o,XVEL));o[RENDER]^=1u;p16(o,TIMER,w16(o,O3A));
        /* fall through */
    case FC_loc_8956A:                                                      /* Blaster: resume walking */
        cpu_time(16,24,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_8956A: move.b, move.l, rts */
        o[ROUTINE]=2;s3k_put32(o+CALLBACK,FC_loc_8953C);return S3K_OK;
    case FC_loc_8969E: {                                                    /* Blaster animal becomes the badnik */
        int16_t d0=-0x80;
        cpu_time(20,16,16,16,24,8,16,(o[RENDER]&1u)?8:10);                          /* TONGARA-EXTRAS: 68000 time: loc_8969E: move.l, move.b, move.w, move.w, move.l, move.w, btst, beq.s */
        if (o[RENDER]&1u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_896CC: move.w, clr.w, rts */
        s3k_put32(o,FC_Obj_Blaster_2);o[ROUTINE]=2;p16(o,TIMER,0x3f);p16(o,O3A,0x7f);s3k_put32(o+CALLBACK,FC_loc_8953C);
        if (o[RENDER]&1u) d0=(int16_t)-d0;
        p16(o,XVEL,(uint16_t)d0);p16(o,YVEL,0);return S3K_OK;
    }
    case FC_loc_89926:                                                      /* TechnoSqueek: clear the pause bit */
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_89926: bclr, rts */
        o[FLAGS38]&=(uint8_t)~0x20u;return S3K_OK;
    case FC_loc_89932:                                                      /* TechnoSqueek: turn to horizontal */
        cpu_time(16,24);                                                            /* TONGARA-EXTRAS: 68000 time: loc_89932: move.b, move.l */
        o[ROUTINE]=2;s3k_put32(o+ANIM,FC_byte_89B37);return squeek_restart(o);
    case FC_loc_899A4:                                                      /* TechnoSqueek: turn to vertical */
        cpu_time(16,24,10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_899A4: move.b, move.l, bra.s */
        o[ROUTINE]=6;s3k_put32(o+ANIM,FC_byte_89B5D);return squeek_restart(o);
    case FC_loc_89AB6: {                                                    /* TechnoSqueek animal becomes the badnik */
        int16_t d0=0x400;
        cpu_time(20,16,16,24,24,8,12,20,16,(o[RENDER]&1u)?10:8);                    /* TONGARA-EXTRAS: 68000 time: loc_89AB6: move.l, move.b, move.w, move.l, move.l, move.w, move.w, bclr, btst, bne.s */
        if (!(o[RENDER]&1u)) cpu_time(4,20);                                        /* TONGARA-EXTRAS: 68000 time: neg.w, bset */
        cpu_time(12,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_89AF6: move.w, move.w, clr.w, rts */
        s3k_put32(o,FC_Obj_TechnoSqueek_2);o[ROUTINE]=2;p16(o,TIMER,0x800);s3k_put32(o+CALLBACK,FC_loc_89926);
        s3k_put32(o+ANIM,FC_byte_89B2C);p16(o,O3A,0x400);o[FLAGS38]&=(uint8_t)~8u;
        if (!(o[RENDER]&1u)) {d0=(int16_t)-d0;o[FLAGS38]|=8u;}              /* bne.s loc_89AF6 */
        p16(o,XVEL,(uint16_t)d0);p16(o,O3C,0x20);p16(o,YVEL,0);return S3K_OK;
    }
    case FC_Go_Delete_Sprite:return s3k_go_delete_sprite(m,a0);
    }
    return S3K_UNMAPPED;
}

/* loc_86D4A / loc_86D5E: the Blaster's shell and bullet children (generic projectile object, $34 = MoveFall_AnimateRaw) */
static S3kResult projectile(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);uint32_t a=a0;uint16_t c=0;
    if (code==FC_loc_86D4A) {                                               /* movea.l $3E(a0),a1 / SetUp_ObjAttributes */
        cpu_time(16,18);                                                            /* TONGARA-EXTRAS: 68000 time: loc_86D4A: movea.l, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,s3k_be32(o+O3E),1));
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, bset */
        s3k_put32(o,FC_loc_86D5E);o[SHIELD]|=8u;                            /* bset #3,shield_reaction */
    }
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_86D5E: movea.l, jsr */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: MoveFall_AnimateRaw: jsr MoveSprite */
    move1(m,a0);                                                            /* MoveFall_AnimateRaw: MoveSprite + Animate_Raw */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Animate_Raw */
    TRY(s3k_animate_raw(m,&a,&c,badnik_routine,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouchXY */
    return check_delete_touch_xy(m,a0);
}

/* ======================= dispatcher ========================================= */
S3kResult s3k_fbz_fc_badnik_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
    if (!handled) return S3K_BAD_ARGUMENT;
    *handled=1;
    if (!m) return S3K_BAD_ARGUMENT;
    Host h={bus,user};
    switch (code) {
    case FC_Obj_RetractingSpring:case FC_loc_23A0A:case FC_loc_23A26:case FC_loc_23A42:case FC_loc_23A5E:case FC_loc_23A8E:
        return retracting_spring(m,object,code,&h);
    case FC_Obj_Blaster:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: Obj_Blaster: jsr Obj_WaitOffscreen */
        return s3k_obj_wait_offscreen(m,object,FC_Obj_Blaster_2);
    case FC_Obj_Blaster_2:
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: Obj_Blaster_2: moveq, move.b, move.w, jsr */
        TRY(blaster_body(m,object,&h));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
        return check_delete_touch(m,object);
    case FC_loc_89626:return blaster_child_init(m,object);
    case FC_loc_8963E:return blaster_child(m,object,&h);
    case FC_loc_89650:return blaster_animal(m,object,&h);
    case FC_Obj_TechnoSqueek:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: Obj_TechnoSqueek: jsr Obj_WaitOffscreen */
        return s3k_obj_wait_offscreen(m,object,FC_Obj_TechnoSqueek_2);
    case FC_Obj_TechnoSqueek_2:
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: Obj_TechnoSqueek_2: moveq, move.b, move.w, jsr */
        TRY(squeek_body(m,object,&h));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
        return check_delete_touch(m,object);
    case FC_loc_899B4:return squeek_tail(m,object,&h);
    case FC_loc_89A5A:return squeek_animal(m,object,&h);
    case FC_loc_86D4A:case FC_loc_86D5E:
        if (s3k_be32(obj(m,object)+CALLBACK)==FC_MoveFall_AnimateRaw) return projectile(m,object,code,&h);
        break;
    case FC_loc_8953C:case FC_loc_8955A:case FC_loc_8956A:case FC_loc_8969E:case FC_loc_89926:case FC_loc_89932:case FC_loc_899A4:
    case FC_loc_89AB6:case FC_Go_Delete_Sprite: {                           /* $34 callbacks, run directly */
        uint32_t address=object;uint16_t counter=0;return badnik_routine(&h,m,code,&address,&counter);
    }
    default:break;
    }
    *handled=0;return S3K_OK;
}
