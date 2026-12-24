/* Death Egg Zone objects, group db: Energy Bridge (+Curved), Retracting Spring, Tunnel Launcher (+Main, +Countdown), Tunnel Control
 * (+Main and every DEZTunnelControl_* / DEZLightTunnel_* routine), Transporter Ring Spawner (+Main) and Transporter Ring,
 * Spikebonker (+ head, mover and ball children) and Chainspike (+ spike and side-collider children).
 *
 * sonic3k.asm line -> function (labels are kept in comments):
 *   93910-93948  word_47DD6 / sub_47DDE                  -> bridge_attributes
 *   93950-94031  Obj_DEZEnergyBridge, loc_47E5C..47EBE   -> energy_bridge (code Obj_DEZEnergyBridge, loc_47E62, loc_47E8C)
 *                sub_47EE8                               -> bridge_release
 *   94033-94137  Obj_DEZEnergyBridgeCurved, loc_47F26..  -> energy_bridge (Obj_DEZEnergyBridgeCurved, loc_47F2C, loc_47F56)
 *                sub_47F9C                               -> bridge_curved_player
 *   94139-94231  word_4808A, Obj_DEZRetractingSpring     -> retracting_spring (Obj_DEZRetractingSpring, loc_480D4)
 *                (sub_22F98, the shared spring launch)   -> spring_launch
 *   94233-94410  Obj_DEZTunnelLauncher/_Main/_Countdown, sub_48370 -> tunnel_launcher, launcher_grab
 *   94412-94760  Obj_DEZTunnelControl/_Main, sub_48518, DEZTunnelControl_Done/Setup/Normal/ReadWaypoint/NextWaypoint/ReleaseSprite/
 *                MoveSprite/CircleLarge/CircleSmall/DoCircle/SineDown/SineUp/DoSine -> tunnel_control, tunnel_slot, tunnel_*
 *   94727-94798  DEZLightTunnel_LoadPathData, _SetupWaypoint, _SetupHorizontal -> tunnel_load_path, tunnel_setup_waypoint
 *   94763-94840  Obj_DEZTransRingSpawner(+_Main), Obj_DEZTransRing  -> trans_ring_spawner, trans_ring
 *   198995-199106 Obj_Spikebonker, Spikebonker_Index, loc_91A0C/91A6A/91A9A/91AB0/91AC2 -> spikebonker
 *   199107-199302 loc_91AD2/91AEC/91B14/91B3E/91B56/91B68/91B70/91B8A, loc_91BA8/91BC0/91BD4, sub_91BFA -> spikebonker_child, spikebonker_ball
 *   199234-199560 Obj_Chainspike, Chainspike_Index, loc_91C62..91D36, sub_91E7E -> chainspike
 *                loc_91D52..91E46 (spike), loc_91E5A/91E72 (side collider), sub_91EB0 -> chainspike_spike, chainspike_side
 *   (shared helpers translated here and run from source by the tests: MoveSprite_AngleXLookupOffset, Find_OtherObject,
 *    Refresh_ChildPosition, Child_CheckParent, Child_AddToTouchList, Child_DrawTouch_Sprite, Obj_Wait.)
 * All tables (maps, animations, object-attribute and child tables, the waypoint paths, scale factors, wait timers, the
 * angle lookup) are read from the supplied ROM at run time; nothing from the ROM is embedded.  FixBugs=0 behaviour is kept
 * (garbage-register quirks included); every tst/cmp/sub followed by a Bcc is evaluated with the 68000 condition codes. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_dez_db.h"
#include "s3k_dez_db_syms.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
enum { RENDER=4,ROUTINE=5,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,XSUB=0x12,Y=0x14,YSUB=0x16,XVEL=0x18,YVEL=0x1a,GVEL=0x1c,
       ANIM=0x20,PANIM=0x21,FRAME=0x22,ANGLE=0x26,FLIPANGLE=0x27,COLFLAGS=0x28,COLPROP=0x29,STATUS=0x2a,SUBTYPE=0x2c,
       O2E=0x2e,O2F=0x2f,O30=0x30,O32=0x32,O34=0x34,O38=0x38,O39=0x39,O3A=0x3a,O3C=0x3c,O3E=0x3e,O40=0x40,O44=0x44,
       CHILDSPRITES=0x16,SUB2X=0x18,SUB2Y=0x1a,SUB2FRAME=0x1d,CDX=0x42,CDY=0x43,PARENT3=0x46,
       P_JUMPING=0x40,P_SPINDASH=0x3d,P_OBJCTRL=0x2e,P_TOPSOLID=0x46,P_LRBSOLID=0x47,P_FLIPREMAIN=0x30,P_FLIPSPEED=0x31 };
#define P1_STANDING 3u
#define P2_STANDING 4u
#define SFX_BOUNCY 0x8au
#define SFX_TUNNEL_BOOSTER 0x74u
#define SFX_SPRING_LATCH 0x9au
#define SFX_LAUNCH_GRAB 0xa6u
#define SFX_LAUNCH_READY 0xa7u
#define SFX_ENERGY_ZAP 0xa8u
#define SFX_LAUNCH_GO 0xadu
#define SFX_SPRING 0xb1u
#define SFX_LIGHT_TUNNEL 0xcau
typedef struct { S3kZ80Bus bus;void *user; } Host;

static uint16_t g16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static uint32_t sext(uint16_t w) {return (uint32_t)(int32_t)(int16_t)w;}            /* movea.w */
static int is_ram(uint32_t a) {return (a&0xffffffu)>=0xff0000u;}
static int valid_obj(uint32_t a) {return is_ram(a) && (a&65535u)<=65536u-74u;}
/* Object a1 as the 68000 sees it: RAM, or (for a wild movea.w) a read-only ROM image; writes there go nowhere. */
static const uint8_t *view(S3kMemory *m,uint32_t a,uint8_t buf[0x4a]) {
    if (valid_obj(a)) return RAM(m,a);
    for (unsigned i=0;i<0x4au;i++) {uint8_t b=0;if (s3k_read8(m,a+i,&b)!=S3K_OK) b=0;buf[i]=b;}
    return buf;
}
static void wr8(S3kMemory *m,uint32_t a,unsigned off,uint8_t v) {if (valid_obj(a)) RAM(m,a)[off]=v;}
static S3kResult rom8(S3kMemory *m,uint32_t a,uint8_t *v) {return s3k_read8(m,a,v);}
static S3kResult rom16(S3kMemory *m,uint32_t a,uint16_t *v) {uint8_t h,l;TRY(s3k_read8(m,a,&h));TRY(s3k_read8(m,a+1u,&l));*v=(uint16_t)(h<<8|l);return S3K_OK;}
static S3kResult rom32(S3kMemory *m,uint32_t a,uint32_t *v) {uint16_t h,l;TRY(rom16(m,a,&h));TRY(rom16(m,a+2u,&l));*v=((uint32_t)h<<16)|l;return S3K_OK;}
static S3kResult sfx(S3kMemory *m,Host *h,uint8_t id) {return s3k_play_sfx(m,id,h->bus,h->user);}
static int allocate(S3kMemory *m,uint32_t a0,uint32_t *a1,S3kResult *r) {            /* AllocateObjectAfterCurrent; 1 = allocated (beq) */
    uint16_t counter;int found=0;*r=s3k_allocate_object_after(m,a0,a1,&counter,&found);return *r==S3K_OK && found;
}
static int16_t asr16(int16_t v,unsigned n) {return (int16_t)(v<0?~(~v>>n):v>>n);}
static int32_t asr32(int32_t v,unsigned n) {return v<0?~(~v>>n):v>>n;}
static S3kResult sincos(S3kMemory *m,uint8_t angle,int16_t *s,int16_t *c) {          /* GetSineCosine: d0 = sin, d1 = cos */
    int32_t sv,cv;TRY(s3k_sine_cosine(&m->rom,angle,&sv,&cv));*s=(int16_t)sv;*c=(int16_t)cv;return S3K_OK;
}
static void move2(S3kMemory *m,uint32_t a) {s3k_move_sprite2((S3kObject *)(void *)RAM(m,a));}

