/* Hydrocity Zone boss group: Obj_HCZMiniboss (Act 1 mini boss, its rockets, engine, exhaust, water
 * fan/whirlpool, bubbles, player grab and defeat sequence), Obj_HCZEndBoss (Act 2 end boss with its
 * propeller, platform, missiles, geyser and the hand-off to Mushroom Hill... Marble Garden), Obj_RobotnikShip2
 * with its head and flame, and CutsceneKnux_HCZ2. Original sonic3k.asm labels are kept in comments;
 * FixBugs=0 behaviour (including data read past table ends) is preserved.
 * Routines that "jmp (a1)" through $34 are dispatched by routine_call(); object code pointers
 * (the long at object offset 0) select the case in s3k_hcz_boss_objects_call(). */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_hcz.h"
#include "s3k_hcz_boss.h"
#include "s3k_endsign.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
#ifdef S3K_TRACE
#include <stdio.h>
#undef TRY
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) {fprintf(stderr,"HCZ boss line %d: %s -> %d\n",__LINE__,#expr,(int)try_result);return try_result;}} while (0)
#endif
enum { RENDER=4,ROUTINE=5,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,GVEL=0x1c,YRAD=0x1e,
       ANIM=0x20,FRAME=0x22,ANIM_FRAME=0x23,ANIM_TIMER=0x24,COLL_SAVE=0x25,SAVED_MUS=0x26,BITS27=0x27,COLLISION=0x28,CPROP=0x29,
       STATUS=0x2a,SHIELD=0x2b,SUBTYPE=0x2c,OBJCTRL=0x2e,TIMER=0x2e,ANIMPTR=0x30,CALLBACK=0x34,FLAGS38=0x38,COUNT39=0x39,
       BYTE3A=0x3a,WORD3A=0x3a,WORD3C=0x3c,BYTE3C=0x3c,BYTE3D=0x3d,WORD3E=0x3e,WORD40=0x40,BYTE40=0x40,BYTE41=0x41,
       WORD42=0x42,BYTE42=0x42,BYTE43=0x43,WORD44=0x44,PARENT3=0x46,RESPAWN=0x48,
       P_SPINDASH=0x3d,P_CHARID=0x38,P_INVULN=0x34 };
typedef struct { S3kZ80Bus bus;void *user;S3kObjectRoutineCall external;void *external_user; } BossHost;

/* ---- small accessors -------------------------------------------------------- */
static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static void put_ram16(S3kMemory *m,uint32_t a,uint16_t v) {s3k_put16(RAM(m,a),v);}
static uint32_t word_address(uint16_t w) {return (uint32_t)(int32_t)(int16_t)w;}   /* movea.w */
static uint32_t parent3(S3kMemory *m,uint32_t a0) {return word_address(w16(obj(m,a0),PARENT3));}
static uint8_t frame_count(S3kMemory *m) {return *RAM(m,S3K_HCZB_V_INT_RUN_COUNT+3u);}   /* V_int_run_count+3 */
static uint8_t character(S3kMemory *m) {return obj(m,S3K_HCZB_PLAYER_1)[P_CHARID];}
static S3kResult rom8(S3kMemory *m,uint32_t a,uint8_t *v) {return s3k_read8(m,a,v);}
static S3kResult rom16(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t hi,lo;TRY(s3k_read8(m,a,&hi));TRY(s3k_read8(m,a+1u,&lo));*v=(uint16_t)(hi<<8|lo);return S3K_OK;
}
static S3kResult rom32(S3kMemory *m,uint32_t a,uint32_t *v) {
    uint16_t hi,lo;TRY(rom16(m,a,&hi));TRY(rom16(m,a+2u,&lo));*v=(uint32_t)hi<<16|lo;return S3K_OK;
}
static S3kResult sfx(S3kMemory *m,BossHost *h,uint32_t id) {return s3k_play_sfx(m,(uint8_t)id,h->bus,h->user);}
static S3kResult music(S3kMemory *m,BossHost *h,uint32_t id) {return s3k_play_music(m,(uint8_t)id,h->bus,h->user);}
static void move_sprite(S3kMemory *m,uint32_t a0) {s3k_move_sprite((S3kObject *)(void *)obj(m,a0));}
static void move_sprite2(S3kMemory *m,uint32_t a0) {s3k_move_sprite2((S3kObject *)(void *)obj(m,a0));}
static S3kResult setup(S3kMemory *m,uint32_t a0,uint32_t table,unsigned entry) {return s3k_set_up_obj_attributes(m,a0,&table,entry);}
/* CreateChild1_Normal; *a1 is the register as the source leaves it (first slot tried), *made=Z (success). */
static S3kResult child1_a1(S3kMemory *m,uint32_t a0,uint32_t table,uint32_t *a1,int *made) {
    uint16_t counter;int found;uint32_t first;
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: the port finding a1; the 68000 makes no such call */
    S3kResult e=s3k_allocate_object_after(m,a0,&first,&counter,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: counted again */
    TRY(e);
    unsigned n;TRY(s3k_create_child1_normal(m,a0,&table,&n));
    if (a1) *a1=first;
    if (made) *made=n!=0u;
    return S3K_OK;
}
static S3kResult child1(S3kMemory *m,uint32_t a0,uint32_t table) {unsigned n;return s3k_create_child1_normal(m,a0,&table,&n);}
static S3kResult child6(S3kMemory *m,uint32_t a0,uint32_t table) {unsigned n;return s3k_create_child6_simple(m,a0,&table,&n);}
/* AllocateObject + move.l #code,(a1); returns a1 when made. */
static S3kResult allocate(S3kMemory *m,uint32_t code,uint32_t *a1,int *made) {
    uint32_t a;uint16_t counter;int found;TRY(s3k_allocate_object(m,&a,&counter,&found));
    *made=found;if (found) {s3k_put32(obj(m,a),code);if (a1) *a1=a;}
    return S3K_OK;
}
/* CreateChild7_Normal2: like child 1 but not limited to slots after the parent (AllocateObject);
 * subtype counts 0,2,4...; each child gets the parent's mappings and art_tile. a1 is the last child. */
static S3kResult child7_normal2(S3kMemory *m,uint32_t a0,uint32_t table,uint32_t *a1,int *made) {
    uint16_t count;TRY(rom16(m,table,&count));table+=2u;uint16_t d2=0;*made=0;
    cpu_time(4,8);                                                                  /* TONGARA-EXTRAS: 68000 time: CreateChild7_Normal2: moveq, move.w */
    for (;;) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        uint32_t a;uint16_t counter;int found;TRY(s3k_allocate_object(m,&a,&counter,&found));
        if (a1) *a1=a;
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
        if (!found) return S3K_OK;                                         /* bne.s .end */
        cpu_time(12,28,20,20,12,12,8,12,4,4,12,12,8,12,4,4,12,4,count?10:14);       /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.w, move.l, move.b, move.w, move.b, move.b, ext.w, add.w, move.w, move.w, move.b, move.b, ext.w, add.w, move.w, addq.w, dbf */
        if (!count) cpu_time(4,16);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
        uint8_t *c=obj(m,a),*o=obj(m,a0);uint32_t code;TRY(rom32(m,table,&code));table+=4u;
        p16(c,PARENT3,(uint16_t)a0);s3k_put32(c+MAP,s3k_be32(o+MAP));p16(c,ART,w16(o,ART));
        s3k_put32(c,code);c[SUBTYPE]=(uint8_t)d2;
        uint8_t dx,dy;TRY(rom8(m,table,&dx));TRY(rom8(m,table+1u,&dy));table+=2u;
        c[BYTE42]=dx;p16(c,X,(uint16_t)(w16(o,X)+(uint16_t)(int16_t)(int8_t)dx));
        c[BYTE43]=dy;p16(c,Y,(uint16_t)(w16(o,Y)+(uint16_t)(int16_t)(int8_t)dy));
        d2=(uint16_t)(d2+2u);
        if (count==0u) {*made=1;return S3K_OK;}                            /* moveq #0,d0 */
        count=(uint16_t)(count-1u);
    }
}

/* ---- routine dispatch ------------------------------------------------------ */
static S3kResult routine_call(S3kMemory *m,uint32_t code,uint32_t *a0,BossHost *h);
static S3kResult boss_routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)counter;return routine_call(m,code,address,(BossHost *)user);
}
static S3kResult call34(S3kMemory *m,uint32_t a0,BossHost *h) {uint32_t a=a0;uint16_t counter=0;if(h->external)return h->external(h->external_user,m,s3k_be32(obj(m,a0)+CALLBACK),&a,&counter);return routine_call(m,s3k_be32(obj(m,a0)+CALLBACK),&a,h);}
static S3kResult wait(S3kMemory *m,uint32_t a0,BossHost *h) {uint32_t a=a0;uint16_t c=0;return s3k_object_wait(m,&a,&c,boss_routine,h);}
static S3kResult animate_raw(S3kMemory *m,uint32_t a0,BossHost *h) {uint32_t a=a0;uint16_t c=0;return s3k_animate_raw(m,&a,&c,boss_routine,h);}
static S3kResult animate_raw_no_sst(S3kMemory *m,uint32_t a0,uint32_t table,BossHost *h) {
    uint32_t a=a0;uint16_t c=0;return s3k_animate_raw_no_sst(m,&a,table,&c,boss_routine,h);
}
/* Animate_RawNoSSTMultiDelay (table) / Animate_RawMultiDelay (table 0 = $30) */
static S3kResult animate_multi(S3kMemory *m,uint32_t a0,uint32_t table,BossHost *h) {
    uint32_t a=a0;uint16_t c=0;int changed;return s3k_animate_raw_multi_delay(m,&a,table,table==0u,&c,boss_routine,h,&changed);
}
static S3kResult go_delete_sprite(S3kMemory *m,uint32_t a0) {return s3k_go_delete_sprite(m,a0);}
static S3kResult go_delete_sprite2(S3kMemory *m,uint32_t a0) {return s3k_go_delete_sprite2(m,a0);}

/* ---- generic framework routines not available natively ------------------------ */
/* Check_CameraInRange: *alive=0 when the object was removed (the original pops its caller's return address).
 * The table is {min Y, max Y, min X, max X}; the two compares after it read the words at table+8 and table+12
 * (data/code that follows the table in ROM). `cont` is the caller's return address, stored as the code pointer. */
