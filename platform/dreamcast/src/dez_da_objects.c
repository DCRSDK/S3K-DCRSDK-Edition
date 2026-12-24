/* Death Egg Zone simple gimmick objects (tag "da"):
   Obj_DEZFloatingPlatform (51229-51275, motion routines 51098-51210 shared with the LRZ platform), Obj_DEZTiltingBridge
   (92740-92960), Obj_DEZHangCarrier (92885-93050), Obj_DEZTorpedoLauncher (93052-93130), Obj_DEZLiftPad (93132-93362),
   Obj_DEZStaircase (93363-93555), Obj_DEZConveyorBelt (93556-93607), Obj_DEZLightning (93608-93659) and Obj_DEZConveyorPad
   (93660-93947) of sonic3k.asm, with every state routine they install in their code pointer.
   Original labels are kept in comments.  Every condition-code branch is evaluated explicitly (cmp/sub/tst then Bcc), word
   and byte sizes follow the opcode suffixes, FixBugs=0 behaviour is kept.  Mappings, animation scripts and lookup tables
   (word_25AB8, byte_46ED8, Ani_*) are read from the supplied ROM at run time; nothing from the ROM is compiled in. */
#include "s3k_dez_da.h"
#include "dcrsdk_extras.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
enum { RENDER=4,ROUTINE=5,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,GVEL=0x1c,
       YRAD=0x1e,XRAD=0x1f,ANIM=0x20,PANIM=0x21,FRAME=0x22,ANGLE=0x26,FLIPANGLE=0x27,COLL=0x28,STATUS=0x2a,SUBTYPE=0x2c,
       OBJCTRL=0x2e,JUMPING=0x40,RESPAWN=0x48,CHILDSPR=0x16,SUB2=0x18,SUB2FRAME=0x1d,SUB3=0x1e };
enum { ST_FACING=1,ST_INAIR=2,ST_ROLL=4,ST_ROLLJUMP=0x10 };
enum { SFX_SWITCH=0x5b,SFX_LIGHTNING=0x79,SFX_CHAIN_TENSION=0x7c,SFX_GRAVITY_LIFT=0xa3,SFX_FAN_BIG=0xc0,SFX_RISING=0xd0,
       SFX_CONVEYOR=0xd7 };
#define P1 0xffffb000u
#define P2 0xffffb04au
/* make_art_tile(tile,palette,priority) */
#define ARTTILE(tile,pal,pri) ((uint16_t)(((unsigned)(pri)<<15)|((unsigned)(pal)<<13)|(unsigned)(tile)))
typedef struct{S3kZ80Bus bus;void *user;}Host;
static uint16_t w16(const uint8_t *o,unsigned off){return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v){s3k_put16(o+off,v);}
static uint32_t l32(const uint8_t *o,unsigned off){return s3k_be32(o+off);}
static void p32(uint8_t *o,unsigned off,uint32_t v){s3k_put32(o+off,v);}
static uint16_t ram16(S3kMemory *m,uint32_t a){return s3k_be16(RAM(m,a));}
static uint16_t neg16(uint16_t v){return (uint16_t)(0u-v);}
static uint32_t ref(uint16_t w){return (uint32_t)(int32_t)(int16_t)w;}              /* movea.w: sign extension */
static int16_t s16(uint16_t v){return (int16_t)v;}
/* Word access through an address register that may hold a movea.w result: RAM at $FF0000+, otherwise the read-only cartridge. */
static S3kResult ld16(S3kMemory *m,uint32_t a,uint16_t *v){
    a&=0xffffffu;if(a>=0xff0000u){*v=s3k_be16(RAM(m,a));return S3K_OK;}
    const uint8_t *p;TRY(s3k_rom_slice(&m->rom,a,2,&p));*v=s3k_be16(p);return S3K_OK;
}
static void st16(S3kMemory *m,uint32_t a,uint16_t v){a&=0xffffffu;if(a>=0xff0000u)s3k_put16(RAM(m,a),v);}
static void st8(S3kMemory *m,uint32_t a,uint8_t v){a&=0xffffffu;if(a>=0xff0000u)*RAM(m,a)=v;}
static uint8_t ld8ram(S3kMemory *m,uint32_t a){return *RAM(m,a);}
static S3kResult sfx(S3kMemory *m,Host *h,uint8_t id){return s3k_play_sfx(m,id,h->bus,h->user);}
static S3kResult onscreen(S3kMemory *m,uint32_t a0){return s3k_sprite_onscreen_test(m,a0);}               /* Sprite_OnScreen_Test */
static S3kResult onscreen2(S3kMemory *m,uint32_t a0,uint16_t x){return s3k_sprite_onscreen_test2(m,a0,x);}/* Sprite_OnScreen_Test2 */
static S3kResult solid_full(S3kMemory *m,uint32_t a0,uint16_t d1,uint16_t d2,uint16_t d3,uint16_t d4,Host *h,uint32_t *d6){
    S3kSolidResult r;TRY(s3k_solid_object_full(m,a0,d1,d2,d3,d4,0,h->bus,h->user,&r));if(d6)*d6=r.d6;return S3K_OK;
}
/* SolidObjectFull sized from the object: d1 = width_pixels+$B, d2 = height_pixels, d3 = height_pixels+1 */
static S3kResult solid_box(S3kMemory *m,uint32_t a0,uint16_t d4,Host *h){
    uint8_t *o=RAM(m,a0);return solid_full(m,a0,(uint16_t)(o[WIDTH]+0xbu),o[HEIGHT],(uint16_t)(o[HEIGHT]+1u),d4,h,NULL);
}
static S3kResult alloc_after(S3kMemory *m,uint32_t a0,uint32_t *a1,int *found){uint16_t counter;return s3k_allocate_object_after(m,a0,a1,&counter,found);}
static int debug_mode(S3kMemory *m){return ram16(m,DA_Debug_placement_mode)!=0;}                          /* tst.w (Debug_placement_mode).w */

/* ===== Obj_DEZFloatingPlatform (51229) ====================================================================== */
/* sub_25974 ($25974): acceleration oscillator on $36 (word position, byte compared), $40 (speed), $3C (direction);
   d2 = limit; returns d0 = (status bit 0 ? d2 - pos : pos). */