/* ---- shared object helpers (run from the assembler source by the tests) ---- */
/* Find_OtherObject: d0 0/2 (other is left/right of a0), d1 0/2 (above/below), d2 |dx|, d3 |dy| */
static void find_other(S3kMemory *m,uint32_t a0,uint32_t a1,uint16_t *d0,uint16_t *d1,uint16_t *d2,uint16_t *d3) {
    const uint8_t *o=RAM(m,a0),*p=RAM(m,a1);
    int left=(g16(o,X)-g16(p,X))&0x8000u,above=(g16(o,Y)-g16(p,Y))&0x8000u;         /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,4,12,12,left?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: moveq, moveq, move.w, sub.w, bpl.s */
    if (left) cpu_time(4,4);                                                        /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    cpu_time(4,12,12,above?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, bpl.s */
    if (above) cpu_time(4,4);                                                       /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    *d0=0;*d1=0;
    *d2=(uint16_t)(g16(o,X)-g16(p,X));
    if ((int16_t)*d2<0) {*d2=(uint16_t)(0u-*d2);*d0=(uint16_t)(*d0+2u);}               /* bpl */
    *d3=(uint16_t)(g16(o,Y)-g16(p,Y));
    if ((int16_t)*d3<0) {*d3=(uint16_t)(0u-*d3);*d1=(uint16_t)(*d1+2u);}
}
/* Refresh_ChildPosition */
static void refresh_child_position(S3kMemory *m,uint32_t a) {
    uint8_t *o=RAM(m,a),buf[0x4a];const uint8_t *p=view(m,sext(g16(o,PARENT3)),buf);
    cpu_time(12,12,12,4,4,12,12,12,4,4,12,16);                                      /* TONGARA-EXTRAS: 68000 time: Refresh_ChildPosition */
    p16(o,X,(uint16_t)(g16(p,X)+(uint16_t)(int16_t)(int8_t)o[CDX]));
    p16(o,Y,(uint16_t)(g16(p,Y)+(uint16_t)(int16_t)(int8_t)o[CDY]));
}
static int parent_deleted(S3kMemory *m,uint32_t a) {                                  /* btst #7,status(parent3) */
    uint8_t buf[0x4a];const uint8_t *p=view(m,sext(g16(RAM(m,a),PARENT3)),buf);return (p[STATUS]&0x80u)!=0;
}
static S3kResult child_check_parent(S3kMemory *m,uint32_t a) {                       /* Child_CheckParent */
    int gone=parent_deleted(m,a);                                                   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,16,gone?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.w */
    if (!gone) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (parent_deleted(m,a)) return s3k_go_delete_sprite(m,a);
    return S3K_OK;
}
static S3kResult child_add_to_touch_list(S3kMemory *m,uint32_t a) {                   /* Child_AddToTouchList */
    int gone=parent_deleted(m,a);                                                   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,16,gone?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.w */
    if (!gone) cpu_time(12);                                                        /* TONGARA-EXTRAS: 68000 time: jmp Add_SpriteToCollisionResponseList */
    if (parent_deleted(m,a)) return s3k_go_delete_sprite(m,a);
    return s3k_add_sprite_to_collision_list(m,a);
}
static S3kResult child_draw_touch_sprite(S3kMemory *m,uint32_t a) {                   /* Child_DrawTouch_Sprite */
    int gone=parent_deleted(m,a);                                                   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,16,gone?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.w */
    if (!gone) cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    if (parent_deleted(m,a)) return s3k_go_delete_sprite(m,a);
    TRY(s3k_add_sprite_to_collision_list(m,a));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a);
}
/* MoveSprite_AngleXLookupOffset: a1 = lookup table (AngleLookup_1); only x_pos follows the parent with the table offset */
static S3kResult move_sprite_angle_x_lookup_offset(S3kMemory *m,uint32_t a,uint32_t table) {
    uint8_t *o=RAM(m,a),buf[0x4a];
    uint16_t d0=o[O3C],quadrant=(uint16_t)(((uint8_t)((o[O3C]<<3)|(o[O3C]>>5)))&6u),d1;uint8_t b;
    cpu_time(4,12,4,12,8,14,14);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.b, rol.b, andi.w, move.w, jmp */
    if (quadrant==0) cpu_time(14,10);                                               /* TONGARA-EXTRAS: 68000 time: move.b, bra.w */
    if (quadrant==2) cpu_time(4,4,14,10);                                           /* TONGARA-EXTRAS: 68000 time: moveq, sub.w, move.b, bra.w */
    if (quadrant==4) cpu_time(4,8,14,4,10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, move.b, neg.w, bra.w */
    if (quadrant==6) cpu_time(8,4,14,4,10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, move.b, neg.w, bra.w */
    switch (quadrant>>1) {
    case 0:TRY(rom8(m,table+d0,&b));d1=b;break;                                          /* loc_84E58 */
    case 1:TRY(rom8(m,table+(uint16_t)(0x7fu-d0),&b));d1=b;break;                          /* loc_84E60 */
    case 2:TRY(rom8(m,table+(d0&0x3fu),&b));d1=(uint16_t)(0u-b);break;                     /* loc_84E6C */
    default:TRY(rom8(m,table+(uint16_t)(0xffu-d0),&b));d1=(uint16_t)(0u-b);break;          /* loc_84E7C */
    }
    uint32_t pa=sext(g16(o,PARENT3));const uint8_t *p=view(m,pa,buf);                      /* loc_84E8C */
    cpu_time(12,12,12,4,4,16,(p[RENDER]&1u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, move.b, ext.w, add.w, btst, beq.s */
    if (p[RENDER]&1u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(4,12,12,12,4,4,12,16);                                                 /* TONGARA-EXTRAS: 68000 time: add.w, move.w, move.w, move.b, ext.w, add.w, move.w, rts */
    uint16_t d2=(uint16_t)(g16(p,X)+(uint16_t)(int16_t)(int8_t)o[CDX]);
    if (p[RENDER]&1u) d1=(uint16_t)(0u-d1);
    p16(o,X,(uint16_t)(d2+d1));
    p16(o,Y,(uint16_t)(g16(p,Y)+(uint16_t)(int16_t)(int8_t)o[CDY]));
    return S3K_OK;
}

/* ======================= Energy Bridge / Curved ============================ */
/* sub_47DDE: shared attribute setup; returns the d0 (phase) and d1 (open time) the callers compare */
static S3kResult bridge_attributes(S3kMemory *m,uint32_t a,uint16_t *rd0,uint16_t *rd1) {
    uint8_t *o=RAM(m,a);
    p16(o,ART,(uint16_t)(0x2000u|(0x34du+0xb2u)));                                      /* make_art_tile(ArtTile_DEZMisc+$B2,1,0) */
    o[RENDER]|=4u;p16(o,PRIORITY,0x300);
    uint8_t st=o[SUBTYPE];
    uint16_t v;TRY(rom16(m,DB_word_47DD6+((st&0xcu)>>1),&v));
    p16(o,O32,v);
    uint16_t d0=(uint16_t)((uint16_t)(v+1u)>>4);
    uint16_t d1=(uint16_t)((st&0xf0u)>>4);
    cpu_time(16,20,16,12,4,8,8,14,12,4,14,8,14);                                    /* TONGARA-EXTRAS: 68000 time: move.w, ori.b, move.w, move.b, move.b, andi.w, lsr.w, move.w, move.w, addq.w, lsr.w, andi.w, lsr.w */
    cpu_mulu(d1,0);                                                                 /* TONGARA-EXTRAS: 68000 time: mulu.w */
    cpu_time(12,12,8,4,16,12,12,12,16);                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.b, andi.b, addq.b, lsl.w, move.w, add.w, and.w, rts */
    p16(o,O30,(uint16_t)((uint32_t)d0*d1));                                              /* mulu.w d1,d0 */
    d1=(uint16_t)(((st&3u)+2u)<<5);
    *rd0=(uint16_t)((ram16(m,DB_Level_frame_counter)+g16(o,O30))&g16(o,O32));
    *rd1=d1;return S3K_OK;
}
/* sub_47EE8 */
static void bridge_release(S3kMemory *m,uint32_t a,uint32_t a1,unsigned bit) {
    uint8_t *o=RAM(m,a),*p=RAM(m,a1);
    uint8_t was=(uint8_t)(o[STATUS]&(1u<<bit));o[STATUS]&=(uint8_t)~(1u<<bit);
    cpu_time(16,was?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
    if (was) cpu_time(20,20);                                                       /* TONGARA-EXTRAS: 68000 time: bclr, bset */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!was) return;                                                                    /* beq locret_47EFA */
    p[STATUS]&=(uint8_t)~8u;p[STATUS]|=2u;                                               /* Status_OnObj / Status_InAir */
}
/* sub_47F9C */
static void bridge_curved_player(S3kMemory *m,uint32_t a,uint32_t a1,unsigned bit) {
    uint8_t *o=RAM(m,a),*p=RAM(m,a1);
    uint16_t cdx=(uint16_t)(g16(p,X)-g16(o,X)+0x50u),cdy=(uint16_t)(g16(p,Y)-g16(o,Y)+0x30u); /* TONGARA-EXTRAS: 68000 time */
    int on=g16(o,O34)!=0;                                                           /* TONGARA-EXTRAS: 68000 time */
    int inside=on && cdx<0xa0u && cdy<0x60u,stood=(o[STATUS]&(1u<<bit))!=0;         /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,on?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (on) cpu_time(12,12,8,8,cdx<0xa0u?8:10);                                     /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
    if (on && cdx<0xa0u) cpu_time(12,12,8,8,cdy<0x60u?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
    if (inside) cpu_time(16,16,16,16);                                              /* TONGARA-EXTRAS: 68000 time: bset, move.b, move.b, rts */
    else { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,stood?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
        if (stood) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,on?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
            if (!on) cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: bset */
            cpu_time(16,16);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
        } /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
    } /* TONGARA-EXTRAS: 68000 time */
    if (g16(o,O34)) {
        uint16_t dx=(uint16_t)(g16(p,X)-g16(o,X)+0x50u);
        if (dx<0xa0u) {
            uint16_t dy=(uint16_t)(g16(p,Y)-g16(o,Y)+0x30u);
            if (dy<0x60u) {o[STATUS]|=(uint8_t)(1u<<bit);p[P_TOPSOLID]=0xe;p[P_LRBSOLID]=0xf;return;}
        }
    }
    uint8_t was=(uint8_t)(o[STATUS]&(1u<<bit));o[STATUS]&=(uint8_t)~(1u<<bit);          /* loc_47FD8 */
    if (!was) return;
    if (!g16(o,O34)) p[STATUS]|=2u;
    p[P_TOPSOLID]=0xc;p[P_LRBSOLID]=0xd;                                                 /* loc_47FEA */
}
static S3kResult bridge_finish(S3kMemory *m,uint32_t a,Host *h) {                      /* loc_47EBE / loc_47F62 tail */
    uint8_t *o=RAM(m,a);uint8_t lf=*RAM(m,DB_Level_frame_counter+1u);
    int shown=(o[RENDER]&0x80u)!=0;                                                 /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,8,12,12,shown?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, move.b, tst.b, bpl.s */
    if (shown) cpu_time(12,8,(lf&7u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (shown && !(lf&7u)) cpu_time(4,20);                                          /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    o[FRAME]=(uint8_t)(lf&3u);
    if ((o[RENDER]&0x80u) && !(lf&7u)) TRY(sfx(m,h,SFX_ENERGY_ZAP));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a);                                                /* loc_47EE2 */
}
static S3kResult energy_bridge(S3kMemory *m,uint32_t a,uint32_t code,Host *h) {
    uint8_t *o=RAM(m,a);
    if (code==DB_Obj_DEZEnergyBridge) {
        cpu_time(24,16,16,20,18);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b, bset, bsr.s sub_47DDE */
        s3k_put32(o+MAP,DB_Map_DEZEnergyBridge);o[WIDTH]=0x40;o[HEIGHT]=8;o[STATUS]|=0x80u;
        uint16_t d0,d1;TRY(bridge_attributes(m,a,&d0,&d1));
        cpu_time(4,d0<d1?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: sub.w, bcc.s */
        if (d0<d1) cpu_time(4,12,20,10);                                            /* TONGARA-EXTRAS: 68000 time: neg.w, move.w, move.l, bra.s */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l */
        if (d0<d1) {p16(o,O34,(uint16_t)(d1-d0));s3k_put32(o,DB_loc_47E8C);code=DB_loc_47E8C;}   /* sub.w d1,d0 / bcc loc_47E5C */
        else {s3k_put32(o,DB_loc_47E62);code=DB_loc_47E62;}                                       /* loc_47E5C */
    }
    if (code==DB_loc_47E62) {
        uint16_t d0=(uint16_t)((ram16(m,DB_Level_frame_counter)+g16(o,O30))&g16(o,O32));
        cpu_time(12,12,12,d0?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, add.w, and.w, beq.s */
        if (d0) cpu_time(12);                                                       /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
        else cpu_time(12,8,4,16,12,20);                                             /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, addq.b, lsl.w, move.w, move.l */
        if (d0) return s3k_delete_sprite_if_not_in_range(m,a);
        p16(o,O34,(uint16_t)(((o[SUBTYPE]&3u)+2u)<<5));s3k_put32(o,DB_loc_47E8C);code=DB_loc_47E8C;   /* loc_47E76 */
    }
    if (code==DB_loc_47E8C) {
        uint16_t t=(uint16_t)(g16(o,O34)-1u);p16(o,O34,t);
        cpu_time(16,t?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
        if (!t) {
            cpu_time(8,4,18);                                                       /* TONGARA-EXTRAS: 68000 time: lea, moveq, bsr.s sub_47EE8 */
            bridge_release(m,a,S3K_RAM_PLAYER_1,P1_STANDING);
            cpu_time(8,4,18);                                                       /* TONGARA-EXTRAS: 68000 time: lea, moveq, bsr.s sub_47EE8 */
            bridge_release(m,a,S3K_RAM_PLAYER_2,P2_STANDING);
            cpu_time(20,10);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, bra.s */
            s3k_put32(o,DB_loc_47E62);
        } else {
            cpu_time(4,12,8,12,20);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, move.w, jsr SolidObjectTop */
            TRY(s3k_solid_object_top(m,a,o[WIDTH],9,g16(o,X),h->bus,h->user));                       /* loc_47EAA */
        }
        return bridge_finish(m,a,h);
    }
    if (code==DB_Obj_DEZEnergyBridgeCurved) {
        cpu_time(24,16,16,18);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b, bsr.w sub_47DDE */
        s3k_put32(o+MAP,DB_Map_DEZEnergyBridgeCurved);o[WIDTH]=0x50;o[HEIGHT]=0x30;
        uint16_t d0,d1;TRY(bridge_attributes(m,a,&d0,&d1));
        cpu_time(4,d0<d1?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: sub.w, bcc.s */
        if (d0<d1) cpu_time(4,12,20,10);                                            /* TONGARA-EXTRAS: 68000 time: neg.w, move.w, move.l, bra.s */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l */
        if (d0<d1) {p16(o,O34,(uint16_t)(d1-d0));s3k_put32(o,DB_loc_47F56);code=DB_loc_47F56;}
        else {s3k_put32(o,DB_loc_47F2C);code=DB_loc_47F2C;}                                       /* loc_47F26 */
    }
    if (code==DB_loc_47F2C) {
        uint16_t d0=(uint16_t)((ram16(m,DB_Level_frame_counter)+g16(o,O30))&g16(o,O32));
        cpu_time(12,12,12,d0?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, add.w, and.w, beq.s */
        if (d0) cpu_time(12);                                                       /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
        else cpu_time(12,8,4,16,12,20);                                             /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, addq.b, lsl.w, move.w, move.l */
        if (d0) return s3k_delete_sprite_if_not_in_range(m,a);
        p16(o,O34,(uint16_t)(((o[SUBTYPE]&3u)+2u)<<5));s3k_put32(o,DB_loc_47F56);code=DB_loc_47F56;   /* loc_47F40 */
    }
    if (code==DB_loc_47F56) {
        uint16_t t=(uint16_t)(g16(o,O34)-1u);p16(o,O34,t);
        cpu_time(16,t?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
        if (!t) cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l */
        if (!t) s3k_put32(o,DB_loc_47F2C);
        cpu_time(8,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, moveq, bsr.s sub_47F9C */
        bridge_curved_player(m,a,S3K_RAM_PLAYER_1,P1_STANDING);
        cpu_time(8,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, moveq, bsr.s sub_47F9C */
        bridge_curved_player(m,a,S3K_RAM_PLAYER_2,P2_STANDING);                              /* loc_47F62 */
        return bridge_finish(m,a,h);
    }
    return S3K_UNMAPPED;
}

/* ======================= Retracting Spring ================================= */
/* sub_22F98: the spring launch shared with the other springs (a0 = spring, a1 = player) */
static S3kResult spring_launch(S3kMemory *m,uint32_t a0,uint32_t a1,Host *h) {
    uint8_t *o=RAM(m,a0),*p=RAM(m,a1);
    uint8_t sub=o[SUBTYPE];                                                         /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,16,12,*RAM(m,DB_Reverse_gravity_flag)?8:10);                        /* TONGARA-EXTRAS: 68000 time: sub_22F98: move.w, addq.w, tst.b, beq.s */
    if (*RAM(m,DB_Reverse_gravity_flag)) cpu_time(20);                              /* TONGARA-EXTRAS: 68000 time: subi.w */
    cpu_time(20,20,20,16,16,16,16,12,(sub&0x80u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: move.w, bset, bclr, clr.b, clr.b, move.b, move.b, move.b, bpl.s */
    if (sub&0x80u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(10,(sub&1u)?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_22FE0: btst, beq.s */
    if (sub&1u) cpu_time(16,16,16,16,16,10,(sub&2u)?10:8);                          /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, move.b, move.b, btst, bne.s */
    if ((sub&1u) && !(sub&2u)) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: move.b */
    if (sub&1u) cpu_time(16,(p[STATUS]&1u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_23010: btst, beq.s */
    if ((sub&1u) && (p[STATUS]&1u)) cpu_time(16,16);                                /* TONGARA-EXTRAS: 68000 time: neg.b, neg.w */
    cpu_time(8,8,(sub&0xcu)==4u?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_23020: andi.b, cmpi.b, bne.s */
    if ((sub&0xcu)==4u) cpu_time(16,16);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(8,(sub&0xcu)==8u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_23036: cmpi.b, bne.s */
    if ((sub&0xcu)==8u) cpu_time(16,16);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_23048: moveq, jmp Play_SFX */
    o[ANIM]=1;o[PANIM]=0;                                                                /* move.w #1<<8,anim(a0) */
    uint16_t y=(uint16_t)(g16(p,Y)+8u);
    if (*RAM(m,DB_Reverse_gravity_flag)) y=(uint16_t)(y-16u);
    p16(p,Y,y);p16(p,YVEL,g16(o,O30));
    p[STATUS]|=2u;p[STATUS]&=(uint8_t)~8u;p[P_JUMPING]=0;p[P_SPINDASH]=0;p[ANIM]=0x10;p[ROUTINE]=2;
    uint8_t d0=o[SUBTYPE];
    if (d0&0x80u) p16(p,XVEL,0);                                                         /* bpl loc_22FE0 */
    if (d0&1u) {                                                                         /* loc_22FE0 */
        p16(p,GVEL,1);p[FLIPANGLE]=1;p[ANIM]=0;p[P_FLIPREMAIN]=0;p[P_FLIPSPEED]=4;
        if (!(d0&2u)) p[P_FLIPREMAIN]=1;
        if (p[STATUS]&1u) {p[FLIPANGLE]=(uint8_t)(0u-p[FLIPANGLE]);p16(p,GVEL,(uint16_t)(0u-g16(p,GVEL)));}
    }
    d0&=0xcu;                                                                            /* loc_23020 */
    if (d0==4) {p[P_TOPSOLID]=0xc;p[P_LRBSOLID]=0xd;}
    if (d0==8) {p[P_TOPSOLID]=0xe;p[P_LRBSOLID]=0xf;}
    return sfx(m,h,SFX_SPRING);
}
static S3kResult retracting_spring(S3kMemory *m,uint32_t a,uint32_t code,Host *h) {
    uint8_t *o=RAM(m,a);
    if (code==DB_Obj_DEZRetractingSpring) {
        cpu_time(24,16,20,16,16,16,20,16,12,8,22,20);                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ori.b, move.w, move.b, move.b, move.w, move.w, move.b, andi.w, move.w, move.l */
        s3k_put32(o+MAP,DB_Map_DEZRetractingSpring);p16(o,ART,(uint16_t)(0x2000u|0x332u));
        o[RENDER]|=4u;p16(o,PRIORITY,0x280);o[WIDTH]=0x10;o[HEIGHT]=0x20;
        p16(o,O44,g16(o,X));p16(o,O32,0x20);
        uint16_t v;TRY(rom16(m,DB_word_4808A+(o[SUBTYPE]&2u),&v));p16(o,O30,v);
        s3k_put32(o,DB_loc_480D4);code=DB_loc_480D4;
    }
    if (code!=DB_loc_480D4) return S3K_UNMAPPED;
    {   /* loc_480D4 */
        uint16_t py=ram16(m,S3K_RAM_PLAYER_1+Y),y=g16(o,Y),d0=(uint16_t)(py-y);
        cpu_time(12,12,py<y?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, bcs.s */
        if (py<y) cpu_time(8,(int16_t)d0<-0x20?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_48102: cmpi.w, bge.s */
        if (py<y && (int16_t)d0<-0x20) cpu_time(12,g16(o,O34)?8:10);                /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (py<y && (int16_t)d0<-0x20 && g16(o,O34)) cpu_time(12,12,g16(o,O32)==g16(o,O34)?8:10);/* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bne.s */
        if (py>=y) {
            cpu_time(8,(int16_t)d0>=0x20?8:10);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
            if ((int16_t)d0>=0x20) cpu_time(12,12,g16(o,O32)!=g16(o,O34)?8:10);     /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, beq.s */
            if ((int16_t)d0>=0x20 && g16(o,O32)!=g16(o,O34)) {
                cpu_time(12,g16(o,O34)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
                if (!g16(o,O34)) cpu_time(4,20);                                    /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
                if (!g16(o,O34)) TRY(sfx(m,h,SFX_SPRING_LATCH));
                cpu_time(16,10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_480FC: addq.w, bra.s */
                p16(o,O34,(uint16_t)(g16(o,O34)+8u));                                    /* loc_480FC */
            }
        } else if ((int16_t)d0<-0x20 && g16(o,O34)) {                                   /* loc_48102 */
            if (g16(o,O32)==g16(o,O34)) cpu_time(4,20);                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
            if (g16(o,O32)==g16(o,O34)) TRY(sfx(m,h,SFX_SPRING_LATCH));
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: loc_48120: subq.w */
            p16(o,O34,(uint16_t)(g16(o,O34)-8u));                                        /* loc_48120 */
        }
    }
    {   /* loc_48124 */
        uint16_t d0=g16(o,O34);
        cpu_time(12,16,(o[STATUS]&1u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, btst, bne.s */
        if (!(o[STATUS]&1u)) cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16,(o[STATUS]&2u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_48132: btst, beq.s */
        if (o[STATUS]&2u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
        if (!(o[STATUS]&1u)) d0=(uint16_t)(0u-d0);
        if (o[STATUS]&2u) d0=(uint16_t)(0u-d0);
        p16(o,X,(uint16_t)(d0+g16(o,O44)));
        uint16_t d1=o[WIDTH],d4=g16(o,X);
        cpu_time(12,12,4,12,4,12,8,4);                                              /* TONGARA-EXTRAS: 68000 time: loc_4813C: add.w, move.w, moveq, move.b, moveq, move.w, lea, moveq */
        cpu_movem_l(4,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr SolidObjectTop_1P */
        TRY(s3k_solid_object_top_1p(m,a,S3K_RAM_PLAYER_1,d1,9,d4,P1_STANDING,h->bus,h->user));
        cpu_time(16,(o[STATUS]&(1u<<P1_STANDING))?8:10);                            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (o[STATUS]&(1u<<P1_STANDING)) cpu_time(20);                              /* TONGARA-EXTRAS: 68000 time: jsr sub_22F98 */
        if (o[STATUS]&(1u<<P1_STANDING)) TRY(spring_launch(m,a,S3K_RAM_PLAYER_1,h));
        cpu_movem_l(4,12);                                                          /* TONGARA-EXTRAS: 68000 time: loc_4816E: movem.l */
        cpu_time(8,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: lea, moveq, jsr SolidObjectTop_1P */
        TRY(s3k_solid_object_top_1p(m,a,S3K_RAM_PLAYER_2,d1,9,d4,P2_STANDING,h->bus,h->user));
        cpu_time(16,(o[STATUS]&(1u<<P2_STANDING))?8:10);                            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (o[STATUS]&(1u<<P2_STANDING)) cpu_time(20);                              /* TONGARA-EXTRAS: 68000 time: jsr sub_22F98 */
        if (o[STATUS]&(1u<<P2_STANDING)) TRY(spring_launch(m,a,S3K_RAM_PLAYER_2,h));
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_4818C: lea, jsr Animate_Sprite */
        TRY(s3k_animate_sprite(&m->rom,(S3kObject *)(void *)o,DB_Ani_DEZRetractingSpring,0));
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jmp Sprite_OnScreen_Test2 */
        return s3k_sprite_onscreen_test2(m,a,g16(o,O44));
    }
}

/* ======================= Tunnel Launcher =================================== */
/* sub_48370: a1 = player, a4 = this player's control slot ($30 for Player_1, $38 for Player_2) */
static S3kResult launcher_grab(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t a4,Host *h) {
    uint8_t *o=RAM(m,a0),*p=RAM(m,a1);
    uint16_t gx=(uint16_t)(g16(p,X)-g16(o,X)+8u),gy=(uint16_t)(g16(p,Y)-g16(o,Y)+0x10u);(void)gx;(void)gy; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,4,8,gx>=0x10u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: sub_48370: move.w, sub.w, addq.w, cmpi.w, bhs.w */
    if (gx<0x10u) cpu_time(12,12,8,8,gy>=0x20u?10:12);                              /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
    if (gx<0x10u && gy<0x20u) cpu_time(16,(p[STATUS]&2u)?10:12);                    /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (gx<0x10u && gy<0x20u && !(p[STATUS]&2u)) cpu_time(12,p[P_OBJCTRL]?10:8);    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (gx>=0x10u || gy>=0x20u || (p[STATUS]&2u) || p[P_OBJCTRL]) cpu_time(16);     /* TONGARA-EXTRAS: 68000 time: locret_48422: rts */
    if ((uint16_t)(g16(p,X)-g16(o,X)+8u)>=0x10u) return S3K_OK;                          /* bhs locret_48422 */
    if ((uint16_t)(g16(p,Y)-g16(o,Y)+0x10u)>=0x20u) return S3K_OK;
    if (p[STATUS]&2u) return S3K_OK;                                                     /* btst #Status_InAir */
    if (p[P_OBJCTRL]) return S3K_OK;
    cpu_time(20,12,8,20,16,12,4,20);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.b, andi.b, andi.b, or.b, move.l, movea.l, jsr Player_TouchFloor */
    p16(p,X,g16(o,X));
    uint8_t d0=(uint8_t)(o[STATUS]&1u);
    p[STATUS]=(uint8_t)((p[STATUS]&0xfeu)|d0);
    TRY(s3k_player_touch_floor(m,a1,h->bus,h->user));                                    /* a0 := a1 around Player_TouchFloor */
    p[P_OBJCTRL]=0x81;p[ANIM]=9;
    RAM(m,a4)[0]=2;                                                                      /* dezTunnel_routine(a4) */
    cpu_time(12,16,16,12,12,o[O2F]?10:8);                                           /* TONGARA-EXTRAS: 68000 time: movea.l, move.b, move.b, move.b, tst.b, bne.s */
    if (o[O2F]) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[O2F]) return S3K_OK;
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    TRY(sfx(m,h,SFX_LAUNCH_GRAB));
    cpu_time(10,(a1&0xffffu)==(S3K_RAM_PLAYER_1&0xffffu)?8:10);                     /* TONGARA-EXTRAS: 68000 time: cmpa.w, bne.s */
    if ((a1&0xffffu)==(S3K_RAM_PLAYER_1&0xffffu)) {                                      /* cmpa.w #Player_1,a1 */
        cpu_time(16,16,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.b, moveq, jsr Play_SFX */
        p16(o,O2E,0x3c0a);o[SUB2FRAME]=0xa;
        TRY(sfx(m,h,SFX_LAUNCH_READY));
        cpu_time(12,o[FRAME]?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!o[FRAME]) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_4840E: rts */
        if (!o[FRAME]) o[FRAME]=7;
        return S3K_OK;
    }
    cpu_time(16,12,o[FRAME]?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_48410: move.w, tst.b, bne.s */
    if (!o[FRAME]) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_48422: rts */
    p16(o,O2E,0x3c00);                                                                   /* loc_48410 */
    if (!o[FRAME]) o[FRAME]=7;
    return S3K_OK;
}
static S3kResult tunnel_launcher(S3kMemory *m,uint32_t a,uint32_t code,Host *h) {
    uint8_t *o=RAM(m,a);
    if (code==DB_Obj_DEZTunnelLauncher) {
        cpu_time(24,16,20,20,16,16,16,20,8,16,12,8,16,(o[STATUS]&1u)?8:10);         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ori.b, andi.b, move.b, move.b, move.w, bset, lea, move.w, move.w, addi.w, btst, beq.s */
        if (o[STATUS]&1u) cpu_time(8);                                              /* TONGARA-EXTRAS: 68000 time: subi.w */
        cpu_time(8,12,8,16,(o[STATUS]&2u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_48242: move.w, move.w, subi.w, btst, beq.s */
        if (o[STATUS]&2u) cpu_time(8,20);                                           /* TONGARA-EXTRAS: 68000 time: addi.w, bset */
        cpu_time(8,12,16,20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_4825E: move.w, move.w, move.b, move.l */
        s3k_put32(o+MAP,DB_Map_DEZTunnelLauncher);p16(o,ART,(uint16_t)(0x34du+0x38u));
        o[RENDER]|=4u;o[RENDER]&=0xfeu;o[WIDTH]=0x48;o[HEIGHT]=0x50;p16(o,PRIORITY,0x80);o[RENDER]|=0x40u;
        p16(o,CHILDSPRITES,1);
        uint16_t d2=(uint16_t)(g16(o,X)+0x38u);
        if (o[STATUS]&1u) d2=(uint16_t)(d2-2u*0x38u);
        p16(o,SUB2X,d2);
        uint16_t d3=(uint16_t)(g16(o,Y)-0x2cu);
        if (o[STATUS]&2u) {d3=(uint16_t)(d3+2u*0x2cu);o[RENDER]|=1u;}
        p16(o,SUB2Y,d3);p16(o,0x1c,0);o[FRAME]=0;
        s3k_put32(o,DB_Obj_DEZTunnelLauncher_Main);code=DB_Obj_DEZTunnelLauncher_Main;
    }
    if (code==DB_Obj_DEZTunnelLauncher_Main) {
        cpu_time(8,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_DEZTunnelLauncher_Main: lea, lea, bsr.w sub_48370 */
        TRY(launcher_grab(m,a,S3K_RAM_PLAYER_1,a+0x30u,h));
        cpu_time(8,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, bsr.w sub_48370 */
        TRY(launcher_grab(m,a,S3K_RAM_PLAYER_2,a+0x38u,h));
        cpu_time(12,g16(o,O2E)?12:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
        if (g16(o,O2E)) {                                                                /* tst.w $2E(a0) / beq loc_48316 */
            o[O2E]=(uint8_t)(o[O2E]-1u);
            cpu_time(16,o[O2E]?10:8);                                               /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
            if (!o[O2E]) {
                o[O2E]=60;
                cpu_time(16,12,o[O2F]?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.b, tst.b, beq.s */
                if (o[O2F]) {
                    o[O2F]=(uint8_t)(o[O2F]-1u);
                    cpu_time(16,4,16,o[O2F]==7?10:8);                               /* TONGARA-EXTRAS: 68000 time: subq.b, moveq, cmpi.b, beq.s */
                    if (o[O2F]!=7) cpu_time(4);                                     /* TONGARA-EXTRAS: 68000 time: moveq */
                    cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: loc_482B2: jsr Play_SFX */
                    TRY(sfx(m,h,o[O2F]==7?SFX_LAUNCH_GO:SFX_LAUNCH_READY));
                    cpu_time(16,o[O2F]==7?8:10);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
                    if (o[O2F]==7) {
                        uint32_t a1;S3kResult r;
                        cpu_time(20);                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
                        int got=allocate(m,a,&a1,&r);
                        cpu_time(got?12:10);                                        /* TONGARA-EXTRAS: 68000 time: bne.w */
                        if (got) {
                            cpu_time(20,20,20,20,20,20);                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b, move.b, move.b */
                            uint8_t *q=RAM(m,a1);
                            s3k_put32(q,DB_Obj_DEZTunnelControl);p16(q,X,g16(o,X));p16(q,Y,g16(o,Y));
                            q[SUBTYPE]=o[SUBTYPE];q[O30]=o[O30];q[O38]=o[O38];
                        }
                        TRY(r);
                        cpu_time(20);                                               /* TONGARA-EXTRAS: 68000 time: loc_482EE: move.l */
                        s3k_put32(o,DB_Obj_DEZTunnelLauncher_Countdown);                 /* loc_482EE */
                    }
                }
            }
            /* loc_482F4 */
            o[FRAME]=(uint8_t)(o[FRAME]-1u);
            cpu_time(16,o[FRAME]?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_482F4: subq.b, bne.s */
            if (!o[FRAME]) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(16,12,8,(o[O2E]&1u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_48300: move.b, move.b, andi.b, beq.s */
            if (o[O2E]&1u) cpu_time(20);                                            /* TONGARA-EXTRAS: 68000 time: move.b */
            if (!o[FRAME]) o[FRAME]=2;
            o[SUB2FRAME]=0;                                                              /* loc_48300 */
            if (o[O2E]&1u) o[SUB2FRAME]=o[O2F];
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_48316: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,a);                                            /* loc_48316 */
    }
    if (code==DB_Obj_DEZTunnelLauncher_Countdown) {
        o[O2E]=(uint8_t)(o[O2E]-1u);
        cpu_time(16,o[O2E]?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: Obj_DEZTunnelLauncher_Countdown: subq.b, bne.s */
        if (!o[O2E]) {
            cpu_time(16,16,16,16,16,20,10,12);                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, move.b, move.b, move.l, bra.s, jmp Sprite_OnScreen_Test */
            p16(o,O2E,0);o[FRAME]=0;o[SUB2FRAME]=0;o[O30]=0;o[O38]=0;
            s3k_put32(o,DB_Obj_DEZTunnelLauncher_Main);
            return s3k_sprite_onscreen_test(m,a);                                        /* loc_4836A */
        }
        cpu_time(16,12,8,(o[O2E]&1u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_48348: move.b, move.b, andi.b, beq.s */
        if (o[O2E]&1u) cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16,o[FRAME]==6?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_4835E: cmpi.b, beq.s */
        if (o[FRAME]!=6) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: addq.b */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_4836A: jmp Sprite_OnScreen_Test */
        o[SUB2FRAME]=0;                                                                  /* loc_48348 */
        if (o[O2E]&1u) o[SUB2FRAME]=o[O2F];
        if (o[FRAME]!=6) o[FRAME]=(uint8_t)(o[FRAME]+1u);                                /* loc_4835E */
        return s3k_sprite_onscreen_test(m,a);
    }
    return S3K_UNMAPPED;
}

/* ======================= Tunnel Control ==================================== */
/* dezTunnel_* slot layout (a4): routine 0, timer 1, waypointsLeft 2, angle 3, currentWaypoint (long) 4 */
enum { T_ROUTINE=0,T_TIMER=1,T_LEFT=2,T_ANGLE=3,T_WAYPOINT=4 };
/* divs.w: dividend / sign-extended divisor; on overflow the destination is left untouched (V set).  Division by zero would be
 * a 68000 exception; it only arises from corrupt path data and is reported as unmapped. */
static S3kResult divs_w(uint32_t *dst,uint16_t divisor) {
    int16_t dv=(int16_t)divisor;int32_t dividend=(int32_t)*dst;
    if (!dv) return S3K_UNMAPPED;
    int64_t q=(int64_t)dividend/dv,r=(int64_t)dividend%dv;
    if (q<-32768 || q>32767) return S3K_OK;
    *dst=((uint32_t)(uint16_t)(int16_t)r<<16)|(uint16_t)(int16_t)q;return S3K_OK;
}
/* DEZLightTunnel_SetupWaypoint: d4/d5 target, d2 speed (a1 = moving object, a4 = slot) */
static S3kResult tunnel_setup_waypoint(S3kMemory *m,uint32_t a1,uint32_t a4,uint16_t d4,uint16_t d5,uint16_t d2) {
    uint8_t *p=RAM(m,a1),*s=RAM(m,a4);
    uint16_t d3=d2,px=g16(p,X),py=g16(p,Y);
    uint16_t dx=(uint16_t)(d4-px),dy=(uint16_t)(d5-py),d0=dx,d1=dy;
    cpu_time(4,4,4,12,(int16_t)d4<(int16_t)px?8:10);                                /* TONGARA-EXTRAS: 68000 time: DEZLightTunnel_SetupWaypoint: moveq, move.w, move.w, sub.w, bge.s */
    if ((int16_t)d4<(int16_t)px) cpu_time(4,4);                                     /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
    cpu_time(4,4,12,(int16_t)d5<(int16_t)py?8:10);                                  /* TONGARA-EXTRAS: 68000 time: loc_48772: moveq, move.w, sub.w, bge.s */
    if ((int16_t)d5<(int16_t)py) cpu_time(4,4);                                     /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
    if ((int16_t)d4<(int16_t)px) {d0=(uint16_t)(0u-d0);d2=(uint16_t)(0u-d2);}            /* sub.w / bge / neg.w */
    if ((int16_t)d5<(int16_t)py) {d1=(uint16_t)(0u-d1);d3=(uint16_t)(0u-d3);}
    cpu_time(4,d1<d0?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: loc_48780: cmp.w, blo.s */
    uint32_t r0,r1;
    if (!(d1<d0)) {                                                                      /* cmp.w d0,d1 / blo */
        cpu_time(4,4,12,4);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, swap */
        cpu_divs((int32_t)((uint32_t)dy<<16),(int16_t)d3,0);                        /* TONGARA-EXTRAS: 68000 time: divs.w */
        r1=(uint32_t)dy<<16;TRY(divs_w(&r1,d3));                                         /* swap d1 / divs.w d3,d1 */
        cpu_time(4,4,12,dx?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, beq.s */
        r0=dx;
        if (dx) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: swap */
        if (dx) cpu_divs((int32_t)((uint32_t)dx<<16),(int16_t)(uint16_t)r1,0);      /* TONGARA-EXTRAS: 68000 time: divs.w */
        if (dx) {r0=(uint32_t)dx<<16;TRY(divs_w(&r0,(uint16_t)r1));}                     /* beq loc_4879E / swap d0 / divs.w d1,d0 */
        p16(p,XVEL,(uint16_t)r0);p16(p,YVEL,d3);                                         /* loc_4879E */
        uint16_t t=(uint16_t)r1;
        cpu_time(12,12,4,(int16_t)t<0?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_4879E: move.w, move.w, tst.w, bpl.s */
        if ((int16_t)t<0) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(22,12,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_487AC: lsr.w, move.b, rts */
        if ((int16_t)t<0) t=(uint16_t)(0u-t);
        s[T_TIMER]=(uint8_t)(t>>8);
    } else {                                                                             /* DEZLightTunnel_SetupHorizontal */
        cpu_time(4,4,12,4);                                                         /* TONGARA-EXTRAS: 68000 time: DEZLightTunnel_SetupHorizontal: moveq, move.w, sub.w, swap */
        cpu_divs((int32_t)((uint32_t)dx<<16),(int16_t)d2,0);                        /* TONGARA-EXTRAS: 68000 time: divs.w */
        r0=(uint32_t)dx<<16;TRY(divs_w(&r0,d2));
        cpu_time(4,4,12,dy?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, beq.s */
        r1=dy;
        if (dy) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: swap */
        if (dy) cpu_divs((int32_t)((uint32_t)dy<<16),(int16_t)(uint16_t)r0,0);      /* TONGARA-EXTRAS: 68000 time: divs.w */
        if (dy) {r1=(uint32_t)dy<<16;TRY(divs_w(&r1,(uint16_t)r0));}                     /* beq loc_487CE */
        p16(p,YVEL,(uint16_t)r1);p16(p,XVEL,d2);                                         /* loc_487CE */
        uint16_t t=(uint16_t)r0;
        cpu_time(12,12,4,(int16_t)t<0?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_487CE: move.w, move.w, tst.w, bpl.s */
        if ((int16_t)t<0) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(22,12,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_487DC: lsr.w, move.b, rts */
        if ((int16_t)t<0) t=(uint16_t)(0u-t);
        s[T_TIMER]=(uint8_t)(t>>8);
    }
    return S3K_OK;
}
/* DEZLightTunnel_LoadPathData (a0 = Tunnel Control, a1 = moving object, a4 = slot) */
static S3kResult tunnel_load_path(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t a4) {
    uint8_t *o=RAM(m,a0),*p=RAM(m,a1),*s=RAM(m,a4);
    cpu_time(12,8,4,4,12,18,8,4,12,8,12,8,12,16,8,8,8);                             /* TONGARA-EXTRAS: 68000 time: DEZLightTunnel_LoadPathData: move.b, andi.w, add.w, add.w, lea, movea.l, move.w, subq.b, move.b, move.w, move.w, move.w, move.w, move.l, move.w, move.w, move.w */
    uint32_t a2;TRY(rom32(m,DB_DEZTunnelPaths+4u*(o[SUBTYPE]&0x1fu),&a2));
    uint16_t count,x,y;TRY(rom16(m,a2,&count));a2+=2u;
    s[T_LEFT]=(uint8_t)(count-1u);
    TRY(rom16(m,a2,&x));a2+=2u;TRY(rom16(m,a2,&y));a2+=2u;
    p16(p,X,x);p16(p,Y,y);s3k_put32(s+T_WAYPOINT,a2);
    uint16_t d4,d5;TRY(rom16(m,a2,&d4));TRY(rom16(m,a2+2u,&d5));
    return tunnel_setup_waypoint(m,a1,a4,d4,d5,0xc00);
}
/* DEZTunnelControl_ReadWaypoint (a2 = next waypoint data) */
static S3kResult tunnel_read_waypoint(S3kMemory *m,uint32_t a1,uint32_t a4,uint32_t a2) {
    uint8_t *p=RAM(m,a1),*s=RAM(m,a4);
    s[T_LEFT]=(uint8_t)(s[T_LEFT]-1u);
    cpu_time(16,s[T_LEFT]?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: DEZTunnelControl_ReadWaypoint: subq.b, beq.s */
    if (!s[T_LEFT]) cpu_time(16,12,16);                                             /* TONGARA-EXTRAS: 68000 time: DEZTunnelControl_ReleaseSprite: clr.b, clr.b, rts */
    if (!s[T_LEFT]) {p[P_OBJCTRL]=0;s[T_ROUTINE]=0;return S3K_OK;}                        /* DEZTunnelControl_ReleaseSprite */
    uint8_t first;TRY(rom8(m,a2,&first));
    cpu_time(8,(first&0x80u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
    if (!(first&0x80u)) cpu_time(8,8,8,10);                                         /* TONGARA-EXTRAS: 68000 time: DEZTunnelControl_NextWaypoint: move.w, move.w, move.w, bra.w */
    if (!(first&0x80u)) {                                                                /* DEZTunnelControl_NextWaypoint */
        uint16_t d4,d5;TRY(rom16(m,a2,&d4));TRY(rom16(m,a2+2u,&d5));
        return tunnel_setup_waypoint(m,a1,a4,d4,d5,0xc00);
    }
    uint8_t d4=(uint8_t)(first&0x7fu);a2++;
    cpu_time(8,8,20,s3k_be32(p)==DB_Obj_DEZTransRingSpawner_Main?8:10);             /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, cmpi.l, bne.s */
    if (s3k_be32(p)==DB_Obj_DEZTransRingSpawner_Main) {
        cpu_time(4,14,12);                                                          /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w */
        uint8_t wait;TRY(rom8(m,DB_DEZTunnelControl_WaitTimers+d4,&wait));p16(p,O30,wait);
    }
    cpu_time(4,14,4,12,16,8,12,8,8,20);                                             /* TONGARA-EXTRAS: 68000 time: loc_485D0: add.b, move.w, addq.b, add.b, move.b, move.b, move.b, addi.b, andi.b, jsr GetSineCosine */
    d4=(uint8_t)(d4+d4);                                                                 /* loc_485D0 */
    uint16_t d2;TRY(rom16(m,DB_DEZTunnelControl_ScaleFactors+d4,&d2));
    d4=(uint8_t)(d4+2u);s[T_ROUTINE]=(uint8_t)(s[T_ROUTINE]+d4);
    uint8_t timer,angle;TRY(rom8(m,a2,&timer));a2++;TRY(rom8(m,a2,&angle));a2++;
    s[T_TIMER]=timer;s[T_ANGLE]=angle;
    int16_t sn,cs;TRY(sincos(m,(uint8_t)((angle+0x20u)&0xc0u),&sn,&cs));
    cpu_muls((int16_t)d2,0);                                                        /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_muls((int16_t)d2,0);                                                        /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,24,12,12,12,12,12,s[T_ROUTINE]>=0xa?8:10);                          /* TONGARA-EXTRAS: 68000 time: asr.l, asr.l, add.w, move.w, add.w, move.w, cmpi.b, blo.s */
    if (s[T_ROUTINE]>=0xa) cpu_time(20);                                            /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_48616: rts */
    int32_t d0=asr32((int32_t)sn*(int16_t)d2,8),d1=asr32((int32_t)cs*(int16_t)d2,8);     /* muls.w / asr.l #8 */
    p16(p,XSUB,(uint16_t)(d0+(int32_t)g16(p,X)));
    p16(p,YSUB,(uint16_t)(d1+(int32_t)g16(p,Y)));
    if (s[T_ROUTINE]>=0xa) p16(p,YSUB,g16(p,Y));
    return S3K_OK;
}
/* DEZTunnelControl_Setup */
static S3kResult tunnel_setup(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t a4) {
    uint8_t *p=RAM(m,a1),*s=RAM(m,a4);
    s[T_TIMER]=(uint8_t)(s[T_TIMER]-1u);
    cpu_time(16,(s[T_TIMER]&0x80u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: DEZTunnelControl_Setup: subq.b, bpl.s */
    if (!(s[T_TIMER]&0x80u)) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_48590: rts */
    if (!(s[T_TIMER]&0x80u)) return S3K_OK;                                              /* bpl locret_48590 */
    cpu_time(12,16,16,16,16,16,16,16,20,18);                                        /* TONGARA-EXTRAS: 68000 time: addq.b, move.b, clr.b, move.b, move.w, move.w, move.w, move.w, bset, bsr.w DEZLightTunnel_LoadPathData */
    s[T_ROUTINE]=(uint8_t)(s[T_ROUTINE]+2u);
    p[ANIM]=2;p[P_JUMPING]=0;p[P_OBJCTRL]=0x81;p16(p,GVEL,0x800);p16(p,XVEL,0);p16(p,YVEL,0);p16(p,ANGLE,0);p[STATUS]|=2u;
    TRY(tunnel_load_path(m,a0,a1,a4));
    uint32_t kind=s3k_be32(p);(void)kind;                                           /* TONGARA-EXTRAS: 68000 time */
    cpu_time(20,kind==DB_Obj_DEZTransRingSpawner?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.l, beq.s */
    if (kind!=DB_Obj_DEZTransRingSpawner) cpu_time(20,kind==DB_Obj_DEZTransRingSpawner_Main?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.l, beq.s */
    if (kind==DB_Obj_DEZTransRingSpawner || kind==DB_Obj_DEZTransRingSpawner_Main) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: locret_48590: rts */
    else cpu_time(16,4,12,12);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, jmp Perform_Player_DPLC */
    if (s3k_be32(p)==DB_Obj_DEZTransRingSpawner || s3k_be32(p)==DB_Obj_DEZTransRingSpawner_Main) return S3K_OK;
    p[FRAME]=0x96;
    return s3k_perform_player_dplc(m,a1,0x96);
}
/* DEZTunnelControl_Normal */
static S3kResult tunnel_normal(S3kMemory *m,uint32_t a1,uint32_t a4) {
    uint8_t *p=RAM(m,a1),*s=RAM(m,a4);
    s[T_TIMER]=(uint8_t)(s[T_TIMER]-1u);
    cpu_time(16,(s[T_TIMER]!=0 && s[T_TIMER]!=0xffu)?10:12);                        /* TONGARA-EXTRAS: 68000 time: DEZTunnelControl_Normal: subq.b, bhi.w */
    if (s[T_TIMER]!=0 && s[T_TIMER]!=0xffu) {                                            /* bhi.w DEZTunnelControl_MoveSprite */
        cpu_time(16,16,12,4,24,8,12,4,24,8,16,16,16);                               /* TONGARA-EXTRAS: 68000 time: DEZTunnelControl_MoveSprite: move.l, move.l, move.w, ext.l, asl.l, add.l, move.w, ext.l, asl.l, add.l, move.l, move.l, rts */
        uint32_t x=s3k_be32(p+X),y=s3k_be32(p+Y);
        x+=(uint32_t)((int32_t)(int16_t)g16(p,XVEL)*256);y+=(uint32_t)((int32_t)(int16_t)g16(p,YVEL)*256);
        s3k_put32(p+X,x);s3k_put32(p+Y,y);return S3K_OK;
    }
    cpu_time(16,8,12,8,12,16);                                                      /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, move.w, move.w, move.w, move.l */
    uint32_t a2=s3k_be32(s+T_WAYPOINT);uint16_t d4,d5;
    TRY(rom16(m,a2,&d4));a2+=2u;p16(p,X,d4);TRY(rom16(m,a2,&d5));a2+=2u;p16(p,Y,d5);
    s3k_put32(s+T_WAYPOINT,a2);
    return tunnel_read_waypoint(m,a1,a4,a2);
}
/* DEZTunnelControl_CircleLarge / _CircleSmall (+ _DoCircle) */
static S3kResult tunnel_circle(S3kMemory *m,uint32_t a1,uint32_t a4,unsigned shift) {
    uint8_t *p=RAM(m,a1),*s=RAM(m,a4);
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, jsr GetSineCosine */
    int16_t d0,d1;TRY(sincos(m,s[T_ANGLE],&d0,&d1));
    if (shift==1u) cpu_time(8,8,10);                                                /* TONGARA-EXTRAS: 68000 time: asr.w, asr.w, bra.s */
    else cpu_time(10,10);                                                           /* TONGARA-EXTRAS: 68000 time: asr.w, asr.w */
    d0=asr16(d0,shift);d1=asr16(d1,shift);
    uint16_t x=(uint16_t)(d0+(int16_t)g16(p,XSUB)),d2=(uint16_t)(x-g16(p,X));
    p16(p,X,x);p16(p,XVEL,(uint16_t)(d2<<8));
    uint16_t y=(uint16_t)(d1+(int16_t)g16(p,YSUB));d2=(uint16_t)(y-g16(p,Y));
    p16(p,Y,y);p16(p,YVEL,(uint16_t)(d2<<8));
    uint32_t a2=s3k_be32(s+T_WAYPOINT);uint16_t w4,w5;TRY(rom16(m,a2,&w4));TRY(rom16(m,a2+2u,&w5));a2+=4u;
    cpu_time(12,4,12,12,22,12,12,4,12,12,22,12,16,8,8,12,(uint8_t)w5==s[T_ANGLE]?8:10);/* TONGARA-EXTRAS: 68000 time: DEZTunnelControl_DoCircle: add.w to cmp.b, bne.s */
    if ((uint8_t)w5==s[T_ANGLE]) cpu_time(12,16,10);                                /* TONGARA-EXTRAS: 68000 time: move.b, move.l, bra.w */
    else cpu_time(16,16);                                                           /* TONGARA-EXTRAS: 68000 time: loc_486BE: add.b, rts */
    if ((uint8_t)w5==s[T_ANGLE]) {s[T_ROUTINE]=4;s3k_put32(s+T_WAYPOINT,a2);return tunnel_read_waypoint(m,a1,a4,a2);}
    s[T_ANGLE]=(uint8_t)(s[T_ANGLE]+(uint8_t)w4);                                        /* loc_486BE */
    return S3K_OK;
}
/* DEZTunnelControl_SineDown / _SineUp (+ _DoSine) */
static S3kResult tunnel_sine(S3kMemory *m,uint32_t a1,uint32_t a4,int down) {
    uint8_t *p=RAM(m,a1),*s=RAM(m,a4);
    if (down) cpu_time(16,16,10);                                                   /* TONGARA-EXTRAS: 68000 time: DEZTunnelControl_SineDown: addq.w, move.w, bra.s */
    else cpu_time(16,16);                                                           /* TONGARA-EXTRAS: 68000 time: DEZTunnelControl_SineUp: subq.w, move.w */
    cpu_time(16,12,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: DEZTunnelControl_DoSine: move.b, move.b, move.b, jsr GetSineCosine */
    if (down) {p16(p,Y,(uint16_t)(g16(p,Y)+3u));p16(p,YVEL,0x300);}
    else {p16(p,Y,(uint16_t)(g16(p,Y)-3u));p16(p,YVEL,(uint16_t)-0x300);}
    p[ANGLE]=0xff;p[FLIPANGLE]=s[T_ANGLE];
    int16_t d0,d1;TRY(sincos(m,s[T_ANGLE],&d0,&d1));
    d0=asr16(d0,1);
    uint16_t x=(uint16_t)(d0+(int16_t)g16(p,XSUB)),d2=(uint16_t)(x-g16(p,X));
    p16(p,X,x);p16(p,XVEL,(uint16_t)(d2<<8));
    uint32_t a2=s3k_be32(s+T_WAYPOINT);uint16_t w4,w5;TRY(rom16(m,a2,&w4));TRY(rom16(m,a2+2u,&w5));a2+=4u;
    cpu_time(8,10,12,4,12,12,22,12,16,8,8,12,(uint8_t)w5==s[T_ANGLE]?8:10);         /* TONGARA-EXTRAS: 68000 time: asr.w to cmp.b, bne.s */
    if ((uint8_t)w5==s[T_ANGLE]) cpu_time(12,16,16,10);                             /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, bra.w */
    else cpu_time(16,16);                                                           /* TONGARA-EXTRAS: 68000 time: loc_48726: add.b, rts */
    if ((uint8_t)w5==s[T_ANGLE]) {
        s[T_ROUTINE]=4;p16(p,ANGLE,0);s3k_put32(s+T_WAYPOINT,a2);return tunnel_read_waypoint(m,a1,a4,a2);
    }
    s[T_ANGLE]=(uint8_t)(s[T_ANGLE]+(uint8_t)w4);                                        /* loc_48726 */
    return S3K_OK;
}
/* sub_48518: dispatch on the slot routine */
static S3kResult tunnel_slot(S3kMemory *m,uint32_t a0,uint32_t a4,uint32_t a1) {
    uint8_t r=RAM(m,a4)[T_ROUTINE];
    cpu_time(4,8,14,14);                                                            /* TONGARA-EXTRAS: 68000 time: sub_48518: moveq, move.b, move.w, jmp */
    if (r==0) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: DEZTunnelControl_Done: rts */
    if (r==0) return S3K_OK;                                                             /* DEZTunnelControl_Done */
    if (r>12u || (r&1u) || !valid_obj(a1)) return S3K_UNMAPPED;
    switch (r) {
    case 2:return tunnel_setup(m,a0,a1,a4);
    case 4:return tunnel_normal(m,a1,a4);
    case 6:return tunnel_circle(m,a1,a4,1);
    case 8:return tunnel_circle(m,a1,a4,2);
    case 10:return tunnel_sine(m,a1,a4,1);
    default:return tunnel_sine(m,a1,a4,0);
    }
}
static S3kResult tunnel_control(S3kMemory *m,uint32_t a,uint32_t code) {
    uint8_t *o=RAM(m,a);
    if (code==DB_Obj_DEZTunnelControl) {
        o[0x31]=0xa;o[0x39]=0xa;
        uint32_t a1;S3kResult r;
        cpu_time(16,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.b, jsr AllocateObjectAfterCurrent */
        int got=allocate(m,a,&a1,&r);
        cpu_time(got?12:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.w */
        if (got) {
            cpu_time(20,20,20,12,16);                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, move.b */
            uint8_t *q=RAM(m,a1);
            s3k_put32(q,DB_Obj_DEZTransRingSpawner);p16(q,X,g16(o,X));p16(q,Y,g16(o,Y));
            p16(o,O2E,(uint16_t)a1);o[0x40]=2;
        }
        TRY(r);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_484E2: move.l */
        s3k_put32(o,DB_Obj_DEZTunnelControl_Main);code=DB_Obj_DEZTunnelControl_Main;       /* loc_484E2 */
    }
    if (code!=DB_Obj_DEZTunnelControl_Main) return S3K_UNMAPPED;
    cpu_time(8,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: Obj_DEZTunnelControl_Main: lea, lea, bsr.s sub_48518 */
    TRY(tunnel_slot(m,a,a+0x30u,S3K_RAM_PLAYER_1));
    cpu_time(8,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, bsr.s sub_48518 */
    TRY(tunnel_slot(m,a,a+0x38u,S3K_RAM_PLAYER_2));
    cpu_time(12,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: movea.w, lea, bsr.s sub_48518 */
    TRY(tunnel_slot(m,a,a+0x40u,sext(g16(o,O2E))));
    cpu_time(12,12,(uint8_t)(o[O30]+o[O38])?8:10);                                  /* TONGARA-EXTRAS: 68000 time: move.b, add.b, beq.s */
    if ((uint8_t)(o[O30]+o[O38])) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(12);                                                              /* TONGARA-EXTRAS: 68000 time: loc_48512: jmp Delete_Sprite_If_Not_In_Range */
    if ((uint8_t)(o[O30]+o[O38])==0) return s3k_delete_sprite_if_not_in_range(m,a);      /* loc_48512 */
    return S3K_OK;
}

/* ======================= Transporter Ring Spawner / Transporter Ring ======= */
static S3kResult trans_ring_spawner(S3kMemory *m,uint32_t a,uint32_t code,Host *h) {
    uint8_t *o=RAM(m,a);
    if (code==DB_Obj_DEZTransRingSpawner) cpu_time(16,20);                          /* TONGARA-EXTRAS: 68000 time: move.w, move.l */
    if (code==DB_Obj_DEZTransRingSpawner) {p16(o,O30,7);s3k_put32(o,DB_Obj_DEZTransRingSpawner_Main);code=DB_Obj_DEZTransRingSpawner_Main;}
    if (code!=DB_Obj_DEZTransRingSpawner_Main) return S3K_UNMAPPED;
    uint16_t t=(uint16_t)(g16(o,O30)-1u);p16(o,O30,t);
    cpu_time(16,(t&0x8000u)?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_DEZTransRingSpawner_Main: subq.w, bpl.w */
    if (t&0x8000u) {                                                                     /* bpl.w loc_48896 */
        p16(o,O30,1);
        uint32_t a1;S3kResult r;
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jsr AllocateObjectAfterCurrent */
        int got=allocate(m,a,&a1,&r);
        cpu_time(got?12:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.w */
        if (got) {
            cpu_time(20,20,20,24,16,20,16,16,16,16,o[ANGLE]==0xffu?8:10);           /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.l, move.w, ori.b, move.b, move.b, move.w, cmpi.b, bne.s */
            uint8_t *q=RAM(m,a1);
            s3k_put32(q,DB_Obj_DEZTransRing);p16(q,X,g16(o,X));p16(q,Y,g16(o,Y));
            s3k_put32(q+MAP,DB_Map_DEZTransRings);p16(q,ART,(uint16_t)(0x2000u|(0x34du+0x38u)));
            q[RENDER]|=4u;q[WIDTH]=0x10;q[HEIGHT]=0x10;p16(q,PRIORITY,0x80);
            if (o[ANGLE]==0xffu) {
                uint8_t d1=o[FLIPANGLE];p16(q,PRIORITY,0);
                cpu_time(12,16,4,4,((uint8_t)(d1+d1)&0x80u)?8:10);                  /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.b, add.b, bpl.s */
                if ((uint8_t)(d1+d1)&0x80u) cpu_time(20,16);                        /* TONGARA-EXTRAS: 68000 time: bset, move.w */
                cpu_time(4,14,8,4,12,10);                                           /* TONGARA-EXTRAS: 68000 time: DEZTransRing_SineAnim: addq.b, lsr.b, andi.b, addq.b, move.b, bra.s */
                if ((uint8_t)(d1+d1)&0x80u) {q[STATUS]|=1u;p16(q,PRIORITY,0x80);}       /* add.b d0,d0 / bpl DEZTransRing_SineAnim */
                d1=(uint8_t)(d1+8u);d1=(uint8_t)(d1>>4);d1&=7u;d1=(uint8_t)(d1+8u);
                q[ANIM]=d1;
            } else {                                                                     /* DEZTransRing_NormalAnim */
                cpu_time(12,12,20);                                                 /* TONGARA-EXTRAS: 68000 time: DEZTransRing_NormalAnim: move.w, move.w, jsr GetArcTan */
                uint16_t angle;TRY(s3k_arctan(&m->rom,g16(o,XVEL),g16(o,YVEL),&angle));
                cpu_time(4,14,8,12);                                                /* TONGARA-EXTRAS: 68000 time: addq.b, lsr.b, andi.b, move.b */
                uint8_t d0=(uint8_t)angle;d0=(uint8_t)(d0+8u);d0=(uint8_t)(d0>>4);d0&=7u;
                q[ANIM]=d0;
            }
        }
        TRY(r);
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_4888E: moveq, jsr Play_SFX */
        TRY(sfx(m,h,SFX_LIGHT_TUNNEL));                                                  /* loc_4888E */
    }
    cpu_time(12,o[P_OBJCTRL]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_48896: tst.b, beq.s */
    if (o[P_OBJCTRL]) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(12);                                                              /* TONGARA-EXTRAS: 68000 time: loc_4889E: jmp Delete_Current_Sprite */
    if (o[P_OBJCTRL]) return S3K_OK;                                                     /* loc_48896: tst.b object_control(a0) */
    return s3k_delete_sprite(m,a);                                                       /* loc_4889E */
}
static S3kResult trans_ring(S3kMemory *m,uint32_t a) {
    uint8_t *o=RAM(m,a);
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: Obj_DEZTransRing: lea, jsr Animate_Sprite */
    TRY(s3k_animate_sprite(&m->rom,(S3kObject *)(void *)o,DB_Ani_DEZTransRings,0));
    cpu_time(12,o[ROUTINE]?8:10,12);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s, jmp Delete_Current_Sprite or Draw_Sprite */
    if (o[ROUTINE]) return s3k_delete_sprite(m,a);
    return s3k_draw_sprite(m,a);                                                         /* loc_488BC */
}

/* ======================= Spikebonker ======================================= */
/* Obj_Wait: source $2E signed countdown, $34 callback on expiry (callbacks are the routines below) */
static S3kResult callback(S3kMemory *m,uint32_t a,uint32_t target,Host *h);
static S3kResult obj_wait(S3kMemory *m,uint32_t a,Host *h) {
    uint8_t *o=RAM(m,a);
    uint16_t t=(uint16_t)(g16(o,O2E)-1u);p16(o,O2E,t);
    cpu_time(16,(t&0x8000u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: Obj_Wait: subq.w, bmi.s */
    if (t&0x8000u) cpu_time(16,8);                                                  /* TONGARA-EXTRAS: 68000 time: movea.l, jmp */
    else cpu_time(16);                                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (t&0x8000u) return callback(m,a,s3k_be32(o+O34),h);                               /* bmi loc_84892 */
    return S3K_OK;
}
static S3kResult create_child1(S3kMemory *m,uint32_t a,uint32_t table) {
    unsigned created;return s3k_create_child1_normal(m,a,&table,&created);
}
static S3kResult set_attributes(S3kMemory *m,uint32_t a,uint32_t table,unsigned entry) {
    return s3k_set_up_obj_attributes(m,a,&table,entry);
}
static S3kResult spikebonker(S3kMemory *m,uint32_t a,uint32_t code,Host *h) {
    uint8_t *o=RAM(m,a);
    if (code==DB_Obj_Spikebonker) cpu_time(20);                                     /* TONGARA-EXTRAS: 68000 time: jsr Obj_WaitOffscreen */
    if (code==DB_Obj_Spikebonker) return s3k_obj_wait_offscreen(m,a,DB_Obj_Spikebonker+6u);   /* jsr Obj_WaitOffscreen */
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr Spikebonker_Index */
    switch (o[ROUTINE]) {
    case 0: {                                                                            /* loc_91A0C */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(set_attributes(m,a,DB_ObjDat_Spikebonker,1));
        cpu_time(8,16,(o[RENDER]&1u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
        if (o[RENDER]&1u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,4,12,4,4,12,4,4,12,24,8,20);                                    /* TONGARA-EXTRAS: 68000 time: move.w to jsr CreateChild1_Normal */
        p16(o,XVEL,(o[RENDER]&1u)?0x80:(uint16_t)-0x80);
        uint16_t d0=o[SUBTYPE],d1=d0;
        p16(o,O2E,(uint16_t)(d0-1u));
        d1=(uint16_t)(d1+d1);d1=(uint16_t)(d1-1u);p16(o,O3A,d1);
        s3k_put32(o+O34,DB_loc_91AB0);
        TRY(create_child1(m,a,DB_ChildObjDat_91C2C));
        cpu_time(8,12,12,16,20,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, bclr, rts */
        p16(o,O3E,0x40);p16(o,YVEL,0x40);p16(o,O40,4);o[O38]&=0xfeu;
        break;
    }
    case 2: {                                                                            /* loc_91A6A */
        uint16_t d0,d1,d2,d3;
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Find_OtherObject */
        find_other(m,a,S3K_RAM_PLAYER_1,&d0,&d1,&d2,&d3);
        cpu_time(8,d2<0x60u?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (d2<0x60u) {
            cpu_time(16,(o[RENDER]&1u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if (o[RENDER]&1u) cpu_time(4);                                          /* TONGARA-EXTRAS: 68000 time: subq.w */
            if (o[RENDER]&1u) d0=(uint16_t)(d0-2u);
            cpu_time(4,d0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
            if (!d0) {                                                                   /* loc_91A9A */
                cpu_time(16,20,4,20);                                               /* TONGARA-EXTRAS: 68000 time: move.b, bset, moveq, jsr Play_SFX */
                o[ROUTINE]=4;o[O38]|=8u;TRY(sfx(m,h,SFX_BOUNCY));
                cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
                break;
            }
        }
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        int turned;TRY(s3k_swing(m,a,0,&turned));                                        /* loc_91A88 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(m,a);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(obj_wait(m,a,h));
        break;
    }
    case 4:                                                                              /* loc_91AC2 */
        cpu_time(16,(o[O38]&8u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (!(o[O38]&8u)) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(o[O38]&8u)) o[ROUTINE]=2;
        break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
    return s3k_sprite_check_delete(m,a,0,1,0);                                           /* Sprite_CheckDeleteTouch */
}
/* the extending arm piece: loc_91AD2 / loc_91AEC / loc_91B3E / loc_91B70 */
static S3kResult spikebonker_child(S3kMemory *m,uint32_t a,uint32_t code,Host *h) {
    uint8_t *o=RAM(m,a),buf[0x4a];
    if (code==DB_loc_91AD2) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(set_attributes(m,a,DB_word_91C26,3));
        cpu_time(20,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, lea, jmp CreateChild1_Normal */
        s3k_put32(o,DB_loc_91AEC);
        return create_child1(m,a,DB_ChildObjDat_91C34);
    }
    if (code==DB_loc_91AEC) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,a));
        uint32_t a1=sext(g16(o,O44));const uint8_t *q=view(m,a1,buf);
        uint8_t d0=q[O3C];
        cpu_time(12,12,d0?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: movea.w, move.b, bne.s */
        if (!d0) {
            const uint8_t *pp=view(m,sext(g16(o,PARENT3)),buf);
            cpu_time(12,16,(pp[O38]&8u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
            if (pp[O38]&8u) {                                                            /* loc_91B14 */
                cpu_time(20,4,16,(o[RENDER]&1u)?8:10);                              /* TONGARA-EXTRAS: 68000 time: move.l, moveq, btst, beq.s */
                if (o[RENDER]&1u) cpu_time(4);                                      /* TONGARA-EXTRAS: 68000 time: neg.w */
                cpu_time(12,16,24,12);                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.l, jmp Child_CheckParent */
                s3k_put32(o,DB_loc_91B3E);
                p16(o,XVEL,(o[RENDER]&1u)?4:(uint16_t)-4);
                p16(o,O2E,0x1f);s3k_put32(o+O34,DB_loc_91B68);
                return child_check_parent(m,a);
            }
        }
        cpu_time(4,12,12);                                                          /* TONGARA-EXTRAS: 68000 time: subq.b, move.b, jmp Child_CheckParent */
        d0=(uint8_t)(d0-8u);wr8(m,a1,O3C,d0);                                            /* loc_91B08 */
        return child_check_parent(m,a);
    }
    if (code==DB_loc_91B3E) {
        cpu_time(12,12,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, jsr Obj_Wait */
        p16(o,X,(uint16_t)(g16(o,X)+g16(o,XVEL)));
        TRY(obj_wait(m,a,h));                                                            /* jsr Obj_Wait */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_CheckParent */
        return child_check_parent(m,a);
    }
    if (code==DB_loc_91B70) {
        uint32_t a1=sext(g16(o,O44));const uint8_t *q=view(m,a1,buf);
        uint8_t d0=q[O3C];
        cpu_time(12,12,8,d0==0x80u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: movea.w, move.b, cmpi.b, beq.s */
        if (d0==0x80u) cpu_time(20,16,16,24,12);                                    /* TONGARA-EXTRAS: 68000 time: move.l, neg.w, move.w, move.l, jmp Child_CheckParent */
        else cpu_time(4,12,12);                                                     /* TONGARA-EXTRAS: 68000 time: subq.b, move.b, jmp Child_CheckParent */
        if (d0==0x80u) {                                                                 /* loc_91B8A */
            s3k_put32(o,DB_loc_91B3E);p16(o,XVEL,(uint16_t)(0u-g16(o,XVEL)));
            p16(o,O2E,0x1f);s3k_put32(o+O34,DB_loc_91B56);
            return child_check_parent(m,a);
        }
        d0=(uint8_t)(d0-8u);wr8(m,a1,O3C,d0);
        return child_check_parent(m,a);
    }
    return S3K_UNMAPPED;
}
/* sub_91BFA: mapping frame from the table at byte_91C0E (pairs: limit, frame) for angle d0 */
static S3kResult ball_frame(S3kMemory *m,uint32_t a,uint8_t d0) {
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
    for (uint32_t d1=0;;d1+=2u) {
        uint8_t limit,frame;TRY(rom8(m,DB_byte_91C0E+d1,&limit));
        cpu_time(12,8,d0<=limit?10:8);                                              /* TONGARA-EXTRAS: 68000 time: lea, cmp.b, bls.s */
        if (d0>limit) cpu_time(4,10);                                               /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
        if (d0<=limit) cpu_time(16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.b, rts */
        if (d0<=limit) {TRY(rom8(m,DB_byte_91C0E+d1+1u,&frame));RAM(m,a)[FRAME]=frame;return S3K_OK;}   /* bls loc_91C08 */
    }
}
/* loc_91BA8: the rotating ball on the arm */
static S3kResult spikebonker_ball(S3kMemory *m,uint32_t a) {
    uint8_t *o=RAM(m,a);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr off_91BBC */
    switch (o[ROUTINE]) {
    case 0: {                                                                            /* loc_91BC0 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(set_attributes(m,a,DB_word_91C26,3));
        cpu_time(12,12,16);                                                         /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, rts */
        uint32_t parent=sext(g16(o,PARENT3));
        if (valid_obj(parent)) p16(RAM(m,parent),O44,(uint16_t)a);                        /* move.w a0,$44(a1) */
        break;
    }
    case 2: {                                                                            /* loc_91BD4 */
        uint8_t d0=o[O3C];
        cpu_time(12,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w sub_91BFA */
        TRY(ball_frame(m,a,d0));
        p16(o,PRIORITY,0x200);
        d0=(uint8_t)(d0+0x40u);
        cpu_time(16,8,(d0&0x80u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, addi.b, bpl.s */
        if (d0&0x80u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jmp MoveSprite_AngleXLookupOffset */
        if (d0&0x80u) p16(o,PRIORITY,0x280);
        TRY(move_sprite_angle_x_lookup_offset(m,a,DB_AngleLookup_1));
        break;
    }
    default:return S3K_UNMAPPED;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite */
    return child_draw_touch_sprite(m,a);
}

/* ======================= Chainspike ======================================== */
/* sub_91E7E: returns 1 when a player is close and the routine was switched (the caller is then abandoned: addq.w #4,sp) */
static S3kResult chainspike_trigger(S3kMemory *m,uint32_t a,int *triggered) {
    uint8_t *o=RAM(m,a);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_91E7E: jsr Find_SonicTails */
    uint16_t d0,d1,d2,d3;uint32_t pl;s3k_find_sonic_tails(m,a,&d0,&d1,&d2,&d3,&pl);
    *triggered=0;
    cpu_time(8,d2>=0x10u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (d2>=0x10u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_91EAE: rts */
    if (d2>=0x10u) return S3K_OK;
    cpu_time(20,16,20,24,24,8,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.l, move.l, addq.w, rts */
    o[O3A]=o[ROUTINE];o[ROUTINE]=6;p16(o,ANGLE,g16(o,O2E));
    s3k_put32(o+O30,DB_byte_91F06);s3k_put32(o+O34,DB_loc_91D12);
    *triggered=1;return S3K_OK;
}
static S3kResult animate_callback(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)counter;return callback(m,*address,code,(Host *)user);
}
static S3kResult chainspike(S3kMemory *m,uint32_t a,uint32_t code,Host *h) {
    uint8_t *o=RAM(m,a);
    if (code==DB_Obj_Chainspike) cpu_time(20);                                      /* TONGARA-EXTRAS: 68000 time: jsr Obj_WaitOffscreen */
    if (code==DB_Obj_Chainspike) return s3k_obj_wait_offscreen(m,a,DB_Obj_Chainspike+6u);
    int triggered;
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr Chainspike_Index */
    switch (o[ROUTINE]) {
    case 0: {                                                                            /* loc_91C62 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(set_attributes(m,a,DB_ObjDat_Chainspike,1));
        cpu_time(8,8,16,(o[RENDER]&1u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, btst, beq.s */
        if (o[RENDER]&1u) cpu_time(4,4);                                            /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
        cpu_time(12,12,24,8,12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_91C80: move.w, move.w, move.l, lea, jmp CreateChild1_Normal */
        uint16_t d0=(uint16_t)-0x1200,d1=0x180;
        if (o[RENDER]&1u) {d0=(uint16_t)(0u-d0);d1=(uint16_t)(0u-d1);}
        p16(o,O3E,d0);p16(o,O3C,d1);s3k_put32(o+O34,DB_loc_91CA6);
        TRY(create_child1(m,a,DB_ChildObjDat_91EEC));
        break;
    }
    case 2:                                                                              /* loc_91C9A */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_91E7E */
        TRY(chainspike_trigger(m,a,&triggered));
        if (!triggered) cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        if (!triggered) TRY(obj_wait(m,a,h));
        break;
    case 4: {                                                                            /* loc_91CC2 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_91E7E */
        TRY(chainspike_trigger(m,a,&triggered));
        if (triggered) break;
        uint16_t d0=g16(o,XVEL),d2=0xc,d1=g16(o,O40);
        cpu_time(12,4,12,(d1&0x8000u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, moveq, move.w, bmi.s */
        if (!(d1&0x8000u)) cpu_time(4);                                             /* TONGARA-EXTRAS: 68000 time: neg.w */
        if (!(d1&0x8000u)) d2=(uint16_t)(0u-d2);
        d1=(uint16_t)(d1+d2);p16(o,O40,d1);d0=(uint16_t)(d0+d1);
        cpu_time(4,12,4,(d0&0x8000u)?6:4,12,(g16(o,O3E)&0x8000u)?8:10);             /* TONGARA-EXTRAS: 68000 time: loc_91CD6: add.w, move.w, add.w, smi, tst.w, bpl.s */
        if (g16(o,O3E)&0x8000u) cpu_time(4);                                        /* TONGARA-EXTRAS: 68000 time: not.b */
        uint8_t stop=(d0&0x8000u)?0xffu:0u;                                              /* smi d2 */
        if (g16(o,O3E)&0x8000u) stop=(uint8_t)~stop;
        cpu_time(4,stop?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: loc_91CE8: tst.b, bne.s */
        if (!stop) cpu_time(12,12);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, jmp MoveSprite2 */
        else cpu_time(16,16,16,16,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_91CF6: move.b, move.w, neg.w, neg.w, rts */
        if (!stop) {p16(o,XVEL,d0);move2(m,a);break;}                                     /* loc_91CE8 */
        o[ROUTINE]=2;p16(o,O2E,(2u*60u)-1u);                                             /* loc_91CF6 */
        p16(o,O3E,(uint16_t)(0u-g16(o,O3E)));p16(o,O3C,(uint16_t)(0u-g16(o,O3C)));
        break;
    }
    case 6: {                                                                            /* loc_91D0C: Animate_RawGetFaster */
        uint32_t aa=a;uint16_t counter=0;int changed;
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawGetFaster */
        TRY(s3k_animate_raw_get_faster(m,&aa,&counter,animate_callback,h,&changed));
        break;
    }
    case 8:                                                                              /* loc_91D20 */
        cpu_time(16,(o[O38]&2u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (!(o[O38]&2u)) cpu_time(16,16);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_91D34: rts */
        if (!(o[O38]&2u)) {o[ROUTINE]=0xa;o[O39]=0x1f;}
        break;
    case 10:                                                                             /* loc_91D36 */
        o[O39]=(uint8_t)(o[O39]-1u);
        cpu_time(16,(o[O39]&0x80u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
        if (o[O39]&0x80u) cpu_time(20,20,24);                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_91D50: rts */
        if (!(o[O39]&0x80u)) break;                                                      /* bpl locret_91D50 */
        o[ROUTINE]=o[O3A];p16(o,O2E,g16(o,ANGLE));s3k_put32(o+O34,DB_loc_91CA6);
        break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
    return s3k_sprite_check_delete(m,a,0,1,0);
}
/* sub_91EB0: spike frame from the distance travelled; d0 = the new y_pos */
static void spike_frame(S3kMemory *m,uint32_t a,uint16_t d0) {
    uint8_t *o=RAM(m,a);
    uint16_t d1=(uint16_t)(g16(o,O3A)-d0);
    cpu_time(12,4,(d1&0x8000u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: sub_91EB0: move.w, sub.w, bpl.s */
    if (d1&0x8000u) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(4,4,4);                                                                /* TONGARA-EXTRAS: 68000 time: loc_91EBA: moveq, moveq, moveq */
    if (d1&0x8000u) d1=(uint16_t)(0u-d1);
    uint16_t d2=0,d4=3;
    for (;;) {
        d2=(uint16_t)(d2+0x18u);
        cpu_time(4,4,d1<=d2?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_91EC0: add.w, cmp.w, bls.s */
        if (d1<=d2) break;                                                               /* bls loc_91ECC */
        cpu_time(d4?10:14);                                                         /* TONGARA-EXTRAS: 68000 time: dbf */
        if (!d4) cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: moveq */
        if (d4--==0) {d4=0;break;}                                                       /* dbf d4 / moveq #0,d4 */
    }
    cpu_time(22,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_91ECC: move.b, rts */
    uint8_t frame=0;(void)s3k_read8(m,DB_RawAni_91ED4+d4,&frame);
    o[FRAME]=frame;
}
/* loc_91E46 (callback and branch target) */
static void spike_bounce(S3kMemory *m,uint32_t a) {
    uint8_t *o=RAM(m,a);
    cpu_time(16,12,10,4,12,16);                                                     /* TONGARA-EXTRAS: 68000 time: loc_91E46: move.w, move.w, asr.w, neg.w, move.w, rts */
    p16(o,O2E,0x5f);p16(o,YVEL,(uint16_t)(0u-(uint16_t)asr16((int16_t)g16(o,YVEL),2)));
}
/* loc_91D52: moving spike head child */
static S3kResult chainspike_spike(S3kMemory *m,uint32_t a,Host *h) {
    uint8_t *o=RAM(m,a),buf[0x4a];
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr off_91D66 */
    switch (o[ROUTINE]) {
    case 0:                                                                              /* loc_91D6C */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(set_attributes(m,a,DB_word_91EE6,3));
        cpu_time(24,12,o[SUBTYPE]?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.l, tst.b, beq.s */
        if (o[SUBTYPE]) cpu_time(20);                                               /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_91D8A: rts */
        s3k_put32(o+O34,DB_loc_91E46);
        if (o[SUBTYPE]) o[RENDER]|=2u;
        break;
    case 2: {                                                                            /* loc_91D8C */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
        refresh_child_position(m,a);
        uint32_t pa=sext(g16(o,PARENT3));const uint8_t *p=view(m,pa,buf);
        cpu_time(12,16,(p[O38]&2u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
        if (!(p[O38]&2u)) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_91DE0: rts */
        if (!(p[O38]&2u)) break;
        cpu_time(16,(p[RENDER]&2u)?6:4,12,o[SUBTYPE]?8:10);                         /* TONGARA-EXTRAS: 68000 time: btst, sne, tst.b, beq.s */
        if (o[SUBTYPE]) cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: not.b */
        uint8_t d0=(p[RENDER]&2u)?0xffu:0u;
        if (o[SUBTYPE]) d0=(uint8_t)~d0;
        cpu_time(4,d0?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: loc_91DAE: tst.b, bne.s */
        if (d0) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_91DE0: rts */
        if (d0) break;
        cpu_time(16,16,16,4,16,(p[RENDER]&2u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, moveq, btst, beq.s */
        if (p[RENDER]&2u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,20,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_91DD0: move.w, move.w, move.w, rts */
        o[ROUTINE]=4;o[COLFLAGS]=0x18;o[COLPROP]=0xff;
        uint16_t v=8;
        if (p[RENDER]&2u) v=(uint16_t)(0u-v);
        p16(o,YVEL,v);p16(o,O3A,g16(o,Y));p16(o,O2E,0x17);
        break;
    }
    case 4: {                                                                            /* loc_91DE2 */
        cpu_time(12,12,12,18);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, bsr.w sub_91EB0 */
        uint16_t y=(uint16_t)(g16(o,Y)+g16(o,YVEL));p16(o,Y,y);
        spike_frame(m,a,y);
        cpu_time(12,y==g16(o,O3A)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmp.w, beq.s */
        if (y==g16(o,O3A)) {                                                             /* loc_91E22 */
            cpu_time(16,16,16,12,20,16);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, movea.w, bclr, rts */
            o[ROUTINE]=2;o[COLFLAGS]=0x98;o[FRAME]=2;
            wr8(m,sext(g16(o,PARENT3)),O38,(uint8_t)(view(m,sext(g16(o,PARENT3)),buf)[O38]&0xfdu));
            break;
        }
        cpu_time(16,(o[RENDER]&2u)?6:4,12,(g16(o,YVEL)&0x8000u)?10:8);              /* TONGARA-EXTRAS: 68000 time: btst, sne, tst.w, bmi.s */
        if (!(g16(o,YVEL)&0x8000u)) cpu_time(4);                                    /* TONGARA-EXTRAS: 68000 time: not.b */
        uint8_t d0=(o[RENDER]&2u)?0xffu:0u;
        if (!(g16(o,YVEL)&0x8000u)) d0=(uint8_t)~d0;
        cpu_time(4,d0?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_91E08: tst.b, beq.s */
        if (d0) {
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
            int16_t d1;uint8_t angle;TRY(s3k_object_floor_distance(m,a,0,0,&d1,&angle));
            cpu_time(4,d1<0?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
            if (d1>=0) cpu_time(12,o[COLFLAGS]?8:10);                               /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
            if (d1>=0 && !o[COLFLAGS]) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: loc_91E40: move.b */
            if (d1<0) {spike_bounce(m,a);break;}                                         /* bmi loc_91E46 */
            if (!o[COLFLAGS]) {o[COLFLAGS]=0x18;spike_bounce(m,a);break;}                /* loc_91E40 */
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_91E1C: jmp Obj_Wait */
        TRY(obj_wait(m,a,h));                                                            /* loc_91E1C */
        break;
    }
    default:return S3K_UNMAPPED;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite */
    return child_draw_touch_sprite(m,a);
}
/* loc_91E5A / loc_91E72: side collision sensors */
static S3kResult chainspike_side(S3kMemory *m,uint32_t a,uint32_t code) {
    uint8_t *o=RAM(m,a);
    if (code==DB_loc_91E5A) cpu_time(16,16,16,20);                                  /* TONGARA-EXTRAS: 68000 time: loc_91E5A: move.b, move.b, move.b, move.l */
    if (code==DB_loc_91E5A) {o[COLFLAGS]=0x98;o[WIDTH]=8;o[HEIGHT]=8;s3k_put32(o,DB_loc_91E72);}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_91E72: jsr Refresh_ChildPosition */
    refresh_child_position(m,a);                                                         /* loc_91E72 */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_AddToTouchList */
    return child_add_to_touch_list(m,a);
}
/* Obj_Wait callbacks */
static S3kResult callback(S3kMemory *m,uint32_t a,uint32_t target,Host *h) {
    uint8_t *o=RAM(m,a),buf[0x4a];
    switch (target) {
    case DB_loc_91AB0:                                                                   /* Spikebonker turns round */
        cpu_time(16,20,20,16);                                                      /* TONGARA-EXTRAS: 68000 time: neg.w, bchg, move.w, rts */
        p16(o,XVEL,(uint16_t)(0u-g16(o,XVEL)));o[RENDER]^=1u;p16(o,O2E,g16(o,O3A));return S3K_OK;
    case DB_loc_91B68:
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, rts */
        s3k_put32(o,DB_loc_91B70);return S3K_OK;
    case DB_loc_91B56: {
        cpu_time(20,12,20,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, movea.w, bclr, rts */
        s3k_put32(o,DB_loc_91AEC);
        uint32_t pa=sext(g16(o,PARENT3));wr8(m,pa,O38,(uint8_t)(view(m,pa,buf)[O38]&0xf7u));return S3K_OK;
    }
    case DB_loc_91CA6:                                                                   /* Chainspike launches */
        cpu_time(16,20,20,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_91CA6: move.b, move.w, move.w, moveq, jsr Play_SFX */
        o[ROUTINE]=4;p16(o,XVEL,g16(o,O3E));p16(o,O40,g16(o,O3C));TRY(sfx(m,h,SFX_TUNNEL_BOOSTER));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case DB_loc_91D12:
        cpu_time(16,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_91D12: move.b, bset, rts */
        o[ROUTINE]=8;o[O38]|=2u;return S3K_OK;
    case DB_loc_91E46:spike_bounce(m,a);return S3K_OK;
    default:return S3K_UNMAPPED;
    }
}

S3kResult s3k_dez_db_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    switch (code) {
    case DB_Obj_DEZEnergyBridge:case DB_loc_47E62:case DB_loc_47E8C:
    case DB_Obj_DEZEnergyBridgeCurved:case DB_loc_47F2C:case DB_loc_47F56:
    case DB_Obj_DEZRetractingSpring:case DB_loc_480D4:
    case DB_Obj_DEZTunnelLauncher:case DB_Obj_DEZTunnelLauncher_Main:case DB_Obj_DEZTunnelLauncher_Countdown:
    case DB_Obj_DEZTunnelControl:case DB_Obj_DEZTunnelControl_Main:
    case DB_Obj_DEZTransRingSpawner:case DB_Obj_DEZTransRingSpawner_Main:case DB_Obj_DEZTransRing:
    case DB_Obj_Spikebonker:case DB_Obj_Spikebonker+6u:case DB_loc_91AD2:case DB_loc_91AEC:case DB_loc_91B3E:case DB_loc_91B70:case DB_loc_91BA8:
    case DB_Obj_Chainspike:case DB_Obj_Chainspike+6u:case DB_loc_91D52:case DB_loc_91E5A:case DB_loc_91E72:
        *handled=1;break;
    default:*handled=0;return S3K_OK;
    }
    if (!valid_obj(a)) return S3K_UNMAPPED;
    Host host={bus,user},*h=&host;
    switch (code) {
    case DB_Obj_DEZEnergyBridge:case DB_loc_47E62:case DB_loc_47E8C:
    case DB_Obj_DEZEnergyBridgeCurved:case DB_loc_47F2C:case DB_loc_47F56:return energy_bridge(m,a,code,h);
    case DB_Obj_DEZRetractingSpring:case DB_loc_480D4:return retracting_spring(m,a,code,h);
    case DB_Obj_DEZTunnelLauncher:case DB_Obj_DEZTunnelLauncher_Main:case DB_Obj_DEZTunnelLauncher_Countdown:return tunnel_launcher(m,a,code,h);
    case DB_Obj_DEZTunnelControl:case DB_Obj_DEZTunnelControl_Main:return tunnel_control(m,a,code);
    case DB_Obj_DEZTransRingSpawner:case DB_Obj_DEZTransRingSpawner_Main:return trans_ring_spawner(m,a,code,h);
    case DB_Obj_DEZTransRing:return trans_ring(m,a);
    case DB_Obj_Spikebonker:case DB_Obj_Spikebonker+6u:return spikebonker(m,a,code,h);
    case DB_loc_91AD2:case DB_loc_91AEC:case DB_loc_91B3E:case DB_loc_91B70:return spikebonker_child(m,a,code,h);
    case DB_loc_91BA8:return spikebonker_ball(m,a);
    case DB_Obj_Chainspike:case DB_Obj_Chainspike+6u:return chainspike(m,a,code,h);
    case DB_loc_91D52:return chainspike_spike(m,a,h);
    default:return chainspike_side(m,a,code);
    }
}