static S3kResult check_camera_in_range(S3kMemory *m,uint32_t a0,uint32_t table,uint32_t cont,int *alive) {
    uint16_t t[7];for (unsigned i=0;i<7u;i++) TRY(rom16(m,table+2u*i,&t[i]));
    uint16_t cy=ram16(m,S3K_HCZB_CAMERA_Y_POS),cx=ram16(m,S3K_HCZB_CAMERA_X_POS);
    uint8_t *o=obj(m,a0);*alive=0;
    cpu_time(12,8,cy<t[0]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: Check_CameraInRange: move.w, cmp.w, blo.s */
    if (cy>=t[0]) {                                                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,cy>t[1]?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
        if (cy<=t[1]) {                                                             /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,8,cx<t[2]?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.s */
            if (cx>=t[2]) cpu_time(8,cx>t[3]?10:8);                                 /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (cy>=t[0] && cy<=t[1] && cx>=t[2] && cx<=t[3]) {
        cpu_time(20,8,cy>t[4]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: bclr, cmp.w, bls.s */
        if (cy>t[4]) cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(20,12,cx>t[6]?8:10);                                               /* TONGARA-EXTRAS: 68000 time: bclr, cmp.w, bls.s */
        if (cx>t[6]) cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, rts */
        o[BITS27]&=(uint8_t)~0x80u;if (cy>t[4]) o[BITS27]|=0x80u;
        o[BITS27]&=(uint8_t)~0x40u;if (cx>t[6]) o[BITS27]|=0x40u;
        s3k_put32(o,cont);*alive=1;return S3K_OK;
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Delete_Sprite_If_Not_In_Range */
    S3kResult e=s3k_delete_sprite_if_not_in_range(m,a0);                    /* loc_85C74 */
    cpu_time(8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: addq.w, rts */
    return e;
}
/* sub_85D6A / loc_85D70 / loc_85D7E: boss arena set-up; a1 is where Check_CameraInRange left it. */
static S3kResult boss_arena_begin(S3kMemory *m,uint32_t a0,uint32_t a1,BossHost *h,int mark_boss) {
    if(mark_boss) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: sub_85D6A: move.b */
    if(mark_boss)*RAM(m,S3K_HCZB_BOSS_FLAG)=1;                                           /* sub_85D6A */
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_85D70: moveq, jsr Play_Music */
    TRY(music(m,h,S3K_HCZB_CMD_FADEOUT));p16(obj(m,a0),TIMER,2*60);          /* loc_85D70 */
    cpu_time(16,20,20,20,20,16,16,16,16,16);                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w x4, move.w (a1)+ x4, rts */
    put_ram16(m,S3K_HCZB_CAMERA_STORED_MIN_Y_POS,ram16(m,S3K_HCZB_CAMERA_MIN_Y_POS));     /* loc_85D7E */
    put_ram16(m,S3K_HCZB_CAMERA_STORED_MAX_Y_POS,ram16(m,S3K_HCZB_CAMERA_TARGET_MAX_Y_POS));
    put_ram16(m,S3K_HCZB_CAMERA_STORED_MIN_X_POS,ram16(m,S3K_HCZB_CAMERA_MIN_X_POS));
    put_ram16(m,S3K_HCZB_CAMERA_STORED_MAX_X_POS,ram16(m,S3K_HCZB_CAMERA_MAX_X_POS));
    const uint32_t dst[4]={S3K_HCZB__UNKFAB0,S3K_HCZB__UNKFAB2,S3K_HCZB__UNKFAB4,S3K_HCZB__UNKFAB6};
    for (unsigned i=0;i<4u;i++) {uint16_t v;TRY(rom16(m,a1+2u*i,&v));put_ram16(m,dst[i],v);}
    return S3K_OK;
}
static S3kResult boss_arena_start(S3kMemory *m,uint32_t a0,uint32_t a1,BossHost *h) {return boss_arena_begin(m,a0,a1,h,1);}
/* loc_85CA4: boss camera lock-in, music start, then the $34 callback once the arena is closed */
static S3kResult boss_arena_run(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(16,(o[BITS27]&1u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_85CA4: btst, bne.s */
    if (!(o[BITS27]&1u)) {
        uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
        cpu_time(16,(t&0x8000u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if (t&0x8000u) {
            cpu_time(12,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.b, jsr Play_Music */
            uint8_t d0=o[SAVED_MUS];*RAM(m,S3K_HCZB_CURRENT_MUSIC+1u)=d0;
            TRY(music(m,h,d0));o[BITS27]|=1u;
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: bset */
        }
    }
    cpu_time(16,(o[BITS27]&2u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_85CC6: btst, bne.s */
    if (!(o[BITS27]&2u)) {                                                  /* loc_85CC6 */
        uint16_t d0=ram16(m,S3K_HCZB_CAMERA_Y_POS);int lock=0;
        cpu_time(12,12,(o[BITS27]&0x80u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, bmi.s */
        if (!(o[BITS27]&0x80u)) {
            cpu_time(12,d0>=ram16(m,S3K_HCZB__UNKFAB0)?10:8);                       /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
            if (d0<ram16(m,S3K_HCZB__UNKFAB0)) cpu_time(12,10);                     /* TONGARA-EXTRAS: 68000 time: move.w, bra.w */
            if (d0>=ram16(m,S3K_HCZB__UNKFAB0)) lock=1;
            else put_ram16(m,S3K_HCZB_CAMERA_MIN_Y_POS,d0);
        } else {                                                            /* loc_85CE6 */
            uint16_t d1=(uint16_t)(ram16(m,S3K_HCZB__UNKFAB2)+0x60u);
            cpu_time(12,8,4,(d0>d1)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_85CE6: move.w, addi.w, cmp.w, bhi.s */
            if (!(d0>d1)) lock=1;
        }
        if (lock) cpu_time(20,20,12,12);                                            /* TONGARA-EXTRAS: 68000 time: loc_85CF2: bset, move.w, move.w, move.w */
        if (lock) {                                                         /* loc_85CF2 */
            o[BITS27]|=2u;put_ram16(m,S3K_HCZB_CAMERA_MIN_Y_POS,ram16(m,S3K_HCZB__UNKFAB0));
            put_ram16(m,S3K_HCZB_CAMERA_TARGET_MAX_Y_POS,ram16(m,S3K_HCZB__UNKFAB2));
        }
    }
    cpu_time(16,(o[BITS27]&4u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_85D06: btst, bne.s */
    if (!(o[BITS27]&4u)) {                                                  /* loc_85D06 */
        uint16_t d0=ram16(m,S3K_HCZB_CAMERA_X_POS);int lock=0;
        cpu_time(12,16,(o[BITS27]&0x40u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.w, btst, bne.s */
        if (!(o[BITS27]&0x40u)) {
            cpu_time(12,d0>=ram16(m,S3K_HCZB__UNKFAB4)?10:8);                       /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
            if (d0<ram16(m,S3K_HCZB__UNKFAB4)) cpu_time(12,10);                     /* TONGARA-EXTRAS: 68000 time: move.w, bra.w */
            if (d0>=ram16(m,S3K_HCZB__UNKFAB4)) lock=1;
            else put_ram16(m,S3K_HCZB_CAMERA_MIN_X_POS,d0);
        } else {                                                            /* loc_85D28 */
            cpu_time(12,d0<=ram16(m,S3K_HCZB__UNKFAB6)?10:8);                       /* TONGARA-EXTRAS: 68000 time: loc_85D28: cmp.w, bls.s */
            if (d0>ram16(m,S3K_HCZB__UNKFAB6)) cpu_time(12,10);                     /* TONGARA-EXTRAS: 68000 time: move.w, bra.w */
            if (d0<=ram16(m,S3K_HCZB__UNKFAB6)) lock=1;
            else put_ram16(m,S3K_HCZB_CAMERA_MAX_X_POS,d0);
        }
        if (lock) cpu_time(20,20,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_85D36: bset, move.w, move.w */
        if (lock) {                                                         /* loc_85D36 */
            o[BITS27]|=4u;put_ram16(m,S3K_HCZB_CAMERA_MIN_X_POS,ram16(m,S3K_HCZB__UNKFAB4));
            put_ram16(m,S3K_HCZB_CAMERA_MAX_X_POS,ram16(m,S3K_HCZB__UNKFAB6));
        }
    }
    cpu_time(12,8,8,((o[BITS27]&7u)!=7u)?10:12);                                    /* TONGARA-EXTRAS: 68000 time: loc_85D48: move.b, andi.b, cmpi.b, bne.w */
    if ((o[BITS27]&7u)!=7u) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
    if ((o[BITS27]&7u)!=7u) return S3K_OK;                                  /* loc_85D48 */
    cpu_time(16,16,16,16,8);                                                        /* TONGARA-EXTRAS: 68000 time: clr.b, clr.w, clr.b, movea.l, jmp (a1) */
    o[BITS27]=0;p16(o,GVEL,0);o[SAVED_MUS]=0;return call34(m,a0,h);
}
/* ---- Child_* draw helpers ---------------------------------------------------- */
static S3kResult child_draw_touch_sprite(S3kMemory *m,uint32_t a0) {      /* Child_DrawTouch_Sprite */
    cpu_time(12,16,(obj(m,parent3(m,a0))[STATUS]&0x80u)?10:12);                     /* TONGARA-EXTRAS: 68000 time: Child_DrawTouch_Sprite: movea.w, btst, bne.w */
    if (obj(m,parent3(m,a0))[STATUS]&0x80u) return go_delete_sprite(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* loc_849D8: the parent died or left; the child becomes a flickering fragment (d0 = Set_IndexedVelocity index) */
static S3kResult child_flicker_move(S3kMemory *m,uint32_t a0,uint16_t d0) {
    cpu_time(20,20,16,18);                                                          /* TONGARA-EXTRAS: 68000 time: loc_849D8: bset, move.l, clr.b, bsr.w Set_IndexedVelocity */
    uint8_t *o=obj(m,a0);o[STATUS]|=0x80u;s3k_put32(o,S3K_HCZB_OBJ_FLICKERMOVE);o[COLLISION]=0;
    TRY(s3k_set_indexed_velocity(m,a0,d0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
static S3kResult child_draw_sprite2_flicker_move(S3kMemory *m,uint32_t a0,uint16_t d0) {   /* Child_Draw_Sprite2_FlickerMove */
    cpu_time(12,16,(obj(m,parent3(m,a0))[FLAGS38]&0x10u)?10:8);                     /* TONGARA-EXTRAS: 68000 time: Child_Draw_Sprite2_FlickerMove: movea.w, btst, bne.s */
    if (obj(m,parent3(m,a0))[FLAGS38]&0x10u) return child_flicker_move(m,a0,d0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
static S3kResult child_draw_touch_sprite_flicker_move(S3kMemory *m,uint32_t a0,uint16_t d0) {   /* Child_DrawTouch_Sprite_FlickerMove */
    cpu_time(12,16,(obj(m,parent3(m,a0))[STATUS]&0x80u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: Child_DrawTouch_Sprite_FlickerMove: movea.w, btst, bne.s */
    if (obj(m,parent3(m,a0))[STATUS]&0x80u) return child_flicker_move(m,a0,d0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
static S3kResult child_draw_touch_sprite2_flicker_move(S3kMemory *m,uint32_t a0,uint16_t d0) {  /* Child_DrawTouch_Sprite2_FlickerMove */
    uint8_t *p=obj(m,parent3(m,a0));
    cpu_time(12,16,(p[FLAGS38]&0x10u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: Child_DrawTouch_Sprite2_FlickerMove: movea.w, btst, bne.s */
    if (p[FLAGS38]&0x10u) return child_flicker_move(m,a0,d0);
    cpu_time(16,(p[STATUS]&0x80u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (p[STATUS]&0x80u) cpu_time(20,12);                                           /* TONGARA-EXTRAS: 68000 time: bset, jmp Draw_Sprite */
    if (p[STATUS]&0x80u) {obj(m,a0)[STATUS]|=0x80u;return s3k_draw_sprite(m,a0);}         /* loc_84A3C not reached */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_84A3C: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* AnimateRaw_DrawTouch */
static S3kResult animate_raw_draw_touch(S3kMemory *m,uint32_t a0,BossHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: AnimateRaw_DrawTouch: jsr Animate_RawMultiDelay */
    TRY(animate_multi(m,a0,0,h));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);
}
/* MoveChkDel */
static S3kResult move_chk_del(S3kMemory *m,uint32_t a0) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: MoveChkDel: jsr MoveSprite */
    move_sprite(m,a0);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteXY */
    return s3k_sprite_check_delete(m,a0,0,0,1);}
/* MoveSprite_LightGravity */
static void move_light_gravity(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,4,24,24,12,16,4,24,24,16);                                        /* TONGARA-EXTRAS: 68000 time: MoveSprite_LightGravity: moveq, move.w, ext.l, lsl.l, add.l, move.w, add.w, ext.l, lsl.l, add.l, rts */
    s3k_put32(o+X,s3k_be32(o+X)+(uint32_t)((int32_t)(int16_t)w16(o,XVEL)*256));
    int16_t d0=(int16_t)w16(o,YVEL);p16(o,YVEL,(uint16_t)(d0+0x20));
    s3k_put32(o+Y,s3k_be32(o+Y)+(uint32_t)((int32_t)d0*256));
}
/* ObjHitFloor_DoRoutine */
static S3kResult obj_hit_floor(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,(w16(o,YVEL)&0x8000u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: ObjHitFloor_DoRoutine: tst.w, bmi.s */
    if (w16(o,YVEL)&0x8000u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if (w16(o,YVEL)&0x8000u) return S3K_OK;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
    int16_t d1;uint8_t angle;TRY(s3k_object_floor_distance(m,a0,0,0,&d1,&angle));
    cpu_time(4,d1<0?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
    if (d1>=0) cpu_time(d1==0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (d1>0) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if (d1>0) return S3K_OK;
    cpu_time(16,16,8);                                                              /* TONGARA-EXTRAS: 68000 time: loc_848AC: add.w, movea.l, jmp (a1) */
    p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)d1));return call34(m,a0,h);
}
/* Displace_PlayerOffObject */
void s3k_displace_player_off_object(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,8,(o[STATUS]&0x18u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: Displace_PlayerOffObject: move.b, andi.b, beq.s */
    if (!(o[STATUS]&0x18u)) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(o[STATUS]&0x18u)) return;
    cpu_time(20,(o[STATUS]&0x08u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
    if (o[STATUS]&0x08u) cpu_time(8,20,20);                                         /* TONGARA-EXTRAS: 68000 time: lea, bclr, bset */
    cpu_time(20,(o[STATUS]&0x10u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_85970: bclr, beq.s */
    if (o[STATUS]&0x10u) cpu_time(8,20,20);                                         /* TONGARA-EXTRAS: 68000 time: lea, bclr, bset */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[STATUS]&0x08u) {
        o[STATUS]&=(uint8_t)~0x08u;uint8_t *p=obj(m,S3K_HCZB_PLAYER_1);
        p[STATUS]&=(uint8_t)~0x08u;p[STATUS]|=2u;                          /* Status_OnObj / Status_InAir */
    }
    if (o[STATUS]&0x10u) {
        o[STATUS]&=(uint8_t)~0x10u;uint8_t *p=obj(m,S3K_HCZB_PLAYER_2);
        p[STATUS]&=(uint8_t)~0x08u;p[STATUS]|=2u;
    }
}
/* Restore_PlayerControl / Restore_PlayerControl2 */
static void restore_player_control(S3kMemory *m,uint32_t a1) {
    cpu_time(16,20,16,16,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: Restore_PlayerControl2: clr.b, bclr, move.w, clr.b, clr.b, rts */
    uint8_t *p=obj(m,a1);p[OBJCTRL]=0;p[STATUS]&=(uint8_t)~2u;p16(p,ANIM,0x0505);p[ANIM_FRAME]=0;p[ANIM_TIMER]=0;
}
/* Play_SFX_Continuous */
static S3kResult sfx_continuous(S3kMemory *m,BossHost *h,uint32_t id) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the move.b's read */
    cpu_time(12,8,(vints&0x0fu)?10:12);                                             /* TONGARA-EXTRAS: 68000 time: Play_SFX_Continuous: move.b, andi.b, bne.w */
    if (vints&0x0fu) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (vints&0x0fu) return S3K_OK;                                                 /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (frame_count(m)&0x0fu) return S3K_OK;
#endif
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Play_SFX */
    return sfx(m,h,id);
}
/* Go_Delete_SpriteSlotted3 */
static S3kResult go_delete_sprite_slotted3(S3kMemory *m,uint32_t a0) {
    cpu_time(20,10);                                                                /* TONGARA-EXTRAS: 68000 time: Go_Delete_SpriteSlotted3: move.l, bra.s Remove_From_TrackingSlot */
    s3k_put32(obj(m,a0),S3K_HCZB_DELETE_CURRENT_SPRITE);return s3k_remove_from_tracking_slot(m,a0);
}
/* Sprite_CheckDeleteTouchSlotted */
static S3kResult sprite_check_delete_touch_slotted(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,(o[STATUS]&0x80u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: Sprite_CheckDeleteTouchSlotted: tst.b, bmi.s */
    if (o[STATUS]&0x80u) return go_delete_sprite_slotted3(m,a0);
    uint16_t d0=(uint16_t)((w16(o,X)&0xff80u)-ram16(m,S3K_HCZB_CAMERA_X_POS_COARSE_BACK));
    cpu_time(12,8,12,8,(d0>0x280u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w, bhi.s */
    if (d0>0x280u) {                                                       /* Go_Delete_SpriteSlotted */
        uint16_t r=w16(o,RESPAWN);
        cpu_time(12,r?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: Go_Delete_SpriteSlotted: move.w, beq.s */
        if (r) cpu_time(4,16);                                                      /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: Go_Delete_SpriteSlotted2: move.l, bset */
        if (r) *RAM(m,word_address(r))&=0x7fu;                             /* bclr #7,(a2) */
        s3k_put32(o,S3K_HCZB_DELETE_CURRENT_SPRITE);o[STATUS]|=0x80u;
        return s3k_remove_from_tracking_slot(m,a0);
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* StartNewLevel */
static void start_new_level(S3kMemory *m,uint16_t d0) {
    cpu_time(12,12,16,16,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: StartNewLevel: move.w, move.w, move.w, clr.b, clr.b, rts */
    put_ram16(m,S3K_HCZB_CURRENT_ZONE_AND_ACT,d0);put_ram16(m,S3K_HCZB_APPARENT_ZONE_AND_ACT,d0);put_ram16(m,S3K_HCZB_RESTART_LEVEL_FLAG,1);
    *RAM(m,S3K_HCZB_LAST_STAR_POST_HIT)=0;*RAM(m,S3K_HCZB_SPECIAL_BONUS_ENTRY_FLAG)=0;
}
/* sub_65DD6: the transition-music fader (Knuckles theme) */
static S3kResult make_knuckles_music_fader(S3kMemory *m) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_65DD6: jsr AllocateObject */
    uint32_t a1;int made;TRY(allocate(m,S3K_HCZB_OBJ_SONG_FADE_TRANSITION,&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_65DEA: rts */
    if (made) obj(m,a1)[SUBTYPE]=(uint8_t)S3K_HCZB_MUS_KNUCKLES;
    return S3K_OK;
}
/* Animate_RawGetFaster */
static S3kResult animate_raw_get_faster(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);uint32_t a1=s3k_be32(o+ANIMPTR);
    uint8_t old=o[FLAGS38];o[FLAGS38]|=0x20u;
    cpu_time(16,20,(old&0x20u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: Animate_RawGetFaster: movea.l, bset, bne.s */
    if (!(old&0x20u)) cpu_time(16,16);                                              /* TONGARA-EXTRAS: 68000 time: move.b, clr.b */
    if (!(old&0x20u)) {TRY(rom8(m,a1,&o[TIMER]));o[TIMER+1u]=0;}    /* move.b (a1),$2E(a0) / clr.b $2F(a0) */
    o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
    cpu_time(16,(o[ANIM_TIMER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_84714: subq.b, bpl.s */
    if (!(o[ANIM_TIMER]&0x80u)) cpu_time(4,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_8474C: moveq, rts */
    if (!(o[ANIM_TIMER]&0x80u)) return S3K_OK;
    uint8_t d2=o[TIMER];uint16_t d0=(uint16_t)(o[ANIM_FRAME]+1u);d0=(uint8_t)d0;
    uint8_t d1;TRY(rom8(m,a1+2u+d0,&d1));
    cpu_time(12,4,12,4,14,(d1&0x80u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, addq.b, move.b, bpl.s */
    if (d1&0x80u) {
        d0=0;TRY(rom8(m,a1+2u,&d1));
        cpu_time(4,12,4,d2?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, move.b, tst.b, beq.s */
        if (d2==0) {                                                       /* loc_84750 */
            o[ANIM_FRAME]=(uint8_t)d0;o[FRAME]=d1;o[ANIM_TIMER]=d2;
            uint8_t c=(uint8_t)(o[TIMER+1u]+1u);o[TIMER+1u]=c;
            uint8_t lim;TRY(rom8(m,a1+1u,&lim));
            cpu_time(12,12,12,12,4,12,12,c<lim?10:8);                               /* TONGARA-EXTRAS: 68000 time: loc_84750: move.b x3, move.b, addq.b, move.b, cmp.b, blo.s */
            if (c<lim) cpu_time(4,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_8477C: moveq, rts */
            if (c<lim) return S3K_OK;
            cpu_time(20,16,16,16);                                                  /* TONGARA-EXTRAS: 68000 time: bclr, clr.b, movea.l, jsr (a2) */
            o[FLAGS38]&=(uint8_t)~0x20u;o[TIMER+1u]=0;TRY(call34(m,a0,h));
            cpu_time(4,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_8477C: moveq, rts */
            return S3K_OK;
        }
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: subq.b, move.b */
        d2=(uint8_t)(d2-1u);o[TIMER]=d2;
    }
    cpu_time(12,12,12,4,16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_8473C: move.b x3, moveq, rts */
    o[ANIM_FRAME]=(uint8_t)d0;o[FRAME]=d1;o[ANIM_TIMER]=d2;return S3K_OK;      /* loc_8473C */
}
/* Animate_RawGetSlower */
static S3kResult animate_raw_get_slower(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);uint32_t a1=s3k_be32(o+ANIMPTR);
    uint8_t old=o[FLAGS38];o[FLAGS38]|=0x20u;
    cpu_time(16,20,(old&0x20u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: Animate_RawGetSlower: movea.l, bset, bne.s */
    if (!(old&0x20u)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: clr.w */
    if (!(old&0x20u)) p16(o,TIMER,0);
    o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
    cpu_time(16,(o[ANIM_TIMER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_84790: subq.b, bpl.s */
    if (!(o[ANIM_TIMER]&0x80u)) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(o[ANIM_TIMER]&0x80u)) return S3K_OK;
    uint8_t d2=o[TIMER];uint16_t d0=(uint8_t)(o[ANIM_FRAME]+1u);
    uint8_t d1;TRY(rom8(m,a1+1u+d0,&d1));
    cpu_time(12,4,12,4,14,(d1&0x80u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, addq.b, move.b, bpl.s */
    if (d1&0x80u) cpu_time(4,12,4);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addq.b */
    if (d1&0x80u) {d0=0;TRY(rom8(m,a1+1u,&d1));d2=(uint8_t)(d2+1u);}
    o[ANIM_FRAME]=(uint8_t)d0;o[FRAME]=d1;o[ANIM_TIMER]=d2;
    uint8_t lim;TRY(rom8(m,a1,&lim));
    cpu_time(12,12,12,8,d2>=lim?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_847B0: move.b x3, cmp.b, bhs.s */
    if (d2<lim) cpu_time(12,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    if (d2<lim) {o[TIMER]=d2;return S3K_OK;}
    uint8_t c=(uint8_t)(o[TIMER+1u]+1u);o[TIMER+1u]=c;                      /* loc_847C6 */
    uint8_t lim2;TRY(rom8(m,a1+1u,&lim2));
    cpu_time(12,4,12,12,c<lim2?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_847C6: move.b, addq.b, move.b, cmp.b, blo.s */
    if (c<lim2) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
    if (c<lim2) return S3K_OK;
    cpu_time(20,16,16,8);                                                           /* TONGARA-EXTRAS: 68000 time: bclr, clr.b, movea.l, jmp (a2) */
    o[FLAGS38]&=(uint8_t)~0x20u;o[TIMER+1u]=0;return call34(m,a0,h);
}

/* ======================================================================================
 * Obj_HCZMiniboss
 * ====================================================================================== */
/* sub_6AAB6: the boss splashes into the water */
static S3kResult miniboss_splash(S3kMemory *m,uint32_t a0,BossHost *h) {
    cpu_time(20,4,20);                                                              /* TONGARA-EXTRAS: 68000 time: sub_6AAB6: bset, moveq, jsr Play_SFX */
    obj(m,a0)[FLAGS38]|=0x80u;TRY(sfx(m,h,S3K_HCZB_SFX_SPLASH));
    cpu_time(16,8,12);                                                              /* TONGARA-EXTRAS: 68000 time: clr.w, lea, jmp CreateChild1_Normal */
    put_ram16(m,S3K_HCZB_SLOTTED_OBJECT_BITS,0);
    return child1(m,a0,S3K_HCZB_CHILDOBJDAT_6AD7E);
}
/* sub_6AAA0 */
static S3kResult miniboss_check_splash(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(16,(o[FLAGS38]&0x80u)?10:12);                                          /* TONGARA-EXTRAS: 68000 time: sub_6AAA0: btst, bne.w */
    if (o[FLAGS38]&0x80u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_69F78: rts */
    if (o[FLAGS38]&0x80u) return S3K_OK;
    cpu_time(12,12,(w16(o,Y)<ram16(m,S3K_HCZB_WATER_LEVEL))?10:12);                 /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.w */
    if (w16(o,Y)<ram16(m,S3K_HCZB_WATER_LEVEL)) cpu_time(16);                       /* TONGARA-EXTRAS: 68000 time: locret_69F78: rts */
    if (w16(o,Y)<ram16(m,S3K_HCZB_WATER_LEVEL)) return S3K_OK;
    return miniboss_splash(m,a0,h);
}
/* sub_6AAD2: pick the side/column of the next dive from byte_6AB0A */
static S3kResult miniboss_pick_dive(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint16_t d0=o[BYTE3A];o[BYTE3A]=(uint8_t)(o[BYTE3A]+2u);d0&=0x0eu;
    uint32_t a1=S3K_HCZB_BYTE_6AB0A+d0;uint8_t b;TRY(rom8(m,a1,&b));
    d0=b;if (!b) d0=0x100;
    uint16_t d2=0x400;if (d0>=0xa0u) d2=(uint16_t)-d2;
    cpu_time(12,16,8,12,8,b?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: sub_6AAD2: move.b, addq.b, andi.w, lea, move.b, bne.s */
    if (!b) cpu_time(8);                                                            /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(8,8,(d0<0xa0u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_6AAEA: move.w, cmpi.w, blo.s */
    if (d0>=0xa0u) cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,12,4,12,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: loc_6AAF6: move.w, move.w, add.w, move.w, move.b, rts */
    p16(o,WORD40,d2);p16(o,X,(uint16_t)(ram16(m,S3K_HCZB_CAMERA_X_POS)+d0));
    return rom8(m,a1+1u,&o[COUNT39]);
}
/* sub_6AC48: hit flash, defeat */
static S3kResult miniboss_hit(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,o[COLLISION]?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: sub_6AC48: tst.b, bne.s */
    if (o[COLLISION]) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: locret_6ACA4: rts */
    if (o[COLLISION]) return S3K_OK;
    cpu_time(12,o[CPROP]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!o[CPROP]) {                                                        /* loc_6ACA6 */
        cpu_time(20,24,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6ACA6: move.l, move.l, lea, jsr CreateChild1_Normal */
        s3k_put32(o,S3K_HCZB_WAIT_FADETOLEVELMUSIC);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6A22A);
        TRY(child1(m,a0,S3K_HCZB_CHILD6_CREATEBOSSEXPLOSION));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp BossDefeated_StopTimer */
        return s3k_boss_defeated(m,a0,1,h->bus,h->user);
    }
    cpu_time(12,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!o[ANIM]) cpu_time(16,4,20);                                                /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
    if (!o[ANIM]) {o[ANIM]=0x20;TRY(sfx(m,h,S3K_HCZB_SFX_BOSSHIT));}
    o[STATUS]|=0x40u;                                                       /* loc_6AC68 */
    uint16_t d0=(o[ANIM]&1u)?0:2*7;
    cpu_time(20,4,16,(o[ANIM]&1u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_6AC68: bset, moveq, btst, bne.s */
    if (!(o[ANIM]&1u)) cpu_time(8);                                                 /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(8,12,20);                                                              /* TONGARA-EXTRAS: 68000 time: loc_6AC7C: lea, lea, jsr CopyWordData_7 */
    TRY(s3k_copy_word_data(m,S3K_HCZB_WORD_6ACC6,S3K_HCZB_WORD_6ACD4+d0,7));
    o[ANIM]=(uint8_t)(o[ANIM]-1u);
    cpu_time(16,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if (o[ANIM]) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: locret_6ACA4: rts */
    if (o[ANIM]) return S3K_OK;
    cpu_time(20,16,o[FRAME]?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: bclr, cmpi.b, bne.s */
    if (!o[FRAME]) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_6ACA4: rts */
    o[STATUS]&=(uint8_t)~0x40u;
    if (o[FRAME]==0) o[COLLISION]=o[COLL_SAVE];
    return S3K_OK;
}
/* Obj_HCZMiniboss */
static S3kResult miniboss_start(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: Obj_HCZMiniboss: lea, jsr Check_CameraInRange */
    int alive;TRY(check_camera_in_range(m,a0,S3K_HCZB_WORD_69ED2,S3K_HCZB_OBJ_HCZMINIBOSS+10u,&alive));
    if (!alive) return S3K_OK;
    cpu_time(20,16,16,4,20);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.b, st, moveq, jsr Load_PLC */
    s3k_put32(obj(m,a0),S3K_HCZB_LOC_69EDA);
    *RAM(m,S3K_HCZB_BOSS_FLAG)=1;*RAM(m,S3K_HCZB_EVENTS_BG+0x16u)=0xff;
    TRY(s3k_load_plc(m,(uint16_t)S3K_HCZB_PLCID_5B,0));
    cpu_time(16,8,12);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, lea, jmp CreateChild1_Normal */
    put_ram16(m,S3K_HCZB_CAMERA_MIN_Y_POS,0x300);
    return child1(m,a0,S3K_HCZB_CHILDOBJDAT_6AD6E);
}
/* loc_69EDA: wait for the camera to reach the arena */
static S3kResult miniboss_arena(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(16,(o[FLAGS38]&1u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_69EDA: btst, bne.s */
    if (!(o[FLAGS38]&1u)) {                                                 /* loc_69EDA */
        uint16_t d0=0x638;
        cpu_time(8,12,(d0>ram16(m,S3K_HCZB_CAMERA_Y_POS))?10:8);                    /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhi.s */
        if (!(d0>ram16(m,S3K_HCZB_CAMERA_Y_POS))) cpu_time(20,12,12,12);            /* TONGARA-EXTRAS: 68000 time: bset, move.w, move.w, move.w */
        if (!(d0>ram16(m,S3K_HCZB_CAMERA_Y_POS))) {
            o[FLAGS38]|=1u;put_ram16(m,S3K_HCZB_CAMERA_MIN_Y_POS,d0);put_ram16(m,S3K_HCZB_CAMERA_MAX_Y_POS,d0);
            put_ram16(m,S3K_HCZB_CAMERA_TARGET_MAX_Y_POS,d0);
        }
    }
    uint16_t d0=0x3680,d1=ram16(m,S3K_HCZB_CAMERA_X_POS);                   /* loc_69EFE */
    cpu_time(16,8,12,12,4,(d0>d1)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_69EFE: btst, move.w, move.w, move.w, cmp.w, bhi.s */
    if (!(d0>d1)) cpu_time(20,12,12);                                               /* TONGARA-EXTRAS: 68000 time: bset, move.w, move.w */
    put_ram16(m,S3K_HCZB_CAMERA_MIN_X_POS,d1);
    if (!(d0>d1)) {o[FLAGS38]|=2u;put_ram16(m,S3K_HCZB_CAMERA_MIN_X_POS,d0);put_ram16(m,S3K_HCZB_CAMERA_MAX_X_POS,d0);}
    cpu_time(16,(o[FLAGS38]==3u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_69F22: cmpi.b, beq.s */
    if (o[FLAGS38]!=3u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[FLAGS38]!=3u) return S3K_OK;                                      /* loc_69F22 */
    cpu_time(20,20,20,16,24,4,20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_69F2C: move.w, move.w, move.l, move.w, move.l, moveq, jsr Play_Music */
    put_ram16(m,S3K_HCZB_CAMERA_STORED_MAX_X_POS,ram16(m,S3K_HCZB_CAMERA_MAX_X_POS));    /* loc_69F2C */
    p16(o,WORD44,w16(o,Y));s3k_put32(o,S3K_HCZB_OBJ_WAIT);p16(o,TIMER,2*60);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_69F64);
    TRY(music(m,h,S3K_HCZB_CMD_FADEOUT));o[FLAGS38]|=8u;
    cpu_time(20,8,12);                                                              /* TONGARA-EXTRAS: 68000 time: bset, lea, jmp PalLoad_Line1 */
    uint32_t pal=S3K_HCZB_PAL_HCZMINIBOSS;return s3k_pal_load_line1(m,&pal);
}
/* loc_6A046: start a dive */
static S3kResult miniboss_dive(S3kMemory *m,uint32_t a0,BossHost *h) {
    cpu_time(16,4,20);                                                              /* TONGARA-EXTRAS: 68000 time: loc_6A046: move.b, moveq, jsr Play_SFX */
    uint8_t *o=obj(m,a0);o[ROUTINE]=0x0a;TRY(sfx(m,h,S3K_HCZB_SFX_ROLL));
    cpu_time(20,20,16,16,24,16);                                                    /* TONGARA-EXTRAS: 68000 time: bset, bclr, move.w, move.w, move.l, rts */
    o[FLAGS38]|=0x40u;o[FLAGS38]&=(uint8_t)~0x80u;p16(o,YVEL,0x400);p16(o,TIMER,0x47);
    s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6A098);return S3K_OK;
}
/* loc_6A042 */
static S3kResult miniboss_pick_and_dive(S3kMemory *m,uint32_t a0,BossHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6A042: bsr.w sub_6AAD2 */
    TRY(miniboss_pick_dive(m,a0));return miniboss_dive(m,a0,h);
}
/* the main loop (Obj_HCZ_MinibossLoop) */
static S3kResult miniboss_loop(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_HCZ_MinibossLoop: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                 /* loc_69FAA */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_69FAA: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_HCZB_OBJDAT_HCZMINIBOSS_LOOP,1));o[CPROP]=6;o[YRAD]=0x28;o[FLAGS38]|=8u;
        cpu_time(16,16,20,16,16,24,8,12);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bset, move.w, move.w, move.l, lea, jmp CreateChild1_Normal */
        p16(o,YVEL,0x100);p16(o,TIMER,0xdf);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_69FF0);
        TRY(child1(m,a0,S3K_HCZB_CHILD1_HCZMINIBOSS_ROCKETSENGINE));break;
    case 2:case 6:                                                          /* loc_69FE4 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_69FE4: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 4:case 8:case 0x14:                                                /* loc_6A00A */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6A00A: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 0x0a:                                                              /* loc_6A076 */
        cpu_time(16,(o[FLAGS38]&0x80u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_6A076: btst, bne.s */
        if (!(o[FLAGS38]&0x80u)) {                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,12,(w16(o,Y)<ram16(m,S3K_HCZB_WATER_LEVEL))?10:8);          /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.s */
            if (w16(o,Y)>=ram16(m,S3K_HCZB_WATER_LEVEL)) cpu_time(18);              /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6AAB6 */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (!(o[FLAGS38]&0x80u) && w16(o,Y)>=ram16(m,S3K_HCZB_WATER_LEVEL)) TRY(miniboss_splash(m,a0,h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6A08C: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp ObjHitFloor_DoRoutine */
        TRY(obj_hit_floor(m,a0,h));break;
    case 0x0c: {                                                            /* loc_6A0C2 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6A0C2: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        int16_t d1;uint8_t angle;TRY(s3k_object_floor_distance(m,a0,0,0,&d1,&angle));
        cpu_time(16,12);                                                            /* TONGARA-EXTRAS: 68000 time: add.w, jmp Obj_Wait */
        p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)d1));TRY(wait(m,a0,h));break;
    }
    case 0x0e:                                                              /* loc_6A0F8 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6A0F8: bsr.w sub_6AAA0 */
        TRY(miniboss_check_splash(m,a0,h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12,12,(w16(o,Y)<=w16(o,WORD44))?10:12);                            /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bls.w */
        if (!(w16(o,Y)<=w16(o,WORD44))) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (w16(o,Y)<=w16(o,WORD44)) TRY(miniboss_dive(m,a0,h));
        break;
    case 0x10: {                                                            /* loc_6A110 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6A110: bsr.w sub_6AAA0 */
        TRY(miniboss_check_splash(m,a0,h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        uint16_t d0=(uint16_t)(w16(o,WORD44)+0x108u);
        cpu_time(12,8,12,(d0<w16(o,Y))?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bhs.s */
        if (d0<w16(o,Y)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
        if (d0<w16(o,Y)) break;
        cpu_time(16,20,12,8,12,(w16(o,WORD40)&0x8000u)?8:10);                       /* TONGARA-EXTRAS: 68000 time: loc_6A12A: move.b, bclr, move.w, move.w, tst.w, bpl.s */
        if (w16(o,WORD40)&0x8000u) cpu_time(4);                                     /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6A146: move.w, move.w, move.l, rts */
        o[ROUTINE]=0x12;o[FLAGS38]&=(uint8_t)~0x80u;p16(o,Y,d0);             /* loc_6A12A */
        d0=0x180;if (w16(o,WORD40)&0x8000u) d0=(uint16_t)-d0;
        p16(o,XVEL,d0);p16(o,TIMER,0x3f);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6A16C);break;
    }
    case 0x12:                                                              /* loc_6A15A */
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_6A15A: addi.w, jsr MoveSprite2 */
        p16(o,YVEL,(uint16_t)(w16(o,YVEL)+0x20u));move_sprite2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 0x16:                                                              /* loc_6A216 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6A216: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12,12,(w16(o,Y)<=w16(o,WORD44))?10:12);                            /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bls.w */
        if (!(w16(o,Y)<=w16(o,WORD44))) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (w16(o,Y)<=w16(o,WORD44)) TRY(miniboss_pick_and_dive(m,a0,h));
        break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6AC48 */
    TRY(miniboss_hit(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);
}

/* ---- rockets and exhaust ----------------------------------------------------- */
/* sub_6AB76: d1 = sign-extended twist table entry, a2 = parent */
static S3kResult twist_lookup(S3kMemory *m,uint32_t a0,uint8_t d0,int16_t *d1,uint32_t *a2) {
    cpu_time(8,(d0<0x80u)?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: sub_6AB76: cmpi.b, blo.s */
    if (d0>=0x80u) cpu_time(4,4,4);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, sub.b, move.b */
    cpu_time(12,14,4,12,16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_6AB82: lea, move.b, ext.w, movea.w, rts */
    if (d0>=0x80u) d0=(uint8_t)(0xffu-d0);
    uint8_t v;TRY(rom8(m,S3K_HCZB_HCZMINIBOSS_ROCKETTWISTLOOKUP+d0,&v));
    *d1=(int16_t)(int8_t)v;*a2=parent3(m,a0);return S3K_OK;
}
/* sub_6AB1A: orbit the boss and pick the frame/priority */
static S3kResult rocket_update(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint8_t d2=o[BYTE40];int16_t d1;uint32_t a2;
    cpu_time(12,16,18,4,12,18);                                                     /* TONGARA-EXTRAS: 68000 time: sub_6AB1A: move.b, add.b, bsr.w sub_6AB60, moveq, move.b, bsr.w sub_6AB76 */
    o[BYTE3C]=(uint8_t)(o[BYTE3C]+d2);                                      /* sub_6AB60 */
    TRY(twist_lookup(m,a0,o[BYTE3C],&d1,&a2));p16(o,X,(uint16_t)(w16(obj(m,a2),X)+(uint16_t)d1));
    cpu_time(12,4,12,16,16,18,4,12,18);                                             /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, rts, add.b, bsr.w sub_6AB94, moveq, move.b, bsr.s sub_6AB76 */
    o[BYTE3D]=(uint8_t)(o[BYTE3D]+d2);                                      /* sub_6AB94 */
    TRY(twist_lookup(m,a0,o[BYTE3D],&d1,&a2));p16(o,Y,(uint16_t)(w16(obj(m,a2),Y)+(uint16_t)d1));
    uint16_t d0=(uint16_t)(o[BYTE3D]>>4);
    cpu_time(12,4,12,16,4,12,14,22,16,8,((uint8_t)d0<8u)?10:8);                     /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, rts, moveq, move.b, lsr.w, move.b, move.w, cmpi.b, blo.s */
    if ((uint8_t)d0>=8u) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_6AB4E: rts */
    TRY(rom8(m,S3K_HCZB_BYTE_6AB50+d0,&o[FRAME]));
    p16(o,PRIORITY,0x200);if ((uint8_t)d0>=8u) p16(o,PRIORITY,0x280);
    return S3K_OK;
}
static S3kResult rocket(S3kMemory *m,uint32_t a0,BossHost *h) {         /* Obj_HCZMiniboss_Rockets */
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_HCZMiniboss_Rockets: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                 /* loc_6A2DE */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6A2DE: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_HCZB_OBJDAT_HCZMINIBOSS_ROCKETS,1));o[FLAGS38]|=0x40u;
        cpu_time(20,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: bset, lea, jmp CreateChild1_Normal */
        TRY(child1(m,a0,S3K_HCZB_CHILDOBJDAT_6AD76));break;
    case 2: {                                                               /* loc_6A2F8 */
        o[COLLISION]=0;
        cpu_time(16,12,16,(obj(m,parent3(m,a0))[FLAGS38]&8u)?12:10);                /* TONGARA-EXTRAS: 68000 time: loc_6A2F8: clr.b, movea.w, btst, beq.w */
        if (!(obj(m,parent3(m,a0))[FLAGS38]&8u)) cpu_time(16);                      /* TONGARA-EXTRAS: 68000 time: locret_69F78: rts */
        if (!(obj(m,parent3(m,a0))[FLAGS38]&8u)) break;
        o[ROUTINE]=4;o[BYTE40]=1;p16(o,TIMER,0x3f);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6A356);
        uint8_t d0=o[SUBTYPE];uint16_t v;TRY(rom16(m,S3K_HCZB_WORD_6A344+d0,&v));p16(o,WORD3C,v);
        cpu_time(16,16,16,24,4,12,22,8,(d0<4u)?10:8);                               /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.l, moveq, move.b, move.w, cmpi.b, blo.s */
        if (d0>=4u) cpu_time(20,16);                                                /* TONGARA-EXTRAS: 68000 time: bset, move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_6A342: rts */
        if (d0<4u) break;
        o[RENDER]|=1u;o[ROUTINE]=6;break;
    }
    case 4:case 8:                                                          /* loc_6A34C / loc_6A37A */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6A34C: bsr.w sub_6AB1A */
        TRY(rocket_update(m,a0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 6:                                                                 /* loc_6A36C */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6A36C: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 0x0a:                                                              /* loc_6A404 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6A404: bsr.w sub_6AB1A */
        TRY(rocket_update(m,a0));
        cpu_time(12,16,(obj(m,parent3(m,a0))[FLAGS38]&8u)?10:12);                   /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.w */
        if (obj(m,parent3(m,a0))[FLAGS38]&8u) cpu_time(16);                         /* TONGARA-EXTRAS: 68000 time: locret_69F78: rts */
        if (obj(m,parent3(m,a0))[FLAGS38]&8u) break;
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_6A416: move.b, rts */
        o[ROUTINE]=0x0c;break;                                              /* loc_6A416 */
    case 0x0c: {                                                            /* loc_6A41E */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6A41E: bsr.w sub_6AB1A */
        TRY(rocket_update(m,a0));uint8_t d1;TRY(rom8(m,S3K_HCZB_BYTE_6A45C+(o[SUBTYPE]>>1),&d1));
        cpu_time(4,12,8,14,12,(d1==o[BYTE3C])?10:8);                                /* TONGARA-EXTRAS: 68000 time: moveq, move.b, lsr.b, move.b, cmp.b, beq.s */
        if (d1!=o[BYTE3C]) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
        if (d1!=o[BYTE3C]) break;
        cpu_time(16,16,16,16,24,20,16);                                             /* TONGARA-EXTRAS: 68000 time: loc_6A436: move.b, clr.b, move.b, move.w, move.l, bset, rts */
        o[ROUTINE]=8;o[COLLISION]=0;o[BYTE40]=2;p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6A3C4);   /* loc_6A436 */
        o[FLAGS38]|=0x40u;break;
    }
    default:return S3K_UNMAPPED;
    }
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Child_DrawTouch_Sprite_FlickerMove */
    return child_draw_touch_sprite_flicker_move(m,a0,0x20);
}
/* sub_6ABA8: rocket exhaust position from the rocket's angle */
static S3kResult exhaust_position(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint32_t a2=parent3(m,a0);uint8_t *p=obj(m,a2);
    uint16_t d0=(uint16_t)((p[BYTE3D]>>3)&0xfffeu);
    uint16_t pri;TRY(rom16(m,S3K_HCZB_WORD_6ABF8+d0,&pri));p16(o,PRIORITY,pri);
    uint8_t b1,b2;TRY(rom8(m,S3K_HCZB_BYTE_6AC18+d0,&b1));TRY(rom8(m,S3K_HCZB_BYTE_6AC18+d0+1u,&b2));
    int16_t d1=(int8_t)b1,d2=(int8_t)b2;
    cpu_time(12,4,12,12,8,22,12,8,4,16,(p[RENDER]&1u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: sub_6ABA8: movea.w, moveq, move.b, lsr.w, andi.w, move.w, lea, move.b, ext.w, btst, beq.s */
    if (p[RENDER]&1u) cpu_time(4,20);                                               /* TONGARA-EXTRAS: 68000 time: neg.w, bset */
    cpu_time(8,4,12,4,12,12,4,12,8,22,16);                                          /* TONGARA-EXTRAS: 68000 time: loc_6ABD6: move.b, ext.w, move.w, add.w, move.w, move.w, add.w, move.w, lsr.w, move.b, rts */
    if (p[RENDER]&1u) {d1=(int16_t)-d1;o[RENDER]|=1u;}
    p16(o,X,(uint16_t)(w16(p,X)+(uint16_t)d1));p16(o,Y,(uint16_t)(w16(p,Y)+(uint16_t)d2));
    return rom8(m,S3K_HCZB_BYTE_6AC38+(uint32_t)(d0>>1),&o[FRAME]);
}
/* loc_6A47C */
static S3kResult exhaust_draw(S3kMemory *m,uint32_t a0) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *p=obj(m,parent3(m,a0));
    cpu_time(12,16,(p[STATUS]&0x80u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_6A47C: movea.w, btst, bne.s */
    if (p[STATUS]&0x80u) cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: loc_6A4A2: jmp Go_Delete_Sprite */
    if (p[STATUS]&0x80u) return go_delete_sprite(m,a0);                    /* loc_6A4A2 */
    cpu_time(16,(p[FLAGS38]&0x40u)?10:12);                                          /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (p[FLAGS38]&0x40u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_69F78: rts */
    if (p[FLAGS38]&0x40u) return S3K_OK;
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,(vints&1u)?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (vints&1u) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: locret_69F78: rts */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (vints&1u) return S3K_OK;                                                    /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (frame_count(m)&1u) return S3K_OK;
#endif
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);
}
/* ---- ground splash ------------------------------------------------------------ */
static S3kResult splash_start(S3kMemory *m,uint32_t a0) {                 /* loc_6A4C8 */
    uint32_t table=S3K_HCZB_OBJSLOT_6AD30;int allocated;
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_6A4C8: lea, jsr SetUp_ObjAttributesSlotted */
    TRY(s3k_set_up_obj_attributes_slotted(m,a0,&table,&allocated));
    if (!allocated) return S3K_OK;
    uint8_t *o=obj(m,a0);
    cpu_time(20,20,12,o[SUBTYPE]?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.l, tst.b, beq.s */
    if (o[SUBTYPE]) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(24,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_6A4EA: move.l, rts */
    p16(o,Y,ram16(m,S3K_HCZB_WATER_LEVEL));s3k_put32(o,S3K_HCZB_OBJ_WAIT);
    if (o[SUBTYPE]) p16(o,TIMER,7);
    s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6A4F4);return S3K_OK;
}
static S3kResult splash_draw(S3kMemory *m,uint32_t a0,BossHost *h) {      /* loc_6A504 */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_6A504: lea, jsr Animate_RawNoSST */
    TRY(animate_raw_no_sst(m,a0,S3K_HCZB_BYTE_6AE3B,h));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
    uint32_t dplc=S3K_HCZB_DPLCPTR_HCZMINIBOSSSPLASH;TRY(s3k_perform_dplc(m,a0,&dplc));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* ---- player handling (sub_6A986 .. sub_6AA30) ---------------------------------- */
static void release_player(S3kMemory *m,uint16_t d0) {                    /* sub_6A996 */
    cpu_time(4,20,16,16,16);                                                        /* TONGARA-EXTRAS: 68000 time: sub_6A996: movea.w, bset, clr.b, move.w, rts */
    uint8_t *p=obj(m,word_address(d0));p[STATUS]|=2u;p[OBJCTRL]=0;p16(p,PRIORITY,0x100);
}
static void release_players(S3kMemory *m,uint32_t a0) {                   /* loc_6A986 */
    uint8_t *o=obj(m,a0);
    cpu_time(12,w16(o,WORD42)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_6A986: move.w, beq.s */
    if (w16(o,WORD42)) cpu_time(18);                                                /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6A996 */
    if (w16(o,WORD42)) release_player(m,w16(o,WORD42));
    cpu_time(12,w16(o,WORD44)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_6A990: move.w, beq.s */
    if (!w16(o,WORD44)) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_6A9A8: rts */
    if (w16(o,WORD44)) release_player(m,w16(o,WORD44));
}
static void grab_player(S3kMemory *m,uint32_t a2) {                       /* sub_6AA00 */
    cpu_time(20,16,16,16,16,16,16,16);                                              /* TONGARA-EXTRAS: 68000 time: sub_6AA00: bset, move.b, move.b, clr.b, clr.w, clr.w, clr.w, rts */
    uint8_t *p=obj(m,a2);p[STATUS]|=2u;p[OBJCTRL]=1;p[ANIM]=0x0f;p[P_SPINDASH]=0;
    p16(p,XVEL,0);p16(p,YVEL,0);p16(p,GVEL,0);
}
/* sub_6AA30: pull a2 towards a0 horizontally and nudge it vertically */
static uint16_t pull_towards(S3kMemory *m,uint32_t a0,uint32_t a2) {   /* returns d0, which the callers read afterwards */
    uint8_t *o=obj(m,a0),*p=obj(m,a2);
    uint16_t d0=w16(p,X),d1=w16(p,XVEL),d2=0x40;
    uint16_t sub=w16(o,X);int borrow=d0<sub;uint8_t d3=borrow?0xffu:0;d0=(uint16_t)(d0-sub);
    if (borrow) d0=(uint16_t)-d0;
    cpu_time(12,12,8,12,borrow?6:4,borrow?8:10);                                    /* TONGARA-EXTRAS: 68000 time: sub_6AA30: move.w, move.w, move.w, sub.w, scs, bcc.s */
    if (borrow) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(8,(d0>3u)?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: loc_6AA46: cmpi.w, bhi.s */
    if (d0<=3u) {
        cpu_time(4,(d1&0x8000u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if (d1&0x8000u) cpu_time(10,4);                                             /* TONGARA-EXTRAS: 68000 time: bra.w, loc_6AA60: neg.w */
        if (!(d1&0x8000u)) goto apply;                                     /* tst.w d1 / bpl loc_6AA62 */
        d2=(uint16_t)-d2;goto apply;                                       /* loc_6AA60 */
    }
    cpu_time(8,(d0<=0x70u)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_6AA54: cmpi.w, bls.s */
    if (d0>0x70u) cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(4,d3?10:8);                                                            /* TONGARA-EXTRAS: 68000 time: loc_6AA5C: tst.b, bne.s */
    if (!d3) cpu_time(4);                                                           /* TONGARA-EXTRAS: 68000 time: loc_6AA60: neg.w */
    if (d0>0x70u) d1=0;                                                    /* loc_6AA54 */
    if (!d3) d2=(uint16_t)-d2;                                             /* loc_6AA5C */
apply:
    d1=(uint16_t)(d1+d2);p16(p,PRIORITY,0x100);p16(p,XVEL,d1);
    cpu_time(4,16,12,(d1&0x8000u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_6AA62: add.w, move.w, move.w, bpl.s */
    if (d1&0x8000u) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    if (d1&0x8000u) p16(p,PRIORITY,0x300);
    s3k_put32(p+X,s3k_be32(p+X)+(uint32_t)((int32_t)(int16_t)d1*256));
    uint32_t d4=0x8000u;int16_t d5=(int16_t)(w16(p,Y)-w16(o,Y));
    cpu_time(4,24,24,12,12,12,8,(d5<-0x10)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_6AA76: ext.l, lsl.l, add.l, move.l, move.w, sub.w, cmpi.w, blt.s */
    if (d5<-0x10) cpu_time(24,16);                                                  /* TONGARA-EXTRAS: 68000 time: loc_6AA9A: add.l, rts */
    if (d5>=-0x10) {                                                                /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,(d5<=0x10)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, ble.s */
        if (d5<=0x10) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: locret_6AA9E: rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (d5>0x10) cpu_time(6,24,16);                                                 /* TONGARA-EXTRAS: 68000 time: neg.l, loc_6AA9A: add.l, rts */
    if (d5<-0x10) {s3k_put32(p+Y,s3k_be32(p+Y)+d4);return d0;}               /* loc_6AA9A */
    if (d5<=0x10) return d0;
    s3k_put32(p+Y,s3k_be32(p+Y)-d4);return d0;
}
/* sub_6A9B8: the whirlpool captures the players */
static void whirl_players(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);p16(o,WORD42,0);p16(o,WORD44,0);
    uint16_t d0=(uint16_t)(w16(o,Y)-0x20u);
    uint32_t a2=S3K_HCZB_PLAYER_1;
    cpu_time(24,12,8,8,12,(d0>w16(obj(m,a2),Y))?10:8);                              /* TONGARA-EXTRAS: 68000 time: sub_6A9B8: clr.l, move.w, subi.w, lea, cmp.w, bhi.s */
    if (!(d0>w16(obj(m,a2),Y))) {
        cpu_time(12,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w sub_6AA30 */
        p16(o,WORD42,(uint16_t)a2);d0=pull_towards(m,a0,a2);                  /* sub_6AA30 leaves |dx| in d0 */
        cpu_time(12,obj(m,a2)[OBJCTRL]?10:8);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!obj(m,a2)[OBJCTRL]) cpu_time(18);                                      /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6AA00 */
        if (!obj(m,a2)[OBJCTRL]) grab_player(m,a2);
    }
    a2=S3K_HCZB_PLAYER_2;                                                   /* loc_6A9E0 */
    cpu_time(8,12,(d0>w16(obj(m,a2),Y))?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_6A9E0: lea, cmp.w, bhi.s */
    if (d0>w16(obj(m,a2),Y)) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_6AA22: rts */
    if (d0>w16(obj(m,a2),Y)) return;
    cpu_time(16,(obj(m,a2)[ROUTINE]>=6u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (obj(m,a2)[ROUTINE]>=6u) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_6AA22: rts */
    if (obj(m,a2)[ROUTINE]>=6u) return;
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w sub_6AA30 */
    p16(o,WORD44,(uint16_t)a2);pull_towards(m,a0,a2);
    cpu_time(12,obj(m,a2)[OBJCTRL]?10:8);                                           /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (obj(m,a2)[OBJCTRL]) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: locret_6AA22: rts */
    if (!obj(m,a2)[OBJCTRL]) grab_player(m,a2);
}
/* sub_6A9AA: pull the bubble (a0) towards its parent column */
static void bubble_pull(S3kMemory *m,uint32_t a0) {
    cpu_time(4,4,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: sub_6A9AA: movea.l, movea.l, movea.l, bsr.w sub_6AA30 */
    (void)pull_towards(m,parent3(m,a0),a0);
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
}
/* ---- fan / whirlpool controller (loc_6A51E) --------------------------------------- */
static S3kResult whirl_controller(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_6A51E: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                 /* loc_6A542 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6A542: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_HCZB_OBJDAT3_6AD18,1));
        cpu_time(20,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: addi.w, clr.w, clr.w, rts */
        p16(o,Y,(uint16_t)(w16(o,Y)+0x148u));p16(o,WORD42,0);p16(o,WORD44,0);break;
    case 2:                                                                 /* loc_6A55C */
        cpu_time(12,(o[RENDER]&0x80u)?12:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_6A55C: tst.b, bpl.w */
        if (!(o[RENDER]&0x80u)) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_69F78: rts */
        if (!(o[RENDER]&0x80u)) break;
        cpu_time(16,8,8,4);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, lea, lea, moveq */
        for (unsigned i=0;i<8u;i++) cpu_time(20,(i<7u)?10:14);                      /* TONGARA-EXTRAS: 68000 time: loc_6A574: move.l, dbf */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        o[ROUTINE]=4;
        for (unsigned i=0;i<0x20u;i++) {uint8_t b;TRY(rom8(m,S3K_HCZB_PAL_HCZMINIBOSSWATER+i,&b));*RAM(m,S3K_HCZB_WATER_PALETTE_LINE_2+i)=b;}
        break;
    case 4:                                                                 /* loc_6A57C */
        cpu_time(12,16,(obj(m,parent3(m,a0))[FLAGS38]&4u)?12:10);                   /* TONGARA-EXTRAS: 68000 time: loc_6A57C: movea.w, btst, beq.w */
        if (!(obj(m,parent3(m,a0))[FLAGS38]&4u)) cpu_time(16);                      /* TONGARA-EXTRAS: 68000 time: locret_69F78: rts */
        if (!(obj(m,parent3(m,a0))[FLAGS38]&4u)) break;
        cpu_time(16,24,24,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.l, moveq, jsr Play_SFX */
        o[ROUTINE]=6;s3k_put32(o+ANIMPTR,S3K_HCZB_BYTE_6ADEC);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6A5BC);
        TRY(sfx(m,h,S3K_HCZB_SFX_FANBIG));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild6_Simple */
        TRY(child6(m,a0,S3K_HCZB_CHILDOBJDAT_6AD92));break;
    case 6:                                                                 /* loc_6A5B2 */
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6A5B2: lea, jmp Animate_RawNoSSTMultiDelay */
        TRY(animate_multi(m,a0,S3K_HCZB_BYTE_6ADEC,h));break;
    case 8:                                                                 /* loc_6A5D8 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6A5D8: bsr.w sub_6A9B8 */
        whirl_players(m,a0);
        cpu_time(12,16,(obj(m,parent3(m,a0))[FLAGS38]&4u)?8:10);                    /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
        if (obj(m,parent3(m,a0))[FLAGS38]&4u) {
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX_Continuous */
            TRY(sfx_continuous(m,h,S3K_HCZB_SFX_BOSSROTATE));
            cpu_time(8,12);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jmp Animate_RawNoSST */
            TRY(animate_raw_no_sst(m,a0,S3K_HCZB_BYTE_6AE11,h));break;
        }
        cpu_time(16,20,24,18);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6A5FA: move.b, bset, move.l, bsr.w loc_6A986 */
        o[ROUTINE]=0x0a;o[FLAGS38]|=8u;s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6A622);release_players(m,a0);   /* loc_6A5FA */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawMultiDelay */
        TRY(animate_multi(m,a0,0,h));break;
    case 0x0a:                                                              /* loc_6A618 */
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6A618: lea, jmp Animate_RawNoSSTMultiDelay */
        TRY(animate_multi(m,a0,S3K_HCZB_BYTE_6AE16,h));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6A960 */
    {                                                                       /* sub_6A960 */
        uint8_t *q=obj(m,a0);
        cpu_time(12,16,(obj(m,parent3(m,a0))[STATUS]&0x80u)?12:10);                 /* TONGARA-EXTRAS: 68000 time: sub_6A960: movea.w, btst, beq.w */
        if (!(obj(m,parent3(m,a0))[STATUS]&0x80u)) cpu_time(16);                    /* TONGARA-EXTRAS: 68000 time: locret_69F78: rts */
        if (obj(m,parent3(m,a0))[STATUS]&0x80u) {
            s3k_put32(q,S3K_HCZB_LOC_6A636);q[COLLISION]=0;
            uint8_t old=q[FLAGS38];q[FLAGS38]&=(uint8_t)~8u;
            cpu_time(20,16,20,(old&8u)?12:10);                                      /* TONGARA-EXTRAS: 68000 time: move.l, clr.b, bclr, beq.w */
            if (!(old&8u)) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_69F78: rts */
            if (old&8u) cpu_time(10);                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_6A986 */
            if (old&8u) release_players(m,a0);
        }
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);
}
/* loc_6A636: the whirlpool dissolves when the boss is gone */
static S3kResult whirl_end(S3kMemory *m,uint32_t a0) {
    cpu_time(12,16,(obj(m,parent3(m,a0))[FLAGS38]&0x10u)?8:10);                     /* TONGARA-EXTRAS: 68000 time: loc_6A636: movea.w, btst, beq.s */
    if (obj(m,parent3(m,a0))[FLAGS38]&0x10u) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        TRY(child1(m,a0,S3K_HCZB_CHILDOBJDAT_6ADC4));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w loc_6A986 */
        release_players(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Go_Delete_Sprite_2 */
        TRY(go_delete_sprite2(m,a0));
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6A656: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* ---- bubbles ----------------------------------------------------------------- */
static uint32_t random_number(S3kMemory *m) {
    uint32_t seed=s3k_be32(RAM(m,S3K_HCZB_RNG_SEED));uint32_t r=s3k_random_number(&seed);s3k_put32(RAM(m,S3K_HCZB_RNG_SEED),seed);return r;
}
/* loc_6A65C: bubbles rising from the fan */
static S3kResult bubble_start(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_6A65C: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=obj(m,a0);TRY(setup(m,a0,S3K_HCZB_OBJDAT3_6AD24,1));s3k_put32(o,S3K_HCZB_LOC_6A6B8);
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, jsr Random_Number */
    uint32_t r=random_number(m);
    cpu_time(8,4,16,4,8,4,16,8,12,10,30,16,24,16);                                  /* TONGARA-EXTRAS: 68000 time: andi.w, ext.w, add.w, swap, andi.w, subq.w, add.w, andi.w, move.b, lsl.w, move.l, move.w, move.l, rts */
    int16_t dx=(int16_t)(int8_t)(r&0xffu);p16(o,X,(uint16_t)(w16(o,X)+(uint16_t)dx));
    uint16_t d0=(uint16_t)(((r>>16)&0x3fu)-8u);p16(o,Y,(uint16_t)(w16(o,Y)+d0));
    d0&=3u;o[FRAME]=(uint8_t)d0;
    uint32_t a;TRY(rom32(m,S3K_HCZB_OFF_6A6A8+(uint32_t)(d0<<2),&a));s3k_put32(o+ANIMPTR,a);
    p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6A6D2);return S3K_OK;
}
static S3kResult bubble_rise(S3kMemory *m,uint32_t a0,BossHost *h) {        /* loc_6A6B8 */
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_6A6B8: movea.w, bsr.w sub_6A9AA */
    bubble_pull(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
    TRY(animate_raw(m,a0,h));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
    TRY(wait(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
    return s3k_child_draw_sprite2(m,a0);
}
/* sub_6A940: steer by distance; returns d0 as left for the caller */
static uint16_t bubble_x_velocity(S3kMemory *m,uint32_t a0,uint16_t d0) {
    d0=(uint16_t)(d0+d0);int neg=(d0&0x8000u)!=0;if (neg) d0=(uint16_t)-d0;
    uint16_t d3=(uint16_t)(0x100u-d0);if (d3&0x8000u) d3=0;
    d3=(uint16_t)(d3<<4);if (neg) d3=(uint16_t)-d3;
    int clamp=((uint16_t)(0x100u-d0)&0x8000u)!=0; /* TONGARA-EXTRAS: the sign sub.w leaves in d3, for the cost lines */
    cpu_time(4,neg?6:4,neg?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: sub_6A940: add.w, smi, bpl.s */
    if (neg) cpu_time(4);                                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(8,4,clamp?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_6A948: move.w, sub.w, bpl.s */
    if (clamp) cpu_time(4);                                                         /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(14,4,neg?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_6A952: lsl.w, tst.b, beq.s */
    if (neg) cpu_time(4);                                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_6A95A: move.w, rts */
    (void)clamp;                                                                    /* TONGARA-EXTRAS: 68000 time */
    p16(obj(m,a0),XVEL,d3);return d0;
}
/* sub_6A916: horizontal steering around $3A */
static void bubble_steer(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint16_t d0=w16(o,X),d1=w16(o,XVEL),d2=0x100;
    int borrow=d0<w16(o,WORD3A);uint8_t d3=borrow?0xffu:0;
    cpu_time(12,12,8,12,borrow?6:4,borrow?10:8);                                    /* TONGARA-EXTRAS: 68000 time: sub_6A916: move.w, move.w, move.w, cmp.w, scs, bcs.s */
    if (!borrow) cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(4,12,(d3==o[BYTE3C])?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_6A92C: add.w, cmp.b, beq.s */
    if (d3!=o[BYTE3C]) cpu_time(12,4);                                              /* TONGARA-EXTRAS: 68000 time: move.b, add.w */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_6A93A: move.w, rts */
    if (!borrow) d2=(uint16_t)-d2;
    d1=(uint16_t)(d1+d2);
    if (d3!=o[BYTE3C]) {o[BYTE3C]=d3;d1=(uint16_t)(d1+d2);}
    p16(o,XVEL,d1);
}
static S3kResult bubble_wobble(S3kMemory *m,uint32_t a0,uint32_t code) {   /* loc_6A6D2 / loc_6A6E4 */
    uint8_t *o=obj(m,a0);
    if (code==S3K_HCZB_LOC_6A6D2) {
        cpu_time(20,16,20,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6A6D2: move.l, movea.l, move.b, rts */
        s3k_put32(o,S3K_HCZB_LOC_6A6E4);uint32_t a1=s3k_be32(o+ANIMPTR);return rom8(m,a1+1u,&o[FRAME]);
    }
    uint32_t a3=parent3(m,a0);
    cpu_time(12,16,(obj(m,a3)[FLAGS38]&8u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_6A6E4: movea.w, btst, bne.s */
    if (obj(m,a3)[FLAGS38]&8u) {                                            /* loc_6A6FA */
        cpu_time(20,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6A6FA: move.l, move.w, move.l, rts */
        s3k_put32(o,S3K_HCZB_LOC_6A6B8);p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,S3K_HCZB_GO_DELETE_SPRITE);return S3K_OK;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6A9AA */
    bubble_pull(m,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
    return s3k_child_draw_sprite2(m,a0);
}
static S3kResult bubble_water_start(S3kMemory *m,uint32_t a0) {            /* loc_6A710 */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_6A710: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=obj(m,a0);TRY(setup(m,a0,S3K_HCZB_OBJDAT3_6AD24,1));s3k_put32(o,S3K_HCZB_LOC_6A79C);
    cpu_time(20,12,8,12,12,12,4,12,20);                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, addi.w, move.w, move.w, move.w, addq.w, move.w, jsr Random_Number */
    uint16_t d0=(uint16_t)(ram16(m,S3K_HCZB_CAMERA_X_POS)+0xa0u);p16(o,X,d0);p16(o,WORD3A,d0);
    p16(o,Y,(uint16_t)(ram16(m,S3K_HCZB_WATER_LEVEL)+8u));
    uint32_t r=random_number(m);uint16_t d1=(uint16_t)(r&0xffu);d0=(uint16_t)(int16_t)(int8_t)(r&0xffu);
    cpu_time(8,4,4,(d0&0x8000u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: andi.w, move.w, ext.w, bpl.s */
    if (d0&0x8000u) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: st */
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_6A74E: add.w, bsr.w sub_6A940 */
    if (d0&0x8000u) o[BYTE3C]=0xff;
    p16(o,X,(uint16_t)(w16(o,X)+d0));d0=bubble_x_velocity(m,a0,d0);d0=(uint16_t)(d0<<4);p16(o,XVEL,d0);
    cpu_time(14,12,8,12,4,8,16,8,12,10,8,30,16,16,24,12);                           /* TONGARA-EXTRAS: 68000 time: lsl.w, move.w, andi.b, move.b, swap, andi.w, add.w, andi.w, move.b, lsl.w, lea, move.l, move.w, move.w, move.l, jmp Draw_Sprite */
    o[ANIM_FRAME]=(uint8_t)(d1&1u);
    d0=(uint16_t)((r>>16)&0x1fu);p16(o,Y,(uint16_t)(w16(o,Y)+d0));d0&=3u;o[FRAME]=(uint8_t)d0;
    uint32_t a;TRY(rom32(m,S3K_HCZB_OFF_6A6A8+(uint32_t)(d0<<2),&a));s3k_put32(o+ANIMPTR,a);
    p16(o,YVEL,0x200);p16(o,TIMER,0xbf);s3k_put32(o+CALLBACK,S3K_HCZB_GO_DELETE_SPRITE);
    return s3k_draw_sprite(m,a0);
}
static S3kResult bubble_water_move(S3kMemory *m,uint32_t a0,BossHost *h) { /* loc_6A79C */
    uint8_t *o=obj(m,a0);
    cpu_time(12,(o[RENDER]&0x80u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_6A79C: tst.b, bpl.s */
    if (!(o[RENDER]&0x80u)) cpu_time(12);                                           /* TONGARA-EXTRAS: 68000 time: loc_6A7BE: jmp Delete_Current_Sprite */
    if (!(o[RENDER]&0x80u)) return s3k_delete_sprite(m,a0);                /* loc_6A7BE */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6A916 */
    bubble_steer(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
    TRY(animate_raw(m,a0,h));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
    TRY(wait(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* loc_6A7C4: a bubble that carries a player out of the water */
static S3kResult player_bubble_start(S3kMemory *m,uint32_t a0) {
    cpu_time(8,16,(obj(m,S3K_HCZB_PLAYER_1)[STATUS]&0x40u)?12:10);                  /* TONGARA-EXTRAS: 68000 time: loc_6A7C4: lea, btst, beq.w */
    if (!(obj(m,S3K_HCZB_PLAYER_1)[STATUS]&0x40u)) cpu_time(16);                    /* TONGARA-EXTRAS: 68000 time: locret_69F78: rts */
    if (!(obj(m,S3K_HCZB_PLAYER_1)[STATUS]&0x40u)) return S3K_OK;
    uint8_t *o=obj(m,a0);s3k_put32(o,S3K_HCZB_LOC_6A872);*RAM(m,S3K_HCZB__UNKFAA2)=0;
    cpu_time(20,16,12,20,16,8,8,12,o[SUBTYPE]?8:10);                                /* TONGARA-EXTRAS: 68000 time: move.l, clr.b, movea.w, bset, move.b, lea, lea, tst.b, beq.s */
    obj(m,parent3(m,a0))[FLAGS38]|=1u;o[RENDER]=4;
    uint32_t a1=S3K_HCZB_PLAYER_1,a2=S3K_HCZB_CTRL_1_LOCKED;
    if (o[SUBTYPE]) {
        a1=S3K_HCZB_PLAYER_2;a2=S3K_HCZB_CTRL_2_LOCKED;
        cpu_time(8,8,16,(obj(m,a1)[STATUS]&0x40u)?12:10);                           /* TONGARA-EXTRAS: 68000 time: lea, lea, btst, beq.w */
        if (!(obj(m,a1)[STATUS]&0x40u)) cpu_time(12);                               /* TONGARA-EXTRAS: 68000 time: loc_6A86C: jmp Delete_Current_Sprite */
        if (!(obj(m,a1)[STATUS]&0x40u)) return s3k_delete_sprite(m,a0);
    }
    *RAM(m,a2)=0;
    cpu_time(12,12,s3k_be32(obj(m,a1))?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_6A80C: clr.b, tst.l, beq.s */
    if (!s3k_be32(obj(m,a1))) cpu_time(12);                                         /* TONGARA-EXTRAS: 68000 time: loc_6A86C: jmp Delete_Current_Sprite */
    if (!s3k_be32(obj(m,a1))) return s3k_delete_sprite(m,a0);              /* loc_6A86C */
    uint8_t *p=obj(m,a1);p16(o,WORD44,(uint16_t)a1);o[ART]&=0x7fu;
    uint16_t d0=w16(p,X);p16(o,X,d0);p16(o,Y,w16(p,Y));
    uint16_t d1=(uint16_t)(ram16(m,S3K_HCZB_CAMERA_X_POS)+0xa0u);p16(o,WORD3A,d1);
    d0=(uint16_t)(d0-d1);if (d0&0x8000u) o[BYTE3C]=0xff;
    cpu_time(12,20,12,12,20,12,8,12,4,(d0&0x8000u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: move.w, bclr, move.w, move.w, move.w, move.w, addi.w, move.w, sub.w, bpl.s */
    if (d0&0x8000u) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: st */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6A83E: bsr.w sub_6A940 */
    bubble_x_velocity(m,a0,d0);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    p16(o,YVEL,0x200);grab_player(m,a1);return S3K_OK;
}
static S3kResult player_bubble_carry(S3kMemory *m,uint32_t a0) {           /* loc_6A872 */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6A872: bsr.w sub_6A916 */
    uint8_t *o=obj(m,a0);bubble_steer(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(m,a0);
    uint32_t a1=word_address(w16(o,WORD44));uint8_t *p=obj(m,a1);
    p16(p,X,w16(o,X));uint16_t d0=w16(o,Y);p16(p,Y,d0);
    cpu_time(12,20,12,12,8,(d0<0x828u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, move.w, move.w, cmpi.w, bhs.s */
    if (d0<0x828u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0<0x828u) return S3K_OK;
    cpu_time(12,o[SUBTYPE]?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_6A896: tst.b, beq.s */
    if (o[SUBTYPE]) {                                                       /* loc_6A896 */
        cpu_time(8,12,s3k_be32(obj(m,S3K_HCZB_PLAYER_2))?8:10);                     /* TONGARA-EXTRAS: 68000 time: lea, tst.l, beq.s */
        if (s3k_be32(obj(m,S3K_HCZB_PLAYER_2))) cpu_time(20);                       /* TONGARA-EXTRAS: 68000 time: jsr Restore_PlayerControl2 */
        if (s3k_be32(obj(m,S3K_HCZB_PLAYER_2))) restore_player_control(m,S3K_HCZB_PLAYER_2);
        if (s3k_be32(obj(m,S3K_HCZB_PLAYER_2))) cpu_time(10);                       /* TONGARA-EXTRAS: 68000 time: bra.w loc_6A8C0 */
    } else {
        cpu_time(20,8);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6A8AE: jsr Restore_PlayerControl, lea */
        restore_player_control(m,S3K_HCZB_PLAYER_1);
        cpu_time(16,20,8,10);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, jsr Make_LevelSizeObj, lea, jmp CreateChild1_Normal */
        put_ram16(m,S3K_HCZB_CAMERA_STORED_MIN_Y_POS,0);
        TRY(child1(m,a0,S3K_HCZB_CHILD1_ACT2LEVELSIZE));                   /* Make_LevelSizeObj */
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6A8C0: jmp Delete_Current_Sprite */
    return s3k_delete_sprite(m,a0);                                         /* loc_6A8C0 */
}
/* loc_6A8C6 / loc_6A8EE: boss debris */
static S3kResult debris_flicker(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_6A8C6: lea, jsr SetUp_ObjAttributes3 */
    uint8_t *o=obj(m,a0);TRY(setup(m,a0,S3K_HCZB_WORD_6AD42,3));
    cpu_time(20,4,12,8,8,12,4,12);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, lsr.w, addi.b, move.b, moveq, jmp Set_IndexedVelocity */
    s3k_put32(o,S3K_HCZB_OBJ_FLICKERMOVE);
    o[FRAME]=(uint8_t)(((uint16_t)o[SUBTYPE]>>1)+0x1bu);return s3k_set_indexed_velocity(m,a0,0x20);
}
static S3kResult debris_move(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_6A8EE: lea, jsr SetUp_ObjAttributes3 */
    uint8_t *o=obj(m,a0);TRY(setup(m,a0,S3K_HCZB_WORD_6AD48,3));
    cpu_time(20,4,12,8,8,12,4,12);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, lsr.w, addi.b, move.b, moveq, jmp Set_IndexedVelocity */
    s3k_put32(o,S3K_HCZB_MOVECHKDEL);
    o[FRAME]=(uint8_t)(((uint16_t)o[SUBTYPE]>>1)+0x1fu);return s3k_set_indexed_velocity(m,a0,0x1c);
}
/* ---- after the miniboss: sign post and hand-over ---------------------------------- */
static S3kResult miniboss_aftermath(S3kMemory *m,uint32_t a0,BossHost *h) {   /* loc_6A22A */
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_6A22A: st, jsr Obj_EndSignControl */
    *RAM(m,S3K_HCZB__UNKFAA2)=0xff;TRY(s3k_end_sign_control(m,a0,h->bus,h->user));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    uint32_t a1;int made;TRY(allocate(m,S3K_HCZB_LOC_6A24C,&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_6A242: lea, jmp CreateChild1_Normal */
    return child1(m,a0,S3K_HCZB_CHILDOBJDAT_6ADAA);
}
static S3kResult miniboss_release(S3kMemory *m,uint32_t a0,BossHost *h) {  /* loc_6A2A0 */
    cpu_time(16,(obj(m,a0)[FLAGS38]&1u)?12:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_6A2A0: btst, beq.w */
    if (!(obj(m,a0)[FLAGS38]&1u)) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: locret_69F78: rts */
    if (!(obj(m,a0)[FLAGS38]&1u)) return S3K_OK;
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
    TRY(child6(m,a0,S3K_HCZB_CHILDOBJDAT_6AD98));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
    return wait(m,a0,h);
}
static S3kResult miniboss_end_level(S3kMemory *m,uint32_t a0,BossHost *h) {            /* loc_6A270 */
    cpu_time(12,*RAM(m,S3K_HCZB_END_OF_LEVEL_FLAG)?12:10);                          /* TONGARA-EXTRAS: 68000 time: loc_6A270: tst.b, beq.w */
    if (!*RAM(m,S3K_HCZB_END_OF_LEVEL_FLAG)) cpu_time(16);                          /* TONGARA-EXTRAS: 68000 time: locret_69F78: rts */
    if (!*RAM(m,S3K_HCZB_END_OF_LEVEL_FLAG)) return S3K_OK;
    uint8_t *o=obj(m,a0);s3k_put32(o,S3K_HCZB_LOC_6A2A0);
    cpu_time(20,8,12,*RAM(m,S3K_HCZB_PLAYER_MODE+1u)?8:10);                         /* TONGARA-EXTRAS: 68000 time: move.l, lea, tst.b, beq.s */
    if (*RAM(m,S3K_HCZB_PLAYER_MODE+1u)) cpu_time(8);                               /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6A28C: jsr CreateChild6_Simple */
    uint32_t a2=S3K_HCZB_CHILDOBJDAT_6ADA4;if (*RAM(m,S3K_HCZB_PLAYER_MODE+1u)) a2=S3K_HCZB_CHILDOBJDAT_6AD9E;
    TRY(child6(m,a0,a2));
    cpu_time(16,24);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.l */
    p16(o,TIMER,0x2f);s3k_put32(o+CALLBACK,S3K_HCZB_GO_DELETE_SPRITE);
    return miniboss_release(m,a0,h);                                        /* falls into loc_6A2A0 */
}
static S3kResult miniboss_after_wait(S3kMemory *m,uint32_t a0,BossHost *h) {           /* loc_6A24C */
    cpu_time(12,*RAM(m,S3K_HCZB__UNKFAA8)?10:12);                                   /* TONGARA-EXTRAS: 68000 time: loc_6A24C: tst.b, bne.w */
    if (*RAM(m,S3K_HCZB__UNKFAA8)) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: locret_69F78: rts */
    if (*RAM(m,S3K_HCZB__UNKFAA8)) return S3K_OK;
    cpu_time(20,16,16,16,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, clr.w, clr.w, st, st, move.b */
    s3k_put32(obj(m,a0),S3K_HCZB_LOC_6A270);
    put_ram16(m,S3K_HCZB_CTRL_1_LOGICAL,0);put_ram16(m,S3K_HCZB_CTRL_2_LOGICAL,0);
    *RAM(m,S3K_HCZB_CTRL_1_LOCKED)=0xff;*RAM(m,S3K_HCZB_CTRL_2_LOCKED)=0xff;
    obj(m,S3K_HCZB_PLAYER_1)[OBJCTRL]=0x80;return miniboss_end_level(m,a0,h);   /* falls into loc_6A270 */
}


/* ======================================================================================
 * Obj_HCZEndBoss
 * ====================================================================================== */
/* Child_SyncDraw */
static void child_sync_draw(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0),*p=obj(m,parent3(m,a0));
    cpu_time(12,16,(p[FLAGS38]&0x40u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: Child_SyncDraw: movea.w, btst, bne.s */
    if (p[FLAGS38]&0x40u) {                                                         /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_69B56: bset, rts */
    } else {                                                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20,20,16,(p[ART]&0x80u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: bclr, bset, btst, bne.s */
        if (!(p[ART]&0x80u)) cpu_time(20);                                          /* TONGARA-EXTRAS: 68000 time: bclr */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (p[FLAGS38]&0x40u) {o[FLAGS38]|=0x40u;return;}                       /* loc_69B56 */
    o[FLAGS38]&=(uint8_t)~0x40u;o[ART]|=0x80u;
    if (!(p[ART]&0x80u)) o[ART]&=(uint8_t)~0x80u;
}
/* sub_6BBC4: hit flash and defeat of the end boss */
static S3kResult end_boss_hit(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,s3k_be32(o)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: sub_6BBC4: tst.l, beq.s */
    if (!s3k_be32(o)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: locret_6BC1A: rts */
    if (!s3k_be32(o)) return S3K_OK;
    cpu_time(12,o[COLLISION]?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (o[COLLISION]) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: locret_6BC1A: rts */
    if (o[COLLISION]) return S3K_OK;
    cpu_time(12,o[CPROP]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!o[CPROP]) {                                                        /* loc_6BC1C */
        cpu_time(20,24,12);                                                         /* TONGARA-EXTRAS: 68000 time: loc_6BC1C: move.l, move.l, jmp BossDefeated_StopTimer */
        s3k_put32(o,S3K_HCZB_WAIT_FADETOLEVELMUSIC);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6B0B0);
        return s3k_boss_defeated(m,a0,1,h->bus,h->user);
    }
    cpu_time(12,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!o[ANIM]) cpu_time(16,4,20);                                                /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
    if (!o[ANIM]) {o[ANIM]=0x20;TRY(sfx(m,h,S3K_HCZB_SFX_BOSSHIT));}
    o[STATUS]|=0x40u;                                                       /* loc_6BBE8 */
    uint16_t d0=(o[ANIM]&1u)?0:2*3;
    cpu_time(20,4,16,(o[ANIM]&1u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_6BBE8: bset, moveq, btst, bne.s */
    if (!(o[ANIM]&1u)) cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(8,12,20);                                                              /* TONGARA-EXTRAS: 68000 time: loc_6BBFA: lea, lea, jsr CopyWordData_3 */
    TRY(s3k_copy_word_data(m,S3K_HCZB_WORD_6BC30,S3K_HCZB_WORD_6BC36+d0,3));
    o[ANIM]=(uint8_t)(o[ANIM]-1u);
    cpu_time(16,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if (o[ANIM]) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: locret_6BC1A: rts */
    if (o[ANIM]) return S3K_OK;
    cpu_time(20,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: bclr, move.b, rts */
    o[STATUS]&=(uint8_t)~0x40u;o[COLLISION]=o[COLL_SAVE];
    return S3K_OK;
}
/* Obj_HCZEndBoss */
static S3kResult end_boss_start(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint32_t table=S3K_HCZB_WORD_6AE96;
    cpu_time(8,16,(character(m)!=2u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: Obj_HCZEndBoss: lea, cmpi.b, bne.s */
    if (character(m)==2u) cpu_time(8);                                              /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6AEC6: jsr Check_CameraInRange */
    if (character(m)==2u) table=S3K_HCZB_WORD_6AEA6;
    int alive;TRY(check_camera_in_range(m,a0,table,S3K_HCZB_OBJ_HCZENDBOSS+22u,&alive));   /* loc_6AEC6 */
    if (!alive) return S3K_OK;
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, jsr sub_85D6A */
    uint8_t *o=obj(m,a0);o[SAVED_MUS]=(uint8_t)S3K_HCZB_MUS_ENDBOSS;
    TRY(boss_arena_start(m,a0,table+8u,h));                                 /* sub_85D6A (a1 = table+8) */
    cpu_time(20,24,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.l, moveq, jsr Load_PLC */
    s3k_put32(o,S3K_HCZB_LOC_6AEFE);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6AF04);
    TRY(s3k_load_plc(m,(uint16_t)S3K_HCZB_PLCID_6C,0));
    cpu_time(16,8,12);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, lea, jmp PalLoad_Line1 */
    put_ram16(m,S3K_HCZB_NORMAL_PALETTE+0x1eu,0);
    uint32_t pal=S3K_HCZB_PAL_HCZENDBOSS;return s3k_pal_load_line1(m,&pal);
}
/* loc_6AF0C: the main loop */
static S3kResult end_boss_main(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_6AF0C: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0: {                                                               /* loc_6AF32 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6AF32: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_HCZB_OBJDAT_HCZENDBOSS,1));o[CPROP]=8;p16(o,YVEL,0x80);p16(o,TIMER,0xef);
        cpu_time(16,16,16,24,12,20);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.l, lea, jsr CreateChild1_Normal */
        s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6AF80);
        uint32_t a1;int made;TRY(child1_a1(m,a0,S3K_HCZB_CHILDOBJDAT_6BDEC,&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6AF6A: lea, jmp CreateChild1_Normal */
        if (made) obj(m,a1)[SUBTYPE]=5;
        TRY(child1(m,a0,S3K_HCZB_CHILDOBJDAT_6BD8A));                        /* loc_6AF6A */
        break;
    }
    case 2:case 6:case 8:                                                   /* loc_6AF74 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6AF74: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 4:case 0x0a: {                                                     /* loc_6AFB6 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6AFB6: jsr Swing_UpAndDown */
        int turned;TRY(s3k_swing(m,a0,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    }
    case 0x0c: {                                                            /* loc_6B064 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6B064: jsr Swing_UpAndDown */
        int turned;TRY(s3k_swing(m,a0,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
        TRY(wait(m,a0,h));
        uint16_t t=(uint16_t)(w16(o,0x30)-1u);p16(o,0x30,t);
        cpu_time(16,(t&0x8000u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if (t&0x8000u) cpu_time(16,20,16);                                          /* TONGARA-EXTRAS: 68000 time: neg.w, bchg, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_6B08C: rts */
        if (!(t&0x8000u)) break;
        p16(o,XVEL,(uint16_t)-w16(o,XVEL));o[RENDER]^=1u;p16(o,0x30,0x13f);
        break;
    }
    default:return S3K_UNMAPPED;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6BBC4 */
    TRY(end_boss_hit(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);
}
/* callbacks of the end boss itself */
static S3kResult end_boss_callback(S3kMemory *m,uint32_t code,uint32_t a0,BossHost *h,int *handled) {
    uint8_t *o=obj(m,a0);*handled=1;
    switch (code) {
    case S3K_HCZB_LOC_6AF04:
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_6AF04: move.l, locret_6AF0A: rts */
        s3k_put32(o,S3K_HCZB_LOC_6AF0C);return S3K_OK;
    case S3K_HCZB_LOC_6AF80:
        cpu_time(16,20,16,16,16,24,12,20);                                          /* TONGARA-EXTRAS: 68000 time: loc_6AF80: move.b, move.w, move.w, move.w, move.w, move.l, lea, jsr Load_PLC_Raw */
        o[ROUTINE]=4;p16(o,WORD3A,w16(o,Y));p16(o,WORD44,(uint16_t)-0x100);p16(o,0x30,0x9f);p16(o,TIMER,0x3f);
        s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6AFC8);TRY(s3k_load_plc_raw(m,S3K_HCZB_PLC_EXPLOSION));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Swing_Setup1 */
        return s3k_swing_setup1(m,a0);
    case S3K_HCZB_LOC_6AFC8:
        cpu_time(20,16,(character(m)==2u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_6AFC8: bset, cmpi.b, beq.s */
        o[FLAGS38]|=8u;
        if (character(m)==2u) {                                             /* loc_6AFF2 */
            cpu_time(16,16,24,16);                                                  /* TONGARA-EXTRAS: 68000 time: loc_6AFF2: move.b, move.w, move.l, rts */
            o[ROUTINE]=0x0a;p16(o,TIMER,0x1ff);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6B03A);return S3K_OK;
        }
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.l, rts */
        o[ROUTINE]=6;p16(o,YVEL,0x80);p16(o,TIMER,0x9f);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6B008);return S3K_OK;
    case S3K_HCZB_LOC_6B008:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6B008: move.w, move.w, move.l, rts */
        p16(o,YVEL,(uint16_t)-0x100);p16(o,TIMER,0x4f);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6B01E);return S3K_OK;
    case S3K_HCZB_LOC_6B01E:
        cpu_time(16,16,20,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_6B01E: move.b, move.w, move.w, move.l, rts */
        o[ROUTINE]=0x0a;p16(o,TIMER,0xff);p16(o,Y,w16(o,WORD3A));s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6B03A);return S3K_OK;
    case S3K_HCZB_LOC_6B03A:
        cpu_time(16,20,20,16,24,16,10);                                             /* TONGARA-EXTRAS: 68000 time: loc_6B03A: move.b, bclr, move.w, move.w, move.l, move.b, jmp Swing_Setup1 */
        o[ROUTINE]=0x0c;o[FLAGS38]&=(uint8_t)~8u;p16(o,XVEL,w16(o,WORD44));p16(o,TIMER,0xbf);
        s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6B08E);o[COUNT39]=8;return s3k_swing_setup1(m,a0);
    case S3K_HCZB_LOC_6B08E:
        p16(o,TIMER,0x5f);o[COUNT39]=(uint8_t)(o[COUNT39]-1u);
        cpu_time(16,16,(o[COUNT39]&0x80u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_6B08E: move.w, subq.b, bmi.s */
        if (!(o[COUNT39]&0x80u)) cpu_time(20,16);                                   /* TONGARA-EXTRAS: 68000 time: bset, rts */
        if (!(o[COUNT39]&0x80u)) {o[FLAGS38]|=2u;return S3K_OK;}
        cpu_time(20,16,10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_6B0A2: move.w, clr.w, bra.w loc_6AFC8 */
        p16(o,WORD44,w16(o,XVEL));p16(o,XVEL,0);                            /* loc_6B0A2 */
        return end_boss_callback(m,S3K_HCZB_LOC_6AFC8,a0,h,handled);
    case S3K_HCZB_LOC_6B0B0:
        cpu_time(20,20,24,4,12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_6B0B0: move.l, bset, move.l, moveq, jmp Set_IndexedVelocity */
        s3k_put32(o,S3K_HCZB_LOC_6B0CC);o[FLAGS38]|=0x10u;s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6B0E8);
        return s3k_set_indexed_velocity(m,a0,0x0c);
    case S3K_HCZB_LOC_6B0E8: {
        cpu_time(20,20,16,16,12,8,12,12,20);                                        /* TONGARA-EXTRAS: 68000 time: loc_6B0E8: move.l, bclr, st, clr.b, move.w, addi.w, move.w, lea, jsr CreateChild6_Simple */
        s3k_put32(o,S3K_HCZB_LOC_6B154);o[RENDER]&=0x7fu;*RAM(m,S3K_HCZB__UNKFAA8)=0xff;*RAM(m,S3K_HCZB_BOSS_FLAG)=0;
        put_ram16(m,S3K_HCZB_CAMERA_STORED_MAX_X_POS,(uint16_t)(ram16(m,S3K_HCZB__UNKFAB4)+0x180u));
        TRY(child6(m,a0,S3K_HCZB_CHILD6_INCLEVX));
        cpu_time(16,(character(m)==2u)?10:8,20);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s, jsr AllocateObject */
        uint32_t a1;int made;TRY(allocate(m,S3K_HCZB_OBJ_EGGCAPSULE,&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(20,16,16);                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_6B136: rts */
        if (!made) return S3K_OK;
        if (character(m)!=2u) {p16(obj(m,a1),X,0x4250);p16(obj(m,a1),Y,0x7e0);}   /* loc_6B138 for Knuckles */
        else {p16(obj(m,a1),X,0x4760);p16(obj(m,a1),Y,0x360);}
        return S3K_OK;
    }
    }
    *handled=0;return S3K_OK;
}
/* loc_6B0CC: debris of the boss falls apart */
static S3kResult end_boss_explode(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6B0CC: jsr MoveSprite */
    move_sprite(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
    TRY(wait(m,a0,h));
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,(vints&1u)?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: btst, beq.w */
    if (!(vints&1u)) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_6AF0A: rts */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (!(vints&1u)) return S3K_OK;                                                 /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (!(frame_count(m)&1u)) return S3K_OK;
#endif
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* loc_6B154: wait for the capsule hand-over, then the geyser cut-scene */
static S3kResult end_boss_release(S3kMemory *m,uint32_t a0,BossHost *h) {
    cpu_time(20,12,*RAM(m,S3K_HCZB__UNKFAA8)?10:12);                                /* TONGARA-EXTRAS: 68000 time: loc_6B154: move.w, tst.b, bne.w */
    if (*RAM(m,S3K_HCZB__UNKFAA8)) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: locret_6AF0A: rts */
    put_ram16(m,S3K_HCZB_CAMERA_MIN_X_POS,ram16(m,S3K_HCZB_CAMERA_X_POS));
    if (*RAM(m,S3K_HCZB__UNKFAA8)) return S3K_OK;
    cpu_time(16,16,16,16,16,20,8);                                                  /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, st, st, move.b, jsr Restore_PlayerControl, lea */
    put_ram16(m,S3K_HCZB_CTRL_1_LOGICAL,0);put_ram16(m,S3K_HCZB_CTRL_2_LOGICAL,0);
    *RAM(m,S3K_HCZB_CTRL_1_LOCKED)=0xff;*RAM(m,S3K_HCZB_CTRL_2_LOCKED)=0xff;
    obj(m,S3K_HCZB_PLAYER_1)[OBJCTRL]=0x80;
    restore_player_control(m,S3K_HCZB_PLAYER_1);
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Restore_PlayerControl2 */
    restore_player_control(m,S3K_HCZB_PLAYER_2);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Restore_LevelMusic */
    TRY(s3k_restore_level_music(m,h->bus,h->user));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    uint32_t a1;int made;TRY(allocate(m,S3K_HCZB_LOC_6B7BC,&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16,12);                                                                /* TONGARA-EXTRAS: 68000 time: loc_6B19C: move.w, jmp Go_Delete_Sprite_2 */
    put_ram16(m,S3K_HCZB_CAMERA_MIN_Y_POS,0);
    return go_delete_sprite2(m,a0);
}

/* ---- propeller (loc_6B1A8) ---------------------------------------------------------------- */
static S3kResult propeller(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_6B1A8: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                 /* loc_6B1CE */
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6B1CE: lea, jmp SetUp_ObjAttributes3 */
        TRY(setup(m,a0,S3K_HCZB_WORD_6BD32,3));break;
    case 2:                                                                 /* loc_6B1D8 */
        cpu_time(12,16,(obj(m,parent3(m,a0))[FLAGS38]&8u)?10:8);                    /* TONGARA-EXTRAS: 68000 time: loc_6B1D8: movea.w, btst, bne.s */
        if (!(obj(m,parent3(m,a0))[FLAGS38]&8u)) cpu_time(16);                      /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(obj(m,parent3(m,a0))[FLAGS38]&8u)) break;
        cpu_time(16,16,24,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_6B1E6: move.b, move.b, move.l, move.l, rts */
        o[ROUTINE]=4;o[COLLISION]=0xa6;s3k_put32(o+ANIMPTR,S3K_HCZB_BYTE_6BDF4);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6B212);
        break;
    case 4:                                                                 /* loc_6B204 */
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6B204: moveq, jsr Play_SFX_Continuous */
        TRY(sfx_continuous(m,h,S3K_HCZB_SFX_FANBIG));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawGetFaster */
        TRY(animate_raw_get_faster(m,a0,h));break;
    case 6:                                                                 /* loc_6B22A */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6B22A: jsr Animate_Raw */
        TRY(animate_raw(m,a0,h));
        cpu_time(12,16,(obj(m,parent3(m,a0))[FLAGS38]&8u)?8:10);                    /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
        if (obj(m,parent3(m,a0))[FLAGS38]&8u) cpu_time(4,12);                       /* TONGARA-EXTRAS: 68000 time: moveq, jmp Play_SFX_Continuous */
        if (obj(m,parent3(m,a0))[FLAGS38]&8u) {TRY(sfx_continuous(m,h,S3K_HCZB_SFX_FANBIG));break;}
        cpu_time(16,24,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6B244: move.b, move.l, move.l, rts */
        o[ROUTINE]=8;s3k_put32(o+ANIMPTR,S3K_HCZB_BYTE_6BE01);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6B262);break;   /* loc_6B244 */
    case 8:                                                                 /* loc_6B25C */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6B25C: jmp Animate_RawGetSlower */
        TRY(animate_raw_get_slower(m,a0,h));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Child_DrawTouch_Sprite2_FlickerMove */
    return child_draw_touch_sprite2_flicker_move(m,a0,0);
}
static S3kResult propeller_callback(S3kMemory *m,uint32_t code,uint32_t a0,int *handled) {
    uint8_t *o=obj(m,a0);*handled=1;
    switch (code) {
    case S3K_HCZB_LOC_6B212:
        cpu_time(16,24,8,12);                                                       /* TONGARA-EXTRAS: 68000 time: loc_6B212: move.b, move.l, lea, jmp CreateChild1_Normal */
        o[ROUTINE]=6;s3k_put32(o+ANIMPTR,S3K_HCZB_BYTE_6BDFB);return child1(m,a0,S3K_HCZB_CHILDOBJDAT_6BDBA);
    case S3K_HCZB_LOC_6B262:
        cpu_time(16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_6B262: move.b, clr.b, rts */
        o[ROUTINE]=2;o[COLLISION]=0;return S3K_OK;
    }
    *handled=0;return S3K_OK;
}

/* ---- the rising platform (loc_6B26E) ------------------------------------------------------- */
/* sub_6BC8A */
static S3kResult platform_rise(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);uint16_t d0=w16(o,WORD3A),y=w16(o,Y);
    int carry=d0<y;d0=(uint16_t)(d0-y);
    cpu_time(12,12,carry?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: sub_6BC8A: move.w, sub.w, bcs.s */
    if (carry) cpu_time(16,8);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6BCAC: movea.l, jmp (a2) */
    if (carry) return call34(m,a0,h);                                       /* loc_6BCAC */
    d0=(uint16_t)((d0&0xf0u)>>4);o[COUNT39]=(uint8_t)d0;
    cpu_time(8,14,12,12,(w16(o,YVEL)&0x8000u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: andi.w, lsr.w, move.b, tst.w, bpl.s */
    if (w16(o,YVEL)&0x8000u) {                                                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,((uint8_t)d0>=5u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if ((uint8_t)d0>=5u) cpu_time(16,8);                                        /* TONGARA-EXTRAS: 68000 time: loc_6BCAC: movea.l, jmp (a2) */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (!(w16(o,YVEL)&0x8000u) || (uint8_t)d0<5u) cpu_time(16);                     /* TONGARA-EXTRAS: 68000 time: locret_6BCAA: rts */
    if (!(w16(o,YVEL)&0x8000u)) return S3K_OK;
    if ((uint8_t)d0>=5u) return call34(m,a0,h);
    return S3K_OK;
}
/* sub_6BC42 */
static S3kResult platform_defeat(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,16,(obj(m,word_address(w16(o,WORD44)))[STATUS]&0x80u)?8:10);        /* TONGARA-EXTRAS: 68000 time: sub_6BC42: movea.w, btst, beq.s */
    if (!(obj(m,word_address(w16(o,WORD44)))[STATUS]&0x80u)) cpu_time(16);          /* TONGARA-EXTRAS: 68000 time: locret_6BC6E: rts */
    if (!(obj(m,word_address(w16(o,WORD44)))[STATUS]&0x80u)) return S3K_OK;
    cpu_time(20,20,16,24,20);                                                       /* TONGARA-EXTRAS: 68000 time: bset, move.l, move.w, move.l, jsr Displace_PlayerOffObject */
    o[STATUS]|=0x80u;s3k_put32(o,S3K_HCZB_LOC_6B3C8);p16(o,YVEL,0x100);s3k_put32(o+CALLBACK,S3K_HCZB_GO_DELETE_SPRITE_2);
    s3k_displace_player_off_object(m,a0);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_6BC6E: rts */
    return S3K_OK;
}
static S3kResult platform(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);uint16_t previous_x=w16(o,X);
    cpu_time(16,4,12,14,22);                                                        /* TONGARA-EXTRAS: 68000 time: loc_6B26E: move.w, moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0: {                                                               /* loc_6B2AA */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6B2AA: lea, jsr SetUp_ObjAttributes2 */
        TRY(setup(m,a0,S3K_HCZB_WORD_6BD3E,2));
        cpu_time(12,4,12,12,24,24,8,20);                                            /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, move.w, move.w, move.l, move.l, lea, jsr CreateChild1_Normal */
        uint16_t d0=(uint16_t)(ram16(m,S3K_HCZB_WATER_LEVEL)-8u);p16(o,Y,d0);p16(o,WORD3A,d0);
        s3k_put32(o+ANIMPTR,S3K_HCZB_BYTE_6BE0C);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6B2F8);
        TRY(child1(m,a0,S3K_HCZB_CHILDOBJDAT_6BDCA));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
        TRY(child6(m,a0,S3K_HCZB_CHILDOBJDAT_6BDE6));
        cpu_time(12,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, rts */
        p16(o,WORD44,w16(obj(m,parent3(m,a0)),PARENT3));break;
    }
    case 2:                                                                 /* loc_6B2F2 */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6B2F2: jmp Animate_Raw */
        TRY(animate_raw(m,a0,h));break;
    case 4:case 8:                                                          /* loc_6B31E */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6B31E: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
        TRY(animate_raw(m,a0,h));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w sub_6BC8A */
        TRY(platform_rise(m,a0,h));break;
    case 6: {                                                               /* loc_6B336 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6B336: jsr Animate_Raw */
        TRY(animate_raw(m,a0,h));uint8_t *b=obj(m,word_address(w16(o,WORD44)));
        cpu_time(12,16,(b[FLAGS38]&8u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
        if (b[FLAGS38]&8u) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
        if (b[FLAGS38]&8u) break;
        cpu_time(16,20,16,24,16,12,(w16(b,XVEL)&0x8000u)?8:10);                     /* TONGARA-EXTRAS: 68000 time: loc_6B34A: move.b, bset, move.w, move.l, move.w, tst.w, bpl.s */
        if (w16(b,XVEL)&0x8000u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_6B374: rts */
        o[ROUTINE]=8;o[FLAGS38]|=8u;p16(o,YVEL,0x80);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6B37A);   /* loc_6B34A */
        p16(o,XVEL,0x80);
        if (w16(b,XVEL)&0x8000u) p16(o,XVEL,(uint16_t)-w16(o,XVEL));
        break;
    }
    default:return S3K_UNMAPPED;
    }
    cpu_time(8,8,8,8,20);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, jsr SolidObjectTop */
    TRY(s3k_solid_object_top(m,a0,0x1f,0x0c,previous_x,h->bus,h->user));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6BC42 */
    TRY(platform_defeat(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* loc_6B394: the platform sinks back */
static S3kResult platform_sink(S3kMemory *m,uint32_t a0,BossHost *h) {
    cpu_time(8,8,8,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_6B394: move.w, move.w, move.w, move.w, jsr SolidObjectTop */
    TRY(s3k_solid_object_top(m,a0,0x1f,0x0c,w16(obj(m,a0),X),h->bus,h->user));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
    TRY(animate_raw(m,a0,h));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
    TRY(wait(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* loc_6B3C8: the platform falls away after the boss is defeated */
static S3kResult platform_fall(S3kMemory *m,uint32_t a0,BossHost *h) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6B3C8: jsr MoveSprite2 */
    move_sprite2(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
    TRY(animate_raw(m,a0,h));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6BC8A */
    TRY(platform_rise(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
static S3kResult platform_callback(S3kMemory *m,uint32_t code,uint32_t a0,int *handled) {
    uint8_t *o=obj(m,a0);*handled=1;
    switch (code) {
    case S3K_HCZB_LOC_6B2F8:
        cpu_time(16,24,16,24,8,12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_6B2F8: move.b, move.l, move.w, move.l, lea, jmp CreateChild1_Normal */
        o[ROUTINE]=4;s3k_put32(o+ANIMPTR,S3K_HCZB_BYTE_6BE15);p16(o,YVEL,(uint16_t)-0x100);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6B32E);
        return child1(m,a0,S3K_HCZB_CHILDOBJDAT_6BDC2);
    case S3K_HCZB_LOC_6B32E:
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_6B32E: move.b, rts */
        o[ROUTINE]=6;return S3K_OK;
    case S3K_HCZB_LOC_6B37A:
        cpu_time(20,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_6B37A: move.l, move.w, clr.w, move.l, rts */
        s3k_put32(o,S3K_HCZB_LOC_6B394);p16(o,TIMER,0x0f);p16(o,XVEL,0);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6B3BC);return S3K_OK;
    case S3K_HCZB_LOC_6B3BC:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6B3BC: jsr Displace_PlayerOffObject */
        s3k_displace_player_off_object(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite_2 */
        return go_delete_sprite2(m,a0);
    }
    *handled=0;return S3K_OK;
}

/* ---- water column (loc_6B3DE) that carries and pushes the players ----------------------------- */
/* sub_6B916 */
static S3kResult column_frame(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint8_t d0=obj(m,parent3(m,a0))[COUNT39];
    cpu_time(12,4,12,12,(d0==o[COUNT39])?10:8);                                     /* TONGARA-EXTRAS: 68000 time: sub_6B916: movea.w, moveq, move.b, cmp.b, beq.s */
    if (d0==o[COUNT39]) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_6B946: rts */
    if (d0==o[COUNT39]) return S3K_OK;
    cpu_time(12,14,4,12,4,12,10,30,16,16);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.b, ext.w, move.w, add.w, move.w, lsl.w, move.l, clr.b, rts */
    o[COUNT39]=d0;uint8_t b;TRY(rom8(m,S3K_HCZB_BYTE_6B948+1u+d0,&b));
    p16(o,Y,(uint16_t)(ram16(m,S3K_HCZB_WATER_LEVEL)+(uint16_t)(int16_t)(int8_t)b));
    uint32_t a;TRY(rom32(m,S3K_HCZB_OFF_6B954+(uint32_t)(uint16_t)(d0<<2),&a));s3k_put32(o+ANIMPTR,a);
    o[ANIM_TIMER]=0;return S3K_OK;
}
/* sub_6B9C8 */
/* sub_6B9C8: returns d2 as the routine leaves it (neg.l changes it in place). */
static uint32_t column_push_player(S3kMemory *m,uint32_t a0,uint32_t a1,uint16_t d0,uint16_t d1,uint32_t d2) {
    (void)a0;uint8_t *p=obj(m,a1);
    cpu_time(12,p[OBJCTRL]?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: sub_6B9C8: tst.b, bne.s */
    if (p[OBJCTRL]) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_6B9E0: rts */
    if (p[OBJCTRL]) return d2;
    cpu_time(12,(d1>=w16(p,Y))?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
    if (d1>=w16(p,Y)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: locret_6B9E0: rts */
    if (d1>=w16(p,Y)) return d2;
    cpu_time(12,(d0>=w16(p,X))?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
    if (!(d0>=w16(p,X))) cpu_time(6);                                               /* TONGARA-EXTRAS: 68000 time: neg.l */
    cpu_time(24,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_6B9DC: add.l, rts */
    if (!(d0>=w16(p,X))) d2=(uint32_t)-(int32_t)d2;
    s3k_put32(p+X,s3k_be32(p+X)+d2);
    return d2;
}
/* sub_6B9AC */
static void column_push(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint16_t d0=w16(o,X),d1=(uint16_t)(ram16(m,S3K_HCZB_WATER_LEVEL)+8u);
    cpu_time(12,12,4,12,8,18);                                                      /* TONGARA-EXTRAS: 68000 time: sub_6B9AC: move.w, move.w, addq.w, move.l, lea, bsr.w sub_6B9C8 */
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_HCZ_BOSS_COLUMN
    /* TONGARA-EXTRAS: Player 2's push starts from d2 as Player 1's left it, as on the console;
     * a fresh $20000 for each (the #else) can push Tails the other way. */
    uint32_t d2=column_push_player(m,a0,S3K_HCZB_PLAYER_1,d0,d1,0x20000u);
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: lea */
    column_push_player(m,a0,S3K_HCZB_PLAYER_2,d0,d1,d2);
#else
    column_push_player(m,a0,S3K_HCZB_PLAYER_1,d0,d1,0x20000u);
    column_push_player(m,a0,S3K_HCZB_PLAYER_2,d0,d1,0x20000u);
#endif
}
/* sub_6BB02: the player is thrown out; d4 selects the grab flag byte (a stale register in the callers) */
static void column_release(S3kMemory *m,uint32_t a0,uint32_t a2,uint8_t d4) {
    uint8_t *o=obj(m,a0),*p=obj(m,a2);
    cpu_time(18,20,16,16,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: sub_6BB02: clr.b, bset, clr.b, move.b, move.w, rts */
    o[d4]=0;p[STATUS]|=2u;p[OBJCTRL]=0;p[ANIM]=2;p16(p,YVEL,(uint16_t)-0x200);
}
/* sub_6BADA */
static void column_grab(S3kMemory *m,uint32_t a0,uint32_t a2,uint8_t d4) {
    uint8_t *o=obj(m,a0),*p=obj(m,a2);
    cpu_time(18,20,16,16,16,16,16,16,16);                                           /* TONGARA-EXTRAS: 68000 time: sub_6BADA: st, bset, move.b, move.b, clr.b, clr.w, clr.w, clr.w, locret_6BB00: rts */
    o[d4]=0xff;p[STATUS]|=2u;p[OBJCTRL]=1;p[ANIM]=0x18;p[P_SPINDASH]=0;p16(p,XVEL,0);p16(p,YVEL,0);p16(p,GVEL,0);
}
/* sub_6BA06; *a1 is the table pointer, advanced by the post-increment of loc_6BA6C */
static S3kResult column_player(S3kMemory *m,uint32_t a0,uint32_t a2,uint32_t *a1,uint8_t d4) {
    uint8_t *o=obj(m,a0),*p=obj(m,a2);uint32_t a3=parent3(m,a0);
    cpu_time(12,16,(obj(m,a3)[STATUS]&0x80u)?10:12);                                /* TONGARA-EXTRAS: 68000 time: sub_6BA06: movea.w, btst, bne.w */
    if (obj(m,a3)[STATUS]&0x80u) {column_release(m,a0,a2,d4);return S3K_OK;}    /* bra sub_6BB02 */
    int lost=p[ROUTINE]>=6u||p[P_INVULN]!=0u;
    cpu_time(16,(p[ROUTINE]>=6u)?10:12);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    if (p[ROUTINE]<6u) cpu_time(12,p[P_INVULN]?10:12);                              /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    int skip_to_push=0;
    if (!lost) {
        cpu_time(12,p[OBJCTRL]?8:10);                                               /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (p[OBJCTRL]) cpu_time(14,o[d4]?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (p[OBJCTRL] && o[d4]) skip_to_push=1;
        if (!skip_to_push) {                                                /* loc_6BA32 */
            uint16_t w0,w1;TRY(rom16(m,*a1,&w0));TRY(rom16(m,*a1+2u,&w1));
            uint16_t d0=(uint16_t)(w16(o,Y)+w0),d2=w16(p,Y);
            cpu_time(12,12,8,4,(d2<d0)?10:12);                                      /* TONGARA-EXTRAS: 68000 time: loc_6BA32: move.w, move.w, add.w, cmp.w, blo.w */
            if (d2<d0) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_6BB00: rts */
            if (d2<d0) return S3K_OK;
            d0=(uint16_t)(d0+w1);
            cpu_time(12,4,(d2>=d0)?10:12);                                          /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bhs.w */
            if (d2>=d0) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_6BB00: rts */
            if (d2>=d0) return S3K_OK;
            d0=(uint16_t)(w16(o,X)-w16(p,X)+0x10u);
            cpu_time(12,12,4,8,8,(d0>=0x20u)?10:12);                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, sub.w, addi.w, cmpi.w, bhs.w */
            if (d0>=0x20u) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_6BB00: rts */
            if (d0>=0x20u) return S3K_OK;
            cpu_time(12,p[OBJCTRL]?10:8);                                           /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if (!p[OBJCTRL]) cpu_time(18);                                          /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6BADA */
            if (!p[OBJCTRL]) column_grab(m,a0,a2,d4);
        }
    } else {                                                                /* loc_6BAB2 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6BAB2: jsr Displace_PlayerOffObject */
        s3k_displace_player_off_object(m,a0);
        cpu_time(18,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, rts */
        o[d4]=0;p[OBJCTRL]=0;return S3K_OK;
    }
    {                                                                       /* loc_6BA6C */
        uint16_t w0;TRY(rom16(m,*a1,&w0));*a1+=2u;
        uint16_t d0=(uint16_t)(w16(o,Y)+w0),d2=w16(p,Y);
        cpu_time(12,12,8,4,(d2<d0)?10:12);                                          /* TONGARA-EXTRAS: 68000 time: loc_6BA6C: move.w, move.w, add.w, cmp.w, blo.w */
        if (d2<d0) {column_release(m,a0,a2,d4);return S3K_OK;}
        int16_t dx=(int16_t)(w16(p,X)-w16(o,X));uint16_t d1=w16(p,XVEL),step=0x80;
        cpu_time(12,12,8,12,8,(dx<=-0x12)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, sub.w, cmpi.w, ble.s */
        if (dx>-0x12) cpu_time(8,(dx>=0x12)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
        if (dx<=-0x12 || dx>=0x12) {column_release(m,a0,a2,d4);return S3K_OK;}
        cpu_time(4,(dx<0)?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (dx>=0) cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(4,12,4,24,24,16,16);                                               /* TONGARA-EXTRAS: 68000 time: loc_6BA9E: add.w, move.w, ext.l, lsl.l, add.l, subq.w, rts */
        if (dx>=0) step=(uint16_t)-step;
        d1=(uint16_t)(d1+step);p16(p,XVEL,d1);
        s3k_put32(p+X,s3k_be32(p+X)+(uint32_t)((int32_t)(int16_t)d1*256));
        p16(p,Y,(uint16_t)(w16(p,Y)-2u));
    }
    return S3K_OK;
}
/* sub_6B9E2 */
static S3kResult column_players(S3kMemory *m,uint32_t a0) {
    uint8_t d0=obj(m,parent3(m,a0))[COUNT39];
    uint32_t a1=S3K_HCZB_WORD_6BAC2+(uint32_t)(uint16_t)(d0<<2);
    cpu_time(12,4,12,10,8,12,4,8,18);                                               /* TONGARA-EXTRAS: 68000 time: sub_6B9E2: movea.w, moveq, move.b, lsl.w, lea, lea, moveq, lea, bsr.w sub_6BA06 */
    TRY(column_player(m,a0,S3K_HCZB_PLAYER_1,&a1,0x42));
    cpu_time(4,8);                                                                  /* TONGARA-EXTRAS: 68000 time: moveq, lea */
    return column_player(m,a0,S3K_HCZB_PLAYER_2,&a1,0x43);
}
/* loc_6BB1E: d4 is still $43 from sub_6B9E2 */
static void column_release_all(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,o[BYTE42]?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_6BB1E: tst.b, beq.s */
    if (o[BYTE42]) cpu_time(16,8,18);                                               /* TONGARA-EXTRAS: 68000 time: clr.b, lea, bsr.s sub_6BB02 */
    if (o[BYTE42]) {o[BYTE42]=0;column_release(m,a0,S3K_HCZB_PLAYER_1,0x43);}
    cpu_time(12,o[BYTE43]?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_6BB2E: tst.b, beq.s */
    if (o[BYTE43]) cpu_time(16,8,18);                                               /* TONGARA-EXTRAS: 68000 time: clr.b, lea, bsr.s sub_6BB02 */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_6BB3E: rts */
    if (o[BYTE43]) {o[BYTE43]=0;column_release(m,a0,S3K_HCZB_PLAYER_2,0x43);}
}
static S3kResult column(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_6B3DE: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                 /* loc_6B3FC */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6B3FC: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,S3K_HCZB_WORD_6BD46,3));
        cpu_time(24,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, rts */
        s3k_put32(o+ANIMPTR,S3K_HCZB_BYTE_6BE19);break;
    case 2: {                                                               /* loc_6B410 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6B410: bsr.w sub_6B9E2 */
        TRY(column_players(m,a0));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6B9AC */
        column_push(m,a0);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6B916 */
        TRY(column_frame(m,a0));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
        TRY(animate_raw(m,a0,h));
        uint8_t *b=obj(m,parent3(m,a0));
        cpu_time(12,16,(b[FLAGS38]&8u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (!(b[FLAGS38]&8u)) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(b[FLAGS38]&8u)) break;
        cpu_time(16,20,10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_6B430: move.b, move.w, bra.w loc_6BB1E */
        o[ROUTINE]=4;p16(o,XVEL,w16(b,XVEL));column_release_all(m,a0);break;   /* loc_6B430 */
    }
    case 4: {                                                               /* loc_6B440 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6B440: bsr.w sub_6B916 */
        TRY(column_frame(m,a0));
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jsr MoveSprite2 */
        p16(o,XVEL,w16(obj(m,parent3(m,a0)),XVEL));
        move_sprite2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_Raw */
        TRY(animate_raw(m,a0,h));break;
    }
    default:return S3K_UNMAPPED;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6BC70 */
    {                                                                       /* sub_6BC70 */
        cpu_time(12,16,(obj(m,parent3(m,a0))[STATUS]&0x80u)?8:10);                  /* TONGARA-EXTRAS: 68000 time: sub_6BC70: movea.w, btst, beq.s */
        if (obj(m,parent3(m,a0))[STATUS]&0x80u) cpu_time(20,16);                    /* TONGARA-EXTRAS: 68000 time: bset, move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_6BC88: rts */
        if (obj(m,parent3(m,a0))[STATUS]&0x80u) {o[STATUS]|=0x80u;o[ROUTINE]=4;}
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
    return s3k_child_draw_sprite2(m,a0);
}

/* ---- bubbles at the water surface -------------------------------------------------------------- */
static S3kResult surface_bubble(S3kMemory *m,uint32_t a0,uint32_t code) {   /* loc_6B456 / loc_6B47A */
    uint8_t *o=obj(m,a0);
    if (code==S3K_HCZB_LOC_6B456) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6B456: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,S3K_HCZB_WORD_6BD4C,3));
        cpu_time(20,24,12,4,12,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.l, loc_6B46E: move.w, subq.w, move.w, rts */
        s3k_put32(o,S3K_HCZB_LOC_6B47A);s3k_put32(o+ANIMPTR,S3K_HCZB_BYTE_6BE32);
        p16(o,Y,(uint16_t)(ram16(m,S3K_HCZB_WATER_LEVEL)-4u));return S3K_OK;      /* loc_6B46E */
    }
    return S3K_UNMAPPED;
}
/* loc_6B47A */
static S3kResult surface_bubble_main(S3kMemory *m,uint32_t a0,BossHost *h) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6B47A: jsr Animate_Raw */
    uint8_t *o=obj(m,a0);TRY(animate_raw(m,a0,h));
    cpu_time(4,12,14,12,12,4,12,12);                                                /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, movea.w, move.w, add.w, move.w, jmp Child_Draw_Sprite2 */
    uint16_t d0;TRY(rom16(m,S3K_HCZB_WORD_6B49E+o[SUBTYPE],&d0));
    p16(o,X,(uint16_t)(w16(obj(m,parent3(m,a0)),X)+d0));
    return s3k_child_draw_sprite2(m,a0);
}
/* loc_6B4A2 */
static S3kResult splash_ring(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_6B4A2: lea, jsr SetUp_ObjAttributes2 */
    uint8_t *o=obj(m,a0);TRY(setup(m,a0,S3K_HCZB_WORD_6BD52,2));
    cpu_time(20,24,24,10,12,4,12,16);                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.l, bra.s loc_6B46E, move.w, subq.w, move.w, rts */
    s3k_put32(o,S3K_HCZB_ANIMATERAW_DRAWTOUCH);s3k_put32(o+ANIMPTR,S3K_HCZB_BYTE_6BE36);s3k_put32(o+CALLBACK,S3K_HCZB_GO_DELETE_SPRITE);
    p16(o,Y,(uint16_t)(ram16(m,S3K_HCZB_WATER_LEVEL)-4u));return S3K_OK;      /* bra loc_6B46E */
}

/* ---- spray (loc_6B4C4) ---------------------------------------------------------------------------- */
/* sub_6B96C */
static S3kResult spray_position(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint16_t d0=o[SUBTYPE];p16(o,TIMER,d0);
    cpu_time(4,12,12,14,12,4,12,4,30,16);                                           /* TONGARA-EXTRAS: 68000 time: sub_6B96C: moveq, move.b, move.w, move.w, move.w, add.w, move.w, add.w, move.l, rts */
    uint16_t d1;TRY(rom16(m,S3K_HCZB_WORD_6B98E+d0,&d1));
    p16(o,Y,(uint16_t)(ram16(m,S3K_HCZB_WATER_LEVEL)+d1));
    uint32_t a;TRY(rom32(m,S3K_HCZB_OFF_6B998+(uint32_t)(uint16_t)(d0+d0),&a));s3k_put32(o+ANIMPTR,a);return S3K_OK;
}
static S3kResult spray_start(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_6B4C4: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=obj(m,a0);TRY(setup(m,a0,S3K_HCZB_OBJDAT3_6BD5A,1));
    cpu_time(20,24,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.l, bsr.w sub_6B96C */
    s3k_put32(o,S3K_HCZB_OBJ_WAIT);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6B4F2);
    TRY(spray_position(m,a0));
    cpu_time(12,o[SUBTYPE]?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if (o[SUBTYPE]) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_6AF0A: rts */
    if (o[SUBTYPE]) return S3K_OK;
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
    return child1(m,a0,S3K_HCZB_CHILDOBJDAT_6BDCA);
}
/* sub_6BB5C */
static void spray_hit_player(S3kMemory *m,uint32_t a0,uint32_t a2) {
    uint8_t *o=obj(m,a0),*p=obj(m,a2);
    cpu_time(12,p[OBJCTRL]?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: sub_6BB5C: tst.b, bne.s */
    if (p[OBJCTRL]) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_6BB90: rts */
    if (p[OBJCTRL]) return;
    uint16_t d0=(uint16_t)(w16(o,X)-0x0cu),d1=w16(p,X);
    cpu_time(12,12,8,4,(d1<d0)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, add.w, cmp.w, blo.s */
    if (d1<d0) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: locret_6BB90: rts */
    if (d1<d0) return;
    d0=(uint16_t)(d0+0x18u);
    cpu_time(8,4,(d1>=d0)?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bhs.s */
    if (d1>=d0) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_6BB90: rts */
    if (d1>=d0) return;
    d0=(uint16_t)(w16(o,Y)-0x38u);d1=w16(p,Y);
    cpu_time(12,12,8,4,(d1<d0)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, add.w, cmp.w, blo.s */
    if (d1<d0) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: locret_6BB90: rts */
    if (d1<d0) return;
    d0=(uint16_t)(d0+0x40u);
    cpu_time(8,4,(d1>=d0)?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bhs.s */
    if (d1>=d0) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_6BB90: rts */
    if (d1>=d0) return;
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, locret_6BB90: rts */
    p16(p,YVEL,(uint16_t)-0x800);
}
/* loc_6B502 */
static S3kResult spray_main(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(18,16,(o[ANIM_FRAME]<0x30u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_6B502: bsr.w sub_6BB40, cmpi.b, bhs.s */
    if (!(o[ANIM_FRAME]<0x30u)) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_6BB90: rts */
    if (o[ANIM_FRAME]<0x30u) cpu_time(8,8,18);                                      /* TONGARA-EXTRAS: 68000 time: lea, lea, bsr.w sub_6BB5C */
    if (o[ANIM_FRAME]<0x30u) {spray_hit_player(m,a0,S3K_HCZB_PLAYER_1);
    if (o[ANIM_FRAME]<0x30u) cpu_time(8,8);                                         /* TONGARA-EXTRAS: 68000 time: lea, lea */
    spray_hit_player(m,a0,S3K_HCZB_PLAYER_2);}
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp AnimateRaw_DrawTouch */
    return animate_raw_draw_touch(m,a0,h);
}

/* ---- spray bubbles (loc_6B50C) -------------------------------------------------------------------- */
/* sub_6BB9A */
static void bubble_to_parent(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0),*b=obj(m,parent3(m,a0));
    uint16_t d0=w16(o,X),d1=w16(o,XVEL),d2=0x80;
    d0=(uint16_t)(d0-w16(b,X));
    cpu_time(12,12,12,8,12,4,(d0&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: sub_6BB9A: movea.w, move.w, move.w, move.w, sub.w, tst.w, bmi.s */
    if (!(d0&0x8000u)) cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(4,12,4,24,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6BBB4: add.w, move.w, ext.l, lsl.l, add.l, rts */
    if (!(d0&0x8000u)) d2=(uint16_t)-d2;
    d1=(uint16_t)(d1+d2);p16(o,XVEL,d1);
    s3k_put32(o+X,s3k_be32(o+X)+(uint32_t)((int32_t)(int16_t)d1*256));
}
static S3kResult spray_bubble_start(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_6B50C: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=obj(m,a0);TRY(setup(m,a0,S3K_HCZB_OBJDAT3_6BD72,1));s3k_put32(o,S3K_HCZB_LOC_6B56C);
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, jsr Random_Number */
    uint32_t r=random_number(m);
    cpu_time(8,4,16,4,12,8,4,12,8,12,10,30,16,24,16);                               /* TONGARA-EXTRAS: 68000 time: andi.w, ext.w, add.w, swap, move.w, andi.w, add.w, move.w, andi.w, move.b, lsl.w, move.l, move.w, move.l, rts */
    p16(o,X,(uint16_t)(w16(o,X)+(uint16_t)(int16_t)(int8_t)(r&0xffu)));
    uint16_t d0=(uint16_t)((r>>16)&0x1fu);p16(o,Y,(uint16_t)(ram16(m,S3K_HCZB_WATER_LEVEL)+d0));
    d0&=3u;o[FRAME]=(uint8_t)d0;uint32_t a;TRY(rom32(m,S3K_HCZB_OFF_6B55C+(uint32_t)(d0<<2),&a));s3k_put32(o+ANIMPTR,a);
    p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6B586);return S3K_OK;
}
static S3kResult spray_bubble_rise(S3kMemory *m,uint32_t a0,BossHost *h) {   /* loc_6B56C */
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_6B56C: movea.w, bsr.w sub_6BB9A */
    bubble_to_parent(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
    TRY(animate_raw(m,a0,h));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
    TRY(wait(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
    return s3k_child_draw_sprite2(m,a0);
}
static S3kResult spray_bubble_wait(S3kMemory *m,uint32_t a0) {              /* loc_6B598 */
    uint8_t *o=obj(m,a0);
    cpu_time(12,16,(obj(m,parent3(m,a0))[FLAGS38]&8u)?10:8);                        /* TONGARA-EXTRAS: 68000 time: loc_6B598: movea.w, btst, bne.s */
    if (obj(m,parent3(m,a0))[FLAGS38]&8u) {
        cpu_time(20,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6B5AE: move.l, move.w, move.l, rts */
        s3k_put32(o,S3K_HCZB_LOC_6B56C);p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,S3K_HCZB_GO_DELETE_SPRITE);return S3K_OK;   /* loc_6B5AE */
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6BB9A */
    bubble_to_parent(m,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
    return s3k_child_draw_sprite2(m,a0);
}

/* ---- missiles (loc_6B5C4) ------------------------------------------------------------------------- */
static S3kResult missile_priority(S3kMemory *m,uint32_t a0) {              /* sub_6B8F0 */
    cpu_time(4,12,22,16);                                                           /* TONGARA-EXTRAS: 68000 time: sub_6B8F0: moveq, move.b, move.w, rts */
    uint8_t *o=obj(m,a0);uint16_t v;TRY(rom16(m,S3K_HCZB_WORD_6B8FE+o[SUBTYPE],&v));p16(o,PRIORITY,v);return S3K_OK;
}
static S3kResult missile(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_6B5C4: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                 /* loc_6B5E6 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6B5E6: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,S3K_HCZB_WORD_6BD38,3));o[YRAD]=8;
        cpu_time(16,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w sub_6B8F0 */
        TRY(missile_priority(m,a0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,a0));break;
    case 2:                                                                 /* loc_6B600 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6B600: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,a0));
        cpu_time(12,16,(obj(m,parent3(m,a0))[FLAGS38]&2u)?10:8);                    /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (!(obj(m,parent3(m,a0))[FLAGS38]&2u)) cpu_time(16);                      /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(obj(m,parent3(m,a0))[FLAGS38]&2u)) break;
        cpu_time(16,12,o[SUBTYPE]?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_6B614: move.b, tst.b, beq.s */
        if (o[SUBTYPE]) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (!o[SUBTYPE]) cpu_time(16,16,24,16,16,16);                               /* TONGARA-EXTRAS: 68000 time: loc_6B622: move.b, move.w, move.l, move.b, move.b, rts */
        o[ROUTINE]=4;
        if (o[SUBTYPE]) break;
        o[ROUTINE]=6;p16(o,TIMER,3);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6B6BA);o[BYTE40]=1;o[BYTE41]=0;break;   /* loc_6B622 */
    case 4:                                                                 /* loc_6B644 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6B644: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,a0));
        cpu_time(12,16,(obj(m,parent3(m,a0))[FLAGS38]&2u)?8:10);                    /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
        if (obj(m,parent3(m,a0))[FLAGS38]&2u) cpu_time(16);                         /* TONGARA-EXTRAS: 68000 time: rts */
        if (obj(m,parent3(m,a0))[FLAGS38]&2u) break;
        cpu_time(16,16,16,24,18);                                                   /* TONGARA-EXTRAS: 68000 time: loc_6B658: move.b, subq.b, move.w, move.l, bsr.w sub_6B8F0 */
        o[ROUTINE]=6;o[SUBTYPE]=(uint8_t)(o[SUBTYPE]-2u);p16(o,TIMER,7);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6B694);   /* loc_6B658 */
        TRY(missile_priority(m,a0));
        cpu_time(10,4,12,22,16);                                                    /* TONGARA-EXTRAS: 68000 time: bra.w loc_6B904, moveq, move.b, move.w, rts */
        {uint16_t v;TRY(rom16(m,S3K_HCZB_WORD_6B912+o[SUBTYPE],&v));p16(o,WORD40,v);}                           /* loc_6B904 */
        break;
    case 6:                                                                 /* loc_6B678 */
        cpu_time(12,16,12,16,20);                                                   /* TONGARA-EXTRAS: 68000 time: loc_6B678: move.b, add.b, move.b, add.b, jsr Refresh_ChildPositionAdjusted */
        o[BYTE42]=(uint8_t)(o[BYTE42]+o[BYTE40]);o[BYTE43]=(uint8_t)(o[BYTE43]+o[BYTE41]);
        TRY(s3k_refresh_child_position_adjusted(m,a0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 8:                                                                 /* loc_6B6E6 */
        cpu_time(12,12,(w16(o,Y)>=ram16(m,S3K_HCZB_WATER_LEVEL))?10:8);             /* TONGARA-EXTRAS: 68000 time: loc_6B6E6: move.w, cmp.w, bhs.s */
        if (w16(o,Y)>=ram16(m,S3K_HCZB_WATER_LEVEL)) {
            cpu_time(16,8,12);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6B6FE: move.b, lea, jmp CreateChild1_Normal */
            o[ROUTINE]=0x0a;TRY(child1(m,a0,S3K_HCZB_CHILDOBJDAT_6BDD8));break;     /* loc_6B6FE */
        }
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity */
        move_light_gravity(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjHitFloor_DoRoutine */
        TRY(obj_hit_floor(m,a0,h));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        break;
    case 0x0a:                                                              /* loc_6B70E */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6B70E: jsr MoveSprite_LightGravity */
        move_light_gravity(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjHitFloor_DoRoutine */
        TRY(obj_hit_floor(m,a0,h));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        break;
    case 0x0c:                                                              /* loc_6B734 */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6B734: jmp Animate_RawGetFaster */
        TRY(animate_raw_get_faster(m,a0,h));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite */
    return child_draw_touch_sprite(m,a0);
}
static S3kResult missile_callback(S3kMemory *m,uint32_t code,uint32_t a0,BossHost *h,int *handled) {
    uint8_t *o=obj(m,a0);*handled=1;
    switch (code) {
    case S3K_HCZB_LOC_6B694: {
        cpu_time(16,12,o[SUBTYPE]?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_6B694: move.b, tst.b, bne.s */
        if (o[SUBTYPE]) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_6B6B8: rts */
        o[ROUTINE]=2;
        if (o[SUBTYPE]) return S3K_OK;
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild7_Normal2 */
        uint32_t a1;int made;TRY(child7_normal2(m,a0,S3K_HCZB_CHILDOBJDAT_6BDAA,&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(20,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_6B6B8: rts */
        if (!made) return S3K_OK;
        p16(obj(m,a1),PARENT3,w16(o,PARENT3));obj(m,a1)[SUBTYPE]=4;return S3K_OK;
    }
    case S3K_HCZB_LOC_6B6BA: {
        o[ROUTINE]=8;s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6B71C);p16(o,XVEL,0x100);
        uint8_t *b=obj(m,parent3(m,a0));b[FLAGS38]&=(uint8_t)~2u;
        cpu_time(16,24,16,12,20,16,(b[RENDER]&1u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: loc_6B6BA: move.b, move.l, move.w, movea.w, bclr, btst, beq.s */
        if (b[RENDER]&1u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_6B6E4: rts */
        if (b[RENDER]&1u) p16(o,XVEL,(uint16_t)-w16(o,XVEL));
        return S3K_OK;
    }
    case S3K_HCZB_LOC_6B71C:
        cpu_time(16,24,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6B71C: move.b, move.l, move.l, rts */
        o[ROUTINE]=0x0c;s3k_put32(o+ANIMPTR,S3K_HCZB_BYTE_6BE07);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6B73A);return S3K_OK;
    case S3K_HCZB_LOC_6B73A:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6B73A: lea, jsr CreateChild6_Simple */
        TRY(child6(m,a0,S3K_HCZB_CHILDOBJDAT_6BDE0));
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        TRY(sfx(m,h,S3K_HCZB_SFX_MISSILEEXPLODE));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        TRY(child1(m,a0,S3K_HCZB_CHILDOBJDAT_6BDB2));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
        return go_delete_sprite(m,a0);
    case S3K_HCZB_LOC_6B4F2:
        cpu_time(20,24,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_6B4F2: move.l, move.l, rts */
        s3k_put32(o,S3K_HCZB_LOC_6B502);s3k_put32(o+CALLBACK,S3K_HCZB_GO_DELETE_SPRITE_2);return S3K_OK;
    case S3K_HCZB_LOC_6B586: {
        cpu_time(20,16,20,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6B586: move.l, movea.l, move.b, rts */
        s3k_put32(o,S3K_HCZB_LOC_6B598);uint32_t a1=s3k_be32(o+ANIMPTR);return rom8(m,a1+1u,&o[FRAME]);
    }
    }
    *handled=0;return S3K_OK;
}
/* loc_6B75C: the missile launchers' cover */
static S3kResult launcher_cover(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint8_t *o=obj(m,a0);
    if (code==S3K_HCZB_LOC_6B75C) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6B75C: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,S3K_HCZB_WORD_6BD2C,3));
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, rts */
        s3k_put32(o,S3K_HCZB_LOC_6B76E);return S3K_OK;
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6B76E: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a0));
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Child_Draw_Sprite2_FlickerMove */
    return child_draw_sprite2_flicker_move(m,a0,0);   /* loc_6B76E */
}
/* loc_6B77C: missile explosion */
static S3kResult missile_explosion(S3kMemory *m,uint32_t a0,uint32_t code,BossHost *h) {
    uint8_t *o=obj(m,a0);
    if (code==S3K_HCZB_LOC_6B77C) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6B77C: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_HCZB_OBJDAT3_6BD66,1));
        cpu_time(20,24,24,12);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.l, jmp Draw_And_Touch_Sprite */
        s3k_put32(o,S3K_HCZB_LOC_6B7A2);
        s3k_put32(o+ANIMPTR,S3K_HCZB_BYTE_6BF02);s3k_put32(o+CALLBACK,S3K_HCZB_GO_DELETE_SPRITE);
        return s3k_draw_and_touch_sprite(m,a0);
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6B7A2: jsr Animate_Raw */
    TRY(animate_raw(m,a0,h));                                               /* loc_6B7A2 */
    cpu_time(16,(o[FRAME]>=3u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (o[FRAME]<3u) cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    if (o[FRAME]<3u) TRY(s3k_add_sprite_to_collision_list(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6B7B6: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}

/* ---- the geyser cut-scene (loc_6B7BC .. loc_6B8C8) ------------------------------------------------- */
/* loc_6BCB2 */
static S3kResult geyser_debris(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint32_t a3=S3K_HCZB_BYTE_303EA;
    uint16_t d2=w16(o,X),d3=(uint16_t)(w16(o,Y)-0x80u);
    cpu_time(12,12,12,8,4);                                                         /* TONGARA-EXTRAS: 68000 time: loc_6BCB2: lea, move.w, move.w, subi.w, moveq */
    for (int d1=8-1;d1>=0;d1--) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6BCC6: jsr AllocateObjectAfterCurrent */
        uint32_t a1;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,a0,&a1,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) {                                                               /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_6BD1E: rts */
        } else {                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(20,24,16,16,8,4,4,12,8,4,4,12,16,16,16,16,16,12,d1?10:14);     /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, move.b, move.b, ext.w, add.w, move.w, move.b, ext.w, add.w, move.w, move.w, move.b, move.b, move.w, move.w, move.b, dbf */
            if (!d1) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_6BD1E: rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (!found) return S3K_OK;
        uint8_t *c=obj(m,a1);uint8_t b;uint16_t w;
        s3k_put32(c,S3K_HCZB_LOC_3011A);s3k_put32(c+MAP,S3K_HCZB_MAP_HCZWATERWALLDEBRIS);
        p16(c,ART,(uint16_t)((S3K_HCZB_ARTTILE_HCZCUTSCENEGEYSER+0x58u)|(2u<<13)));c[RENDER]=0x84;
        TRY(rom8(m,a3,&b));a3++;p16(c,X,(uint16_t)(d2+(uint16_t)(int16_t)(int8_t)b));
        TRY(rom8(m,a3,&b));a3++;p16(c,Y,(uint16_t)(d3+(uint16_t)(int16_t)(int8_t)b));
        p16(c,PRIORITY,0x280);c[WIDTH]=0x18;c[HEIGHT]=0x18;
        TRY(rom16(m,a3,&w));a3+=2u;p16(c,XVEL,w);TRY(rom16(m,a3,&w));a3+=2u;p16(c,YVEL,w);
        c[FRAME]=(uint8_t)d1;
    }
    return S3K_OK;
}
/* loc_6B832 */
static S3kResult geyser_start(S3kMemory *m,uint32_t a0,BossHost *h) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_6B832: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=obj(m,a0);TRY(setup(m,a0,S3K_HCZB_OBJDAT3_6BD7E,1));s3k_put32(o,S3K_HCZB_LOC_6B882);
    cpu_time(20,12,o[SUBTYPE]?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.l, tst.b, bne.s */
    uint32_t a1;
    if (!o[SUBTYPE]) {
        cpu_time(16,16,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: st, st, moveq, jsr Play_SFX */
        *RAM(m,S3K_HCZB_PALETTE_CYCLE_COUNTERS)=0xff;*RAM(m,S3K_HCZB_SCREEN_SHAKE_FLAG)=0xff;
        TRY(sfx(m,h,S3K_HCZB_SFX_GEYSER));a1=S3K_HCZB_PLAYER_1;
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bra.w loc_6B864 */
    } else a1=S3K_HCZB_PLAYER_2;
    if (o[SUBTYPE]) cpu_time(8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_6B860: lea */
    cpu_time(12,12,12,12,8,12,12);                                                  /* TONGARA-EXTRAS: 68000 time: loc_6B864: move.w, move.w, move.w, move.w, addi.w, move.w, jmp loc_6BCB2 */
    p16(o,WORD44,(uint16_t)a1);p16(o,X,w16(obj(m,a1),X));
    p16(o,Y,(uint16_t)(ram16(m,S3K_HCZB_CAMERA_Y_POS)+0x130u));
    return geyser_debris(m,a0);
}
static S3kResult geyser_rise(S3kMemory *m,uint32_t a0) {                    /* loc_6B882 */
    uint8_t *o=obj(m,a0);uint32_t a1=word_address(w16(o,WORD44));
    uint16_t d0=(uint16_t)(w16(o,Y)-6u);p16(o,Y,d0);d0=(uint16_t)(d0-0x60u);
    cpu_time(12,12,4,12,8,12,(d0<w16(obj(m,a1),Y))?8:10);                           /* TONGARA-EXTRAS: 68000 time: loc_6B882: movea.w, move.w, subq.w, move.w, subi.w, cmp.w, bhs.s */
    if (d0<w16(obj(m,a1),Y)) cpu_time(16,16,20,16);                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.l, move.w */
    if (d0<w16(obj(m,a1),Y)) {
        obj(m,a1)[OBJCTRL]=0x81;obj(m,a1)[ANIM]=0x1a;s3k_put32(o,S3K_HCZB_LOC_6B8C8);p16(o,TIMER,0x5f);
    }
    cpu_time(12,o[SUBTYPE]?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_6B8B2: tst.b, bne.s */
    if (!o[SUBTYPE]) cpu_time(12,20);                                               /* TONGARA-EXTRAS: 68000 time: move.l, jsr AnPal_HCZ1 */
    if (!o[SUBTYPE]) TRY(s3k_anpal_hcz1(m));                                /* loc_6B8B2 */
    if (!o[SUBTYPE]) cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: movea.l */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6B8C2: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
static S3kResult geyser_carry(S3kMemory *m,uint32_t a0) {                   /* loc_6B8C8 */
    uint8_t *o=obj(m,a0);uint32_t a1=word_address(w16(o,WORD44));
    cpu_time(12,16,16,12,o[SUBTYPE]?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_6B8C8: movea.w, subq.w, subq.w, tst.b, bne.s */
    if (o[SUBTYPE]) cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: loc_6B8C2: jmp Draw_Sprite */
    p16(o,Y,(uint16_t)(w16(o,Y)-6u));p16(obj(m,a1),Y,(uint16_t)(w16(obj(m,a1),Y)-6u));
    if (o[SUBTYPE]) return s3k_draw_sprite(m,a0);
    uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (!(t&0x8000u)) cpu_time(12,8,12,20);                                         /* TONGARA-EXTRAS: 68000 time: loc_6B8B2: tst.b, bne.s, move.l, jsr AnPal_HCZ1 */
    if (!(t&0x8000u)) {TRY(s3k_anpal_hcz1(m));
    if (!(t&0x8000u)) cpu_time(12,12);                                              /* TONGARA-EXTRAS: 68000 time: movea.l, loc_6B8C2: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);}
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, jsr StartNewLevel */
    start_new_level(m,0x200);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    return s3k_delete_sprite(m,a0);
}
static S3kResult geyser_cutscene(S3kMemory *m,uint32_t a0,uint32_t code,BossHost *h) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o=obj(m,a0);
    switch (code) {
    case S3K_HCZB_LOC_6B7BC:                                                /* loc_6B7BC falls into loc_6B7D2 */
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_6B7BC: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,S3K_HCZB_ARTKOSM_HCZGEYSERVERT,(uint16_t)(S3K_HCZB_ARTTILE_HCZCUTSCENEGEYSER*32u)));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,S3K_HCZB_LOC_6B7D2);
        /* fall through */
    case S3K_HCZB_LOC_6B7D2:
        cpu_time(20,16,24,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_6B7D2: move.l, move.w, move.l, st, rts */
        s3k_put32(o,S3K_HCZB_LOC_6B7EC);p16(o,TIMER,0x5f);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6B804);
        *RAM(m,S3K_HCZB_SCREEN_SHAKE_FLAG)=0xff;return S3K_OK;
    case S3K_HCZB_LOC_6B7EC:
        vints=frame_count(m);                                                       /* TONGARA-EXTRAS: 68000 time: the move.b's read */
        cpu_time(12,8,(vints&7u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_6B7EC: move.b, andi.b, bne.s */
        if (!(vints&7u)) cpu_time(4,20);                                            /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        if (!(vints&7u)) TRY(sfx(m,h,S3K_HCZB_SFX_RUMBLE2));                        /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        if (!(frame_count(m)&7u)) TRY(sfx(m,h,S3K_HCZB_SFX_RUMBLE2));
#endif
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6B7FE: jmp Obj_Wait */
        return wait(m,a0,h);
    case S3K_HCZB_LOC_6B824: {
        uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
        cpu_time(16,(t&0x8000u)?12:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_6B824: subq.w, bpl.w */
        if (!(t&0x8000u)) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_6AF0A: rts */
        if (!(t&0x8000u)) return S3K_OK;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,S3K_HCZB_LOC_6B832);return geyser_start(m,a0,h);
    }
    case S3K_HCZB_LOC_6B832:return geyser_start(m,a0,h);
    case S3K_HCZB_LOC_6B882:return geyser_rise(m,a0);
    case S3K_HCZB_LOC_6B8C8:return geyser_carry(m,a0);
    }
    return S3K_UNMAPPED;
}
static S3kResult geyser_callback(S3kMemory *m,uint32_t code,uint32_t a0,BossHost *h,int *handled) {
    *handled=0;
    if (code!=S3K_HCZB_LOC_6B804) return S3K_OK;
    *handled=1;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6B804: jsr AllocateObject */
    uint32_t a1;int made;TRY(allocate(m,S3K_HCZB_LOC_6B824,&a1,&made));      /* loc_6B804 */
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, st, move.w */
    cpu_time(8,12,8);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6B81C: lea, move.l, jmp (a1) */
    if (made) {obj(m,a1)[SUBTYPE]=0xff;p16(obj(m,a1),TIMER,4);}
    s3k_put32(obj(m,a0),S3K_HCZB_LOC_6B832);return geyser_start(m,a0,h);
}

/* ---- Obj_RobotnikShip2 / Obj_RobotnikHead / Obj_RobotnikShipFlame ----------------------------------- */
/* Ships 2/3 use the same original init/main/ready/escape entries. Their wait
 * entry and ship 3's additional parent-departure tail remain distinct. */
static S3kResult robotnik_ship(S3kMemory *m,uint32_t a0,int variant) {
    int adjusted_wait=variant!=0; /* Ship3/4 share wait/frame10; only Ship3 has the departure tail. */
    uint8_t *o=obj(m,a0);
    if (o[ROUTINE]<=8u && !(o[ROUTINE]&1u)) cpu_time(4,12,14,22);                   /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikShip2, 3 or 4: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                 /* Obj_RobotnikShipInit */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_HCZB_OBJDAT_ROBOTNIKSHIP,1));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Child_SyncDraw */
        child_sync_draw(m,a0);
        cpu_time(20,12,12);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, lea, jmp CreateChild1_Normal */
        o[FRAME]=o[SUBTYPE];
        TRY(child1(m,a0,S3K_HCZB_CHILD1_MAKEROBOHEAD));break;
    case 2: {                                                               /* Obj_RobotnikShipMain */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,a0));
        cpu_time(12,16,(obj(m,parent3(m,a0))[STATUS]&0x80u)?10:8);                  /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (!(obj(m,parent3(m,a0))[STATUS]&0x80u)) cpu_time(16);                    /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(obj(m,parent3(m,a0))[STATUS]&0x80u)) break;
        cpu_time(16,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_67EC8: move.b, lea, jsr CreateChild1_Normal */
        o[ROUTINE]=4;uint32_t a1;int made;                                  /* loc_67EC8 */
        TRY(child1_a1(m,a0,S3K_HCZB_CHILD6_CREATEBOSSEXPLOSION,&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (made) obj(m,a1)[SUBTYPE]=4;
        break;
    }
    case 4:                                                                 /* Obj_RobotnikShip2Wait */
        cpu_time(12,16,(obj(m,parent3(m,a0))[FLAGS38]&0x10u)?10:8);                 /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikShip2Wait or Obj_RobotnikShipWait: movea.w, btst, bne.s */
        if (!(obj(m,parent3(m,a0))[FLAGS38]&0x10u)) cpu_time(adjusted_wait?12:16);  /* TONGARA-EXTRAS: 68000 time: jmp Refresh_ChildPositionAdjusted or rts */
        if (obj(m,parent3(m,a0))[FLAGS38]&0x10u) cpu_time(16,16,16);                /* TONGARA-EXTRAS: 68000 time: move.b, move.b, rts */
        if (!(obj(m,parent3(m,a0))[FLAGS38]&0x10u)) {
            if (adjusted_wait) TRY(s3k_refresh_child_position_adjusted(m,a0));
            break;
        }
        o[ROUTINE]=6;o[FRAME]=adjusted_wait?10:5;break;
    case 6:                                                                 /* Obj_RobotnikShipReady */
        {int ready=!(w16(o,Y)>(uint16_t)(ram16(m,S3K_HCZB_CAMERA_Y_POS)+0x40u));
        cpu_time(12,8,12,ready?10:8);                                               /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikShipReady: move.w, addi.w, cmp.w, bhs.s */
        if (!ready) cpu_time(16,16);                                                /* TONGARA-EXTRAS: 68000 time: subq.w, rts */
        if (ready) cpu_time(16,20,16,16,16,8,12);                                   /* TONGARA-EXTRAS: 68000 time: loc_67F18: move.b, bset, move.w, clr.w, move.w, lea, jmp CreateChild1_Normal */
        (void)ready;}
        if (!(w16(o,Y)>(uint16_t)(ram16(m,S3K_HCZB_CAMERA_Y_POS)+0x40u))) {                         /* bhs: camera+$40 >= y */
            o[ROUTINE]=8;o[RENDER]|=1u;p16(o,XVEL,0x300);p16(o,YVEL,0);p16(o,TIMER,0x100);       /* loc_67F18/loc_67F1E */
            TRY(child1(m,a0,S3K_HCZB_CHILD1_MAKEROBOSHIPFLAME));break;
        }
        p16(o,Y,(uint16_t)(w16(o,Y)-1u));break;
    case 8: {                                                               /* Obj_RobotnikShipEscape */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikShipEscape: jsr MoveSprite2 */
        move_sprite2(m,a0);uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
        cpu_time(16,(t&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
        if (!(t&0x8000u)) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
        if (t&0x8000u) cpu_time(20,16,12);                                          /* TONGARA-EXTRAS: 68000 time: loc_67F4C: bset, clr.b, jmp Go_Delete_Sprite_2 */
        if (!(t&0x8000u)) break;
        o[FLAGS38]|=0x20u;*RAM(m,S3K_HCZB_BOSS_FLAG)=0;TRY(go_delete_sprite2(m,a0));break;     /* loc_67F4C */
    }
    default:return S3K_UNMAPPED;
    }
    if (variant==1) cpu_time(12,16,(obj(m,parent3(m,a0))[FLAGS38]&0x20u)?10:8);     /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite or Go_Delete_Sprite_2 */
    if (variant==1 && (obj(m,parent3(m,a0))[FLAGS38]&0x20u)) return go_delete_sprite2(m,a0);
    return s3k_draw_sprite(m,a0);
}
static S3kResult robotnik_head(S3kMemory *m,uint32_t a0,BossHost *h) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikHead: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a0));uint8_t *o=obj(m,a0);
    if (o[ROUTINE]<=4u && !(o[ROUTINE]&1u)) cpu_time(4,12,14,22);                   /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                 /* Obj_RobotnikHeadInit */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikHeadInit: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_HCZB_OBJDAT_ROBOTNIKHEAD,1));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Child_SyncDraw */
        child_sync_draw(m,a0);
        cpu_time(24,12,20,16,character(m)!=2u?10:8);                                /* TONGARA-EXTRAS: 68000 time: move.l, movea.w, move.w, cmpi.b, bne.s */
        if (character(m)!=2u) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikHeadEnd: rts */
        if (character(m)==2u) cpu_time(24,24,12,8,12);                              /* TONGARA-EXTRAS: 68000 time: sub_67B14: move.l, move.l, lea, move.w, jmp Queue_Kos_Module */
        s3k_put32(o+ANIMPTR,S3K_HCZB_ANIRAW_ROBOTNIKHEAD);
        p16(o,WORD44,w16(obj(m,parent3(m,a0)),PARENT3));
        if (character(m)!=2u) break;                                        /* bne.s Obj_RobotnikHeadEnd */
        s3k_put32(o+MAP,S3K_HCZB_MAP_EGGROBOHEAD);                          /* sub_67B14 */
        s3k_put32(o+ANIMPTR,S3K_HCZB_ANIRAW_EGGROBOHEAD);
        TRY(s3k_queue_kos_module(m,S3K_HCZB_ARTKOSM_EGGROBOHEAD,(uint16_t)(S3K_HCZB_ARTTILE_ROBOTNIKSHIP*32u)));break;
    case 2: {                                                               /* Obj_RobotnikHeadMain */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikHeadMain: jsr Animate_Raw */
        TRY(animate_raw(m,a0,h));uint8_t *b=obj(m,word_address(w16(o,WORD44)));
        cpu_time(12,16,(b[STATUS]&0x80u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (b[STATUS]&0x80u) {                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: loc_67B56: move.b, move.b, rts */
        } else {                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,(b[STATUS]&0x40u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if (b[STATUS]&0x40u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (b[STATUS]&0x80u) {o[ROUTINE]=4;o[FRAME]=3;break;}               /* loc_67B56 */
        if (b[STATUS]&0x40u) o[FRAME]=2;
        break;
    }
    case 4:
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikHeadEnd: rts */
        break;                                                              /* Obj_RobotnikHeadEnd */
    default:return S3K_UNMAPPED;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
    return s3k_child_draw_sprite2(m,a0);
}
static S3kResult robotnik_flame(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o=obj(m,a0);
    if (code==S3K_HCZB_OBJ_ROBOTNIKSHIPFLAME) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikShipFlame: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,S3K_HCZB_OBJDAT3_ROBOSHIPFLAME,3));
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, rts */
        s3k_put32(o,S3K_HCZB_OBJ_ROBOTNIKSHIPFLAMEMAIN);return S3K_OK;
    }
    uint8_t *b=obj(m,parent3(m,a0));                                        /* Obj_RobotnikShipFlameMain */
    cpu_time(12,16,(b[FLAGS38]&0x10u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikShipFlameMain: movea.w, btst, bne.s */
    if (b[FLAGS38]&0x10u) cpu_time(12);                                             /* TONGARA-EXTRAS: 68000 time: loc_6809E: jmp Delete_Current_Sprite */
    if (b[FLAGS38]&0x10u) return s3k_delete_sprite(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a0));
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,(vints&1u)?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (vints&1u) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikHeadEnd: rts */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (vints&1u) return S3K_OK;                                                    /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (frame_count(m)&1u) return S3K_OK;
#endif
    cpu_time(12,w16(b,XVEL)?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
    if (!w16(b,XVEL)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikHeadEnd: rts */
    if (!w16(b,XVEL)) return S3K_OK;
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}

/* ======================================================================================
 * CutsceneKnux_HCZ2 (Knuckles waits at the end of Act 2's geyser corridor)
 * ====================================================================================== */
static void knux_hcz2_laugh(uint8_t *o) {                                   /* loc_62056 */
    s3k_put32(o+ANIMPTR,S3K_HCZB_BYTE_666B9);o[ANIM_TIMER]=0;o[ANIM_FRAME]=0;o[FRAME]=0x1c;
}
static void knux_hcz2_jump(uint8_t *o) {                                    /* loc_62080 / loc_6208C */
    p16(o,XVEL,(uint16_t)-0x100);p16(o,YVEL,(uint16_t)-0x400);
    s3k_put32(o+ANIMPTR,S3K_HCZB_BYTE_666AF);o[ANIM_TIMER]=0;o[ANIM_FRAME]=0;o[FRAME]=8;o[YRAD]=0x13;
}
static S3kResult knux_hcz2(S3kMemory *m,uint32_t a0,uint32_t code,BossHost *h) {
    uint8_t *o=obj(m,a0);
    if (code==S3K_HCZB_CUTSCENEKNUX_HCZ2) {
        cpu_time(16,(character(m)==2u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: CutsceneKnux_HCZ2: cmpi.b, beq.s */
        if (character(m)==2u) cpu_time(12);                                         /* TONGARA-EXTRAS: 68000 time: CutsceneKnux_Delete: jmp Delete_Current_Sprite */
        if (character(m)==2u) return s3k_delete_sprite(m,a0);                /* CutsceneKnux_Delete */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Check_CameraInRange */
        int alive;TRY(check_camera_in_range(m,a0,S3K_HCZB_WORD_62150,S3K_HCZB_CUTSCENEKNUX_HCZ2+18u,&alive));
        if (!alive) return S3K_OK;
    }
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0: {                                                               /* loc_6215E */
        uint32_t table=S3K_HCZB_OBJSLOT_CUTSCENEKNUX;int allocated;
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6215E: lea, jsr SetUp_ObjAttributesSlotted */
        TRY(s3k_set_up_obj_attributes_slotted(m,a0,&table,&allocated));
        if (!allocated) return S3K_OK;                                      /* the source unwinds past the draw */
        cpu_time(20,20,16,8,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, lea, jsr CreateChild1_Normal */
        put_ram16(m,S3K_HCZB_CAMERA_STORED_MIN_Y_POS,ram16(m,S3K_HCZB_CAMERA_MIN_Y_POS));
        put_ram16(m,S3K_HCZB_CAMERA_STORED_MAX_X_POS,ram16(m,S3K_HCZB_CAMERA_MAX_X_POS));
        put_ram16(m,S3K_HCZB_CAMERA_MAX_X_POS,0x3940);
        uint32_t a1;int made;TRY(child1_a1(m,a0,S3K_HCZB_CHILDOBJDAT_665A2,&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_6218C: addi.w, rts */
        if (made) obj(m,a1)[SUBTYPE]=2;
        p16(o,X,(uint16_t)(w16(o,X)+0x9eu));break;                          /* loc_6218C */
    }
    case 2: {                                                               /* loc_62194 */
        uint8_t *p=obj(m,S3K_HCZB_PLAYER_1);
        cpu_time(8,16,(w16(p,X)<0x3990u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_62194: lea, cmpi.w, blo.s */
        if (!(w16(p,X)<0x3990u)) {                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,p[OBJCTRL]?10:8);                                           /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if (!p[OBJCTRL]) cpu_time(16,(p[STATUS]&0x08u)?10:8);                   /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (!(w16(p,X)<0x3990u) && !p[OBJCTRL] && (p[STATUS]&0x08u)) {
            cpu_time(16,18);                                                        /* TONGARA-EXTRAS: 68000 time: loc_621BC: move.b, bsr.w sub_65DD6 */
            o[ROUTINE]=4;TRY(make_knuckles_music_fader(m));                 /* loc_621BC */
            cpu_time(16,24,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.l, rts */
            p16(o,TIMER,(3*60)-1);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_621D6);break;
        }
        cpu_time(20,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_621AE: move.w, move.w, rts */
        put_ram16(m,S3K_HCZB_CAMERA_MIN_Y_POS,ram16(m,S3K_HCZB_CAMERA_Y_POS));      /* loc_621AE */
        put_ram16(m,S3K_HCZB_CAMERA_MIN_X_POS,ram16(m,S3K_HCZB_CAMERA_X_POS));break;
    }
    case 4:case 8:                                                          /* loc_62014 */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_62014: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 6:                                                                 /* loc_62200 */
        cpu_time(16,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_62200: subq.w, lea, jsr Animate_RawNoSST */
        p16(o,X,(uint16_t)(w16(o,X)-4u));TRY(animate_raw_no_sst(m,a0,S3K_HCZB_BYTE_6669F,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 0x0a: {                                                            /* loc_620AA */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_620AA: jsr Animate_Raw */
        TRY(animate_raw(m,a0,h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        move_sprite(m,a0);
        cpu_time(12,(w16(o,YVEL)&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (w16(o,YVEL)&0x8000u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_620D6: rts */
        if (w16(o,YVEL)&0x8000u) break;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        int16_t d1;uint8_t angle;TRY(s3k_object_floor_distance(m,a0,0,0,&d1,&angle));
        cpu_time(4,(d1>=0)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if (d1>=0) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_620D6: rts */
        if (d1>=0) break;
        uint8_t old=o[FLAGS38];o[FLAGS38]|=4u;
        cpu_time(20,(old&4u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: bset, bne.s */
        if (old&4u) cpu_time(16,16,10,24,16,16,16,16);                              /* TONGARA-EXTRAS: 68000 time: loc_620D8: addq.b, add.w, bra.w loc_62056, move.l, clr.b, clr.b, move.b, rts */
        if (!(old&4u)) cpu_time(16,16,16);                                          /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w, rts */
        if (old&4u) {o[ROUTINE]=(uint8_t)(o[ROUTINE]+2u);p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)d1));knux_hcz2_laugh(o);break;}   /* loc_620D8 */
        p16(o,XVEL,(uint16_t)-w16(o,XVEL));p16(o,YVEL,(uint16_t)-w16(o,YVEL));break;
    }
    case 0x0c: {                                                            /* loc_62242 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_62242: jsr Animate_Raw */
        TRY(animate_raw(m,a0,h));
        cpu_time(12,(o[RENDER]&0x80u)?10:12);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.w */
        if (o[RENDER]&0x80u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_6206C: rts */
        if (o[RENDER]&0x80u) break;
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr PalLoad_Line1 */
        uint32_t pal=S3K_HCZB_PAL_HCZ2;TRY(s3k_pal_load_line1(m,&pal));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        TRY(child1(m,a0,S3K_HCZB_CHILDOBJDAT_62280));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        uint32_t a1;int made;TRY(allocate(m,S3K_HCZB_OBJ_SONG_FADE_TOLEVELMUSIC,&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_62274: jsr Remove_From_TrackingSlot */
        TRY(s3k_remove_from_tracking_slot(m,a0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
        TRY(go_delete_sprite(m,a0));break;
    }
    default:return S3K_UNMAPPED;
    }
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
    uint32_t dplc=S3K_HCZB_DPLCPTR_CUTSCENEKNUX;TRY(s3k_perform_dplc(m,a0,&dplc));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouchSlotted */
    return sprite_check_delete_touch_slotted(m,a0);
}
static S3kResult knux_hcz2_callback(S3kMemory *m,uint32_t code,uint32_t a0,int *handled) {
    uint8_t *o=obj(m,a0);*handled=1;
    switch (code) {
    case S3K_HCZB_LOC_621D6: {
        cpu_time(16,20,16,24,16,8,12);                                              /* TONGARA-EXTRAS: 68000 time: loc_621D6: move.b, bset, move.w, move.l, move.w, lea, jmp PalLoad_Line1 */
        o[ROUTINE]=6;o[RENDER]|=1u;p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_62216);
        put_ram16(m,S3K_HCZB_CAMERA_MIN_Y_POS,0x5c0);
        uint32_t pal=S3K_HCZB_PAL_CUTSCENEKNUX;return s3k_pal_load_line1(m,&pal);
    }
    case S3K_HCZB_LOC_62216:
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_62216: move.b, move.b, move.w, move.l, rts */
        o[ROUTINE]=8;o[FRAME]=0x20;p16(o,TIMER,0x3f);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_62232);return S3K_OK;
    case S3K_HCZB_LOC_62232:
        cpu_time(16,20,10,16,16,24,16,16,16,16,16);                                 /* TONGARA-EXTRAS: 68000 time: loc_62232: move.b, bchg, bra.w loc_62080, move.w, move.w, move.l, clr.b, clr.b, move.b, move.b, rts */
        o[ROUTINE]=0x0a;o[RENDER]^=1u;knux_hcz2_jump(o);return S3K_OK;
    }
    *handled=0;return S3K_OK;
}

/* ======================================================================================
 * $34 callbacks
 * ====================================================================================== */
/* every callback address routine_call() implements (Obj_Wait/Wait_FadeToLevelMusic are claimed only for these) */
static int owns_callback(uint32_t code) {
    switch (code) {
    case S3K_HCZB_GO_DELETE_SPRITE:case S3K_HCZB_GO_DELETE_SPRITE_2:case S3K_HCZB_GO_DELETE_SPRITESLOTTED3:
    case S3K_HCZB_LOC_69F64:case S3K_HCZB_LOC_69FF0:case S3K_HCZB_LOC_6A010:case S3K_HCZB_LOC_6A02C:case S3K_HCZB_LOC_6A042:
    case S3K_HCZB_LOC_6A098:case S3K_HCZB_LOC_6A0D8:case S3K_HCZB_LOC_6A16C:case S3K_HCZB_LOC_6A194:case S3K_HCZB_LOC_6A1AA:
    case S3K_HCZB_LOC_6A1C0:case S3K_HCZB_LOC_6A1DE:case S3K_HCZB_LOC_6A1FA:case S3K_HCZB_LOC_6A22A:
    case S3K_HCZB_LOC_6A356:case S3K_HCZB_LOC_6A372:case S3K_HCZB_LOC_6A384:case S3K_HCZB_LOC_6A3A0:case S3K_HCZB_LOC_6A3C4:
    case S3K_HCZB_LOC_6A3DA:case S3K_HCZB_LOC_6A416:case S3K_HCZB_LOC_6A4F4:case S3K_HCZB_LOC_6A5BC:case S3K_HCZB_LOC_6A622:
    case S3K_HCZB_LOC_6A6D2:
    case S3K_HCZB_LOC_6AF04:case S3K_HCZB_LOC_6AF80:case S3K_HCZB_LOC_6AFC8:case S3K_HCZB_LOC_6B008:case S3K_HCZB_LOC_6B01E:
    case S3K_HCZB_LOC_6B03A:case S3K_HCZB_LOC_6B08E:case S3K_HCZB_LOC_6B0B0:case S3K_HCZB_LOC_6B0E8:
    case S3K_HCZB_LOC_6B212:case S3K_HCZB_LOC_6B262:case S3K_HCZB_LOC_6B2F8:case S3K_HCZB_LOC_6B32E:case S3K_HCZB_LOC_6B37A:
    case S3K_HCZB_LOC_6B3BC:case S3K_HCZB_LOC_6B4F2:case S3K_HCZB_LOC_6B586:case S3K_HCZB_LOC_6B694:case S3K_HCZB_LOC_6B6BA:
    case S3K_HCZB_LOC_6B71C:case S3K_HCZB_LOC_6B73A:case S3K_HCZB_LOC_6B804:
    case S3K_HCZB_LOC_621D6:case S3K_HCZB_LOC_62216:case S3K_HCZB_LOC_62232:
        return 1;
    }
    return 0;
}
static S3kResult routine_call(S3kMemory *m,uint32_t code,uint32_t *address,BossHost *h) {
    uint32_t a0=*address;uint8_t *o=obj(m,a0);int handled;S3kResult r;
    switch (code) {
    case S3K_HCZB_GO_DELETE_SPRITE:return go_delete_sprite(m,a0);
    case S3K_HCZB_GO_DELETE_SPRITE_2:return go_delete_sprite2(m,a0);
    case S3K_HCZB_GO_DELETE_SPRITESLOTTED3:return go_delete_sprite_slotted3(m,a0);
    /* ---- Obj_HCZMiniboss */
    case S3K_HCZB_LOC_69F64:
        cpu_time(20,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_69F64: move.l, moveq, jsr Play_Music */
        s3k_put32(o,S3K_HCZB_OBJ_HCZ_MINIBOSSLOOP);TRY(music(m,h,S3K_HCZB_MUS_MINIBOSS));
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, locret_69F78: rts */
        *RAM(m,S3K_HCZB_CURRENT_MUSIC+1u)=(uint8_t)S3K_HCZB_MUS_MINIBOSS;return S3K_OK;
    case S3K_HCZB_LOC_69FF0:
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_69FF0: move.b, clr.w, move.w, move.l, rts */
        o[ROUTINE]=4;p16(o,YVEL,0);p16(o,TIMER,60-1);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6A010);return S3K_OK;
    case S3K_HCZB_LOC_6A010:
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_6A010: move.b, move.w, move.w, move.l, rts */
        o[ROUTINE]=6;p16(o,YVEL,(uint16_t)-0x400);p16(o,TIMER,0x37);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6A02C);return S3K_OK;
    case S3K_HCZB_LOC_6A02C:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6A02C: move.b, move.w, move.l, rts */
        o[ROUTINE]=8;p16(o,TIMER,60-1);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6A042);return S3K_OK;
    case S3K_HCZB_LOC_6A042:return miniboss_pick_and_dive(m,a0,h);
    case S3K_HCZB_LOC_6A098:
        cpu_time(16,20,16,16,16,24,20,16);                                          /* TONGARA-EXTRAS: 68000 time: loc_6A098: move.b, move.w, neg.w, clr.w, move.w, move.l, bclr, rts */
        o[ROUTINE]=0x0c;p16(o,XVEL,w16(o,WORD40));p16(o,WORD40,(uint16_t)-w16(o,WORD40));p16(o,YVEL,0);p16(o,TIMER,0x2f);
        s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6A0D8);o[FLAGS38]&=0x7fu;return S3K_OK;
    case S3K_HCZB_LOC_6A0D8:
        cpu_time(16,16,16,((uint8_t)(o[COUNT39]-1u)&0x80u)?10:8,16,16);             /* TONGARA-EXTRAS: 68000 time: loc_6A0D8: move.w, clr.w, subq.b, bmi.s, move.b, rts */
        p16(o,YVEL,(uint16_t)-0x400);p16(o,XVEL,0);o[COUNT39]=(uint8_t)(o[COUNT39]-1u);
        o[ROUTINE]=(o[COUNT39]&0x80u)?0x10u:0x0eu;return S3K_OK;
    case S3K_HCZB_LOC_6A16C:
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_6A16C: move.b, moveq, jsr Play_SFX */
        o[ROUTINE]=0x14;TRY(sfx(m,h,S3K_HCZB_SFX_DOORCLOSE));
        cpu_time(20,16,24,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: bclr, move.w, move.l, clr.w, rts */
        o[FLAGS38]&=(uint8_t)~8u;p16(o,TIMER,0x9f);
        s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6A194);p16(o,XVEL,0);return S3K_OK;
    case S3K_HCZB_LOC_6A194:
        cpu_time(20,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6A194: bset, move.w, move.l, rts */
        o[FLAGS38]|=4u;p16(o,TIMER,0x17f);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6A1AA);return S3K_OK;
    case S3K_HCZB_LOC_6A1AA:
        cpu_time(20,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6A1AA: bclr, move.w, move.l, rts */
        o[FLAGS38]&=(uint8_t)~4u;p16(o,TIMER,0x7f);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6A1C0);return S3K_OK;
    case S3K_HCZB_LOC_6A1C0:
        cpu_time(20,16,24,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_6A1C0: bset, move.w, move.l, move.l, rts */
        o[FLAGS38]|=8u;p16(o,TIMER,0x3f);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6A1DE);return S3K_OK;
    case S3K_HCZB_LOC_6A1DE:
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_6A1DE: move.b, move.w, move.w, move.l, rts */
        o[ROUTINE]=2;p16(o,YVEL,(uint16_t)-0x20);p16(o,TIMER,0x7f);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6A1FA);return S3K_OK;
    case S3K_HCZB_LOC_6A1FA: {
        cpu_time(16,20,16,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_6A1FA: move.b, bclr, move.w, moveq, jsr Play_SFX */
        o[ROUTINE]=0x16;o[FLAGS38]&=(uint8_t)~0x40u;p16(o,YVEL,(uint16_t)-0x400);S3kResult e=sfx(m,h,S3K_HCZB_SFX_LAVABALL);
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return e;
    }
    case S3K_HCZB_LOC_6A22A:return miniboss_aftermath(m,a0,h);
    /* ---- rockets */
    case S3K_HCZB_LOC_6A356:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6A356: move.b, move.w, move.l, rts */
        o[ROUTINE]=8;p16(o,TIMER,0x3f);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6A384);return S3K_OK;
    case S3K_HCZB_LOC_6A372:
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_6A372: move.b, rts */
        o[ROUTINE]=2;return S3K_OK;
    case S3K_HCZB_LOC_6A384:
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_6A384: move.b, move.b, move.w, move.l, rts */
        o[BYTE40]=2;o[COLLISION]=0x8b;p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6A3A0);return S3K_OK;
    case S3K_HCZB_LOC_6A3A0: {
        cpu_time(16,16,24,20,4,20);                                                 /* TONGARA-EXTRAS: 68000 time: loc_6A3A0: move.b, move.b, move.l, bclr, moveq, jsr Play_SFX */
        o[ROUTINE]=0x0a;o[BYTE40]=4;s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6A416);o[FLAGS38]&=(uint8_t)~0x40u;
        S3kResult e=sfx(m,h,S3K_HCZB_SFX_LEVELPROJECTILE);
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return e;
    }
    case S3K_HCZB_LOC_6A3C4:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6A3C4: move.b, move.w, move.l, rts */
        o[BYTE40]=2;p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6A3DA);return S3K_OK;
    case S3K_HCZB_LOC_6A3DA:
        cpu_time(16,16,(o[SUBTYPE]<4u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_6A3DA: move.b, cmpi.b, blo.s */
        if (o[SUBTYPE]>=4u) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6A3EE: move.b, move.w, move.l, rts */
        o[ROUTINE]=6;if (o[SUBTYPE]>=4u) o[ROUTINE]=4;
        o[BYTE40]=1;p16(o,TIMER,0x3f);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6A372);return S3K_OK;   /* loc_6A3EE */
    case S3K_HCZB_LOC_6A416:
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_6A416: move.b, rts */
        o[ROUTINE]=0x0c;return S3K_OK;
    /* ---- splash, whirlpool, bubbles */
    case S3K_HCZB_LOC_6A4F4:
        cpu_time(20,24,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_6A4F4: move.l, move.l, rts */
        s3k_put32(o,S3K_HCZB_LOC_6A504);s3k_put32(o+CALLBACK,S3K_HCZB_GO_DELETE_SPRITESLOTTED3);return S3K_OK;
    case S3K_HCZB_LOC_6A5BC:
        cpu_time(16,24,24,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_6A5BC: move.b, move.l, move.l, clr.b, rts */
        o[ROUTINE]=8;s3k_put32(o+ANIMPTR,S3K_HCZB_BYTE_6ADEC);s3k_put32(o+CALLBACK,S3K_HCZB_LOC_6A622);o[CPROP]=0;return S3K_OK;
    case S3K_HCZB_LOC_6A622:
        cpu_time(16,16,20,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6A622: move.b, move.b, bclr, rts */
        o[ROUTINE]=4;o[FRAME]=0x16;o[FLAGS38]&=(uint8_t)~8u;return S3K_OK;
    case S3K_HCZB_LOC_6A6D2:return bubble_wobble(m,a0,code);
    default:break;
    }
    r=end_boss_callback(m,code,a0,h,&handled);if (handled) return r;
    r=propeller_callback(m,code,a0,&handled);if (handled) return r;
    r=platform_callback(m,code,a0,&handled);if (handled) return r;
    r=missile_callback(m,code,a0,h,&handled);if (handled) return r;
    r=geyser_callback(m,code,a0,h,&handled);if (handled) return r;
    r=knux_hcz2_callback(m,code,a0,&handled);if (handled) return r;
    return S3K_UNMAPPED;
}

/* ======================================================================================
 * Object dispatcher
 * ====================================================================================== */
S3kResult s3k_hcz_boss_objects_call(S3kMemory *m,uint32_t code,uint32_t a0,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    BossHost h={bus,user,NULL,NULL};*handled=1;
    switch (code) {
    /* Obj_HCZMiniboss */
    case S3K_HCZB_OBJ_HCZMINIBOSS:return miniboss_start(m,a0);
    case S3K_HCZB_LOC_69EDA:return miniboss_arena(m,a0,&h);
    case S3K_HCZB_OBJ_HCZ_MINIBOSSLOOP:return miniboss_loop(m,a0,&h);
    case S3K_HCZB_LOC_6A24C:return miniboss_after_wait(m,a0,&h);
    case S3K_HCZB_LOC_6A270:return miniboss_end_level(m,a0,&h);
    case S3K_HCZB_LOC_6A2A0:return miniboss_release(m,a0,&h);
    case S3K_HCZB_OBJ_HCZMINIBOSS_ROCKETS:return rocket(m,a0,&h);
    case S3K_HCZB_LOC_6A460: {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6A460: lea, jsr SetUp_ObjAttributes2 */
        uint8_t *o=obj(m,a0);TRY(setup(m,a0,S3K_HCZB_WORD_6AD08,2));
        cpu_time(20,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, bset, rts */
        s3k_put32(o,S3K_HCZB_LOC_6A478);o[SHIELD]|=0x10u;return S3K_OK;
    }
    case S3K_HCZB_LOC_6A478:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6A478: bsr.w sub_6ABA8 */
        TRY(exhaust_position(m,a0));return exhaust_draw(m,a0);
    case S3K_HCZB_OBJ_HCZMINIBOSS_ENGINE: {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: Obj_HCZMiniboss_Engine: lea, jsr SetUp_ObjAttributes2 */
        uint8_t *o=obj(m,a0);TRY(setup(m,a0,S3K_HCZB_OBJDAT2_HCZMINIBOSS_ENGINE,2));
        cpu_time(20,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, bset, rts */
        s3k_put32(o,S3K_HCZB_LOC_6A4C0);o[SHIELD]|=0x10u;return S3K_OK;
    }
    case S3K_HCZB_LOC_6A4C0:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6A4C0: jsr Refresh_ChildPosition */
        TRY(s3k_refresh_child_position(m,a0));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s loc_6A47C */
        return exhaust_draw(m,a0);
    case S3K_HCZB_LOC_6A4C8:return splash_start(m,a0);
    case S3K_HCZB_LOC_6A504:return splash_draw(m,a0,&h);
    case S3K_HCZB_LOC_6A51E:return whirl_controller(m,a0,&h);
    case S3K_HCZB_LOC_6A636:return whirl_end(m,a0);
    case S3K_HCZB_LOC_6A65C:return bubble_start(m,a0);
    case S3K_HCZB_LOC_6A6B8:return bubble_rise(m,a0,&h);
    case S3K_HCZB_LOC_6A6E4:return bubble_wobble(m,a0,code);
    case S3K_HCZB_LOC_6A710:return bubble_water_start(m,a0);
    case S3K_HCZB_LOC_6A79C:return bubble_water_move(m,a0,&h);
    case S3K_HCZB_LOC_6A7C4:return player_bubble_start(m,a0);
    case S3K_HCZB_LOC_6A872:return player_bubble_carry(m,a0);
    case S3K_HCZB_LOC_6A8C6:return debris_flicker(m,a0);
    case S3K_HCZB_LOC_6A8EE:return debris_move(m,a0);
    /* shared helpers of this group */
    case S3K_HCZB_MOVECHKDEL:return move_chk_del(m,a0);
    case S3K_HCZB_ANIMATERAW_DRAWTOUCH:return animate_raw_draw_touch(m,a0,&h);
    /* Obj_HCZEndBoss */
    case S3K_HCZB_OBJ_HCZENDBOSS:return end_boss_start(m,a0,&h);
    case S3K_HCZB_LOC_6AEFE:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6AEFE: jmp loc_85CA4 */
        return boss_arena_run(m,a0,&h);
    case S3K_HCZB_LOC_6AF0C:return end_boss_main(m,a0,&h);
    case S3K_HCZB_LOC_6B0CC:return end_boss_explode(m,a0,&h);
    case S3K_HCZB_LOC_6B154:return end_boss_release(m,a0,&h);
    case S3K_HCZB_LOC_6B1A8:return propeller(m,a0,&h);
    case S3K_HCZB_LOC_6B26E:return platform(m,a0,&h);
    case S3K_HCZB_LOC_6B394:return platform_sink(m,a0,&h);
    case S3K_HCZB_LOC_6B3C8:return platform_fall(m,a0,&h);
    case S3K_HCZB_LOC_6B3DE:return column(m,a0,&h);
    case S3K_HCZB_LOC_6B456:return surface_bubble(m,a0,code);
    case S3K_HCZB_LOC_6B47A:return surface_bubble_main(m,a0,&h);
    case S3K_HCZB_LOC_6B4A2:return splash_ring(m,a0);
    case S3K_HCZB_LOC_6B4C4:return spray_start(m,a0);
    case S3K_HCZB_LOC_6B502:return spray_main(m,a0,&h);
    case S3K_HCZB_LOC_6B50C:return spray_bubble_start(m,a0);
    case S3K_HCZB_LOC_6B56C:return spray_bubble_rise(m,a0,&h);
    case S3K_HCZB_LOC_6B598:return spray_bubble_wait(m,a0);
    case S3K_HCZB_LOC_6B5C4:return missile(m,a0,&h);
    case S3K_HCZB_LOC_6B75C:case S3K_HCZB_LOC_6B76E:return launcher_cover(m,a0,code);
    case S3K_HCZB_LOC_6B77C:case S3K_HCZB_LOC_6B7A2:return missile_explosion(m,a0,code,&h);
    case S3K_HCZB_LOC_6B7BC:case S3K_HCZB_LOC_6B7D2:case S3K_HCZB_LOC_6B7EC:case S3K_HCZB_LOC_6B824:
    case S3K_HCZB_LOC_6B832:case S3K_HCZB_LOC_6B882:case S3K_HCZB_LOC_6B8C8:
        return geyser_cutscene(m,a0,code,&h);
    case S3K_HCZB_OBJ_ROBOTNIKSHIP2:return robotnik_ship(m,a0,0);
    case 0x67f5c:return robotnik_ship(m,a0,2);                              /* Obj_RobotnikShip4: no Ship3 departure tail */
    case 0x67e62:return robotnik_ship(m,a0,1);                              /* Obj_RobotnikShip3 */
    case S3K_HCZB_OBJ_ROBOTNIKHEAD:return robotnik_head(m,a0,&h);
    case S3K_HCZB_OBJ_ROBOTNIKSHIPFLAME:case S3K_HCZB_OBJ_ROBOTNIKSHIPFLAMEMAIN:return robotnik_flame(m,a0,code);
    /* CutsceneKnux_HCZ2 (the +18 entry is the address Check_CameraInRange left in the object) */
    case S3K_HCZB_CUTSCENEKNUX_HCZ2:case S3K_HCZB_CUTSCENEKNUX_HCZ2+18u:return knux_hcz2(m,a0,code,&h);
    /* generic waits: only for the callbacks implemented here (the chain gives other groups their own) */
    case S3K_HCZB_OBJ_WAIT:
        if (!owns_callback(s3k_be32(obj(m,a0)+CALLBACK))) break;
        return wait(m,a0,&h);
    case S3K_HCZB_WAIT_FADETOLEVELMUSIC:
        if (!owns_callback(s3k_be32(obj(m,a0)+CALLBACK))) break;
        {uint32_t a=a0;return s3k_wait_fade_to_level_music(m,&a,boss_routine,&h);}
    case S3K_HCZB_WAIT_DRAW:
        if (!owns_callback(s3k_be32(obj(m,a0)+CALLBACK))) break;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: Wait_Draw: jsr Obj_Wait */
        TRY(wait(m,a0,&h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);
    default:break;
    }
    *handled=0;return S3K_OK;
}

/* Shared original boss camera routines, with caller-specific callback dispatch. */
S3kResult s3k_create_child7_normal2(S3kMemory *m,uint32_t parent,uint32_t table,uint32_t *last,int *made) {
    if(!m||!made)return S3K_BAD_ARGUMENT;
    return child7_normal2(m,parent,table,last,made);
}
S3kResult s3k_boss_check_camera_in_range(S3kMemory *m,uint32_t object,uint32_t table,uint32_t continuation,int *alive) {
    if(!m || !alive)return S3K_BAD_ARGUMENT;
    return check_camera_in_range(m,object,table,continuation,alive);
}
S3kResult s3k_boss_arena_start(S3kMemory *m,uint32_t object,uint32_t table,S3kZ80Bus bus,void *user) {
    if(!m)return S3K_BAD_ARGUMENT;
    BossHost h={bus,user,NULL,NULL};return boss_arena_start(m,object,table,&h);
}
S3kResult s3k_boss_arena_run(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user,S3kObjectRoutineCall call,void *call_user) {
    if(!m || !call)return S3K_BAD_ARGUMENT;
    BossHost h={bus,user,call,call_user};return boss_arena_run(m,object,&h);
}

S3kResult s3k_boss_scene_arena_start(S3kMemory *m,uint32_t object,uint32_t table,S3kZ80Bus bus,void *user) {if(!m)return S3K_BAD_ARGUMENT;BossHost h={bus,user,NULL,NULL};return boss_arena_begin(m,object,table,&h,0);}
