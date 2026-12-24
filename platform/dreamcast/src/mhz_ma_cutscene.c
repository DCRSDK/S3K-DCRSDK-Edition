/* MHZ Knuckles cutscene objects (sonic3k.asm 129840-130600, CutsceneKnux_MHZ1 .. loc_633D6):
   CutsceneKnux_MHZ1 / _MHZ2, Obj_MHZ1CutsceneKnuckles, Obj_MHZ1CutsceneButton, their children and the
   shared helpers sub_65DD6 / sub_65DEC / sub_65E4C / sub_65E62 / sub_65E72 / sub_65EB4.
   Object code is keyed by the ROM address of the object's code pointer. Callbacks ($34) go through run(),
   which is also the S3kObjectRoutineCall handed to Obj_Wait / Animate_Raw / Animate_RawNoSSTMultiDelay. */
#include "s3k_mhz_ma.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_badniks.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
#define PA(w) (0xffff0000u|(uint16_t)(w))
#define SFX_SWITCH 0x5bu          /* sfx_Switch */
#define SFX_LEAFBLOWER 0xdau      /* sfx_LeafBlower */
#define MUS_KNUCKLES 0x1fu        /* mus_Knuckles */
#define STANDING_MASK 0x18u       /* p1_standing|p2_standing */
#define TILES_KNUX_PEER 0x500u    /* ArtTile_MHZKnuxPeer */
#define TILES_KNUX_SWITCH 0x528u  /* ArtTile_MHZKnuxSwitch */
typedef struct{S3kZ80Bus bus;void *user;} Host;
static uint16_t gw(S3kMemory *m,uint32_t a){return s3k_be16(RAM(m,a));}
static void pw(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
static uint32_t gl(S3kMemory *m,uint32_t a){return s3k_be32(RAM(m,a));}
static void pl(S3kMemory *m,uint32_t a,uint32_t v){s3k_put32(RAM(m,a),v);}
static uint8_t gb(S3kMemory *m,uint32_t a){return *RAM(m,a);}
static void pb(S3kMemory *m,uint32_t a,uint8_t v){*RAM(m,a)=v;}
static S3kResult run(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter);

/* ---- leaf routines that have no native counterpart ---------------------------------------------------------- */
static void stop_object(S3kMemory *m,uint32_t a1){
    cpu_time(16,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: Stop_Object: clr.w x3, rts */
    pw(m,a1+24,0);pw(m,a1+26,0);pw(m,a1+28,0);}       /* Stop_Object */
static void set_raw_animation(S3kMemory *m,uint32_t a0,uint32_t table){
    cpu_time(16,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: Set_Raw_Animation: move.l, clr.b, clr.b, rts */
    pl(m,a0+48,table);pb(m,a0+35,0);pb(m,a0+36,0);}
static void move_sprite(S3kMemory *m,uint32_t a0,int two){
    S3kObject *o=(S3kObject*)RAM(m,a0);if(two)s3k_move_sprite2(o);else s3k_move_sprite(o);
}
static void move_sprite_light_gravity(S3kMemory *m,uint32_t a0){                                     /* MoveSprite_LightGravity */
    cpu_time(4,12,4,24,24,12,16,4,24,24,16);                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.w, ext.l, lsl.l, add.l, move.w, add.w, ext.l, lsl.l, add.l, rts */
    pl(m,a0+16,gl(m,a0+16)+(uint32_t)((int32_t)(int16_t)gw(m,a0+24)*256));
    int16_t old=(int16_t)gw(m,a0+26);pw(m,a0+26,(uint16_t)(old+0x20));
    pl(m,a0+20,gl(m,a0+20)+(uint32_t)((int32_t)old*256));
}
static S3kResult play_sfx_continuous(S3kMemory *m,uint8_t sound,Host *h){                            /* Play_SFX_Continuous */
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    vints=gb(m,MA_V_int_run_count+3u);                                              /* TONGARA-EXTRAS: 68000 time: the move.b's read */
    cpu_time(12,8,(vints&0xfu)?10:12);                                              /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.w */
    cpu_time((vints&0xfu)?16:12);                                                   /* TONGARA-EXTRAS: 68000 time: rts, or jmp Play_SFX */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if(vints&0xfu)return S3K_OK;                                                    /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if(gb(m,MA_V_int_run_count+3u)&0xfu)return S3K_OK;
#endif
    return s3k_play_sfx(m,sound,h->bus,h->user);
}
/* Check_InMyRange: table = four signed words (x offset, x size, y offset, y size); *in is d0 */
static S3kResult in_my_range(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t table,int *in){
    uint8_t b[8];for(unsigned i=0;i<8u;i++)TRY(s3k_read8(m,table+i,b+i));
    int16_t d0=(int16_t)(gw(m,a0+16)+s3k_be16(b)),d1=(int16_t)gw(m,a1+16);*in=0;
    cpu_time(12,12,8,4,d1<d0?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: Check_InMyRange: move.w, move.w, add.w, cmp.w, blt.s */
    if(d1<d0)cpu_time(4,16);                                                        /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    if(d1<d0)return S3K_OK;                                                                          /* blt */
    d0=(int16_t)(d0+(int16_t)s3k_be16(b+2));
    cpu_time(8,4,d1>=d0?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bge.s */
    if(d1>=d0)cpu_time(4,16);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    if(d1>=d0)return S3K_OK;                                 /* bge */
    d0=(int16_t)(gw(m,a0+20)+s3k_be16(b+4));d1=(int16_t)gw(m,a1+20);
    cpu_time(12,12,8,4,d1<d0?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, add.w, cmp.w, blt.s */
    if(d1<d0)cpu_time(4,16);                                                        /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    if(d1<d0)return S3K_OK;
    d0=(int16_t)(d0+(int16_t)s3k_be16(b+6));
    cpu_time(8,4,d1>=d0?10:8,4,16);                                                 /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bge.s, moveq, rts */
    if(d1>=d0)return S3K_OK;
    *in=1;return S3K_OK;
}
/* Find_OtherObject: d0 0/2 (other is left/right), d2 |dx|, d3 |dy| */
static void find_other(S3kMemory *m,uint32_t a0,uint32_t a1,uint16_t *d0,uint16_t *d2,uint16_t *d3){
    *d0=0;uint16_t x=(uint16_t)(gw(m,a0+16)-gw(m,a1+16));
    cpu_time(4,4,12,12,(x&0x8000u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: Find_OtherObject: moveq, moveq, move.w, sub.w, bpl.s */
    if(x&0x8000u)cpu_time(4,4);                                                     /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    if(x&0x8000u){x=(uint16_t)(0u-x);*d0=2;}
    *d2=x;uint16_t y=(uint16_t)(gw(m,a0+20)-gw(m,a1+20));
    cpu_time(4,12,12,(y&0x8000u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_84BAE: moveq, move.w, sub.w, bpl.s */
    if(y&0x8000u)cpu_time(4,4);                                                     /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(y&0x8000u)y=(uint16_t)(0u-y);
    *d3=y;
}
static S3kResult solid(S3kMemory *m,uint32_t a0,uint16_t d1,uint16_t d2,uint16_t d3,Host *h){        /* ... jmp SolidObjectFull */
    S3kSolidResult r;return s3k_solid_object_full(m,a0,d1,d2,d3,gw(m,a0+16),0,h->bus,h->user,&r);
}
static S3kResult sub_65DEC(S3kMemory *m,uint32_t a0,Host *h){
    cpu_time(8,8,8,12,12);                                                          /* TONGARA-EXTRAS: 68000 time: sub_65DEC: move.w, move.w, move.w, move.w, jmp SolidObjectFull */
    return solid(m,a0,0x1b,4,5,h);}
static S3kResult sub_65E4C(S3kMemory *m,uint32_t a0,Host *h){
    cpu_time(8,8,8,12,12);                                                          /* TONGARA-EXTRAS: 68000 time: sub_65E4C: move.w, move.w, move.w, move.w, jmp SolidObjectFull */
    return solid(m,a0,0x1b,0x20,0x20,h);}
static S3kResult sub_65DD6(S3kMemory *m){                                                             /* sub_65DD6 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    uint32_t a1;uint16_t c;int found;TRY(s3k_allocate_object(m,&a1,&c,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found)cpu_time(20,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(found){pl(m,a1,MA_Obj_Song_Fade_Transition);pb(m,a1+44,MUS_KNUCKLES);}
    return S3K_OK;
}
/* Player_Load_PLC2 (a1 = player) */
static S3kResult player_load_plc2(S3kMemory *m,uint32_t a1){
    cpu_time(12,4,12,gl(m,a1)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.l, movea.l, tst.l, beq.s */
    if(gl(m,a1))cpu_time(4,12,10,18,16);                                            /* TONGARA-EXTRAS: 68000 time: moveq, move.b, lsl.w, movea.l, jsr (a1) */
    if(gl(m,a1)&&gb(m,a1+56)==2)cpu_time(4,12);                                     /* TONGARA-EXTRAS: 68000 time: Knuckles_Load_PLC: moveq, move.b */
    if(!gl(m,a1))cpu_time(12,16);                                                   /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    if(!gl(m,a1))return S3K_OK;
    S3kResult e=S3K_UNMAPPED;                                                                        /* index past Player_Load_PLC_Index */
    switch(gb(m,a1+56)){
    case 0:e=s3k_sonic_load_plc(m,a1);break;
    case 1:e=s3k_tails_load_plc(m,a1);break;
    case 2:e=s3k_knuckles_load_plc_frame(m,gb(m,a1+34));break;
    }
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    return e;
}
static S3kResult sub_65E72(S3kMemory *m,uint32_t a0,uint32_t a1){                                    /* sub_65E72 */
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    pb(m,a1+32,5);
    cpu_time(16,16,gb(m,a0+35)<0xc?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.b, blo.s */
    if(gb(m,a0+35)<0xc)cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    if(gb(m,a0+35)<0xc)return S3K_OK;
    cpu_time(16,16,20,4);                                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bset, moveq */
    vints=gb(m,MA_V_int_run_count+3u);                                              /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,(vints&2u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(vints&2u)cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,22,20);                                                             /* TONGARA-EXTRAS: 68000 time: add.b, move.b, jsr Player_Load_PLC2 */
    pb(m,a1+46,0x83);pb(m,a1+32,0);pb(m,a1+4,(uint8_t)(gb(m,a1+4)|2u));
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    uint8_t d0=0;if(vints&2u)d0=2;                                                  /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    uint8_t d0=0;if(gb(m,MA_V_int_run_count+3u)&2u)d0=2;
#endif
    d0=(uint8_t)(d0+gb(m,a1+56));uint8_t frame;TRY(s3k_read8(m,MA_RawAni_65EB0+d0,&frame));
    pb(m,a1+34,frame);S3kResult e=player_load_plc2(m,a1);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}
static S3kResult sub_65E62(S3kMemory *m,uint32_t a0){                                                /* sub_65E62 */
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_65E72 */
    TRY(sub_65E72(m,a0,MA_Player_1));
    cpu_time(8,12,gl(m,MA_Player_2)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: lea, tst.l, beq.s */
    if(!gl(m,MA_Player_2))cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
    if(!gl(m,MA_Player_2))return S3K_OK;
    return sub_65E72(m,a0,MA_Player_2);
}
static S3kResult sub_65EB4(S3kMemory *m,uint32_t a0){                                                /* sub_65EB4 */
    uint16_t t=(uint16_t)(gw(m,a0+46)-1u);pw(m,a0+46,t);
    cpu_time(16,(t&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if(!(t&0x8000u))cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(!(t&0x8000u))return S3K_OK;                                                                   /* bpl.s locret */
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr AllocateObject */
    pw(m,a0+46,gw(m,a0+62));
    uint32_t a1;uint16_t c;int found;TRY(s3k_allocate_object(m,&a1,&c,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found)cpu_time(20,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(found){pl(m,a1,MA_loc_63324);pw(m,a1+70,(uint16_t)a0);}
    return S3K_OK;
}
/* loc_62422: scene end (restores palette line 2, monitor PLC, music) */
static S3kResult end_scene(S3kMemory *m,uint32_t a0){
    cpu_time(8,8,4);                                                                /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    for(unsigned i=0;i<8u;i++)cpu_time(20,i<7u?10:14);                              /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    for(unsigned i=0;i<32u;i++)pb(m,MA_Normal_palette_line_2+i,gb(m,MA_Target_palette_line_2+i));
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Load_PLC_Raw */
    TRY(s3k_load_plc_raw(m,MA_PLC_Monitors));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    uint32_t a1;uint16_t c;int found;TRY(s3k_allocate_object(m,&a1,&c,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found)cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Remove_From_TrackingSlot */
    if(found)pl(m,a1,MA_Obj_Song_Fade_ToLevelMusic);
    TRY(s3k_remove_from_tracking_slot(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
    return s3k_go_delete_sprite(m,a0);                                                               /* loc_6244C */
}
/* ObjHitFloor_DoRoutine */
static S3kResult hit_floor(S3kMemory *m,uint32_t a0,uint16_t *count,Host *h){
    cpu_time(12,(gw(m,a0+26)&0x8000u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: ObjHitFloor_DoRoutine: tst.w, bmi.s */
    if(gw(m,a0+26)&0x8000u)cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
    if(gw(m,a0+26)&0x8000u)return S3K_OK;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
    int16_t d1;uint8_t angle;TRY(s3k_object_floor_distance(m,a0,0,0,&d1,&angle));
    cpu_time(4,d1<0?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
    if(d1>=0)cpu_time(d1==0?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: beq.s */
    if(d1>0)cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(16,16,8);                                                         /* TONGARA-EXTRAS: 68000 time: loc_848AC: add.w, movea.l, jmp (a1) */
    if(d1>0)return S3K_OK;
    pw(m,a0+20,(uint16_t)(gw(m,a0+20)+(uint16_t)d1));
    uint32_t a=a0;return run(h,m,gl(m,a0+52),&a,count);
}
/* Animate_RawNoSSTMultiDelay followed by beq: *moved=1 only when the Z flag is clear, i.e. a plain frame
   change (every command path ends with clr.b anim_frame, which sets Z). */
static S3kResult multi_delay(S3kMemory *m,uint32_t a0,uint32_t table,uint16_t *count,Host *h,int *moved){
    int expired=(int8_t)(gb(m,a0+36)-1)<0;uint8_t frame=0;
    if(expired)TRY(s3k_read8(m,table+(uint16_t)(gb(m,a0+35)+2u),&frame));
    int changed;uint32_t a=a0;TRY(s3k_animate_raw_multi_delay(m,&a,table,0,count,run,h,&changed));
    *moved=expired&&!(frame&0x80u);return S3K_OK;
}
static S3kResult child6(S3kMemory *m,uint32_t a0,uint32_t table,unsigned *made){
    uint32_t t=table;return s3k_create_child6_simple(m,a0,&t,made);
}
static S3kResult child1(S3kMemory *m,uint32_t a0,uint32_t table){
    uint32_t t=table;unsigned made;return s3k_create_child1_normal(m,a0,&t,&made);
}
static S3kResult attributes(S3kMemory *m,uint32_t a0,uint32_t table){return s3k_set_up_obj_attributes(m,a0,&table,1);}
static S3kResult dplc_draw(S3kMemory *m,uint32_t a0,uint32_t table){
    TRY(s3k_perform_dplc(m,a0,&table));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouchSlotted */
    return s3k_sprite_check_delete_touch_slotted(m,a0);
}

/* ---- CutsceneKnux_MHZ1 ------------------------------------------------------------------------------------- */
static S3kResult knux1(Host *h,S3kMemory *m,uint32_t a0,uint16_t *count){
    uint8_t r=gb(m,a0+5);uint32_t a=a0;
    if(r>14u||(r&1u))return S3K_UNMAPPED;
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    switch(r){
    case 0:{                                                                                          /* loc_62B68 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributesSlotted */
        uint32_t table=MA_ObjSlot_CutsceneKnux;int allocated;TRY(s3k_set_up_obj_attributes_slotted(m,a0,&table,&allocated));
        if(!allocated)return S3K_OK;
        cpu_time(20,16,24,16,16,16,8,8,4);                                          /* TONGARA-EXTRAS: 68000 time: bclr, move.w, move.l, move.w, move.w, move.w, lea, lea, moveq */
        for(unsigned i=0;i<8u;i++)cpu_time(20,i<7u?10:14);                          /* TONGARA-EXTRAS: 68000 time: loc_62BA2: move.l, dbf */
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp PalLoad_Line1 */
        pb(m,a0+10,(uint8_t)(gb(m,a0+10)&0x7fu));pw(m,a0+46,(2*60)-1);pl(m,a0+48,MA_byte_6669F);
        pw(m,a0+16,0x2b0);pw(m,a0+20,0x66c);pw(m,a0+24,0x200);
        for(unsigned i=0;i<32u;i++)pb(m,MA_Target_palette_line_2+i,gb(m,MA_Normal_palette_line_2+i));
        uint32_t pal=MA_Pal_CutsceneKnux;TRY(s3k_pal_load_line1(m,&pal));break;}
    case 2:{                                                                                          /* loc_62BB2 */
        uint16_t t=(uint16_t)(gw(m,a0+46)-1u);pw(m,a0+46,t);
        cpu_time(16,(t&0x8000u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if(t&0x8000u)cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(t&0x8000u)pb(m,a0+5,4);                  /* bpl.s locret */
        break;}
    case 4:                                                                                           /* loc_62BC0 */
        cpu_time(16,gw(m,a0+16)<0x360u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(gw(m,a0+16)<0x360u){
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
            TRY(s3k_animate_raw(m,&a,count,run,h));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
            move_sprite(m,a0,1);break;
        }
        cpu_time(16,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_62BD4: move.b, lea, jsr CreateChild6_Simple */
        pb(m,a0+5,6);{unsigned made;TRY(child6(m,a0,MA_ChildObjDat_665B0,&made));}                    /* loc_62BD4 */
        /* fall through */
    case 6:                                                                                           /* loc_62BE4 */
        cpu_time(16,(gb(m,a0+56)&8u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_62BE4: btst, bne.s */
        if(!(gb(m,a0+56)&8u))cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(gb(m,a0+56)&8u))break;
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: loc_62BEE: move.b */
        pb(m,a0+5,8);
        /* fall through */
    case 8:{                                                                                          /* loc_62BF4 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_62BF4: jsr Animate_Raw */
        TRY(s3k_animate_raw(m,&a,count,run,h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite(m,a0,1);
        uint32_t a1=PA(gw(m,a0+70));uint16_t d0=(uint16_t)(gw(m,a1+16)-0x28u);
        cpu_time(12,12,8,12,d0>gw(m,a0+16)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, subi.w, cmp.w, bls.s */
        if(d0>gw(m,a0+16))cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
        if(d0>gw(m,a0+16))break;                                                                      /* bls not taken: rts */
        cpu_time(12,16,16,16,16,24,8,20);                                           /* TONGARA-EXTRAS: 68000 time: loc_62C14: move.w, move.b, move.b, move.w, move.w, move.l, lea, jsr Set_Raw_Animation */
        pw(m,a0+16,d0);pb(m,a0+5,0xa);pb(m,a0+30,0x17);pw(m,a0+24,0x100);pw(m,a0+26,(uint16_t)-0x400);
        pl(m,a0+52,MA_loc_62C5A);set_raw_animation(m,a0,MA_byte_666AF);
        }
        /* fall through */
    case 10:case 12:                                                                                  /* loc_62C42 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_62C42: jsr Animate_Raw */
        TRY(s3k_animate_raw(m,&a,count,run,h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        move_sprite(m,a0,0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjHitFloor_DoRoutine */
        TRY(hit_floor(m,a0,count,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        TRY(s3k_draw_sprite(m,a0));break;
    case 14:                                                                                          /* loc_62C90 */
        cpu_time(12,(gb(m,a0+4)&0x80u)?12:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_62C90: tst.b, bpl.w */
        if(!(gb(m,a0+4)&0x80u)){TRY(end_scene(m,a0));break;}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
        TRY(s3k_animate_raw(m,&a,count,run,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
        move_sprite(m,a0,1);break;
    }
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
    return dplc_draw(m,a0,MA_DPLCPtr_CutsceneKnux);
}

/* ---- CutsceneKnux_MHZ2 ------------------------------------------------------------------------------------- */
static S3kResult sub_6320e(S3kMemory *m,uint32_t a1){
    cpu_time(16,16,12);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, jmp Stop_Object */
    pb(m,a1+46,0x81);pb(m,a1+32,5);stop_object(m,a1);return S3K_OK;}
static S3kResult knux2(Host *h,S3kMemory *m,uint32_t a0,uint16_t *count,int continued){
    if(!continued){
        cpu_time(16,gb(m,MA_Player_1+56)==2?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if(gb(m,MA_Player_1+56)==2){                                                                  /* loc_6311A */
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
            TRY(child1(m,a0,MA_ChildObjDat_665BC));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
            return s3k_go_delete_sprite(m,a0);
        }
        cpu_time(16,gb(m,MA_Last_star_post_hit)>=7?10:12);                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
        if(gb(m,MA_Last_star_post_hit)>=7)cpu_time(12);                             /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        if(gb(m,MA_Last_star_post_hit)>=7)return s3k_delete_sprite(m,a0);                            /* CutsceneKnux_Delete */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Check_CameraInRange */
        int alive;TRY(s3k_boss_check_camera_in_range(m,a0,MA_word_630D0,MA_CutsceneKnux_MHZ2+0x1cu,&alive));
        if(!alive)return S3K_OK;
    }
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    uint8_t r=gb(m,a0+5);if(r>8u||(r&1u))return S3K_UNMAPPED;
    switch(r){
    case 0:{                                                                                          /* loc_63134 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributesSlotted */
        uint32_t table=MA_ObjSlot_CutsceneKnux_MHZ2;int allocated;TRY(s3k_set_up_obj_attributes_slotted(m,a0,&table,&allocated));
        if(!allocated)return S3K_OK;
        cpu_time(24,20,24,18);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, bsr.w sub_65DD6 */
        pl(m,a0+52,MA_loc_63182);pw(m,MA_Camera_stored_min_X_pos,gw(m,MA_Camera_min_X_pos));
        uint8_t b[2];TRY(s3k_read8(m,MA_word_630DC,b));TRY(s3k_read8(m,MA_word_630DC+1u,b+1));pw(m,MA__unkFAB4,s3k_be16(b));
        TRY(sub_65DD6(m));pb(m,MA_Events_bg+0x16u,0xff);
        cpu_time(16,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: st, lea, jsr PalLoad_Line1 */
        uint32_t pal=MA_Pal_CutsceneKnux;TRY(s3k_pal_load_line1(m,&pal));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        TRY(child1(m,a0,MA_ChildObjDat_665BC));break;}
    case 2:{                                                                                          /* loc_63170 */
        uint16_t d0=gw(m,MA_Camera_X_pos),d1=gw(m,MA__unkFAB4);
        cpu_time(12,12,4,d0<d1?8:10);                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, cmp.w, bhs.s */
        if(d0<d1)cpu_time(12,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        else cpu_time(12,16,16,16,16,16,16,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_63182: move.w to rts */
        if(d0<d1){pw(m,MA_Camera_min_X_pos,d0);break;}
        pw(m,MA_Camera_min_X_pos,d1);pb(m,a0+5,4);pw(m,a0+46,60-1);                                  /* loc_63182 */
        pb(m,MA_Ctrl_1_locked,0xff);pb(m,MA_Ctrl_2_locked,0xff);pw(m,MA_Ctrl_1_logical,0);pw(m,MA_Ctrl_2_logical,0);
        break;}
    case 4:{                                                                                          /* loc_631A4 */
        uint16_t t=(uint16_t)(gw(m,a0+46)-1u);pw(m,a0+46,t);uint8_t d0=0;
        cpu_time(20,(t&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: subi.w, bmi.s */
        if(!(t&0x8000u)){
            cpu_time(4,8,16,(gb(m,MA_Player_1+42)&2u)?10:8);                        /* TONGARA-EXTRAS: 68000 time: moveq, lea, btst, bne.s */
            if(!(gb(m,MA_Player_1+42)&2u))cpu_time(10);                             /* TONGARA-EXTRAS: 68000 time: bset */
            if(!(gb(m,MA_Player_1+42)&2u))d0|=1u;
            uint32_t a2=MA_Player_2;int second=1;                                                     /* bset #1,d0 unless P2 is on screen and in the air */
            if(gl(m,a2)&&(gb(m,a2+4)&0x80u)&&(gb(m,a2+42)&2u))second=0;
            cpu_time(8,12,gl(m,a2)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: lea, tst.l, beq.s */
            if(gl(m,a2))cpu_time(12,(gb(m,a2+4)&0x80u)?8:10);                       /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
            if(gl(m,a2)&&(gb(m,a2+4)&0x80u))cpu_time(16,(gb(m,a2+42)&2u)?10:8);     /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
            if(second)cpu_time(10);                                                 /* TONGARA-EXTRAS: 68000 time: bset */
            if(second)d0|=2u;
            cpu_time(8,d0==3u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
            if(d0!=3u)cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
            if(d0!=3u)break;
        }
        cpu_time(16,24,16,16,16,8,18);                                              /* TONGARA-EXTRAS: 68000 time: loc_631E0: move.b, move.l, move.w, clr.w, move.b, lea, bsr.w sub_6320E */
        pb(m,a0+5,6);pl(m,a0+52,MA_loc_63280);pw(m,a0+62,0x10);pw(m,a0+46,0);pb(m,a0+57,1);          /* loc_631E0 */
        TRY(sub_6320e(m,MA_Player_1));
        cpu_time(8,12,gl(m,MA_Player_2)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: lea, tst.l, beq.s */
        if(!gl(m,MA_Player_2))cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
        if(gl(m,MA_Player_2))TRY(sub_6320e(m,MA_Player_2));
        break;}
    case 6:{                                                                                          /* loc_63220 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_65E62 */
        TRY(sub_65E62(m,a0));
        cpu_time(16,gb(m,a0+35)<8?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
        if(gb(m,a0+35)>=8){
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX_Continuous */
            TRY(play_sfx_continuous(m,SFX_LEAFBLOWER,h));
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w sub_65EB4 */
            TRY(sub_65EB4(m,a0));
        }
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSSTMultiDelay */
        int moved;TRY(multi_delay(m,a0,MA_byte_666F6,count,h,&moved));
        cpu_time(moved?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: beq.s */
        if(!moved)cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
        if(!moved)break;
        cpu_time(16,gb(m,a0+35)==0xc?8:10);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if(gb(m,a0+35)==0xc){
            cpu_time(8,16,8,12,(gb(m,MA_Player_2+4)&0x80u)?8:10);                   /* TONGARA-EXTRAS: 68000 time: lea, move.b, lea, tst.b, bpl.s */
            if(gb(m,MA_Player_2+4)&0x80u)cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: move.b */
            pb(m,MA_Player_1+32,0x14);
            if(gb(m,MA_Player_2+4)&0x80u)pb(m,MA_Player_2+32,0x14);
        }
        cpu_time(16,gb(m,a0+34)!=2?10:8);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if(gb(m,a0+34)!=2)cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
        if(gb(m,a0+34)!=2)break;                                                                      /* loc_63266 */
        cpu_time(16,16,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: addq.b, subq.w, moveq, jsr Play_SFX */
        pb(m,a0+57,(uint8_t)(gb(m,a0+57)+1u));pw(m,a0+62,(uint16_t)(gw(m,a0+62)-4u));
        TRY(s3k_play_sfx(m,SFX_SWITCH,h->bus,h->user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        break;}
    case 8:                                                                                           /* loc_632AE */
        cpu_time(12,(gb(m,a0+4)&0x80u)?12:10);                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
        if(gb(m,a0+4)&0x80u)cpu_time(10);                                           /* TONGARA-EXTRAS: 68000 time: bra.w sub_65EB4 */
        if(!(gb(m,a0+4)&0x80u)){TRY(end_scene(m,a0));break;}
        TRY(sub_65EB4(m,a0));break;                                                                   /* bra.w sub_65EB4 */
    }
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
    return dplc_draw(m,a0,MA_DPLCPtr_MHZKnuxPress);
}

/* ---- Obj_MHZ1CutsceneKnuckles --------------------------------------------------------------------------- */
static S3kResult driver(S3kMemory *m,uint32_t a0){
    cpu_time(16,gb(m,MA_Player_1+56)==2?10:12);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
    if(gb(m,MA_Player_1+56)==2)cpu_time(12);                                        /* TONGARA-EXTRAS: 68000 time: CutsceneKnux_Delete: jmp Delete_Current_Sprite */
    if(gb(m,MA_Player_1+56)==2)return s3k_delete_sprite(m,a0);
    cpu_time(12,gb(m,MA_Last_star_post_hit)?10:12);                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if(gb(m,MA_Last_star_post_hit))cpu_time(12);                                    /* TONGARA-EXTRAS: 68000 time: CutsceneKnux_Delete: jmp Delete_Current_Sprite */
    if(gb(m,MA_Last_star_post_hit))return s3k_delete_sprite(m,a0);
    cpu_time(12,gw(m,MA_SK_alone_flag)?10:12);                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if(gw(m,MA_SK_alone_flag))cpu_time(12);                                         /* TONGARA-EXTRAS: 68000 time: CutsceneKnux_Delete: jmp Delete_Current_Sprite */
    if(gw(m,MA_SK_alone_flag))return s3k_delete_sprite(m,a0);
    uint32_t a1=MA_Player_1;uint8_t st=gb(m,MA__unkFAB8);
    if(st>12u||(st&1u))return S3K_UNMAPPED;
    cpu_time(8,4,12,14,14);                                                         /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.b, move.w, jmp */
    switch(st){
    case 0:{                                                                                          /* loc_62CDE */
        cpu_time(16,16,gl(m,MA_Player_2)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_62CDE: move.b, tst.l, beq.s */
        pb(m,MA__unkFAB8,2);
        if(gl(m,MA_Player_2)){
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
            uint16_t c;int found;TRY(s3k_allocate_object(m,&a1,&c,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found)cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: move.l */
            if(found)pl(m,a1,MA_loc_62DAC);
        }
    }
    /* fall through */
    case 2:                                                                                           /* loc_62CF8 */
        cpu_time(8,12,0x389u>gw(m,a1+16)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_62CF8: move.w, cmp.w, bls.s */
        if(0x389u>gw(m,a1+16))cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
        if(0x389u>gw(m,a1+16))return S3K_OK;
        cpu_time(12,16,20,20,16,16,20);                                             /* TONGARA-EXTRAS: 68000 time: loc_62D04: move.w, move.b, bclr, bclr, st, clr.w, jsr Stop_Object */
        pw(m,a1+16,0x389);pb(m,MA__unkFAB8,4);pb(m,a1+4,(uint8_t)(gb(m,a1+4)&~1u));pb(m,a1+42,(uint8_t)(gb(m,a1+42)&~1u));
        pb(m,MA_Ctrl_1_locked,0xff);pw(m,MA_Ctrl_1_logical,0);stop_object(m,a1);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w sub_65DD6 */
        return sub_65DD6(m);
    case 4:                                                                                           /* loc_62D2C */
        cpu_time(16,(gb(m,a1+42)&2u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_62D2C: btst, beq.s */
        if(gb(m,a1+42)&2u)cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
        if(gb(m,a1+42)&2u)return S3K_OK;
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_62D36: move.b, move.w */
        pb(m,MA__unkFAB8,6);pw(m,a0+46,0x20);
        /* fall through */
    case 6:{                                                                                          /* loc_62D42 */
        uint16_t t=(uint16_t)(gw(m,a0+46)-1u);pw(m,a0+46,t);
        cpu_time(16,(t&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_62D42: subq.w, bmi.s */
        if(!(t&0x8000u))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(t&0x8000u))return S3K_OK;
        cpu_time(16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_62D4A: move.b, st, move.w */
        pb(m,MA__unkFAB8,8);pb(m,MA_Scroll_lock,0xff);pw(m,MA_Ctrl_1_logical,(2<<8)|2);
    }
    /* fall through */
    case 8:                                                                                           /* loc_62D5A */
        pw(m,MA_Camera_Y_pos,(uint16_t)(gw(m,MA_Camera_Y_pos)+2u));
        cpu_time(16,16,gw(m,MA_Camera_Y_pos)>=0x5b0u?10:8);                         /* TONGARA-EXTRAS: 68000 time: loc_62D5A: addq.w, cmpi.w, bhs.s */
        if(gw(m,MA_Camera_Y_pos)>=0x5b0u)cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: loc_62D68: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(gw(m,MA_Camera_Y_pos)>=0x5b0u)pb(m,MA__unkFAB8,0xa);
        return S3K_OK;
    case 10:
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_62D6E: rts */
        return S3K_OK;                                                                            /* locret_62D6E */
    case 12:                                                                                          /* loc_62D70 */
        cpu_time(16,16,16,16,16,16,16,16,16,16,20);                                 /* TONGARA-EXTRAS: 68000 time: loc_62D70: clr.b to jsr Save_Level_Data */
        pb(m,MA__unkFAB8,0);pb(m,MA_Ctrl_1_locked,0);pb(m,MA_Ctrl_2_locked,0);pb(m,MA_Scroll_lock,0);
        pw(m,MA_Ctrl_1_logical,0);pw(m,MA_Ctrl_2_logical,0);pb(m,MA_Player_2+32,5);
        pb(m,MA_Last_star_post_hit,1);pw(m,MA_Saved_X_pos,0x190);pw(m,MA_Saved_Y_pos,0x56c);
        TRY(s3k_save_level_data(m));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
        return s3k_go_delete_sprite(m,a0);
    }
    return S3K_UNMAPPED;
}
static S3kResult tails_follower(S3kMemory *m,uint32_t a0,uint32_t code){                             /* loc_62DAC / loc_62DDC */
    uint32_t a1=MA_Player_2;
    if(code==MA_loc_62DAC){
        uint16_t d0=(uint16_t)code;                                                                   /* d0 still holds the code address from Process_Sprites */
        cpu_time(8,16,gb(m,MA__unkFAB8)<4?8:10);                                    /* TONGARA-EXTRAS: 68000 time: lea, cmpi.b, bhs.s */
        if(gb(m,MA__unkFAB8)<4)cpu_time(8,12,0x371u>gw(m,a1+16)?8:10);              /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bls.s */
        if(gb(m,MA__unkFAB8)<4&&0x371u>gw(m,a1+16))cpu_time(16);                    /* TONGARA-EXTRAS: 68000 time: rts */
        if(gb(m,MA__unkFAB8)<4){d0=0x371;if(d0>gw(m,a1+16))return S3K_OK;}
        cpu_time(12,20,16,16,20);                                                   /* TONGARA-EXTRAS: 68000 time: loc_62DC4: move.w, move.l, st, clr.w, jsr Stop_Object */
        pw(m,a0+16,d0);pl(m,a0,MA_loc_62DDC);pb(m,MA_Ctrl_2_locked,0xff);pw(m,MA_Ctrl_2_logical,0);stop_object(m,a1);
    }
    uint8_t d0=gb(m,MA__unkFAB8);                                                                      /* loc_62DDC */
    cpu_time(8,12,!d0?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: loc_62DDC: lea, move.b, beq.s */
    if(!d0)cpu_time(16,16,12);                                                      /* TONGARA-EXTRAS: 68000 time: loc_62E1A: clr.b, clr.w, jmp Delete_Current_Sprite */
    if(!d0){pb(m,MA_Ctrl_2_locked,0);pw(m,MA_Ctrl_2_logical,0);return s3k_delete_sprite(m,a0);}      /* loc_62E1A */
    cpu_time(16,d0<4?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    if(d0>=4){
        cpu_time(8,12,0x371u>gw(m,a1+16)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhi.s */
        if(0x371u>gw(m,a1+16))cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_62E18: rts */
        if(0x371u>gw(m,a1+16))return S3K_OK;
        cpu_time(16,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, jmp Stop_Object */
        pb(m,a1+32,8);stop_object(m,a1);return S3K_OK;
    }
    cpu_time(12,(gb(m,a1+4)&0x80u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_62E04: tst.b, bmi.s */
    if(!(gb(m,a1+4)&0x80u))cpu_time(20,16,16);                                      /* TONGARA-EXTRAS: 68000 time: move.l, clr.b, clr.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_62E18: rts */
    if(gb(m,a1+4)&0x80u)return S3K_OK;                                                                /* loc_62E04 */
    pl(m,a0,MA_loc_62DAC);pb(m,MA_Ctrl_2_locked,0);pw(m,MA_Ctrl_2_logical,0);return S3K_OK;
}

/* ---- Obj_MHZ1CutsceneButton ------------------------------------------------------------------------------ */
static S3kResult button(Host *h,S3kMemory *m,uint32_t a0,uint32_t code){
    switch(code){
    case MA_Obj_MHZ1CutsceneButton:{
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(attributes(m,a0,MA_ObjDat_MHZ1CutsceneButton));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
        unsigned made;TRY(child6(m,a0,MA_ChildObjDat_665B6,&made));
        pl(m,a0,MA_loc_62F0A);
        cpu_time(20,12,gb(m,MA_Last_star_post_hit)?10:8);                           /* TONGARA-EXTRAS: 68000 time: move.l, tst.b, bne.s */
        if(!gb(m,MA_Last_star_post_hit))cpu_time(16,gb(m,MA_Player_1+56)==2?10:8);  /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if(!gb(m,MA_Last_star_post_hit)&&gb(m,MA_Player_1+56)!=2)cpu_time(20);      /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_62E56: jmp Draw_Sprite */
        if(!gb(m,MA_Last_star_post_hit)&&gb(m,MA_Player_1+56)!=2)pl(m,a0,MA_loc_62E5C);
        return s3k_draw_sprite(m,a0);}
    case MA_loc_62E5C:
        cpu_time(16,gb(m,MA__unkFAB8)<0xa?8:10);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if(gb(m,MA__unkFAB8)<0xa)cpu_time(12);                                      /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        if(gb(m,MA__unkFAB8)<0xa)return s3k_draw_sprite(m,a0);
        pl(m,a0,MA_loc_62E92);
        cpu_time(20,12,8,20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_62E6A: move.l, lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,MA_ArtKosM_MHZKnuxPeer,(uint16_t)(TILES_KNUX_PEER*32u)));
        {   uint32_t next;uint16_t c;int found;
            cpu_uncounted(1);                                                       /* TONGARA-EXTRAS: the port finds the child slot first */
            S3kResult e=s3k_allocate_object_after(m,a0,&next,&c,&found);
            cpu_uncounted(0);                                                       /* TONGARA-EXTRAS: counted again */
            TRY(e);
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
            unsigned made;TRY(child6(m,a0,MA_ChildObjDat_665AA,&made));
            cpu_time(made?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(made)cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
            if(made&&found)pb(m,next+44,0x1c); }
        /* fall through */
    case MA_loc_62E92:{
        uint16_t d0=gw(m,MA__unkFAA4);
        cpu_time(12,d0?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_62E92: move.w, beq.s */
        if(d0){
            cpu_time(4,8,20);                                                       /* TONGARA-EXTRAS: 68000 time: movea.w, lea, jsr Check_InMyRange */
            int in;TRY(in_my_range(m,a0,PA(d0),MA_word_65C48,&in));
            cpu_time(in?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: beq.s */
            if(in){
                cpu_time(20,16,16,20,16,4,20);                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, bset, st, moveq, jsr Play_SFX */
                pl(m,a0,MA_loc_62ED0);pw(m,a0+46,1);pb(m,a0+34,1);pb(m,a0+56,(uint8_t)(gb(m,a0+56)|2u));
                pb(m,MA__unkFAA9,0xff);TRY(s3k_play_sfx(m,SFX_SWITCH,h->bus,h->user));
            }
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_62ECA: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);}
    case MA_loc_62ED0:{
        pb(m,a0+56,(uint8_t)(gb(m,a0+56)&~2u));
        uint16_t t=(uint16_t)(gw(m,a0+46)-1u);pw(m,a0+46,t);
        cpu_time(20,16,(t&0x8000u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: bclr, subq.w, bpl.s */
        if(t&0x8000u)cpu_time(20,16,24,16);                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.l, move.b */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_62EF6: jmp Draw_Sprite */
        if(t&0x8000u){pl(m,a0,MA_Wait_Draw);pw(m,a0+46,0x5f);pl(m,a0+52,MA_loc_62EFC);pb(m,a0+34,0);}
        return s3k_draw_sprite(m,a0);}
    case MA_loc_62F0A:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_65DEC */
        TRY(sub_65DEC(m,a0,h));
        cpu_time(12,8,(gb(m,a0+42)&STANDING_MASK)?8:10);                            /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
        if(gb(m,a0+42)&STANDING_MASK){
            cpu_time(20,16,4,20);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.b, moveq, jsr Play_SFX */
            pl(m,a0,MA_loc_62F4C);pb(m,a0+34,1);TRY(s3k_play_sfx(m,SFX_SWITCH,h->bus,h->user));
            cpu_time(16,(gb(m,a0+56)&4u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
            if(!(gb(m,a0+56)&4u)){
                cpu_time(20,16,4,20);                                               /* TONGARA-EXTRAS: 68000 time: bset, not.b, moveq, jsr Play_SFX */
                pb(m,a0+56,(uint8_t)(gb(m,a0+56)|2u));pb(m,MA__unkFAA9,(uint8_t)~gb(m,MA__unkFAA9));
                TRY(s3k_play_sfx(m,SFX_SWITCH,h->bus,h->user));
            }
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_62F46: jmp Sprite_CheckDelete */
        return s3k_sprite_check_delete(m,a0,0,0,0);
    case MA_loc_62F4C:
        cpu_time(20,18);                                                            /* TONGARA-EXTRAS: 68000 time: bclr, bsr.w sub_65DEC */
        pb(m,a0+56,(uint8_t)(gb(m,a0+56)&~2u));TRY(sub_65DEC(m,a0,h));
        cpu_time(12,8,(gb(m,a0+42)&STANDING_MASK)?10:8);                            /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
        if(!(gb(m,a0+42)&STANDING_MASK))cpu_time(20,16);                            /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_62F6C: jmp Sprite_CheckDelete */
        if(!(gb(m,a0+42)&STANDING_MASK)){pl(m,a0,MA_loc_62F0A);pb(m,a0+34,0);}
        return s3k_sprite_check_delete(m,a0,0,0,0);
    }
    return S3K_UNMAPPED;
}

/* ---- children of the MHZ1 scene ------------------------------------------------------------------------------ */
static S3kResult peer(Host *h,S3kMemory *m,uint32_t a0,uint32_t code,uint16_t *count){
    uint32_t a=a0;
    switch(code){
    case MA_loc_62F72:                                                                                /* loc_62F72 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(attributes(m,a0,MA_ObjDat3_6643E));
        cpu_time(20,16,16,16,16,24);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, move.w, move.l */
        pl(m,a0,MA_loc_62FA2);pw(m,a0+16,0x374);pw(m,a0+20,0x66c);
        pw(m,a0+24,0x200);pw(m,a0+46,7);pl(m,a0+52,MA_loc_62FB4);
        /* fall through */
    case MA_loc_62FA2:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_62FA2: jsr MoveSprite2 */
        move_sprite(m,a0,1);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
        TRY(s3k_object_wait(m,&a,count,run,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);
    case MA_loc_62FCA:{
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSSTMultiDelay */
        int moved;TRY(multi_delay(m,a0,MA_byte_666E1,count,h,&moved));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);}
    }
    return S3K_UNMAPPED;
}
static S3kResult door(Host *h,S3kMemory *m,uint32_t a0,uint32_t code,uint16_t *count){
    uint32_t a=a0;uint32_t parent=PA(gw(m,a0+70));
    if(code==MA_loc_6300C){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(attributes(m,a0,MA_ObjDat3_66462));
        cpu_time(12,12,20,16,16,12,gb(m,MA__unkFAA9)?8:10);                         /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, move.l, move.w, move.w, tst.b, beq.s */
        if(gb(m,MA__unkFAA9))cpu_time(20);                                          /* TONGARA-EXTRAS: 68000 time: addi.w */
        pw(m,parent+68,(uint16_t)a0);pl(m,a0,MA_loc_6303C);
        pw(m,a0+16,0x390);pw(m,a0+20,0x620);
        if(gb(m,MA__unkFAA9))pw(m,a0+20,(uint16_t)(gw(m,a0+20)+0x40u));
        code=MA_loc_6303C;
    }
    if(code==MA_loc_6303C){
        cpu_time(12,16,(gb(m,parent+56)&2u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: loc_6303C: movea.w, btst, bne.s */
        if(!(gb(m,parent+56)&2u)){
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr sub_65E4C */
            TRY(sub_65E4C(m,a0,h));
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jsr Find_OtherObject */
            uint16_t d0,d2,d3;find_other(m,a0,MA_Player_1,&d0,&d2,&d3);
            cpu_time(12,gb(m,MA__unkFAA9)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
            if(gb(m,MA__unkFAA9))cpu_time(4,d0?10:8);                               /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
            if(gb(m,MA__unkFAA9)&&!d0)cpu_time(8,d2>=0x40u?10:8);                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if(gb(m,MA__unkFAA9)&&!d0&&d2<0x40u)cpu_time(8,d3<0x60u?10:8);          /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
            if(!(gb(m,MA__unkFAA9)&&d0==0&&d2<0x40u&&d3<0x60u))cpu_time(12);        /* TONGARA-EXTRAS: 68000 time: loc_6306E: jmp Child_Draw_Sprite */
            if(!(gb(m,MA__unkFAA9)&&d0==0&&d2<0x40u&&d3<0x60u))return s3k_child_draw_sprite(m,a0);   /* loc_6306E */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: loc_63074: clr.b */
            pb(m,MA__unkFAA9,0);                                                                       /* loc_63074 */
        }
        cpu_time(20,12,20,8,12,gb(m,MA__unkFAA9)?10:8);                             /* TONGARA-EXTRAS: 68000 time: loc_63078: move.l, movea.w, bset, move.w, tst.b, bne.s */
        if(!gb(m,MA__unkFAA9))cpu_time(4);                                          /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,16,24);                                                         /* TONGARA-EXTRAS: 68000 time: loc_63094: move.w, move.w, move.l */
        pl(m,a0,MA_loc_630A6);pb(m,parent+56,(uint8_t)(gb(m,parent+56)|4u));                          /* loc_63078 */
        uint16_t d0=0x100;if(!gb(m,MA__unkFAA9))d0=(uint16_t)(0u-d0);
        pw(m,a0+26,d0);pw(m,a0+46,0x3f);pl(m,a0+52,MA_loc_630BE);
        code=MA_loc_630A6;
    }
    if(code==MA_loc_630A6){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_630A6: jsr MoveSprite2 */
        move_sprite(m,a0,1);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_65E4C */
        TRY(sub_65E4C(m,a0,h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
        TRY(s3k_object_wait(m,&a,count,run,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
        return s3k_child_draw_sprite(m,a0);
    }
    return S3K_UNMAPPED;
}

/* ---- children of the MHZ2 scene ------------------------------------------------------------------------------- */
static S3kResult switch_child(S3kMemory *m,uint32_t a0,uint32_t code){
    uint32_t parent=PA(gw(m,a0+70));
    if(code==MA_loc_632CA){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(attributes(m,a0,MA_ObjDat3_66456));pl(m,a0,MA_loc_63308);
        cpu_time(20,16,gb(m,MA_Player_1+56)==2?8:10);                               /* TONGARA-EXTRAS: 68000 time: move.l, cmpi.b, bne.s */
        if(gb(m,MA_Player_1+56)==2)cpu_time(20,16,12,20);                           /* TONGARA-EXTRAS: 68000 time: move.l, move.w, movea.w, move.w */
        cpu_time(12,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jmp Queue_Kos_Module */
        if(gb(m,MA_Player_1+56)==2){
            pl(m,a0,MA_Sprite_OnScreen_Test);pw(m,a0+10,(uint16_t)(0x8000u|TILES_KNUX_SWITCH));
            pw(m,a0+72,gw(m,parent+72));
        }
        return s3k_queue_kos_module(m,MA_ArtKosM_MHZKnuxSwitch,(uint16_t)(TILES_KNUX_SWITCH*32u));
    }
    cpu_time(12,16,16,gb(m,parent+34)==2?8:10);                                     /* TONGARA-EXTRAS: 68000 time: movea.w, clr.b, cmpi.b, bne.s */
    if(gb(m,parent+34)==2)cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    pb(m,a0+34,0);                                                                                    /* loc_63308 */
    if(gb(m,parent+34)==2)pb(m,a0+34,1);
    return s3k_child_draw_sprite(m,a0);
}
static S3kResult leaf(S3kMemory *m,uint32_t a0,uint32_t code){
    if(code==MA_loc_63324){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(attributes(m,a0,MA_ObjDat3_6646E));pl(m,a0,MA_loc_63372);
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, jsr Random_Number */
        uint32_t seed=gl(m,MA_RNG_seed),value=s3k_random_number(&seed);pl(m,MA_RNG_seed,seed);
        uint16_t d0=(uint16_t)(value&0x1ffu);
        cpu_time(8,8,d0<0x140u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: andi.w, cmpi.w, blo.s */
        if(d0>=0x140u)cpu_time(8,10);                                               /* TONGARA-EXTRAS: 68000 time: andi.w, lsl.w */
        cpu_time(12,4,12,12,8,12,4,12,12,4,4,12);                                   /* TONGARA-EXTRAS: 68000 time: loc_6334A: move.w to move.w */
        if(d0>=0x140u){d0&=0x3fu;d0=(uint16_t)(d0<<2);}
        pw(m,a0+16,(uint16_t)(gw(m,MA_Camera_X_pos_copy)+d0));
        pw(m,a0+20,(uint16_t)(gw(m,MA_Camera_Y_pos_copy)+0xe8u));
        uint32_t parent=PA(gw(m,a0+70));uint16_t d1=gb(m,parent+57);
        d1=(uint16_t)(d1+d1);pw(m,a0+26,(uint16_t)(0u-d1));
    }
    pw(m,a0+20,(uint16_t)(gw(m,a0+20)+gw(m,a0+26)));                                                  /* loc_63372 */
    uint16_t d0=(uint16_t)(gw(m,MA_Camera_Y_pos)-8u);
    cpu_time(12,16,12,4,12,d0>=gw(m,a0+20)?10:12);                                  /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, subq.w, cmp.w, bhs.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite or Draw_Sprite */
    if(d0>=gw(m,a0+20))return s3k_delete_sprite(m,a0);                                                /* CutsceneKnux_Delete */
    return s3k_draw_sprite(m,a0);
}
static S3kResult lift(Host *h,S3kMemory *m,uint32_t a0,uint32_t code){
    if(code==MA_loc_6338E){
        cpu_time(8,12,gb(m,a0+44)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: lea, tst.b, beq.s */
        if(gb(m,a0+44))cpu_time(8);                                                 /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(20,12,16,20,20,16,16,20,20,16,16);                                 /* TONGARA-EXTRAS: 68000 time: loc_6339C: move.l to rts */
        uint32_t a1=MA_Player_1;if(gb(m,a0+44))a1=MA_Player_2;
        pl(m,a0,MA_loc_633D6);pw(m,a0+68,(uint16_t)a1);pw(m,a0+26,(uint16_t)-0x1000);
        pw(m,a0+16,gw(m,a1+16));pw(m,a0+20,gw(m,a1+20));
        pb(m,a1+46,0x81);pb(m,a1+32,0xf);pb(m,a1+4,(uint8_t)(gb(m,a1+4)&~2u));pb(m,a1+10,(uint8_t)(gb(m,a1+10)|0x80u));
        pb(m,MA_Fast_V_scroll_flag,0xff);return S3K_OK;
    }
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX_Continuous */
    TRY(play_sfx_continuous(m,SFX_LEAFBLOWER,h));                                                    /* loc_633D6 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity */
    move_sprite_light_gravity(m,a0);
    uint32_t a1=PA(gw(m,a0+68));pw(m,a1+16,gw(m,a0+16));pw(m,a1+20,gw(m,a0+20));
    cpu_time(12,20,20,12,(gw(m,a0+26)&0x8000u)?10:12);                              /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, move.w, tst.w, bmi.w */
    if(gw(m,a0+26)&0x8000u)cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(16,16,16,16,16,20,16,16,16,16,16,16,16,20);                       /* TONGARA-EXTRAS: 68000 time: clr.b to jsr Save_Level_Data */
    if(gw(m,a0+26)&0x8000u)return S3K_OK;
    pb(m,MA_Ctrl_1_locked,0);pb(m,MA_Ctrl_2_locked,0);pw(m,MA_Ctrl_1_logical,0);pw(m,MA_Ctrl_2_logical,0);
    pb(m,a1+46,0);pb(m,a1+10,(uint8_t)(gb(m,a1+10)&0x7fu));pb(m,a1+32,0);pw(m,a1+28,0x10);
    pb(m,MA_Fast_V_scroll_flag,0);pb(m,MA_Events_bg+0x16u,0);pb(m,MA_Last_star_post_hit,7);
    pw(m,MA_Saved_X_pos,0x52a);pw(m,MA_Saved_Y_pos,0x5ac);TRY(s3k_save_level_data(m));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    return s3k_delete_sprite(m,a0);
}

/* ---- dispatcher / callbacks ----------------------------------------------------------------------------------- */
static S3kResult run(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter){
    Host *h=user;uint32_t a0=*address;code&=0xffffffu;
    switch(code){
    case MA_CutsceneKnux_MHZ1:return knux1(h,m,a0,counter);
    case MA_CutsceneKnux_MHZ2:return knux2(h,m,a0,counter,0);
    case MA_CutsceneKnux_MHZ2+0x1cu:return knux2(h,m,a0,counter,1);
    case MA_Obj_MHZ1CutsceneKnuckles:return driver(m,a0);
    case MA_loc_62DAC:case MA_loc_62DDC:return tails_follower(m,a0,code);
    case MA_Obj_MHZ1CutsceneButton:case MA_loc_62E5C:case MA_loc_62E92:case MA_loc_62ED0:case MA_loc_62F0A:case MA_loc_62F4C:
        return button(h,m,a0,code);
    case MA_Wait_Draw:{
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: Wait_Draw: jsr Obj_Wait */
        uint32_t a=a0;TRY(s3k_object_wait(m,&a,counter,run,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);}
    case MA_loc_62F72:case MA_loc_62FA2:case MA_loc_62FCA:return peer(h,m,a0,code,counter);
    case MA_loc_6300C:case MA_loc_6303C:case MA_loc_630A6:return door(h,m,a0,code,counter);
    case MA_loc_632CA:case MA_loc_63308:return switch_child(m,a0,code);
    case MA_loc_63324:case MA_loc_63372:return leaf(m,a0,code);
    case MA_loc_6338E:case MA_loc_633D6:return lift(h,m,a0,code);
    /* $34 callbacks */
    case MA_loc_62C5A:
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_62C5A: move.b, move.b, move.w, move.l, rts */
        pb(m,a0+5,0xc);pb(m,a0+30,0x13);pw(m,a0+26,(uint16_t)-0x300);pl(m,a0+52,MA_loc_62C76);return S3K_OK;
    case MA_loc_62C76:
        cpu_time(16,16,16,8,12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_62C76: move.b, move.w, clr.w, lea, jmp Set_Raw_Animation */
        pb(m,a0+5,0xe);pw(m,a0+24,0x200);pw(m,a0+26,0);set_raw_animation(m,a0,MA_byte_6669F);return S3K_OK;
    case MA_loc_62EFC:
        cpu_time(16,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_62EFC: move.b, move.l, rts */
        pb(m,MA__unkFAB8,0xc);pl(m,a0,MA_loc_62F0A);return S3K_OK;
    case MA_loc_62FB4:
        cpu_time(20,24,20,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_62FB4: move.l, move.l, bset, rts */
        pl(m,a0,MA_loc_62FCA);pl(m,a0+52,MA_loc_62FDA);pb(m,a0+10,(uint8_t)(gb(m,a0+10)|0x80u));return S3K_OK;
    case MA_loc_62FDA:
        cpu_time(20,16,16,24,20,16);                                                /* TONGARA-EXTRAS: 68000 time: loc_62FDA: move.l, move.w, move.w, move.l, bclr, rts */
        pl(m,a0,MA_loc_62FA2);pw(m,a0+24,(uint16_t)-0x400);pw(m,a0+46,0xf);pl(m,a0+52,MA_loc_62FFC);
        pb(m,a0+10,(uint8_t)(gb(m,a0+10)&0x7fu));return S3K_OK;
    case MA_loc_62FFC:{
        cpu_time(12,20,12);                                                         /* TONGARA-EXTRAS: 68000 time: loc_62FFC: movea.w, bset, jmp Go_Delete_Sprite */
        uint32_t p=PA(gw(m,a0+70));pb(m,p+56,(uint8_t)(gb(m,p+56)|8u));return s3k_go_delete_sprite(m,a0);}
    case MA_loc_630BE:{
        cpu_time(20,12,20,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_630BE: move.l, movea.w, bclr, rts */
        pl(m,a0,MA_loc_6303C);uint32_t p=PA(gw(m,a0+70));pb(m,p+56,(uint8_t)(gb(m,p+56)&~4u));return S3K_OK;}
    case MA_loc_63280:{                                                                               /* loc_63280 */
        uint32_t a1;uint16_t c;int found;pb(m,a0+5,8);
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, jsr AllocateObject */
        TRY(s3k_allocate_object(m,&a1,&c,&found));if(found)pl(m,a1,MA_loc_6338E);
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(12,(gb(m,MA_Player_2+4)&0x80u)?8:10);                              /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if(gb(m,MA_Player_2+4)&0x80u){
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
            TRY(s3k_allocate_object(m,&a1,&c,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found)cpu_time(20,16);                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
            if(found){pl(m,a1,MA_loc_6338E);pb(m,a1+44,2);}
        }
        cpu_time(12,(gb(m,a0+4)&0x80u)?12:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_632AE: tst.b, bpl.w */
        if(gb(m,a0+4)&0x80u)cpu_time(10);                                           /* TONGARA-EXTRAS: 68000 time: bra.w sub_65EB4 */
        if(!(gb(m,a0+4)&0x80u))return end_scene(m,a0);                                                /* loc_632AE */
        return sub_65EB4(m,a0);}
    }
    {   int handled;S3kResult r=s3k_level_object_call(m,code,a0,h->bus,h->user,&handled);return handled?r:S3K_UNMAPPED;   }
}

S3kResult s3k_mhz_ma_cutscene_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    code&=0xffffffu;object=PA(object);*handled=0;
    switch(code){
    case MA_CutsceneKnux_MHZ1:case MA_CutsceneKnux_MHZ2:case MA_CutsceneKnux_MHZ2+0x1cu:case MA_Obj_MHZ1CutsceneKnuckles:
    case MA_loc_62DAC:case MA_loc_62DDC:case MA_Obj_MHZ1CutsceneButton:case MA_loc_62E5C:case MA_loc_62E92:case MA_loc_62ED0:
    case MA_loc_62F0A:case MA_loc_62F4C:case MA_loc_62F72:case MA_loc_62FA2:case MA_loc_62FCA:case MA_loc_6300C:
    case MA_loc_6303C:case MA_loc_630A6:case MA_loc_632CA:case MA_loc_63308:case MA_loc_63324:case MA_loc_63372:
    case MA_loc_6338E:case MA_loc_633D6:break;
    case MA_Wait_Draw:if(gl(m,object+52)!=MA_loc_62EFC)return S3K_OK;break;
    case MA_Obj_CutsceneKnuckles:if(gb(m,object+44)!=28u&&gb(m,object+44)!=32u)return S3K_OK;break;     /* subtype 7*4 / 8*4 */
    default:return S3K_OK;
    }
    *handled=1;Host h={bus,user};uint16_t count=0;
    if(code==MA_Obj_CutsceneKnuckles)return s3k_cutscene_knuckles_select(m,&object,&count,run,&h);
    return run(&h,m,code,&object,&count);
}
S3kResult s3k_mhz_ma_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    S3kResult r=s3k_mhz_ma_objects_call(m,code,object,bus,user,handled);
    if(r!=S3K_OK||(handled&&*handled))return r;
    return s3k_mhz_ma_cutscene_call(m,code,object,bus,user,handled);
}