static uint16_t platform_accel(uint8_t *o,uint16_t d2){
    cpu_time(12,o[0x3c]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: sub_25974: tst.b, bne.s */
    if(o[0x3c]==0){                                                                 /* tst.b $3C(a0); bne.s loc_25996 not taken */
        uint16_t d1=(uint16_t)(w16(o,0x40)+4u);p16(o,0x40,d1);p16(o,0x36,(uint16_t)(w16(o,0x36)+d1));
        cpu_time(12,4,12,16,12,((uint8_t)d2>o[0x36])?10:8);                         /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, move.w, add.w, cmp.b, bhi.s */
        if(!((uint8_t)d2>o[0x36])) cpu_time(16,10);                                 /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
        if(!((uint8_t)d2>o[0x36]))o[0x3c]=1;                                        /* cmp.b $36(a0),d2 ; bhi.s loc_259B0 */
    }else{                                                                          /* loc_25996 */
        uint16_t d1=(uint16_t)(w16(o,0x40)-4u);p16(o,0x40,d1);p16(o,0x36,(uint16_t)(w16(o,0x36)+d1));
        cpu_time(12,4,12,16,12,((uint8_t)d2<=o[0x36])?10:8);                        /* TONGARA-EXTRAS: 68000 time: loc_25996: move.w, subq.w, move.w, add.w, cmp.b, bls.s */
        if(!((uint8_t)d2<=o[0x36])) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: move.b */
        if(!((uint8_t)d2<=o[0x36]))o[0x3c]=0;                                       /* cmp.b $36(a0),d2 ; bls.s loc_259B0 */
    }
    cpu_time(4,12,16,(o[STATUS]&ST_FACING)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_259B0: moveq, move.b, btst, beq.s */
    if(o[STATUS]&ST_FACING) cpu_time(4,4);                                          /* TONGARA-EXTRAS: 68000 time: neg.w, add.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_259C2: rts */
    uint16_t d0=o[0x36];                                                            /* loc_259B0 */
    if(o[STATUS]&ST_FACING){d0=neg16(d0);d0=(uint16_t)(d0+d2);}
    return d0;
}
/* The nine movement routines word_25AB8 can select (shared with the LRZ platform). */
static S3kResult platform_motion(S3kMemory *m,uint8_t *o,uint32_t target){
    uint16_t d0;
    if(target==DA_locret_258CE) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_258CE: rts */
    if(target==DA_locret_258CE)return S3K_OK;
    if(target==DA_loc_258D0||target==DA_loc_258DC||target==DA_loc_258FA||target==DA_loc_25906){
        int wide=target==DA_loc_258DC||target==DA_loc_25906,vert=target==DA_loc_258FA||target==DA_loc_25906;
        cpu_time(4,12,8);                                                           /* TONGARA-EXTRAS: 68000 time: loc_258D0: moveq, move.b, subi.w */
        if(!wide) cpu_time(10);                                                     /* TONGARA-EXTRAS: 68000 time: bra.s */
        cpu_time(16,(o[STATUS]&ST_FACING)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_258E6: btst, beq.s */
        if(o[STATUS]&ST_FACING) cpu_time(4);                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,12,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_258F0: add.w, move.w, rts */
        d0=(uint16_t)(*RAM(m,DA_Oscillating_table+(wide?0x1eu:0x0au))-(wide?0x40u:0x20u));
        if(o[STATUS]&ST_FACING)d0=neg16(d0);                                        /* loc_258E6 / loc_25910 */
        if(vert)p16(o,Y,(uint16_t)(d0+w16(o,0x34)));else p16(o,X,(uint16_t)(d0+w16(o,0x30)));
        return S3K_OK;
    }
    if(target==DA_loc_25924||target==DA_loc_25938||target==DA_loc_2594C||target==DA_loc_25960){
        int wide=target==DA_loc_2594C||target==DA_loc_25960,vert=target==DA_loc_25938||target==DA_loc_25960;
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_25924: move.w, bsr.s sub_25974 */
        d0=platform_accel(o,wide?0x7fu:0x5fu);d0=(uint16_t)(d0-(wide?0x80u:0x60u));
        cpu_time(8,12,12,16);                                                       /* TONGARA-EXTRAS: 68000 time: subi.w, add.w, move.w, rts */
        if(vert)p16(o,Y,(uint16_t)(d0+w16(o,0x34)));else p16(o,X,(uint16_t)(d0+w16(o,0x30)));
        return S3K_OK;
    }
    return S3K_UNMAPPED;                                                            /* selector past word_25AB8's nine entries */
}
static S3kResult floating_platform(S3kMemory *m,uint32_t a0,uint32_t code,Host *h){
    uint8_t *o=RAM(m,a0);
    if(code==DA_Obj_DEZFloatingPlatform){
        p32(o,MAP,DA_Map_DEZFloatingPlatform);p16(o,ART,ARTTILE(DA_ArtTile_DEZ2Extra+8u,1,0));
        o[RENDER]=4;p16(o,PRIORITY,0x200);o[WIDTH]=0x20;o[HEIGHT]=0x10;
        p16(o,0x30,w16(o,X));p16(o,0x34,w16(o,Y));
        uint16_t d0=(uint16_t)((o[SUBTYPE]&0xfu)*2u),rel;
        TRY(ld16(m,DA_word_25AB8+d0,&rel));
        p32(o,0x42,DA_word_25AB8+ref(rel));                                         /* lea word_25AB8(pc,d0.w),a1 / move.l a1,$42(a0) */
        p32(o,0,DA_loc_25A7E);
        cpu_time(24,16,16,16,16,16,20,20,12,8,4,14,12,16,20);                       /* TONGARA-EXTRAS: 68000 time: Obj_DEZFloatingPlatform: move.l to move.l */
    }
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_25A7E: move.w, movea.l, jsr (a1) */
    uint16_t d4=w16(o,X);                                                           /* loc_25A7E: move.w x_pos(a0),-(sp) */
    TRY(platform_motion(m,o,l32(o,0x42)));                                          /* movea.l $42(a0),a1 / jsr (a1) */
    cpu_time(8,4,12,8,4,12,4,4,20);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, jsr SolidObjectFull */
    TRY(solid_box(m,a0,d4,h));
    cpu_time(16,20,12,12);                                                          /* TONGARA-EXTRAS: 68000 time: addq.b, andi.b, move.w, jmp Sprite_OnScreen_Test2 */
    o[FRAME]=(uint8_t)((o[FRAME]+1u)&1u);                                           /* addq.b #1 / andi.b #1 */
    return onscreen2(m,a0,w16(o,0x30));
}

/* ===== Obj_DEZTiltingBridge (92740) ========================================================================= */
static S3kResult tilting_bridge(S3kMemory *m,uint32_t a0,uint32_t code,Host *h){
    uint8_t *o=RAM(m,a0);
    if(code==DA_Obj_DEZTiltingBridge){
        uint16_t d2=w16(o,X);p16(o,0x44,d2);d2=(uint16_t)(d2-0x70u);
        cpu_time(12,12,8,4,4,4,10);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_DEZTiltingBridge: move.w, move.w, subi.w, moveq, movea.l, moveq, bra.s */
        uint16_t d1=8-1,d4=1;uint32_t a1=a0;
        for(;;){                                                                    /* loc_46DBC */
            uint8_t *p=RAM(m,a1);
            p32(p,0,DA_loc_46E4C);p16(p,X,d2);p16(p,Y,w16(o,Y));p16(p,0x44,w16(o,0x44));p16(p,0x46,w16(o,Y));
            p32(p,MAP,DA_Map_DEZTiltingBridge);p16(p,ART,ARTTILE(DA_ArtTile_DEZMisc,1,0));
            p[RENDER]|=4;p[WIDTH]=0x10;p[HEIGHT]=0x10;p16(p,PRIORITY,0x280);p[STATUS]|=0x80;
            p16(p,0x3e,(uint16_t)a0);p16(p,0x38,d4);d4=(uint16_t)(d4+1u);d2=(uint16_t)(d2+0x20u);
            cpu_time(20,12,20,20,20,24,16,20,16,16,16,20,12,12,4,8,d1==0?14:10);    /* TONGARA-EXTRAS: 68000 time: loc_46DBC: move.l to addi.w, dbf */
            if(d1==0)break;                                                         /* dbf d1,loc_46DB2 falls through at -1 */
            d1--;
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_46DB2: jsr AllocateObjectAfterCurrent */
            int found;TRY(alloc_after(m,a0,&a1,&found));
            cpu_time(found?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: bne.w */
            if(!found)break;                                                        /* bne.w loc_46E16 */
        }
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_46E16: move.l */
        p32(o,0,DA_loc_46E1C);code=DA_loc_46E1C;                                    /* loc_46E16 */
    }
    if(code==DA_loc_46E1C){
        p16(o,0x30,w16(o,0x34));p16(o,0x32,w16(o,0x36));p16(o,0x34,0);p16(o,0x36,0);
        uint16_t d0=(uint16_t)(w16(o,Y)-w16(o,0x46));
        cpu_time(20,20,16,16,12,12,(d0&0x8000u)?8:10);                              /* TONGARA-EXTRAS: 68000 time: loc_46E1C: move.w, move.w, move.w, move.w, move.w, sub.w, bpl.s */
        if(d0&0x8000u) cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(8,((d0&0x8000u)?neg16(d0):d0)<0x70u?10:8);                         /* TONGARA-EXTRAS: 68000 time: loc_46E40: cmpi.w, blo.s */
        if(!(((d0&0x8000u)?neg16(d0):d0)<0x70u)) cpu_time(16);                      /* TONGARA-EXTRAS: 68000 time: move.b */

        if(d0&0x8000u)d0=neg16(d0);                                                 /* bpl.s loc_46E40 / neg.w d0 */
        if(!(d0<0x70u))o[0x2e]=1;                                                   /* cmpi.w #$70,d0 ; blo.s loc_46E4C */
        code=DA_loc_46E4C;
    }
    if(code==DA_loc_46E4C){
        uint32_t a1=ref(w16(o,0x3e));uint16_t d0,d1=0,t;                            /* movea.w $3E(a0),a1 */
        uint8_t b;
        TRY(ld16(m,a1+0x30u,&d0));
        cpu_time(12,12,(d0!=0)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_46E4C: movea.w, move.w, beq.s */
        if(d0!=0) cpu_time(12,12,8,14,4,4);                                         /* TONGARA-EXTRAS: 68000 time: lsl.w, add.w, subi.w, move.b, ext.w, add.w */
        if(d0!=0){
            d0=(uint16_t)(d0<<3);d0=(uint16_t)(d0+w16(o,0x38));d0=(uint16_t)(d0-9u);
            TRY(s3k_read8(m,DA_byte_46ED8+ref(d0),&b));                             /* byte_46ED8(pc,d0.w) */
            d0=(uint16_t)(int16_t)(int8_t)b;d0=(uint16_t)(d0+d0);                   /* ext.w / add.w d0,d0 */
        }
        TRY(ld16(m,a1+0x32u,&d1));                                                  /* loc_46E68 */
        cpu_time(12,(d1!=0)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_46E68: move.w, beq.s */
        if(d1!=0) cpu_time(12,12,8,14,4,4);                                         /* TONGARA-EXTRAS: 68000 time: lsl.w, add.w, subi.w, move.b, ext.w, add.w */
        if(d1!=0){
            d1=(uint16_t)(d1<<3);d1=(uint16_t)(d1+w16(o,0x38));d1=(uint16_t)(d1-9u);
            TRY(s3k_read8(m,DA_byte_46ED8+ref(d1),&b));
            d1=(uint16_t)(int16_t)(int8_t)b;d1=(uint16_t)(d1+d1);
        }
        d0=(uint16_t)(d0+d1);                                                       /* loc_46E80 */
        p32(o,0x3a,l32(o,0x3a)+(uint32_t)(int32_t)s16(d0));                         /* ext.l d0 / add.l d0,$3A(a0) */
        p32(o,Y,l32(o,Y)+l32(o,0x3a));                                              /* add.l d0,y_pos(a0) */
        cpu_time(4,4,24,16,24,16,(o[STATUS]&8)?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_46E80: add.w, ext.l, add.l, move.l, add.l, btst, beq.s */
        if(o[STATUS]&8) cpu_time(20);                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16,(o[STATUS]&0x10)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_46E9E: btst, beq.s */
        if(o[STATUS]&0x10) cpu_time(20);                                            /* TONGARA-EXTRAS: 68000 time: move.w */
        if(o[STATUS]&8)st16(m,a1+0x34u,w16(o,0x38));                                /* btst #p1_standing_bit / move.w $38(a0),$34(a1) */
        if(o[STATUS]&0x10)st16(m,a1+0x36u,w16(o,0x38));
        TRY(ld16(m,a1+0x2eu,&t));
        cpu_time(12,((t>>8)!=0)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_46EAC: tst.b, beq.s */
        if((t>>8)!=0) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(8,8,8,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_46EB8: move.w, move.w, move.w, move.w, jsr SolidObjectFull */
        if((t>>8)!=0)p32(o,0,DA_loc_46F18);                                         /* tst.b $2E(a1): byte at $2E is the high byte of the word */
        TRY(solid_full(m,a0,0x1b,0x10,0x11,w16(o,X),h,NULL));
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jmp Sprite_OnScreen_Test2 */
        return onscreen2(m,a0,w16(o,0x44));
    }
    if(code==DA_loc_46F18){
        cpu_time(16,12,16,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_46F18: move.l, asl.l, move.l, move.l */
        p32(o,0x3a,l32(o,0x3a)<<2);                                                 /* asl.l #2,d0 */
        p32(o,0,DA_loc_46F28);code=DA_loc_46F28;
    }
    if(code==DA_loc_46F28){
        p32(o,0x3a,l32(o,0x3a)+0x1000u);
        p32(o,Y,l32(o,Y)+l32(o,0x3a));
        uint16_t d0=(uint16_t)(ram16(m,DA_Camera_max_Y_pos)+0x110u);
        cpu_time(12,24,16,24,12,8,12,(s16(d0)>s16(w16(o,Y)))?10:8);                 /* TONGARA-EXTRAS: 68000 time: loc_46F28: move.l, add.l, move.l, add.l, move.w, addi.w, cmp.w, bgt.s */
        if(!(s16(d0)>s16(w16(o,Y)))) cpu_time(16,16);                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
        if(!(s16(d0)>s16(w16(o,Y)))){                                               /* cmp.w y_pos(a0),d0 ; bgt.s loc_46F54 */
            p16(o,X,0x7f00);p16(o,0x44,0x7f00);
        }
        cpu_time(8,8,8,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_46F54: move.w, move.w, move.w, move.w, jsr SolidObjectFull */
        TRY(solid_full(m,a0,0x1b,0x10,0x11,w16(o,X),h,NULL));                       /* loc_46F54 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr CheckPlayerReleaseFromObj */
        TRY(s3k_check_player_release_from_obj(m,a0));
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jmp Sprite_OnScreen_Test2 */
        return onscreen2(m,a0,w16(o,0x44));
    }
    return S3K_UNMAPPED;
}

/* ===== Obj_DEZHangCarrier (92885) =========================================================================== */
/* sub_4703E: a1 = player, a2 = flag bytes (o+$30 / o+$31; the cooldown is 2(a2)), d0 = logical controls */
static S3kResult carrier_player(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned flag,uint16_t d0,Host *h){
    uint8_t *o=RAM(m,a0),*p=RAM(m,a1);uint8_t *a2=o+0x30u+flag;
    cpu_time(8,a2[0]?12:10);                                                        /* TONGARA-EXTRAS: 68000 time: sub_4703E: tst.b, beq.w */
    if(a2[0]!=0){                                                                   /* tst.b (a2) */
        cpu_time(12,(p[RENDER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if(p[RENDER]&0x80u) cpu_time(16,(p[ROUTINE]>=4u)?10:8);                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if(!(p[RENDER]&0x80u)||p[ROUTINE]>=4u) cpu_time(16,12,16,16);               /* TONGARA-EXTRAS: 68000 time: loc_470C4: clr.b, clr.b, move.b, rts */
        if(!(p[RENDER]&0x80u)||p[ROUTINE]>=4u){                                     /* bpl.s loc_470C4 / cmpi.b #4,routine(a1) ; bhs.s */
            p[OBJCTRL]=0;a2[0]=0;a2[2]=60;return S3K_OK;                            /* loc_470C4 */
        }
        d0=(uint16_t)((d0&0xff00u)|((d0&0xffu)&0x70u));                             /* andi.b #A|B|C,d0 */
        cpu_time(8,((d0&0xffu)==0)?10:12);                                          /* TONGARA-EXTRAS: 68000 time: andi.b, beq.w */
        if((d0&0xffu)==0){                                                          /* beq.w loc_470D2 */
            p16(p,X,w16(o,X));p16(p,Y,(uint16_t)(w16(o,Y)+0x28u));
            cpu_time(20,20,20,12,8,(ram16(m,DA_Level_frame_counter)&0xfu)?10:8);    /* TONGARA-EXTRAS: 68000 time: loc_470D2: move.w, move.w, addi.w, move.b, andi.b, bne.s */
            if((ram16(m,DA_Level_frame_counter)&0xfu)==0) cpu_time(4,20);           /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
            if((ram16(m,DA_Level_frame_counter)&0xfu)==0){
                S3kResult played=sfx(m,h,SFX_RISING);
                cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_470F6: rts */
                return played;}
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_470F6: rts */
            return S3K_OK;
        }
        p[OBJCTRL]=0;a2[0]=0;a2[2]=18;
        d0&=0x0f00u;                                                                /* andi.w #(up|down|left|right)<<8,d0 */
        cpu_time(16,12,16,8,d0?12:10);                                              /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, move.b, andi.w, beq.w */
        if(d0) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(10,(d0&0x400u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_47074: btst, beq.s */
        if(d0&0x400u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(10,(d0&0x800u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_47080: btst, beq.s */
        if(d0&0x800u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16,20,16,16,16,16,20,20,16,16);                                    /* TONGARA-EXTRAS: 68000 time: loc_4708C: move.w, bset, move.b, move.b, move.b, move.b, bset, bclr, move.b, rts */
        if(d0!=0)a2[2]=60;
        if(d0&0x400u)p16(p,XVEL,(uint16_t)-0x200);                                  /* button_left+8 */
        if(d0&0x800u)p16(p,XVEL,0x200);                                             /* button_right+8 */
        p16(p,YVEL,(uint16_t)-0x380);p[STATUS]|=ST_INAIR;p[JUMPING]=1;p[YRAD]=0xe;p[XRAD]=7;p[ANIM]=2;
        p[STATUS]|=ST_ROLL;p[STATUS]&=(uint8_t)~ST_ROLLJUMP;p[FLIPANGLE]=0;
        return S3K_OK;
    }
    cpu_time(12,a2[2]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_470F8: tst.b, beq.s */
    if(a2[2]!=0) cpu_time(16,16);                                                   /* TONGARA-EXTRAS: 68000 time: subq.b, rts */
    if(a2[2]!=0){a2[2]--;return S3K_OK;}                                            /* loc_470F8 */
    uint16_t d1,dx=(uint16_t)(w16(p,X)-w16(o,X)+0x10u);                             /* loc_47104 */
    cpu_time(12,12,8,8,(dx<0x20u)?12:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_47104: move.w, sub.w, addi.w, cmpi.w, bhs.w */
    if(!(dx<0x20u)) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_4717C: rts */
    if(!(dx<0x20u))return S3K_OK;
    d1=(uint16_t)(w16(p,Y)-w16(o,Y)-0x28u);
    cpu_time(12,12,8,8,(d1<0x18u)?12:10);                                           /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, subi.w, cmpi.w, bhs.w */
    if(!(d1<0x18u)) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_4717C: rts */
    if(!(d1<0x18u))return S3K_OK;
    cpu_time(12,(p[OBJCTRL]&0x80u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if(p[OBJCTRL]&0x80u) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: locret_4717C: rts */
    if(p[OBJCTRL]&0x80u)return S3K_OK;                                              /* tst.b object_control(a1) ; bmi */
    cpu_time(16,(p[ROUTINE]>=4u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if(p[ROUTINE]>=4u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_4717C: rts */
    if(p[ROUTINE]>=4u)return S3K_OK;
    cpu_time(12,debug_mode(m)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(debug_mode(m)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: locret_4717C: rts */
    if(debug_mode(m))return S3K_OK;
    cpu_time(16,16,16,20,20,20,16,20,16,12,4,20);                                   /* TONGARA-EXTRAS: 68000 time: clr.w to move.b, moveq, jsr Play_SFX */
    p16(p,XVEL,0);p16(p,YVEL,0);p16(p,GVEL,0);
    p16(p,X,w16(o,X));p16(p,Y,(uint16_t)(w16(o,Y)+0x28u));
    p[ANIM]=0x14;p[STATUS]&=(uint8_t)~ST_INAIR;p[OBJCTRL]=1;a2[0]=1;
    S3kResult played=sfx(m,h,SFX_SWITCH);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_4717C: rts */
    return played;
}
static S3kResult carrier_common(S3kMemory *m,uint32_t a0,Host *h){                  /* loc_46FCE */
    cpu_time(8,8,12,18);                                                            /* TONGARA-EXTRAS: 68000 time: loc_46FCE: lea, lea, move.w, bsr.w sub_4703E */
    TRY(carrier_player(m,a0,P1,0,ram16(m,DA_Ctrl_1_logical),h));
    cpu_time(8,8,12,18);                                                            /* TONGARA-EXTRAS: 68000 time: lea, addq.w, move.w, bsr.w sub_4703E */
    TRY(carrier_player(m,a0,P2,1,ram16(m,DA_Ctrl_2_logical),h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return onscreen(m,a0);
}
static S3kResult hang_carrier(S3kMemory *m,uint32_t a0,uint32_t code,Host *h){
    uint8_t *o=RAM(m,a0);
    if(code==DA_Obj_DEZHangCarrier){
        p32(o,MAP,DA_Map_DEZHangCarrier);p16(o,ART,ARTTILE(DA_ArtTile_DEZMisc+0x10u,1,0));
        o[RENDER]|=4;o[WIDTH]=0x18;o[HEIGHT]=0x14;o[YRAD]=0x14;p16(o,PRIORITY,0x80);
        p16(o,0x34,(uint16_t)(o[SUBTYPE]<<2));
        cpu_time(24,16,20,16,16,16,16,4,12,10,12,20);                               /* TONGARA-EXTRAS: 68000 time: Obj_DEZHangCarrier: move.l to move.l */
        p32(o,0,DA_loc_46FC2);code=DA_loc_46FC2;
    }
    if(code==DA_loc_46FC2){
        cpu_time(12,(o[0x30]!=0)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_46FC2: tst.b, beq.s */
        if(o[0x30]!=0) cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: move.l */
        if(o[0x30]!=0)p32(o,0,DA_loc_46FF2);
        return carrier_common(m,a0,h);
    }
    if(code==DA_loc_46FF2){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_46FF2: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: subi.w, jsr ObjCheckCeilingDist */
        p16(o,YVEL,(uint16_t)(w16(o,YVEL)-8u));
        int16_t d1;uint8_t angle;TRY(s3k_obj_check_ceiling_dist(m,a0,&d1,&angle));
        cpu_time(4,(d1<0)?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if(d1<0) cpu_time(16,16,16,16,(o[STATUS]&ST_FACING)?8:10);                  /* TONGARA-EXTRAS: 68000 time: sub.w, move.w, move.w, btst, beq.s */
        if(d1<0 && (o[STATUS]&ST_FACING)) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(d1<0) cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_47024: move.l */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_4702A: bra.s */
        if(d1<0){                                                                   /* tst.w d1 ; bpl.s loc_4702A not taken */
            p16(o,Y,(uint16_t)(w16(o,Y)-(uint16_t)d1));p16(o,YVEL,0);p16(o,XVEL,0x200);
            if(o[STATUS]&ST_FACING)p16(o,XVEL,neg16(w16(o,XVEL)));
            p32(o,0,DA_loc_4702C);
        }
        return carrier_common(m,a0,h);                                              /* loc_4702A: bra.s loc_46FCE */
    }
    if(code==DA_loc_4702C){
        cpu_time(12,(w16(o,0x34)!=0)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_4702C: tst.w, beq.s */
        if(w16(o,0x34)!=0) cpu_time(16,20);                                         /* TONGARA-EXTRAS: 68000 time: subq.w, jsr MoveSprite2 */
        if(w16(o,0x34)!=0){
            p16(o,0x34,(uint16_t)(w16(o,0x34)-1u));s3k_move_sprite2((S3kObject *)(void *)o);
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.s */
        }
        return carrier_common(m,a0,h);
    }
    return S3K_UNMAPPED;
}

/* ===== Obj_DEZTorpedoLauncher (93052) ======================================================================= */
static S3kResult torpedo_launcher(S3kMemory *m,uint32_t a0,uint32_t code,Host *h){
    uint8_t *o=RAM(m,a0);
    if(code==DA_Obj_DEZTorpedoLauncher){
        p32(o,MAP,DA_Map_TorpedoLauncher);p16(o,ART,ARTTILE(DA_ArtTile_DEZMisc+0x26u,0,0));
        o[RENDER]|=4;o[WIDTH]=8;o[HEIGHT]=0x10;p16(o,PRIORITY,0x280);
        uint16_t d0=(uint16_t)(o[SUBTYPE]<<2);p16(o,0x2e,d0);p16(o,0x30,d0);
        cpu_time(24,16,20,16,16,16,4,12,10,12,12,20);                               /* TONGARA-EXTRAS: 68000 time: Obj_DEZTorpedoLauncher: move.l to move.l */
        p32(o,0,DA_loc_471D6);code=DA_loc_471D6;
    }
    if(code==DA_loc_471D6){
        cpu_time(12,(o[RENDER]&0x80u)?12:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_471D6: tst.b, bpl.w */
        if(!(o[RENDER]&0x80u)) cpu_time(12);                                        /* TONGARA-EXTRAS: 68000 time: loc_47266: jmp Sprite_OnScreen_Test */
        if(!(o[RENDER]&0x80u))return onscreen(m,a0);                                /* bpl.w loc_47266 */
        p16(o,0x2e,(uint16_t)(w16(o,0x2e)-1u));
        cpu_time(16,(w16(o,0x2e)&0x8000u)?12:10);                                   /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
        if(!(w16(o,0x2e)&0x8000u)) cpu_time(12);                                    /* TONGARA-EXTRAS: 68000 time: loc_47266: jmp Sprite_OnScreen_Test */
        if(!(w16(o,0x2e)&0x8000u))return onscreen(m,a0);                            /* subq.w ; bpl.w loc_47266 */
        p16(o,0x2e,w16(o,0x30));
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jsr AllocateObjectAfterCurrent */
        uint32_t a1;int found;TRY(alloc_after(m,a0,&a1,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if(found) cpu_time(20,20,20,20,28,16,16,16,16,16,16,16,16,(o[STATUS]&ST_FACING)?10:8);/* TONGARA-EXTRAS: 68000 time: move.l to btst, bne.s */
        if(found && !(o[STATUS]&ST_FACING)) cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(found) cpu_time(4,20);                                                   /* TONGARA-EXTRAS: 68000 time: loc_4724A: moveq, jsr Play_SFX */
        if(found){                                                                  /* bne.w loc_47252 not taken */
            uint8_t *c=RAM(m,a1);
            p32(c,0,DA_loc_4728A);p16(c,X,w16(o,X));p16(c,Y,w16(o,Y));c[RENDER]=o[RENDER];p32(c,MAP,l32(o,MAP));
            p16(c,ART,ARTTILE(DA_ArtTile_DEZMisc+0x26u,1,0));p16(c,PRIORITY,0x300);c[WIDTH]=8;c[HEIGHT]=8;
            c[COLL]=0x9b;c[FRAME]=9;p16(c,XVEL,0x400);
            if(!(o[STATUS]&ST_FACING))p16(c,XVEL,neg16(w16(c,XVEL)));
            TRY(sfx(m,h,SFX_CHAIN_TENSION));
        }
        cpu_time(20,16,16,10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_47252: move.l, move.b, move.b, bra.s */
        p32(o,0,DA_loc_4726C);o[FRAME]=8;o[0x24]=0x1f;                              /* loc_47252 */
        code=DA_loc_4726C;
    }
    if(code==DA_loc_4726C){
        o[0x24]=(uint8_t)(o[0x24]-1u);
        cpu_time(16,(o[0x24]&0x80u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_4726C: subq.b, bpl.s */
        if(o[0x24]&0x80u){                                                          /* bpl.s loc_47284 not taken */
            o[0x24]=7;o[FRAME]=(uint8_t)(o[FRAME]-1u);
            cpu_time(16,16,(o[FRAME]==0)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: move.b, subq.b, bne.s */
            if(o[FRAME]==0) cpu_time(20);                                           /* TONGARA-EXTRAS: 68000 time: move.l */
            if(o[FRAME]==0)p32(o,0,DA_loc_471D6);                                   /* bne.s loc_47284 */
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_47284: jmp Sprite_OnScreen_Test */
        return onscreen(m,a0);
    }
    if(code==DA_loc_4728A){
        cpu_time(12,(o[RENDER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_4728A: tst.b, bpl.s */
        if(!(o[RENDER]&0x80u)) cpu_time(12);                                        /* TONGARA-EXTRAS: 68000 time: loc_472A2: jmp Delete_Current_Sprite */
        if(!(o[RENDER]&0x80u))return s3k_delete_sprite(m,a0);                       /* bpl.s loc_472A2 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
        TRY(s3k_add_sprite_to_collision_list(m,a0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);
    }
    return S3K_UNMAPPED;
}

/* ===== Obj_DEZLiftPad (93132) =============================================================================== */
/* sub_4757A ($4757A): returns d0.b = angle(a0) */
static S3kResult lift_angle(S3kMemory *m,uint32_t a0,Host *h,uint8_t *out){
    uint8_t *o=RAM(m,a0);
    cpu_time(12,(w16(o,0x34)!=0)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: sub_4757A: tst.w, beq.s */
    if(w16(o,0x34)!=0){
        cpu_time(16,(o[STATUS]&8)?10:12);                                           /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
        if(!(o[STATUS]&8)) cpu_time(16,10);                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bra.w */
        if(!(o[STATUS]&8))p16(o,0x34,(uint16_t)(w16(o,0x34)-1u));                  /* bne.w loc_4760E when standing */
    }else{
        int go=1;
        cpu_time(12,o[0x31]?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_47592: tst.b, bne.s */
        if(o[0x31]==0){                                                             /* loc_47592 */
            cpu_time(16,(o[STATUS]&8)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if(o[STATUS]&8) cpu_time(12,debug_mode(m)?10:12);                       /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
            if((o[STATUS]&8) && !debug_mode(m)) cpu_time(16,4,20);                  /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
            if(!(o[STATUS]&8)||debug_mode(m))go=0;                                  /* beq.w / bne.w loc_4760E */
            else{o[0x31]=1;TRY(sfx(m,h,SFX_GRAVITY_LIFT));}
        }
        if(go){
            cpu_time(12,o[0x30]?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_475B6: tst.b, bne.s */
            if(o[0x30]==0){                                                         /* loc_475B6 */
                uint16_t d0=(uint16_t)(w16(o,0x32)+8u);p16(o,0x32,d0);p16(o,ANGLE,(uint16_t)(w16(o,ANGLE)+d0));
                cpu_time(12,8,12,16,4,d0?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, move.w, add.w, tst.w, bne.s */
                if(d0==0) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: move.b */
                cpu_time(16,(o[ANGLE]<0x20u)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: loc_475D6: cmpi.b, blo.s */
                if(!(o[ANGLE]<0x20u)) cpu_time(16,10);                              /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
                if(d0==0)o[0x31]=0;
                if(!(o[ANGLE]<0x20u))o[0x30]=1;                                     /* cmpi.b #$20,angle(a0) ; blo.s loc_4760E */
            }else{                                                                  /* loc_475E6 */
                uint16_t d0=(uint16_t)(w16(o,0x32)-8u);p16(o,0x32,d0);p16(o,ANGLE,(uint16_t)(w16(o,ANGLE)+d0));
                cpu_time(12,8,12,16,4,d0?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_475E6: move.w, subi.w, move.w, add.w, tst.w, bne.s */
                if(d0==0) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: move.w */
                cpu_time(16,(o[ANGLE]>=0x20u)?10:8);                                /* TONGARA-EXTRAS: 68000 time: loc_47600: cmpi.b, bhs.s */
                if(!(o[ANGLE]>=0x20u)) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: move.b */
                if(d0==0)p16(o,0x34,30);
                if(!(o[ANGLE]>=0x20u))o[0x30]=0;                                    /* bhs.s loc_4760E */
            }
        }
    }
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_4760E: move.b, rts */
    *out=o[ANGLE];return S3K_OK;                                                    /* loc_4760E */
}
/* sub_4748E ($4748E) */
static S3kResult lift_update(S3kMemory *m,uint32_t a0,Host *h){
    uint8_t *o=RAM(m,a0);uint8_t ang;
    cpu_time(4,4,18);                                                               /* TONGARA-EXTRAS: 68000 time: sub_4748E: moveq, moveq, bsr.w sub_4757A */
    TRY(lift_angle(m,a0,h,&ang));
    uint16_t d0=ang;
    cpu_time(12,(ang==o[0x36])?10:12);                                              /* TONGARA-EXTRAS: 68000 time: cmp.b, beq.w */
    if(ang==o[0x36]) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_47578: rts */
    if(ang==o[0x36])return S3K_OK;                                                  /* cmp.b $36(a0),d0 ; beq.w locret_47578 */
    o[0x36]=ang;
    cpu_time(12,16,(o[SUBTYPE]&0x10u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.b, btst, beq.s */
    if(o[SUBTYPE]&0x10u) cpu_time(4,16,(o[SUBTYPE]&0x20u)?8:10);                    /* TONGARA-EXTRAS: 68000 time: neg.w, btst, beq.s */
    if((o[SUBTYPE]&0x10u) && (o[SUBTYPE]&0x20u)) cpu_time(4,8,10);                  /* TONGARA-EXTRAS: 68000 time: neg.w, addi.w, bra.s */
    if(!(o[SUBTYPE]&0x10u)) cpu_time(16,(o[SUBTYPE]&0x20u)?8:10);                   /* TONGARA-EXTRAS: 68000 time: loc_474BC: btst, beq.s */
    if(!(o[SUBTYPE]&0x10u) && (o[SUBTYPE]&0x20u)) cpu_time(4,8);                    /* TONGARA-EXTRAS: 68000 time: neg.w, addi.w */
    cpu_time(8,16,(o[STATUS]&ST_FACING)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_474CA: addi.w, btst, beq.s */
    if(o[STATUS]&ST_FACING) cpu_time(4,8);                                          /* TONGARA-EXTRAS: 68000 time: neg.w, addi.w */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_474DC: jsr GetSineCosine */
    if(o[SUBTYPE]&0x10u){
        d0=neg16(d0);
        if(o[SUBTYPE]&0x20u){d0=neg16(d0);d0=(uint16_t)(d0+0xc0u);}
    }else if(o[SUBTYPE]&0x20u){d0=neg16(d0);d0=(uint16_t)(d0+0x40u);}               /* loc_474BC */
    d0=(uint16_t)(d0+0x80u);                                                        /* loc_474CA */
    if(o[STATUS]&ST_FACING){d0=neg16(d0);d0=(uint16_t)(d0+0x80u);}
    int32_t sv,cv;TRY(s3k_sine_cosine(&m->rom,(uint16_t)(d0&0xffu),&sv,&cv));       /* GetSineCosine */
    uint16_t d2=w16(o,0x46),d3=w16(o,0x44);
    uint32_t a1=ref(w16(o,0x3e));uint16_t d6;
    TRY(ld16(m,a1+CHILDSPR,&d6));
    cpu_time(12,12,4,12,12,4,(d6<2u)?10:12);                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, movea.w, move.w, subq.w, bcs.w */
    if(d6<2u) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: locret_47578: rts */
    if(d6<2u)return S3K_OK;                                                         /* subq.w #2,d6 ; bcs.w locret_47578 */
    d6=(uint16_t)(d6-2u);
    cpu_time(4,4,16,16,4,4,8);                                                      /* TONGARA-EXTRAS: 68000 time: swap, swap, asr.l, asr.l, move.l, move.l, lea */
    int32_t l0=(int32_t)((uint32_t)(uint16_t)sv<<16)>>4,l1=(int32_t)((uint32_t)(uint16_t)cv<<16)>>4;   /* swap / asr.l #4 */
    int32_t d4=l0,d5=l1;uint32_t a2=a1+SUB3;
    for(;;){                                                                        /* loc_4750A */
        uint16_t px=(uint16_t)((uint16_t)((uint32_t)d5>>16)+d3),py=(uint16_t)((uint16_t)((uint32_t)d4>>16)+d2);
        st16(m,a2,px);st16(m,a2+2u,py);a2+=4u;
        d4=(int32_t)((uint32_t)d4+(uint32_t)l0);d5=(int32_t)((uint32_t)d5+(uint32_t)l1);a2+=2u;
        cpu_movem_l(2,8);                                                           /* TONGARA-EXTRAS: 68000 time: loc_4750A: movem.l */
        cpu_time(4,4,4,4,8,8);                                                      /* TONGARA-EXTRAS: 68000 time: swap, swap, add.w, add.w, move.w, move.w */
        cpu_movem_l(2,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(8,8,8,d6==0?14:10);                                                /* TONGARA-EXTRAS: 68000 time: add.l, add.l, addq.w, dbf */
        d6=(uint16_t)(d6-1u);if(d6==0xffffu)break;                                  /* dbf d6,loc_4750A */
    }
    cpu_movem_l(2,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(4,4,4,4,12,12,12,12,12,12);                                            /* TONGARA-EXTRAS: 68000 time: swap, swap, add.w, add.w, move.w to move.w */
    cpu_movem_l(2,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(8,8,4,4,12,12,12,8,16,(o[STATUS]&ST_FACING)?8:10);                     /* TONGARA-EXTRAS: 68000 time: add.l, add.l, swap, swap, add.w, add.w, move.w, subi.w, btst, beq.s */
    if(o[STATUS]&ST_FACING) cpu_time(8);                                            /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_47574: move.w, locret_47578: rts */
    {
        uint16_t px=(uint16_t)((uint16_t)((uint32_t)d5>>16)+d3),py=(uint16_t)((uint16_t)((uint32_t)d4>>16)+d2),t2,t3;
        TRY(ld16(m,a1+0x24u,&t2));TRY(ld16(m,a1+ANGLE,&t3));
        st16(m,a1+0x24u,px);st16(m,a1+ANGLE,py);
        st16(m,a1+X,t2);st16(m,a1+Y,t3);
    }
    d4=(int32_t)((uint32_t)d4+(uint32_t)l0);d5=(int32_t)((uint32_t)d5+(uint32_t)l1);
    p16(o,Y,(uint16_t)((uint16_t)((uint32_t)d4>>16)+w16(o,0x46)));
    uint16_t x=(uint16_t)((uint16_t)((uint32_t)d5>>16)+w16(o,0x44));
    x=(uint16_t)(x-0x20u);
    if(o[STATUS]&ST_FACING)x=(uint16_t)(x+0x40u);
    p16(o,X,x);
    return S3K_OK;
}
static S3kResult lift_pad(S3kMemory *m,uint32_t a0,uint32_t code,Host *h){
    uint8_t *o=RAM(m,a0);
    if(code==DA_Obj_DEZLiftPad){
        p32(o,MAP,DA_Map_DEZLiftPad);p16(o,ART,ARTTILE(DA_ArtTile_DEZMisc2+6u,1,0));
        o[RENDER]|=4;o[WIDTH]=0x20;o[HEIGHT]=0x10;p16(o,PRIORITY,0x280);
        p16(o,0x44,w16(o,X));p16(o,0x46,w16(o,Y));
        cpu_time(24,16,20,16,16,16,20,20,20);                                       /* TONGARA-EXTRAS: 68000 time: Obj_DEZLiftPad: move.l to move.w, jsr AllocateObjectAfterCurrent */
        uint32_t a1;int found;TRY(alloc_after(m,a0,&a1,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if(found) cpu_time(20,28,20,20,16,16,16,12,12,12,12,20,8,12,8,12,4);        /* TONGARA-EXTRAS: 68000 time: move.l to subq.w */
        if(found){
            uint8_t *c=RAM(m,a1);
            p32(c,0,DA_Draw_Sprite);p32(c,MAP,l32(o,MAP));p16(c,ART,w16(o,ART));c[RENDER]=o[RENDER];
            c[WIDTH]=0x60;c[HEIGHT]=0x60;p16(c,PRIORITY,0x280);
            uint16_t d2=w16(o,X),d3=w16(o,Y);p16(c,X,d2);p16(c,Y,d3);
            c[RENDER]|=0x40;
            uint32_t a2=a1+SUB2;uint16_t d1=(uint16_t)(o[SUBTYPE]&0xfu);
            p16(c,CHILDSPR,d1);d1=(uint16_t)(d1-1u);
            for(;;){                                                                /* loc_47406 */
                st16(m,a2,d2);st16(m,a2+2u,d3);st16(m,a2+4u,1);a2=(a2+6u)&0xffffffu;
                cpu_time(8,8,12,d1==0?14:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_47406: move.w, move.w, move.w, dbf */
                d1=(uint16_t)(d1-1u);if(d1==0xffffu)break;                          /* dbf d1,loc_47406 */
            }
            cpu_time(16,16,12);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w */
            c[SUB2FRAME]=2;c[FRAME]=1;p16(o,0x3e,(uint16_t)a1);
        }
        cpu_time(16,16,16,20,20);                                                   /* TONGARA-EXTRAS: 68000 time: loc_47422: move.w, move.w, move.b, andi.b, move.l */
        p16(o,ANGLE,0);p16(o,0x32,0);o[0x36]=0xff;o[SUBTYPE]&=0xf0u;               /* loc_47422 */
        p32(o,0,DA_loc_47440);
    }
    if(code!=DA_loc_47440&&code!=DA_Obj_DEZLiftPad)return S3K_UNMAPPED;
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_47440: move.w, bsr.w sub_4748E */
    uint16_t d4=w16(o,X);                                                           /* loc_47440 */
    TRY(lift_update(m,a0,h));
    cpu_time(8,8,8,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, jsr SolidObjectTop */
    TRY(s3k_solid_object_top(m,a0,0x18,9,d4,h->bus,h->user));
    uint16_t d0=(uint16_t)((w16(o,0x44)&0xff80u)-ram16(m,DA_Camera_X_pos_coarse_back));
    cpu_time(12,8,12,8,(d0>0x280u)?10:12);                                          /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if(!(d0>0x280u)) cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if(!(d0>0x280u))return s3k_draw_sprite(m,a0);                                   /* cmpi.w #$280,d0 ; bhi.w loc_47472 */
    d0=w16(o,RESPAWN);                                                              /* loc_47472 */
    cpu_time(12,d0?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: loc_47472: move.w, beq.s */
    if(d0) cpu_time(4,16);                                                          /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_4747E: movea.w, jsr Delete_Referenced_Sprite */
    if(d0!=0){uint32_t a2=ref(d0);st8(m,a2,(uint8_t)(ld8ram(m,a2)&0x7fu));}         /* bclr #7,(a2) */
    uint32_t a1=ref(w16(o,0x3e));
    if((a1&0xffffffu)>=0xff0000u)TRY(s3k_delete_referenced_sprite(m,a1));           /* Delete_Referenced_Sprite */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    return s3k_delete_sprite(m,a0);
}

/* ===== Obj_DEZStaircase (93363) ============================================================================= */
/* off_4773A routines on the parent */
static S3kResult stair_logic(S3kMemory *m,uint32_t a0,Host *h){
    uint8_t *o=RAM(m,a0);unsigned sel=o[SUBTYPE]&7u;                                /* off_4773A selector */
    switch(sel){
    case 0:case 4:                                                                  /* loc_4774A */
        cpu_time(12,(w16(o,0x30)!=0)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_4774A: tst.w, bne.s */
        if(w16(o,0x30)==0) cpu_time(12,8,((o[0x32]&0x30u)!=0)?8:10);                /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
        if(w16(o,0x30)==0 && (o[0x32]&0x30u)!=0) cpu_time(16);                      /* TONGARA-EXTRAS: 68000 time: move.w */
        if(w16(o,0x30)==0) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_47760: rts */
        if(w16(o,0x30)==0){if((o[0x32]&0x30u)!=0)p16(o,0x30,30);return S3K_OK;}
        p16(o,0x30,(uint16_t)(w16(o,0x30)-1u));                                     /* loc_47762 */
        cpu_time(16,(w16(o,0x30)!=0)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_47762: subq.w, bne.s */
        if(w16(o,0x30)!=0) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_47760: rts */
        else cpu_time(16,4,12);                                                     /* TONGARA-EXTRAS: 68000 time: addq.b, moveq, jmp Play_SFX */
        if(w16(o,0x30)!=0)return S3K_OK;
        o[SUBTYPE]=(uint8_t)(o[SUBTYPE]+1u);return sfx(m,h,SFX_FAN_BIG);
    case 2:case 6:                                                                  /* loc_47774 */
        cpu_time(12,(w16(o,0x30)!=0)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_47774: tst.w, bne.s */
        if(w16(o,0x30)==0) cpu_time(12,8,((o[0x32]&0x0cu)!=0)?8:10);                /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
        if(w16(o,0x30)==0 && (o[0x32]&0x0cu)!=0) cpu_time(16);                      /* TONGARA-EXTRAS: 68000 time: move.w */
        if(w16(o,0x30)==0) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_4778A: rts */
        if(w16(o,0x30)==0){if((o[0x32]&0x0cu)!=0)p16(o,0x30,0x3c);return S3K_OK;}
        p16(o,0x30,(uint16_t)(w16(o,0x30)-1u));                                     /* loc_4778C */
        cpu_time(16,(w16(o,0x30)!=0)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_4778C: subq.w, bne.s */
        if(w16(o,0x30)==0) cpu_time(16,4,12);                                       /* TONGARA-EXTRAS: 68000 time: addq.b, moveq, jmp Play_SFX */
        else cpu_time(8,12,10,8,8,8,8,8,8,8,16);                                    /* TONGARA-EXTRAS: 68000 time: loc_4779E: lea to move.w, rts */
        if(w16(o,0x30)==0){o[SUBTYPE]=(uint8_t)(o[SUBTYPE]+1u);return sfx(m,h,SFX_FAN_BIG);}
        {                                                                           /* loc_4779E */
            uint16_t d0=w16(o,0x30);uint8_t lo=(uint8_t)(d0&0xffu);
            lo=(uint8_t)(lo>>2);lo&=1u;d0=(uint16_t)((d0&0xff00u)|lo);
            p16(o,0x34,d0);d0=(uint16_t)((d0&0xff00u)|((d0&0xffu)^1u));
            p16(o,0x36,d0);d0=(uint16_t)((d0&0xff00u)|((d0&0xffu)^1u));
            p16(o,0x38,d0);d0=(uint16_t)((d0&0xff00u)|((d0&0xffu)^1u));
            p16(o,0x3a,d0);
        }
        return S3K_OK;
    case 1:case 3:                                                                  /* loc_477C2 */
        cpu_time(8,12,(w16(o,0x34)==0x80)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_477C2: lea, cmpi.w, beq.s */
        if(w16(o,0x34)==0x80) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_477EA: rts */
        else cpu_time(12,4,8,4,10,4,10,4,8,4,4,4,8,8,8,16);                         /* TONGARA-EXTRAS: 68000 time: addq.w to move.w, rts */
        if(w16(o,0x34)==0x80)return S3K_OK;
        p16(o,0x34,(uint16_t)(w16(o,0x34)+1u));
        {
            uint32_t d1=(uint32_t)w16(o,0x34)<<16;d1>>=1;uint32_t d2=d1;d1>>=1;uint32_t d3=d1;d3+=d2;
            p16(o,0x36,(uint16_t)(d3>>16));p16(o,0x38,(uint16_t)(d2>>16));p16(o,0x3a,(uint16_t)(d1>>16));
        }
        return S3K_OK;
    default:                                                                        /* 5, 7: loc_477EC */
        cpu_time(8,12,(w16(o,0x34)==0xff80u)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: loc_477EC: lea, cmpi.w, beq.s */
        if(w16(o,0x34)==0xff80u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_47814: rts */
        else cpu_time(12,4,8,4,10,4,10,4,8,4,4,4,8,8,8,16);                         /* TONGARA-EXTRAS: 68000 time: subq.w to move.w, rts */
        if(w16(o,0x34)==0xff80u)return S3K_OK;                                      /* cmpi.w #-$80,(a1) */
        p16(o,0x34,(uint16_t)(w16(o,0x34)-1u));
        {
            int32_t d1=(int32_t)((uint32_t)w16(o,0x34)<<16);d1>>=1;int32_t d2=d1;d1>>=1;int32_t d3=d1;d3+=d2;
            p16(o,0x36,(uint16_t)((uint32_t)d3>>16));p16(o,0x38,(uint16_t)((uint32_t)d2>>16));p16(o,0x3a,(uint16_t)((uint32_t)d1>>16));
        }
        return S3K_OK;
    }
}
static S3kResult staircase(S3kMemory *m,uint32_t a0,uint32_t code,Host *h){
    uint8_t *o=RAM(m,a0);
    if(code==DA_Obj_DEZStaircase){
        o[RENDER]|=4;
        uint16_t d0=(uint16_t)(o[SUBTYPE]&7u);
        cpu_time(20,12,8,8,(d0<4u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: Obj_DEZStaircase: ori.b, move.b, andi.w, cmpi.w, blo.s */
        if(!(d0<4u)) cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: bchg */
        cpu_time(16,(o[RENDER]&2u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_47658: btst, beq.s */
        if(o[RENDER]&2u) cpu_time(20);                                              /* TONGARA-EXTRAS: 68000 time: bchg */
        cpu_time(4,4,16,(o[STATUS]&ST_FACING)?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_47666: moveq, moveq, btst, beq.s */
        if(o[STATUS]&ST_FACING) cpu_time(4,4);                                      /* TONGARA-EXTRAS: 68000 time: moveq, moveq */
        cpu_time(12,4,4,10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_47676: move.w, movea.l, moveq, bra.s */
        if(!(d0<4u))o[RENDER]^=1;                                                   /* bchg #0,render_flags(a0) */
        if(o[RENDER]&2u)o[RENDER]^=1;
        uint8_t d3=0x34;int8_t d4=2;
        if(o[STATUS]&ST_FACING){d3=0x3a;d4=-2;}
        uint16_t d2=w16(o,X),d1=3;uint32_t a1=a0;
        for(;;){                                                                    /* loc_47690 */
            uint8_t *c=RAM(m,a1);
            if(a1!=a0)p32(c,0,DA_loc_476FE);                                        /* loc_47680: move.l #loc_476FE,(a1) (a1 = a0 skips it) */
            p32(c,MAP,DA_Map_DEZTiltingBridge);p16(c,ART,ARTTILE(DA_ArtTile_DEZMisc+0x133u,1,0));
            c[RENDER]=o[RENDER];p16(c,PRIORITY,0x180);c[WIDTH]=0x10;c[HEIGHT]=0x10;c[SUBTYPE]=o[SUBTYPE];
            p16(c,X,d2);p16(c,Y,w16(o,Y));p16(c,0x44,w16(o,X));p16(c,0x46,w16(c,Y));
            d2=(uint16_t)(d2+0x20u);c[0x33]=d3;p16(c,0x3e,(uint16_t)a0);d3=(uint8_t)(d3+(uint8_t)d4);
            cpu_time(24,16,20,16,16,16,20,12,20,20,20,8,12,12,4,d1==0?14:10);       /* TONGARA-EXTRAS: 68000 time: loc_47690: move.l to add.b, dbf */
            if(d1==0)break;                                                         /* dbf d1,loc_47680 */
            d1--;
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_47680: jsr AllocateObjectAfterCurrent */
            int found;TRY(alloc_after(m,a0,&a1,&found));
            cpu_time(found?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: bne.w */
            if(found) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
            if(!found)break;                                                        /* bne.w loc_476E4 */
        }
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_476E4: move.l */
        p32(o,0,DA_loc_476EA);code=DA_loc_476EA;                                    /* loc_476E4 */
    }
    if(code==DA_loc_476EA) cpu_time(4,12,8,4,14,22);                                /* TONGARA-EXTRAS: 68000 time: loc_476EA: moveq, move.b, andi.w, add.w, move.w, jsr */
    if(code==DA_loc_476EA)TRY(stair_logic(m,a0,h));                                 /* off_4773A dispatch, then falls into loc_476FE */
    else if(code!=DA_loc_476FE)return S3K_UNMAPPED;
    cpu_time(12,4,12,14,12,12,8,8,8,12,20);                                         /* TONGARA-EXTRAS: 68000 time: loc_476FE: movea.w, moveq, move.b, move.w, add.w, move.w, move.w, move.w, move.w, move.w, jsr SolidObjectFull */
    uint32_t a2=ref(w16(o,0x3e));uint16_t d0=o[0x33],t;                             /* loc_476FE */
    TRY(ld16(m,a2+d0,&t));
    p16(o,Y,(uint16_t)(t+w16(o,0x46)));
    uint32_t d6;
    TRY(solid_full(m,a0,0x1b,0x10,0x11,w16(o,X),h,&d6));
    cpu_time(4,16,12,12);                                                           /* TONGARA-EXTRAS: 68000 time: swap, or.b, move.w, jmp Sprite_OnScreen_Test2 */
    st8(m,a2+0x32u,(uint8_t)(ld8ram(m,a2+0x32u)|(uint8_t)(d6>>16)));               /* swap d6 / or.b d6,$32(a2) */
    return onscreen2(m,a0,w16(o,0x44));
}

/* ===== Obj_DEZConveyorBelt (93556) ========================================================================== */
/* sub_47854 */
static void belt_player(S3kMemory *m,uint32_t a0,uint32_t a1){
    uint8_t *o=RAM(m,a0),*p=RAM(m,a1);
    uint16_t d0=(uint16_t)(w16(p,X)-w16(o,X)+w16(o,0x32));
    cpu_time(12,12,12,12,(d0<w16(o,0x34))?8:10);                                    /* TONGARA-EXTRAS: 68000 time: sub_47854: move.w, sub.w, add.w, cmp.w, bhs.s */
    if(!(d0<w16(o,0x34))) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_47890: rts */
    if(!(d0<w16(o,0x34)))return;                                                    /* cmp.w $34(a0),d0 ; bhs.s locret_47890 */
    uint16_t d1=(uint16_t)(w16(p,Y)-w16(o,Y)+0x30u);
    cpu_time(12,12,8,8,(d1<0x60u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
    if(!(d1<0x60u)) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_47890: rts */
    if(!(d1<0x60u))return;
    cpu_time(16,(p[STATUS]&ST_INAIR)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if(p[STATUS]&ST_INAIR) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_47890: rts */
    if(p[STATUS]&ST_INAIR)return;
    cpu_time(12,8,(d1<0x30u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, bcs.s */
    if(!(d1<0x30u)) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_4788C: add.w, rts */
    d0=w16(o,0x30);
    int carry=d1<0x30u;d1=(uint16_t)(d1-0x30u);(void)d1;                            /* subi.w #$30,d1 ; bcs.s loc_4788C */
    if(!carry)d0=neg16(d0);
    p16(p,X,(uint16_t)(w16(p,X)+d0));
}
static S3kResult conveyor_belt(S3kMemory *m,uint32_t a0,uint32_t code){
    uint8_t *o=RAM(m,a0);
    if(code==DA_Obj_DEZConveyorBelt){
        uint16_t d0=(uint16_t)((o[SUBTYPE]&0x7fu)<<3);p16(o,0x32,d0);d0=(uint16_t)(d0+d0);p16(o,0x34,d0);
        cpu_time(12,8,12,12,4,12,16,16,(o[STATUS]&ST_FACING)?8:10);                 /* TONGARA-EXTRAS: 68000 time: Obj_DEZConveyorBelt: move.b, andi.w, lsl.w, move.w, add.w, move.w, move.w, btst, beq.s */
        if(o[STATUS]&ST_FACING) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_4783C: move.l */
        p16(o,0x30,2);if(o[STATUS]&ST_FACING)p16(o,0x30,neg16(w16(o,0x30)));
        p32(o,0,DA_loc_47842);
    }
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_47842: lea, bsr.s sub_47854 */
    belt_player(m,a0,P1);
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, bsr.s sub_47854 */
    belt_player(m,a0,P2);                                                           /* loc_47842 */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,a0);
}

/* ===== Obj_DEZLightning (93608) ============================================================================= */
static S3kResult lightning(S3kMemory *m,uint32_t a0,uint32_t code,Host *h){
    uint8_t *o=RAM(m,a0);int be=0;
    if(code==DA_Obj_DEZLightning){
        p32(o,MAP,DA_Map_DEZLightning);p16(o,ART,ARTTILE(DA_ArtTile_DEZMisc+0x2cu,0,0));
        cpu_time(24,16,20,16,16,16,16);                                             /* TONGARA-EXTRAS: 68000 time: Obj_DEZLightning: move.l to move.b */
        o[RENDER]|=4;o[WIDTH]=8;o[HEIGHT]=0x18;p16(o,PRIORITY,0x280);o[COLL]=0x9f;
        be=1;                                                                        /* falls into loc_478BE */
    }else if(code==DA_loc_4791A){
        p16(o,0x30,(uint16_t)(w16(o,0x30)-1u));
        cpu_time(16,(w16(o,0x30)&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_4791A: subq.w, bmi.s */
        if(!(w16(o,0x30)&0x8000u)) cpu_time(12);                                    /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        if(!(w16(o,0x30)&0x8000u))return onscreen(m,a0);                            /* bmi.s loc_478BE not taken */
        be=1;
    }
    if(be){
        cpu_time(12,(o[RENDER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_478BE: tst.b, bpl.s */
        if(o[RENDER]&0x80u) cpu_time(4,20);                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if(o[RENDER]&0x80u)TRY(sfx(m,h,SFX_LIGHTNING));                             /* loc_478BE */
        cpu_time(4,12,12,16,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_478CC: moveq, move.b, move.w, move.w, move.l */
        p16(o,0x30,o[SUBTYPE]);p16(o,ANIM,1);                                       /* move.w #1,anim(a0) (and prev_anim) */
        p32(o,0,DA_loc_478E2);code=DA_loc_478E2;
    }
    if(code==DA_loc_478E2){
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_478E2: lea, jsr Animate_Sprite */
        TRY(s3k_animate_sprite(&m->rom,(S3kObject *)(void *)o,DA_Ani_DEZLightning,0));
        cpu_time(12,o[ROUTINE]?8:10);                                               /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if(o[ROUTINE]) cpu_time(16,16,20);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.l */
        if(o[ROUTINE]!=0){o[ROUTINE]=0;o[FRAME]=0;p32(o,0,DA_loc_4791A);}
        cpu_time(16,(o[FRAME]==3)?8:10,12);                                         /* TONGARA-EXTRAS: 68000 time: loc_47906: cmpi.b, bne.s, jmp Sprite_CheckDeleteTouch3 */
        if(o[FRAME]==3)return s3k_sprite_check_delete_touch3(m,a0);                 /* loc_47906 */
        return onscreen(m,a0);
    }
    return S3K_UNMAPPED;
}

/* ===== Obj_DEZConveyorPad (93660) =========================================================================== */
/* sub_47A96 */
static void pad_carry(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned bit){
    uint8_t *o=RAM(m,a0),*p=RAM(m,a1);
    cpu_time(12,(o[STATUS]&(1u<<bit))?8:10);                                        /* TONGARA-EXTRAS: 68000 time: sub_47A96: btst, beq.s */
    if(!(o[STATUS]&(1u<<bit))) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: locret_47AB2: rts */
    if(!(o[STATUS]&(1u<<bit)))return;
    cpu_time(4,12,o[ANIM]?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, tst.b, beq.s */
    if(o[ANIM]) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,*RAM(m,DA_Reverse_gravity_flag)?8:10);                              /* TONGARA-EXTRAS: 68000 time: loc_47AA6: tst.b, beq.s */
    if(*RAM(m,DA_Reverse_gravity_flag)) cpu_time(4);                                /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_47AAE: add.w, rts */
    uint16_t d0=2;if(o[ANIM]!=0)d0=neg16(d0);
    if(*RAM(m,DA_Reverse_gravity_flag)!=0)d0=neg16(d0);
    p16(p,X,(uint16_t)(w16(p,X)+d0));
}
/* loc_47A58 tail shared by loc_479F0 and loc_47A14: animate, solid, onscreen */
static S3kResult pad_finish(S3kMemory *m,uint32_t a0,Host *h){
    uint8_t *o=RAM(m,a0);
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_47A58: lea, jsr Animate_Sprite */
    TRY(s3k_animate_sprite(&m->rom,(S3kObject *)(void *)o,DA_Ani_DEZConveyorPad,0));
    cpu_time(4,12,8,4,12,4,4,12,20);                                                /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull */
    TRY(solid_box(m,a0,w16(o,X),h));                                                /* move.w x_pos(a0),d4 */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return onscreen(m,a0);
}
/* sub_47B58: fall to the floor, settle, then slide with gravity when the floor drops away */
static S3kResult pad_fall(S3kMemory *m,uint32_t a0){
    uint8_t *o=RAM(m,a0);int16_t d1;uint8_t angle;
    uint16_t d0=w16(o,0x36);
    cpu_time(12,(d0!=0)?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: sub_47B58: move.w, bne.s */
    if(d0==0){
        cpu_time(12,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, add.w, jsr ObjCheckFloorDist */
        p16(o,Y,(uint16_t)(w16(o,Y)+w16(o,0x34)));
        TRY(s3k_object_floor_distance(m,a0,0,0,&d1,&angle));
        cpu_time(4,(d1>=0)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if(d1<0) cpu_time(16,16);                                                   /* TONGARA-EXTRAS: 68000 time: add.w, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_47B7A: rts */
        if(d1>=0)return S3K_OK;                                                     /* tst.w d1 ; bpl.s locret_47B7A */
        p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)d1));p16(o,0x36,1);return S3K_OK;
    }
    d0=(uint16_t)(d0-1u);
    cpu_time(4,(d0!=0)?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: loc_47B7C: subq.w, bne.s */
    if(d0==0){                                                                      /* loc_47B7C */
        int16_t e1,e2;uint16_t sx=w16(o,X);
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, jsr ObjCheckFloorDist2 */
        TRY(s3k_object_floor_distance2(m,a0,(uint16_t)(sx-0x30u),&e1,&angle));     /* ObjCheckFloorDist2 with d3 = x-$30 */
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, jsr ObjCheckFloorDist2 */
        TRY(s3k_object_floor_distance2(m,a0,(uint16_t)(sx+0x30u),&e2,&angle));
        cpu_time(8,4,(e2<=e1)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, ble.s */
        if(!(e2<=e1)) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: move.w */
        d1=e2;if(!(d1<=e1))d1=e1;                                                   /* cmp.w d0,d1 ; ble.s loc_47BA6 */
        cpu_time(8,(d1>0xe)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_47BA6: cmpi.w, bgt.s */
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: add.w, rts */
        if(d1<=0xe){p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)d1));return S3K_OK;}      /* cmpi.w #$E,d1 ; bgt.s loc_47BB2 */
        p16(o,0x36,2);return S3K_OK;
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_47BBA: jsr MoveSprite */
    s3k_move_sprite((S3kObject *)(void *)o);                                        /* loc_47BBA */
    d0=(uint16_t)(ram16(m,DA_Camera_max_Y_pos)+0x120u);
    cpu_time(12,8,12,(s16(d0)>s16(w16(o,Y)))?10:8);                                 /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bgt.s */
    if(!(s16(d0)>s16(w16(o,Y)))) cpu_time(8,12,16);                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, rts */
    if(!(s16(d0)>s16(w16(o,Y)))){p16(o,X,0x7f00);return S3K_OK;}                    /* cmp.w y_pos(a0),d0 ; bgt.s loc_47BD8 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_47BD8: jsr ObjCheckFloorDist */
    TRY(s3k_object_floor_distance(m,a0,0,0,&d1,&angle));                            /* loc_47BD8 */
    cpu_time(4,(d1>=0)?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if(d1<0) cpu_time(16,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: add.w, move.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_47BF2: rts */
    if(d1>=0)return S3K_OK;
    p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)d1));p16(o,YVEL,0);p16(o,0x36,1);
    return S3K_OK;
}
static S3kResult conveyor_pad(S3kMemory *m,uint32_t a0,uint32_t code,Host *h){
    uint8_t *o=RAM(m,a0);
    if(code==DA_Obj_DEZConveyorPad){
        p32(o,MAP,DA_Map_DEZConveyorPad);p16(o,ART,ARTTILE(DA_ArtTile_DEZMisc+0xbbu,1,0));
        o[RENDER]|=4;o[WIDTH]=0x40;o[HEIGHT]=0x10;o[XRAD]=0x3f;o[YRAD]=0xf;p16(o,PRIORITY,0x280);o[ANIM]=2;
        o[0x31]=(uint8_t)(o[STATUS]&1u);o[STATUS]&=0xfeu;p16(o,0x34,1);
        uint16_t d0=(uint16_t)(o[SUBTYPE]&0x7fu);
        cpu_time(24,16,20,16,16,16,16,16,16,12,8,12,20,16,12,8,d0?8:10);            /* TONGARA-EXTRAS: 68000 time: Obj_DEZConveyorPad: move.l to andi.w, beq.s */
        if(d0) cpu_time(12,12,12,(o[SUBTYPE]&0x80u)?8:10);                          /* TONGARA-EXTRAS: 68000 time: lsl.w, move.w, tst.b, bpl.s */
        if(d0 && (o[SUBTYPE]&0x80u)) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(d0) cpu_time(24,16,20,16);                                               /* TONGARA-EXTRAS: 68000 time: loc_479D0: move.l, move.b, bset, move.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_479EA: move.l */
        if(d0!=0){
            p16(o,0x32,(uint16_t)(d0<<3));
            if(o[SUBTYPE]&0x80u)p16(o,0x34,neg16(w16(o,0x34)));                     /* tst.b subtype ; bpl.s loc_479D0 */
            p32(o,MAP,DA_Map_DEZConveyorPad2);o[WIDTH]=0x80;o[RENDER]|=0x40;p16(o,CHILDSPR,0);   /* loc_479D0 */
        }
        p32(o,0,DA_loc_479F0);code=DA_loc_479F0;                                    /* loc_479EA */
    }
    if(code==DA_loc_479F0){
        cpu_time(12,8,(o[STATUS]&0x18u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_479F0: move.b, andi.b, beq.s */
        if(o[STATUS]&0x18u) cpu_time(20,20,12,o[SUBTYPE]?10:8);                     /* TONGARA-EXTRAS: 68000 time: move.b, move.l, tst.b, bne.s */
        if((o[STATUS]&0x18u) && !o[SUBTYPE]) cpu_time(20);                          /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_47A12: bra.s */
        if((o[STATUS]&0x18u)!=0){
            o[ANIM]=o[0x31];p32(o,0,DA_loc_47A14);
            if(o[SUBTYPE]==0)p32(o,0,DA_loc_47AB4);
        }
        return pad_finish(m,a0,h);                                                  /* loc_47A12 -> loc_47A58 */
    }
    if(code==DA_loc_47A14){
        cpu_time(12,(w16(o,0x32)!=0)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_47A14: tst.w, beq.s */
        if(w16(o,0x32)!=0) cpu_time(16,12,16,12,8,(ram16(m,DA_Level_frame_counter)&0xfu)?10:8);/* TONGARA-EXTRAS: 68000 time: subq.w, move.w, add.w, move.b, andi.b, bne.s */
        if(w16(o,0x32)!=0 && (ram16(m,DA_Level_frame_counter)&0xfu)==0) cpu_time(4,20);/* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if(w16(o,0x32)!=0){
            p16(o,0x32,(uint16_t)(w16(o,0x32)-1u));
            p16(o,Y,(uint16_t)(w16(o,Y)+w16(o,0x34)));
            if((ram16(m,DA_Level_frame_counter)&0xfu)==0)TRY(sfx(m,h,SFX_CONVEYOR));
        }
        cpu_time(18,8,4,18);                                                        /* TONGARA-EXTRAS: 68000 time: loc_47A38: bsr.w sub_47A88, lea, moveq, bsr.s sub_47A96 */
        pad_carry(m,a0,P1,3);
        cpu_time(8,4);                                                              /* TONGARA-EXTRAS: 68000 time: lea, moveq */
        pad_carry(m,a0,P2,4);                                                       /* sub_47A88 */
        uint8_t d0=o[STATUS],d1=o[0x30];o[0x30]=d0;d1^=d0;d1&=d0;d1&=0x18u;
        cpu_time(12,12,12,4,4,8,d1?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, eor.b, and.b, andi.b, beq.s */
        if(d1) cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: bchg */
        if(d1!=0)o[ANIM]^=1;                                                        /* bchg #0,anim(a0) */
        return pad_finish(m,a0,h);
    }
    if(code==DA_loc_47AB4){
        cpu_time(16,18);                                                            /* TONGARA-EXTRAS: 68000 time: loc_47AB4: move.w, bsr.w sub_47B58 */
        uint16_t d4=w16(o,X);int16_t d1;uint8_t angle;
        TRY(pad_fall(m,a0));
        cpu_time(4,12,o[ANIM]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: moveq, tst.b, beq.s */
        if(o[ANIM]) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_47AC6: add.w, moveq, jsr ObjCheckLeftWallDist */
        uint16_t d0=1;if(o[ANIM]!=0)d0=neg16(d0);
        p16(o,X,(uint16_t)(w16(o,X)+d0));
        TRY(s3k_object_wall_distance(m,a0,(uint16_t)-0x40,1,0,&d1,&angle));         /* moveq #-$40,d3 / ObjCheckLeftWallDist */
        cpu_time(4,(d1<0)?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if(d1<0) cpu_time(16,20);                                                   /* TONGARA-EXTRAS: 68000 time: sub.w, bchg */
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_47AE0: moveq, jsr ObjCheckRightWallDist */
        if(d1<0){p16(o,X,(uint16_t)(w16(o,X)-(uint16_t)d1));o[ANIM]^=1;}
        TRY(s3k_object_wall_distance(m,a0,0x40,0,0,&d1,&angle));                    /* ObjCheckRightWallDist */
        cpu_time(4,(d1<0)?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if(d1<0) cpu_time(16,20);                                                   /* TONGARA-EXTRAS: 68000 time: add.w, bchg */
        if(d1<0){p16(o,X,(uint16_t)(w16(o,X)+(uint16_t)d1));o[ANIM]^=1;}
        d0=o[STATUS];uint8_t e1=o[0x30];o[0x30]=(uint8_t)d0;e1^=(uint8_t)d0;e1&=(uint8_t)d0;e1&=0x18u;
        cpu_time(12,12,12,4,4,8,e1?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_47AF6: move.b, move.b, move.b, eor.b, and.b, andi.b, beq.s */
        if(e1) cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: bchg */
        cpu_time(8,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_47B12: move.w, lea, jsr Animate_Sprite */
        if(e1!=0)o[ANIM]^=1;
        TRY(s3k_animate_sprite(&m->rom,(S3kObject *)(void *)o,DA_Ani_DEZConveyorPad,0));
        cpu_time(4,12,8,4,12,4,4,20);                                               /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, jsr SolidObjectFull */
        TRY(solid_box(m,a0,d4,h));
        cpu_time(12,(o[RENDER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if(o[RENDER]&0x80u) cpu_time(12,8,(ram16(m,DA_Level_frame_counter)&0xfu)?10:8);/* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
        if((o[RENDER]&0x80u) && (ram16(m,DA_Level_frame_counter)&0xfu)==0) cpu_time(4,20);/* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if(o[RENDER]&0x80u){
            if((ram16(m,DA_Level_frame_counter)&0xfu)==0)TRY(sfx(m,h,SFX_CONVEYOR));
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_47B52: jmp Sprite_OnScreen_Test */
        return onscreen(m,a0);
    }
    return S3K_UNMAPPED;
}

/* ===== dispatcher =========================================================================================== */
S3kResult s3k_dez_da_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    code&=0xffffffu;
    int kind=0;
    if(code==DA_Obj_DEZFloatingPlatform||code==DA_loc_25A7E)kind=1;
    else if(code==DA_Obj_DEZTiltingBridge||code==DA_loc_46E1C||code==DA_loc_46E4C||code==DA_loc_46F18||code==DA_loc_46F28)kind=2;
    else if(code==DA_Obj_DEZHangCarrier||code==DA_loc_46FC2||code==DA_loc_46FF2||code==DA_loc_4702C)kind=3;
    else if(code==DA_Obj_DEZTorpedoLauncher||code==DA_loc_471D6||code==DA_loc_4726C||code==DA_loc_4728A)kind=4;
    else if(code==DA_Obj_DEZLiftPad||code==DA_loc_47440)kind=5;
    else if(code==DA_Obj_DEZStaircase||code==DA_loc_476EA||code==DA_loc_476FE)kind=6;
    else if(code==DA_Obj_DEZConveyorBelt||code==DA_loc_47842)kind=7;
    else if(code==DA_Obj_DEZLightning||code==DA_loc_478E2||code==DA_loc_4791A)kind=8;
    else if(code==DA_Obj_DEZConveyorPad||code==DA_loc_479F0||code==DA_loc_47A14||code==DA_loc_47AB4)kind=9;
    *handled=kind!=0;
    if(!kind)return S3K_OK;
    if((object&0xffffffu)<0xff0000u||(object&65535u)>65536u-74u)return S3K_UNMAPPED;
    Host h={bus,user};
    switch(kind){
    case 1:return floating_platform(m,object,code,&h);
    case 2:return tilting_bridge(m,object,code,&h);
    case 3:return hang_carrier(m,object,code,&h);
    case 4:return torpedo_launcher(m,object,code,&h);
    case 5:return lift_pad(m,object,code,&h);
    case 6:return staircase(m,object,code,&h);
    case 7:return conveyor_belt(m,object,code);
    case 8:return lightning(m,object,code,&h);
    default:return conveyor_pad(m,object,code,&h);
    }
}
