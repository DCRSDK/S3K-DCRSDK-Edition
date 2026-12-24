/* Hidden Palace Zone Knuckles cutscene (sonic3k.asm 131316-133555): CutsceneKnux_HPZ, its 47 Knuckles routines and the
   scene objects (dust, scene controller, Robotnik's ship, crane and claw, debris, teleporter-room explosions, dizzy stars),
   plus the shared helpers it uses (sub_66094, loc_660A6/660AE/660BE, sub_660E2, sub_6615A, Knuckles_Load_PLC_661E0,
   sub_66236, sub_6628C, sub_662A6, loc_662C0, sub_66348, sub_66372, Animate_RawCheckResult, Animate_Raw2MultiDelay,
   Check_InTheirRange, CreateChild8_TreeListRepeated, Set_Raw_Animation, MoveSprite_Circular).
   Object code is keyed by the ROM address of the object's code pointer.  $34 callbacks and the reaction tables
   (off_63F10 ...) go through run(), which is also the S3kObjectRoutineCall handed to Obj_Wait / Animate_Raw*. */
#include "s3k_mhz_mn.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_ssz_scene_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
#define PA(w) ((uint32_t)(int32_t)(int16_t)(w))   /* movea.w: sign-extended word */
#define P1 MN_Player_1
#define P2 MN_Player_2
/* object offsets */
enum{X=16,Y=20,XV=24,YV=26,GV=28,RF=4,RT=5,ART=10,MAP=12,ANI=32,FR=34,AF=35,AT=36,COLF=40,COLP=41,ST=42,SS=43,SUB=44,
     W2E=46,A30=48,A34=52,F38=56,F39=57,P44=68,P46=70,DX=66,DY=67,OC=46,CHR=56,PRI=8,WID=7,HGT=6,YR=30,XR=31};
typedef struct{S3kZ80Bus bus;void *user;uint32_t a1;} Host;
static uint16_t gw(S3kMemory *m,uint32_t a){return s3k_be16(RAM(m,a));}
static void pw(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
static uint32_t gl(S3kMemory *m,uint32_t a){return s3k_be32(RAM(m,a));}
static void pl(S3kMemory *m,uint32_t a,uint32_t v){s3k_put32(RAM(m,a),v);}
static uint8_t gb(S3kMemory *m,uint32_t a){return *RAM(m,a);}
static void pb(S3kMemory *m,uint32_t a,uint8_t v){*RAM(m,a)=v;}
static int16_t sw(S3kMemory *m,uint32_t a){return (int16_t)gw(m,a);}
static S3kResult run(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter);

/* ---- small leaf routines ------------------------------------------------------------------------------------ */
static S3kResult rom8(S3kMemory *m,uint32_t a,uint8_t *v){return s3k_read8(m,a,v);}
static S3kResult rom16(S3kMemory *m,uint32_t a,uint16_t *v){uint8_t b[2];TRY(rom8(m,a,b));TRY(rom8(m,a+1u,b+1));*v=s3k_be16(b);return S3K_OK;}
static S3kResult rom32(S3kMemory *m,uint32_t a,uint32_t *v){uint8_t b[4];for(unsigned i=0;i<4u;i++)TRY(rom8(m,a+i,b+i));*v=s3k_be32(b);return S3K_OK;}
static S3kResult sfx(Host *h,S3kMemory *m,unsigned id){return s3k_play_sfx(m,(uint8_t)id,h->bus,h->user);}
static void set_raw(S3kMemory *m,uint32_t a0,uint32_t table){
    cpu_time(16,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: Set_Raw_Animation: move.l, clr.b, clr.b, rts */
    pl(m,a0+A30,table);pb(m,a0+AF,0);pb(m,a0+AT,0);}   /* Set_Raw_Animation */
static void stop_object(S3kMemory *m,uint32_t a1){
    cpu_time(16,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: Stop_Object: clr.w, clr.w, clr.w, rts */
    pw(m,a1+XV,0);pw(m,a1+YV,0);pw(m,a1+GV,0);}                  /* Stop_Object */
static void move_sprite(S3kMemory *m,uint32_t a0,int two){S3kObject *o=(S3kObject*)RAM(m,a0);if(two)s3k_move_sprite2(o);else s3k_move_sprite(o);}
static void move_sprite_light_gravity(S3kMemory *m,uint32_t a0){                                          /* MoveSprite_LightGravity */
    cpu_time(4,12,4,24,24,12,16,4,24,24,16);                                        /* TONGARA-EXTRAS: 68000 time: MoveSprite_LightGravity: moveq to rts */
    pl(m,a0+X,gl(m,a0+X)+(uint32_t)((int32_t)(int16_t)gw(m,a0+XV)*256));
    int16_t old=(int16_t)gw(m,a0+YV);pw(m,a0+YV,(uint16_t)(old+0x20));
    pl(m,a0+Y,gl(m,a0+Y)+(uint32_t)((int32_t)old*256));
}
static S3kResult obj_floor(S3kMemory *m,uint32_t a0,int16_t *d1){uint8_t angle;return s3k_object_floor_distance(m,a0,0,0,d1,&angle);}  /* ObjCheckFloorDist */
static S3kResult allocate(S3kMemory *m,uint32_t code,uint32_t *a1,int *made){                           /* AllocateObject + move.l #code,(a1) */
    uint32_t a;uint16_t c;int found;TRY(s3k_allocate_object(m,&a,&c,&found));
    if(found){pl(m,a,code);if(a1)*a1=a;}
    if(made)*made=found;
    return S3K_OK;
}
static S3kResult child6(S3kMemory *m,uint32_t a0,uint32_t table,uint32_t *a1,int *made){                /* CreateChild6_Simple (a1 = first child) */
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: the port finding a1; the 68000 makes no such call */
    uint16_t c;int found;uint32_t first;S3kResult e=s3k_allocate_object_after(m,a0,&first,&c,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: counted again */
    TRY(e);
    unsigned n;TRY(s3k_create_child6_simple(m,a0,&table,&n));
    if(a1)*a1=first;
    if(made)*made=n!=0u;
    return S3K_OK;
}
static S3kResult child1(S3kMemory *m,uint32_t a0,uint32_t table){uint32_t t=table;unsigned made;return s3k_create_child1_normal(m,a0,&t,&made);}
static S3kResult attributes(S3kMemory *m,uint32_t a0,uint32_t table,unsigned entry){return s3k_set_up_obj_attributes(m,a0,&table,entry);}
static S3kResult sprite_check_delete_xy(S3kMemory *m,uint32_t a0){return s3k_sprite_check_delete(m,a0,0,0,1);}
static void sub_66094(S3kMemory *m,uint32_t a0,uint16_t d0){                                            /* sub_66094: face the player */
    cpu_time(20,4,d0?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: sub_66094: bset, tst.w, beq.s */
    if(d0)cpu_time(20);                                                             /* TONGARA-EXTRAS: 68000 time: bclr */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_660A4: rts */
    pb(m,a0+RF,(uint8_t)(gb(m,a0+RF)|1u));if(d0)pb(m,a0+RF,(uint8_t)(gb(m,a0+RF)&~1u));
}
static void sub_6615a(S3kMemory *m,uint32_t a0){                                                        /* sub_6615A: stop at the screen edges */
    int16_t v=sw(m,a0+XV);
    cpu_time(12,v?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: sub_6615A: tst.w, beq.s */
    if(!v)cpu_time(16);                                                             /* TONGARA-EXTRAS: 68000 time: locret_66188: rts */
    if(!v)return;
    cpu_time(v<0?10:8);                                                             /* TONGARA-EXTRAS: 68000 time: bmi.s */
    if(v>0){uint16_t d0=(uint16_t)(gw(m,MN_Camera_X_pos)+0x130u);
    cpu_time(12,8,12,d0>gw(m,a0+X)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bhi.s */
    if(!(d0>gw(m,a0+X)))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: clr.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(d0>gw(m,a0+X))return;
    pw(m,a0+XV,0);return;}
    uint16_t d0=(uint16_t)(gw(m,MN_Camera_X_pos)+0x10u);
    cpu_time(12,8,12,d0<gw(m,a0+X)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_66176: move.w, addi.w, cmp.w, blo.s */
    if(!(d0<gw(m,a0+X)))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: clr.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_66188: rts */
    if(d0<gw(m,a0+X))return;
    pw(m,a0+XV,0);
}
/* Check_InTheirRange: table = four signed words (x offset, x size, y offset, y size) added to a1; *in is d0 */
static S3kResult in_their_range(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t table,int *in){
    uint16_t t[4];for(unsigned i=0;i<4u;i++)TRY(rom16(m,table+2u*i,t+i));*in=0;
    int16_t d0=sw(m,a0+X),d1=(int16_t)(gw(m,a1+X)+t[0]);
    cpu_time(12,12,8,4,d0<d1?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: Check_InTheirRange: move.w, move.w, add.w, cmp.w, blt.s */
    if(d0<d1)cpu_time(4,16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_858C4: moveq, rts */
    if(d0<d1)return S3K_OK;                                                                           /* blt */
    d1=(int16_t)(d1+(int16_t)t[1]);
    cpu_time(8,4,d0>=d1?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bge.s */
    if(d0>=d1)cpu_time(4,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_858C4: moveq, rts */
    if(d0>=d1)return S3K_OK;                                           /* bge */
    d0=sw(m,a0+Y);d1=(int16_t)(gw(m,a1+Y)+t[2]);
    cpu_time(12,12,8,4,d0<d1?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, add.w, cmp.w, blt.s */
    if(d0<d1)cpu_time(4,16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_858C4: moveq, rts */
    if(d0<d1)return S3K_OK;
    d1=(int16_t)(d1+(int16_t)t[3]);
    cpu_time(8,4,d0>=d1?10:8,4,16);                                                 /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bge.s, moveq, rts */
    if(d0>=d1)return S3K_OK;
    *in=1;return S3K_OK;
}
/* Player_Load_PLC: a0 = Player_1 */
static S3kResult player_load_plc(S3kMemory *m){
    cpu_time(12,8,4,12,10,18,16);                                                   /* TONGARA-EXTRAS: 68000 time: Player_Load_PLC: move.l, lea, moveq, move.b, lsl.w, movea.l, jsr (a1) */
    if(gb(m,P1+CHR)==2u)cpu_time(4,12);                                             /* TONGARA-EXTRAS: 68000 time: Knuckles_Load_PLC: moveq, move.b */
    S3kResult e=S3K_UNMAPPED;                                                                         /* index past Player_Load_PLC_Index */
    switch(gb(m,P1+CHR)){
    case 0:e=s3k_sonic_load_plc(m,P1);break;
    case 1:e=s3k_tails_load_plc(m,P1);break;
    case 2:e=s3k_knuckles_load_plc_frame(m,gb(m,P1+FR));break;
    }
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    return e;
}
/* Delete_Referenced_Sprite (a1 = sign-extended word; writes to ROM space are ignored by the hardware) */
static void delete_referenced(S3kMemory *m,uint32_t a1){
    cpu_time(4,4);                                                                  /* TONGARA-EXTRAS: 68000 time: Delete_Referenced_Sprite: moveq, moveq */
    for(unsigned i=0;i<18u;i++)cpu_time(12,i<17u?10:14);                            /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    cpu_time(8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    if(a1<0xffff8000u)return;
    for(unsigned i=0;i<74u;i++)pb(m,a1+i,0);
}
/* Displace_PlayerOffObject */
static S3kResult displace_player(S3kMemory *m,uint32_t a0,Host *h,uint16_t *count){
    (void)h;(void)count;
    uint8_t st=gb(m,a0+ST);
    cpu_time(12,8,(st&0x18u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: Displace_PlayerOffObject: move.b, andi.b, beq.s */
    if(!(st&0x18u))cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_85988: rts */
    if(!(st&0x18u))return S3K_OK;                                                                     /* beq.s locret_85988 */
    cpu_time(20,(st&8u)?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
    if(st&8u)cpu_time(8,20,20);                                                     /* TONGARA-EXTRAS: 68000 time: lea, bclr, bset */
    cpu_time(20,(st&0x10u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_85970: bclr, beq.s */
    if(st&0x10u)cpu_time(8,20,20);                                                  /* TONGARA-EXTRAS: 68000 time: lea, bclr, bset */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_85988: rts */
    if(st&8u){                                                                                        /* bclr #p1_standing_bit */
        pb(m,a0+ST,(uint8_t)(gb(m,a0+ST)&~8u));
        pb(m,P1+ST,(uint8_t)((gb(m,P1+ST)&~8u)|2u));                                                  /* clear Status_OnObj, set Status_InAir */
    }
    if(gb(m,a0+ST)&0x10u){                                                                            /* loc_85970: bclr #p2_standing_bit */
        pb(m,a0+ST,(uint8_t)(gb(m,a0+ST)&~0x10u));
        pb(m,P2+ST,(uint8_t)((gb(m,P2+ST)&~8u)|2u));
    }
    return S3K_OK;
}
/* CreateChild8_TreeListRepeated: a chain of copies; parent3 = previous link, $44 = creator */
static S3kResult child8(S3kMemory *m,uint32_t a0,uint32_t table){
    unsigned created;return s3k_create_child8_tree_list_repeated(m,a0,&table,&created);
}
/* MoveSprite_Circular */
static S3kResult move_sprite_circular(S3kMemory *m,uint32_t a0){
    int32_t sine,cosine;
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: MoveSprite_Circular: move.b, jsr GetSineCosine */
    TRY(s3k_sine_cosine(&m->rom,gb(m,a0+60),&sine,&cosine));
    cpu_time(12,4);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    cpu_muls((int16_t)sine,0);                                                      /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: swap */
    cpu_muls((int16_t)cosine,0);                                                    /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(4,12,12,4,12,4,4,12,12,4,12,4,4,12,16);                                /* TONGARA-EXTRAS: 68000 time: swap, movea.w, move.w, add.w, move.b, ext.w, add.w, move.w, move.w, add.w, move.b, ext.w, add.w, move.w, rts */
    int32_t d2=(int32_t)(int16_t)gw(m,a0+58),d3=d2;
    d2=(int32_t)((int64_t)(int16_t)d2*(int16_t)sine);d2=(int32_t)(int16_t)((uint32_t)d2>>16);
    d3=(int32_t)((int64_t)(int16_t)d3*(int16_t)cosine);d3=(int32_t)(int16_t)((uint32_t)d3>>16);
    uint32_t p=PA(gw(m,a0+P46));
    pw(m,a0+X,(uint16_t)(gw(m,p+X)+(uint16_t)d2+(uint16_t)(int16_t)(int8_t)gb(m,a0+DX)));
    pw(m,a0+Y,(uint16_t)(gw(m,p+Y)+(uint16_t)d3+(uint16_t)(int16_t)(int8_t)gb(m,a0+DY)));
    return S3K_OK;
}
/* Art loader shared by Knuckles_Load_PLC_661E0 and sub_66236: mapping_frame -> PLC list -> Add_To_DMA_Queue */
static S3kResult plc_queue(S3kMemory *m,uint32_t a0,uint32_t plc,uint32_t art,uint16_t vram){
    int dust=art==MN_ArtUnc_DashDust;                                               /* TONGARA-EXTRAS: 68000 time: sub_66236 loads d6 first */
    if(dust)cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(4,12,12,gb(m,a0+FR)==gb(m,a0+58)?10:8);                                /* TONGARA-EXTRAS: 68000 time: moveq, move.b, cmp.b, beq.s */
    if(gb(m,a0+FR)==gb(m,a0+58))cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: rts */
    uint8_t d0=gb(m,a0+FR);if(d0==gb(m,a0+58))return S3K_OK;pb(m,a0+58,d0);
    uint16_t off;TRY(rom16(m,plc+2u*d0,&off));uint32_t a2=plc+(uint32_t)(int32_t)(int16_t)off;
    uint16_t n;TRY(rom16(m,a2,&n));a2+=2u;int16_t d5=(int16_t)(n-1u);
    cpu_time(12,12,4,18,8,4,d5<0?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.b, lea, add.w, adda.w, move.w, subq.w, bmi.s */
    if(d5<0)cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
    if(d5<0)return S3K_OK;
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    if(!dust)cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: move.l */
    uint16_t d4=vram;
    for(;d5>=0;--d5){
        uint16_t d1;TRY(rom16(m,a2,&d1));a2+=2u;
        uint16_t d3=(uint16_t)(((d1>>8)&0xf0u)+0x10u);
        uint32_t src=(uint32_t)(d1&0xfffu)*32u+art;uint16_t d2=d4;d4=(uint16_t)(d4+d3+d3);
        cpu_time(4,8,4,22,8,8,8,18,8,4,4,4,20);                                     /* TONGARA-EXTRAS: 68000 time: moveq, move.w, move.w, lsr.w, andi.w, addi.w, andi.w, lsl.l, add.l, move.w, add.w, add.w, jsr Add_To_DMA_Queue */
        int queued;TRY(s3k_dma_queue_add(m,src,d2,d3,&queued));
        cpu_time(d5>0?10:14);                                                       /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static S3kResult knuckles_load_plc_661e0(S3kMemory *m,uint32_t a0){return plc_queue(m,a0,MN_PLC_Knuckles,MN_ArtUnc_Knux,(uint16_t)(MN_ArtTile_CutsceneKnux*32u));}
S3kResult s3k_cutscene_knuckles_load_plc(S3kMemory *m,uint32_t object){return knuckles_load_plc_661e0(m,object);}
static S3kResult sub_66236(S3kMemory *m,uint32_t a0){return plc_queue(m,a0,MN_DPLC_DashSplashDrown,MN_ArtUnc_DashDust,(uint16_t)(MN_ArtTile_HPZKnuxBossDust*32u));}
static void sub_6628c(S3kMemory *m,uint32_t a0){                                                        /* sub_6628C */
    pb(m,a0+0x3c,(uint8_t)(gb(m,a0+0x3c)+gb(m,a0+0x40)));
    uint8_t t=(uint8_t)(gb(m,a0+0x39)-1u);pb(m,a0+0x39,t);
    cpu_time(12,16,16,(t&0x80u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: sub_6628C: move.b, add.b, subq.b, bpl.s */
    if(t&0x80u)cpu_time(20,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, neg.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_662A4: rts */
    if(!(t&0x80u))return;
    pb(m,a0+0x39,gb(m,a0+0x30));pb(m,a0+0x40,(uint8_t)(0u-gb(m,a0+0x40)));
}
static void sub_662a6(S3kMemory *m,uint32_t a0){                                                        /* sub_662A6 */
    cpu_time(4,12,8,12,8,8,12,16);                                                  /* TONGARA-EXTRAS: 68000 time: sub_662A6: moveq, move.b, addi.b, rol.b, andi.b, addi.b, move.b, rts */
    uint8_t d0=(uint8_t)(gb(m,a0+0x3c)+0x10u);d0=(uint8_t)((d0<<3)|(d0>>5));d0&=7u;d0=(uint8_t)(d0+0x13u);pb(m,a0+FR,d0);
}
static S3kResult sub_66348(Host *h,S3kMemory *m,uint32_t a0){                                           /* sub_66348 */
    cpu_time(16,(gb(m,a0+ST)&0x40u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: sub_66348: btst, beq.s */
    if(!(gb(m,a0+ST)&0x40u))cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: locret_66370: rts */
    if(!(gb(m,a0+ST)&0x40u))return S3K_OK;
    cpu_time(12,gb(m,a0+ANI)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(!gb(m,a0+ANI))cpu_time(16,4,20);                                             /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
    if(!gb(m,a0+ANI)){pb(m,a0+ANI,0x30);TRY(sfx(h,m,MN_sfx_BossHit));}
    uint8_t t=(uint8_t)(gb(m,a0+ANI)-1u);pb(m,a0+ANI,t);
    cpu_time(16,t?10:8);                                                            /* TONGARA-EXTRAS: 68000 time: loc_66364: subq.b, bne.s */
    if(!t)cpu_time(20);                                                             /* TONGARA-EXTRAS: 68000 time: bclr */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_66370: rts */
    if(t)return S3K_OK;
    pb(m,a0+ST,(uint8_t)(gb(m,a0+ST)&~0x40u));return S3K_OK;
}
static S3kResult sub_66372(Host *h,S3kMemory *m,uint32_t a0){                                           /* sub_66372 */
    cpu_time(12,gb(m,a0+COLF)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: sub_66372: tst.b, bne.s */
    if(gb(m,a0+COLF))cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_663B8: rts */
    if(gb(m,a0+COLF))return S3K_OK;
#if DCRSDK_FIX_EGGMAN_HITS
    if(dcrsdk_feature(m,DCRSDK_FEATURE_FIX_EGGMAN_HITS))pb(m,a0+COLP,0xff);   /* TONGARA-EXTRAS: BUG FIXES: EGGMAN 255 HITS: hits never run out */
#endif
    cpu_time(12,gb(m,a0+ANI)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(!gb(m,a0+ANI))cpu_time(16,4,20);                                             /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
    if(!gb(m,a0+ANI)){pb(m,a0+ANI,0x20);TRY(sfx(h,m,MN_sfx_BossHit));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: bset */
    pb(m,a0+ST,(uint8_t)(gb(m,a0+ST)|0x40u));}
    cpu_time(4,16,(gb(m,a0+ANI)&1u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_66392: moveq, btst, bne.s */
    if(!(gb(m,a0+ANI)&1u))cpu_time(8);                                              /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(20,8,12,12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_663A0: jsr sub_7A614, sub_7A614: lea, lea, jmp CopyWordData_3 */
    uint16_t d0=0;if(!(gb(m,a0+ANI)&1u))d0=(uint16_t)(d0+2u*2u);                                       /* bug kept: should be 2*3 */
    TRY(s3k_copy_word_data(m,MN_word_7A622,MN_word_7A628+d0,3));                                     /* sub_7A614 */
    uint8_t t=(uint8_t)(gb(m,a0+ANI)-1u);pb(m,a0+ANI,t);
    cpu_time(16,t?10:8);                                                            /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if(!t)cpu_time(20,20);                                                          /* TONGARA-EXTRAS: 68000 time: bclr, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_663B8: rts */
    if(t)return S3K_OK;
    pb(m,a0+ST,(uint8_t)(gb(m,a0+ST)&~0x40u));pb(m,a0+COLF,gb(m,a0+37));return S3K_OK;
}

/* ---- raw animation variants that return the result register ---------------------------------------------------- */
/* Animate_RawCheckResult: *d2 = 1 frame changed, 0 timer running, -1 command (restart/jump/custom code).  The custom-code command
   ($F4) reaches loc_84576 through a jsr, so when the callback returns anim_frame is cleared and d2 = -1 like the other commands. */
static S3kResult raw_check_result_table(Host *h,S3kMemory *m,uint32_t a0,uint32_t a1,uint16_t *count,int *d2,int *custom){
    *d2=0;*custom=0;
    uint8_t t=(uint8_t)(gb(m,a0+AT)-1u);pb(m,a0+AT,t);
    cpu_time(16,(t&0x80u)?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: Animate_RawNoSSTCheckResult: subq.b, bpl.s */
    if(!(t&0x80u))cpu_time(4,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_8453E: moveq, rts */
    if(!(t&0x80u))return S3K_OK;                     /* bpl */
    uint16_t d0=(uint16_t)(gb(m,a0+AF)+1u);pb(m,a0+AF,(uint8_t)d0);
    uint32_t a2=a1+1u+d0;uint8_t d1;TRY(rom8(m,a2,&d1));a2++;
    cpu_time(4,12,4,12,12,4,8,8,d1==0xffu?10:8);                                    /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addq.w, move.b, lea, moveq, move.b, cmpi.b, beq.s */
    if(d1!=0xffu)cpu_time(16,12,4,16);                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.b, moveq, rts */
    if(d1!=0xffu){uint8_t t0;TRY(rom8(m,a1,&t0));pb(m,a0+AT,t0);pb(m,a0+FR,d1);*d2=1;return S3K_OK;}
    uint8_t c;TRY(rom8(m,a2,&c));a2++;d1=(uint8_t)(0u-c);                                             /* loc_84542 */
    cpu_time(8,4,22);                                                               /* TONGARA-EXTRAS: 68000 time: loc_84542: move.b, neg.b, jsr off_84552 */
    if(d1==4)cpu_time(10);                                                          /* TONGARA-EXTRAS: 68000 time: bra.w loc_8456A */
    if(d1==8)cpu_time(10,8,4,12,16);                                                /* TONGARA-EXTRAS: 68000 time: bra.w loc_8455E, loc_8455E: move.b, ext.w, lea, move.l */
    if(d1==4||d1==8)cpu_time(20,16,16);                                             /* TONGARA-EXTRAS: 68000 time: loc_8456A: move.b, move.b, rts */
    if(d1==12)cpu_time(10,16,16,8);                                                 /* TONGARA-EXTRAS: 68000 time: bra.w loc_84576, loc_84576: clr.b, movea.l, jmp (a1) */
    if(d1==4||d1==8||d1==12)cpu_time(16,4,16);                                      /* TONGARA-EXTRAS: 68000 time: clr.b, moveq, rts */
    switch(d1){
    case 8:{uint8_t o;TRY(rom8(m,a2,&o));a1=a1+(uint32_t)(int32_t)(int8_t)o;pl(m,a0+A30,a1);}          /* loc_8455E */
        /* fall through */
    case 4:{uint8_t b,t0;TRY(rom8(m,a1+1u,&b));TRY(rom8(m,a1,&t0));pb(m,a0+FR,b);pb(m,a0+AT,t0);break;}   /* loc_8456A */
    case 12:{pb(m,a0+AT,0);uint32_t a=a0;TRY(run(h,m,gl(m,a0+A34),&a,count));break;}                  /* loc_84576 */
    default:return S3K_UNMAPPED;
    }
    pb(m,a0+AF,0);*d2=-1;return S3K_OK;
}
static S3kResult raw_check_result(Host *h,S3kMemory *m,uint32_t a0,uint16_t *count,int *d2,int *custom){
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: Animate_RawCheckResult: movea.l */
    return raw_check_result_table(h,m,a0,gl(m,a0+A30),count,d2,custom);}
/* Animate_Raw2MultiDelay: *d2 as above; the original flags are Z set except after a plain frame change */
static S3kResult raw2_multi_delay(Host *h,S3kMemory *m,uint32_t a0,uint16_t *count,int *d2){
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: Animate_Raw2MultiDelay: movea.l */
    return s3k_animate_raw2_multi_delay(m,a0,gl(m,a0+A30),count,run,h,d2);
}

static S3kResult anim_cr(Host *h,S3kMemory *m,uint32_t a0,uint16_t *count){int d2,custom;return raw_check_result(h,m,a0,count,&d2,&custom);}
static S3kResult anim_r2(Host *h,S3kMemory *m,uint32_t a0,uint16_t *count){int d2;return raw2_multi_delay(h,m,a0,count,&d2);}
static S3kResult anim_nosst(Host *h,S3kMemory *m,uint32_t a0,uint32_t table,uint16_t *count){
    uint32_t a=a0;return s3k_animate_raw_no_sst(m,&a,table,count,run,h);
}

/* ---- loc_660BE: how a touched player reacts, using the four-entry table in a3 ------------------------------------- */
static S3kResult call_table(Host *h,S3kMemory *m,uint32_t a0,uint32_t a3,unsigned entry,uint16_t *count){
    if(entry)cpu_time(16,8);                                                        /* TONGARA-EXTRAS: 68000 time: movea.l, jmp (a4) */
    else cpu_time(12,8);                                                            /* TONGARA-EXTRAS: 68000 time: movea.l, jmp (a4) */
    uint32_t code;TRY(rom32(m,a3+4u*entry,&code));uint32_t a=a0;return run(h,m,code,&a,count);   /* movea.l n(a3),a4 / jmp (a4) */
}
static S3kResult sub_660e2(Host *h,S3kMemory *m,uint32_t a0,uint32_t a3,uint16_t d0,uint16_t *count){
    cpu_time(16,(gb(m,a0+F38)&0x10u)?10:12);                                        /* TONGARA-EXTRAS: 68000 time: sub_660E2: btst, bne.w */
    if(gb(m,a0+F38)&0x10u)cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_6206C: rts */
    if(gb(m,a0+F38)&0x10u)return S3K_OK;
    uint32_t a1=PA(d0);h->a1=a1;
    uint8_t d4=(gb(m,a0+RF)&1u)?0xffu:0u;
    cpu_time(4,16,(gb(m,a0+RF)&1u)?6:4,12,12,gw(m,a1+X)<gw(m,a0+X)?8:10);           /* TONGARA-EXTRAS: 68000 time: movea.w, btst, sne, move.w, cmp.w, bhs.s */
    if(gw(m,a1+X)<gw(m,a0+X))cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: not.b */
    if(gw(m,a1+X)<gw(m,a0+X))d4=(uint8_t)~d4;                                                          /* bhs: keep */
    cpu_time(4,d4?10:8);                                                            /* TONGARA-EXTRAS: 68000 time: loc_66102: tst.b, bne.s */
    if(!d4){
        int16_t d2=(int16_t)(gw(m,a1+Y)-gw(m,a0+Y));
        cpu_time(12,12,d2<0?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, bpl.s */
        if(d2<0)cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(d2<0)d2=(int16_t)-d2;
        cpu_time(8,(uint16_t)d2<0x10u?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_66112: cmpi.w, bhs.s */
        if((uint16_t)d2<0x10u){                                                                         /* loc_66102 */
            cpu_time(16,gb(m,a1+ANI)!=2u?8:10);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
            if(gb(m,a1+ANI)!=2u)cpu_time(16,(gb(m,a1+SS)&2u)?10:12);                /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
            if(gb(m,a1+ANI)!=2u&&(gb(m,a1+SS)&2u)){uint32_t a=a0;return run(h,m,MN_loc_6429E,&a,count);}   /* bne.w loc_6429E */
            return call_table(h,m,a0,a3,0,count);                                                       /* loc_6612A */
        }
    }
    cpu_time(16,gb(m,a1+ANI)!=2u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_66134: cmpi.b, beq.s */
    if(gb(m,a1+ANI)!=2u)cpu_time(16,(gb(m,a1+SS)&2u)?10:12);                        /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if(gb(m,a1+ANI)!=2u&&(gb(m,a1+SS)&2u)){uint32_t a=a0;return run(h,m,MN_loc_6429E,&a,count);}       /* loc_66134 */
    return call_table(h,m,a0,a3,2,count);                                                               /* loc_66146 */
}
static S3kResult react(Host *h,S3kMemory *m,uint32_t a0,uint32_t a3,uint16_t *count){                   /* loc_660BE */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_660BE: lea, jsr Check_PlayerInRange */
    uint32_t d0;TRY(s3k_check_player_in_range(m,a0,MN_word_66152,&d0));
    cpu_time(4,!d0?10:12);                                                          /* TONGARA-EXTRAS: 68000 time: tst.l, beq.w */
    if(!d0)cpu_time(16);                                                            /* TONGARA-EXTRAS: 68000 time: locret_6206C: rts */
    if(!d0)return S3K_OK;
    cpu_time(4,(uint16_t)d0?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if((uint16_t)d0)cpu_time(12,18);                                                /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w sub_660E2 */
    if((uint16_t)d0)TRY(sub_660e2(h,m,a0,a3,(uint16_t)d0,count));
    if((uint16_t)d0)cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    d0=(d0<<16)|(d0>>16);
    cpu_time(4,4,!(uint16_t)d0?10:12);                                              /* TONGARA-EXTRAS: 68000 time: loc_660DA: swap, tst.w, beq.w */
    if(!(uint16_t)d0)cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_6206C: rts */
    if(!(uint16_t)d0)return S3K_OK;
    return sub_660e2(h,m,a0,a3,(uint16_t)d0,count);
}

/* ---- the Knuckles routines (off_63E1E) ------------------------------------------------------------------------ */
static void to_grab(S3kMemory *m,uint32_t a0,uint8_t frame){pw(m,a0+P44,2);pl(m,a0+MAP,MN_Map_HPZKnucklesGrab);pb(m,a0+FR,frame);}
static void to_knux(S3kMemory *m,uint32_t a0,uint8_t frame){pw(m,a0+P44,0);pl(m,a0+MAP,MN_Map_Knuckles);pb(m,a0+FR,frame);}
static void follow_claw(S3kMemory *m,uint32_t a0){                                                       /* loc_64812 */
    cpu_time(12,12,8,12,20,16);                                                     /* TONGARA-EXTRAS: 68000 time: loc_64812: movea.w, move.w, subi.w, move.w, move.w, rts */
    uint32_t a1=PA(gw(m,MN__unkFABA));pw(m,a0+X,(uint16_t)(gw(m,a1+X)-0xcu));pw(m,a0+Y,gw(m,a1+Y));
}
static S3kResult loc_64930(Host *h,S3kMemory *m,uint32_t a0){
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_64930: lea, jsr CreateChild6_Simple */
    (void)h;uint32_t a1;int made;TRY(child6(m,a0,MN_Child6_CreateBossExplosion,&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(made)cpu_time(16,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_64950: rts */
    if(!made)return S3K_OK;
    pb(m,a1+SUB,0x14);pw(m,a1+X,0x1880);pw(m,a1+Y,0x3d0);return S3K_OK;
}
static S3kResult loc_641c4(Host *h,S3kMemory *m,uint32_t a0){
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_641C4: move.b, jsr Find_SonicTails */
    pb(m,a0+RT,0x12);uint16_t d0,d1,d2,d3;uint32_t a1;s3k_find_sonic_tails(m,a0,&d0,&d1,&d2,&d3,&a1);h->a1=a1;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_66094 */
    sub_66094(m,a0,d0);
    cpu_time(16,16,16,8,12);                                                        /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, move.w, lea, jmp Set_Raw_Animation */
    pw(m,a0+XV,0);pw(m,a0+YV,0);pw(m,a0+W2E,60-1);set_raw(m,a0,MN_byte_667F5);return S3K_OK;
}
static S3kResult loc_64066(Host *h,S3kMemory *m,uint32_t a0){
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_64066: move.b, jsr Find_SonicTails */
    pb(m,a0+RT,8);uint16_t d0,d1,d2,d3;uint32_t a1;s3k_find_sonic_tails(m,a0,&d0,&d1,&d2,&d3,&a1);h->a1=a1;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_66094 */
    sub_66094(m,a0,d0);
    cpu_time(16,16,24,8,12);                                                        /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, move.l, lea, jmp Set_Raw_Animation */
    pw(m,a0+XV,0);pw(m,a0+YV,0);pl(m,a0+A34,MN_loc_6401C);set_raw(m,a0,MN_byte_667CC);return S3K_OK;
}
static void loc_63ebe(S3kMemory *m,uint32_t a0){
    cpu_time(16,16,16,16,8,12);                                                     /* TONGARA-EXTRAS: 68000 time: loc_63EBE: move.b, clr.b, clr.w, clr.w, lea, jmp Set_Raw_Animation */
    pb(m,a0+RT,0);pb(m,a0+F39,0);pw(m,a0+XV,0);pw(m,a0+YV,0);set_raw(m,a0,MN_byte_66771);
}
static S3kResult loc_660ae(Host *h,S3kMemory *m,uint32_t a0){                                            /* loc_660AE */
    uint32_t a1=h->a1;
    cpu_time(16,(gb(m,a1+SS)&2u)?10:12);                                            /* TONGARA-EXTRAS: 68000 time: loc_660AE: btst, bne.w */
    if(gb(m,a1+SS)&2u)cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: locret_6206C: rts */
    else cpu_time(12);                                                              /* TONGARA-EXTRAS: 68000 time: jmp HurtCharacter_Directly */
    if(!(gb(m,a1+SS)&2u))cpu_time(4,4,20);                                          /* TONGARA-EXTRAS: 68000 time: HurtCharacter_Directly: movea.l, movea.l, jsr HurtCharacter */
    if(gb(m,a1+SS)&2u)return S3K_OK;                                                  /* btst #Status_InAir,status_secondary(a1) */
    S3kResult e=s3k_hurt_character(m,a1,a0,h->bus,h->user);                                             /* HurtCharacter_Directly */
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    return e;
}
static S3kResult loc_660a6(Host *h,S3kMemory *m,uint32_t a0){
    cpu_time(12,gb(m,h->a1+A34)?10:12);                                             /* TONGARA-EXTRAS: 68000 time: loc_660A6: tst.b, bne.w */
    if(gb(m,h->a1+A34))cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_6206C: rts */
    if(gb(m,h->a1+A34))return S3K_OK;
    return loc_660ae(h,m,a0);
}
static S3kResult loc_63f7a(Host *h,S3kMemory *m,uint32_t a0){
    uint32_t a1=h->a1;pb(m,a0+RT,4);pl(m,a0+A34,MN_loc_63EBE);
    uint16_t d3=0x2c0,d4=(uint16_t)-0x20;
    cpu_time(16,24,8,8,16,(gb(m,a0+RF)&1u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_63F7A: move.b, move.l, move.w, move.w, btst, bne.s */
    if(!(gb(m,a0+RF)&1u))cpu_time(4,4);                                             /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
    if(!(gb(m,a0+RF)&1u)){d3=(uint16_t)-d3;d4=(uint16_t)-d4;}
    pw(m,a0+XV,d3);pw(m,a0+0x40,d4);
    int16_t d0=sw(m,a1+XV),d1=0x100,d2=-0x100;
    cpu_time(12,12,12,8,8,4,d0<d2?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_63F9C: move.w, move.w, move.w, move.w, move.w, cmp.w, blt.s */
    if(!(d0<d2)){                                                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,d0>=d1?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: cmp.w, bge.s */
        if(d0<d1){                                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,d0>=0?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
            if(d0<0)cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: loc_63FBE: move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,12,16,16,8,12);                                                      /* TONGARA-EXTRAS: 68000 time: loc_63FC0: neg.w, move.w, neg.w, neg.w, lea, jmp Set_Raw_Animation */
    if(!(d0<d2)&&d0<d1){if(d0>=0)d0=d1;else d0=d2;}                                                      /* blt / bge, then bpl */
    d0=(int16_t)-d0;pw(m,a1+XV,(uint16_t)d0);pw(m,a1+YV,(uint16_t)-sw(m,a1+YV));pw(m,a1+GV,(uint16_t)-sw(m,a1+GV));
    set_raw(m,a0,MN_byte_667B4);return S3K_OK;
}
static S3kResult loc_63ff8(Host *h,S3kMemory *m,uint32_t a0){
    uint32_t a1=h->a1;
    cpu_time(12,gb(m,a1+A34)?10:12);                                                /* TONGARA-EXTRAS: 68000 time: loc_63FF8: tst.b, bne.w */
    if(gb(m,a1+A34))cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_6206C: rts */
    else cpu_time(16,16,16,10);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, bra.w loc_660AE */
    if(gb(m,a1+A34))return S3K_OK;
    pb(m,a0+RT,6);pb(m,a0+FR,0xde);pw(m,a0+W2E,7);return loc_660ae(h,m,a0);
}
static S3kResult loc_6429e(Host *h,S3kMemory *m,uint32_t a0){
    cpu_time(20,4,20);                                                              /* TONGARA-EXTRAS: 68000 time: loc_6429E: bset, moveq, jsr Play_SFX */
    uint32_t a1=h->a1;pb(m,a0+F38,(uint8_t)(gb(m,a0+F38)|1u));TRY(sfx(h,m,MN_sfx_FloorThump));
    cpu_time(8,12,12,gw(m,a1+X)<gw(m,a0+X)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.w, sub.w, bcs.s */
    if(!(gw(m,a1+X)<gw(m,a0+X)))cpu_time(4);                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
    uint16_t d3=0x300;if(!(gw(m,a1+X)<gw(m,a0+X)))d3=(uint16_t)-d3;                                    /* bcs: keep */
    pw(m,a0+XV,d3);pw(m,a0+YV,(uint16_t)-0x300);
    uint8_t cp=(uint8_t)(gb(m,a0+COLP)-1u);pb(m,a0+COLP,cp);
    cpu_time(12,16,16,cp?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_642BC: move.w, move.w, subq.b, beq.s */
    if(!cp){                                                                                           /* loc_64310 */
        cpu_time(16,16,16,24,16,20,16,20);                                          /* TONGARA-EXTRAS: 68000 time: loc_64310: move.b, clr.b, move.w, move.l, move.b, bset, move.b, jsr AllocateObject */
        pb(m,a0+RT,0x18);pb(m,MN_Update_HUD_timer,0);to_grab(m,a0,2);pb(m,a0+F38,(uint8_t)(gb(m,a0+F38)|0x10u));
        pb(m,MN_Current_music+1u,MN_mus_LRZ2);
        uint32_t c;int made;TRY(allocate(m,MN_Obj_Song_Fade_Transition,&c,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(made)cpu_time(20,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_6434E: rts */
        if(made)pb(m,c+SUB,MN_mus_LRZ2);
        return S3K_OK;
    }
    cpu_time(16,16,24,16,8,12);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, move.b, lea, jmp Set_Raw_Animation */
    pb(m,a0+RT,0x16);to_knux(m,a0,0x8d);set_raw(m,a0,MN_byte_667BC);return S3K_OK;
}

static S3kResult knux_state(Host *h,S3kMemory *m,uint32_t a0,uint16_t *count){
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t r=gb(m,a0+RT);if(r>0x5cu||(r&1u))return S3K_UNMAPPED;
    uint16_t d0,d1,d2,d3;uint32_t a1;int16_t fd;int d2r;int made;
    switch(r){
    case 0x00:{                                                                                        /* loc_63E7C */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_63E7C: jsr Animate_Raw2MultiDelay */
        TRY(raw2_multi_delay(h,m,a0,count,&d2r));
        cpu_time(4,d2r<0?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if(d2r<0)cpu_time(16,(gb(m,MN__unkFAB8)&1u)?8:10);                          /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(d2r<0&&(gb(m,MN__unkFAB8)&1u)){                                                              /* tst.w d2 / bpl.s */
            uint8_t n=(uint8_t)(gb(m,a0+F39)+1u);
            cpu_time(12,4,8,n>=2u?10:12);                                           /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, bhs.w */
            if(n>=2u)return loc_641c4(h,m,a0);
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.b */
            pb(m,a0+F39,n);
        }
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_63EA0: jsr Find_SonicTails */
        s3k_find_sonic_tails(m,a0,&d0,&d1,&d2,&d3,&a1);h->a1=a1;                                         /* loc_63EA0 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_66094 */
        sub_66094(m,a0,d0);
        cpu_time(8,d3>=0x40u?10:12);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w */
        if(d3<0x40u)cpu_time(8,d2>=0x30u?10:12);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w */
        if(d3>=0x40u||d2>=0x30u)cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_6206C: rts */
        else cpu_time(10,16,16,16,8,12);                                            /* TONGARA-EXTRAS: 68000 time: bra.w loc_63F20, loc_63F20: move.b, move.b, move.w, lea, jmp Set_Raw_Animation */
        if(d3>=0x40u||d2>=0x30u)return S3K_OK;
        pb(m,a0+RT,2);pb(m,a0+FR,0xda);pw(m,a0+W2E,(2*60)-1);set_raw(m,a0,MN_byte_667AD);return S3K_OK;   /* loc_63F20 */
    }
    case 0x02:{                                                                                        /* loc_63EDA */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_63EDA: jsr Animate_RawCheckResult */
        TRY(anim_cr(h,m,a0,count));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Find_SonicTails */
        s3k_find_sonic_tails(m,a0,&d0,&d1,&d2,&d3,&a1);h->a1=a1;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_66094 */
        sub_66094(m,a0,d0);
        cpu_time(8,d3>=0x10u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(d3<0x10u)cpu_time(8,d2>=0x20u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(d3<0x10u&&d2<0x20u)cpu_time(16,gb(m,a1+ANI)!=2u?10:12);                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.w */
        if(d3<0x10u&&d2<0x20u&&gb(m,a1+ANI)!=2u)return loc_63ff8(h,m,a0);
        uint16_t t=(uint16_t)(gw(m,a0+W2E)-1u);pw(m,a0+W2E,t);                                           /* loc_63F00 */
        cpu_time(16,(t&0x8000u)?10:12);                                             /* TONGARA-EXTRAS: 68000 time: loc_63F00: subq.w, bmi.w */
        if(t&0x8000u)return loc_64066(h,m,a0);
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bra.w loc_660BE */
        return react(h,m,a0,MN_off_63F10,count);
    }
    case 0x04:{                                                                                        /* loc_63F3C */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_63F3C: jsr sub_6615A */
        sub_6615a(m,a0);
        cpu_time(12,gw(m,a0+XV)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if(gw(m,a0+XV))cpu_time(12,4,12,20);                                        /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, jsr MoveSprite2 */
        if(gw(m,a0+XV)){pw(m,a0+XV,(uint16_t)(gw(m,a0+XV)+gw(m,a0+0x40)));move_sprite(m,a0,1);}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_63F58: jsr Animate_Raw2MultiDelay */
        TRY(raw2_multi_delay(h,m,a0,count,&d2r));                                                        /* bmi.w never taken: the routine ends with clr.b */
        cpu_time(12,8,10);                                                          /* TONGARA-EXTRAS: 68000 time: bmi.w, lea, bra.w loc_660BE */
        return react(h,m,a0,MN_off_63F6A,count);
    }
    case 0x06:{                                                                                        /* loc_63FD8 */
        uint16_t t=(uint16_t)(gw(m,a0+W2E)-1u);pw(m,a0+W2E,t);
        cpu_time(16,(t&0x8000u)?10:12);                                             /* TONGARA-EXTRAS: 68000 time: loc_63FD8: subq.w, bmi.w */
        if(t&0x8000u){loc_63ebe(m,a0);return S3K_OK;}
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bra.w loc_660BE */
        return react(h,m,a0,MN_off_63FE8,count);
    }
    case 0x08:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64016: jmp Animate_RawCheckResult */
        return anim_cr(h,m,a0,count);                                                            /* loc_64016 */
    case 0x0a:                                                                                         /* loc_6403A */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6403A: jsr Animate_RawCheckResult */
        TRY(anim_cr(h,m,a0,count));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        move_sprite(m,a0,0);
        cpu_time(12,(gw(m,a0+YV)&0x8000u)?12:10);                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.w */
        if(!(gw(m,a0+YV)&0x8000u)){                                                                    /* loc_640DC */
            cpu_time(16,16,8,16,(gb(m,a0+RF)&1u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: loc_640DC: move.b, move.b, move.w, btst, beq.s */
            if(gb(m,a0+RF)&1u)cpu_time(4);                                          /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(12,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: loc_640F6: move.w, move.w, rts */
            pb(m,a0+RT,0xc);pb(m,a0+FR,0xc0);pw(m,a0+XV,(gb(m,a0+RF)&1u)?(uint16_t)-0x400:0x400);pw(m,a0+YV,0x80);return S3K_OK;
        }
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bra.w loc_660BE */
        return react(h,m,a0,MN_off_64056,count);
    case 0x0c:{                                                                                        /* loc_64090 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64090: jsr sub_6615A */
        sub_6615a(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite(m,a0,1);
        cpu_time(12,gw(m,a0+XV)?12:10);                                             /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
        if(gw(m,a0+XV)){
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Find_SonicTails */
            s3k_find_sonic_tails(m,a0,&d0,&d1,&d2,&d3,&a1);h->a1=a1;
            cpu_time(8,d2<0x30u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
            if(!(d2<0x30u)){
                uint8_t d4=(gb(m,a0+RF)&1u)?0xffu:0u;if(d0)d4=(uint8_t)~d4;
                cpu_time(16,(gb(m,a0+RF)&1u)?6:4,4,d0?8:10);                        /* TONGARA-EXTRAS: 68000 time: btst, sne, tst.w, beq.s */
                if(d0)cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: not.b */
                cpu_time(4,!d4?10:12);                                              /* TONGARA-EXTRAS: 68000 time: loc_640BE: tst.b, beq.w */
                if(!d4)goto loc_64132;
            }
            cpu_time(8,10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_640C4: lea, bra.w loc_660BE */
            return react(h,m,a0,MN_off_640CC,count);                                                  /* loc_640C4 */
        }
    loc_64132:
        cpu_time(16,20,16,8,12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_64132: move.b, bchg, clr.w, lea, jmp Set_Raw_Animation */
        pb(m,a0+RT,0xe);pb(m,a0+RF,(uint8_t)(gb(m,a0+RF)^1u));pw(m,a0+XV,0);set_raw(m,a0,MN_byte_667D4);return S3K_OK;
    }
    case 0x0e:                                                                                         /* loc_64102 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64102: jsr Animate_Raw2MultiDelay */
        TRY(raw2_multi_delay(h,m,a0,count,&d2r));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        move_sprite(m,a0,0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        TRY(obj_floor(m,a0,&fd));
        cpu_time(4,fd<0?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w */
        if(fd<0){                                                                                      /* loc_64164 */
            cpu_time(16,16,16,24,8,12);                                             /* TONGARA-EXTRAS: 68000 time: loc_64164: add.w, move.b, clr.w, move.l, lea, jmp Set_Raw_Animation */
            pw(m,a0+Y,(uint16_t)(gw(m,a0+Y)+(uint16_t)fd));pb(m,a0+RT,0x10);pw(m,a0+YV,0);pl(m,a0+A34,MN_loc_63EBE);
            set_raw(m,a0,MN_byte_667E0);return S3K_OK;
        }
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bra.w loc_660BE */
        return react(h,m,a0,MN_off_64122,count);
    case 0x10:                                                                                         /* loc_6414C */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6414C: jsr Animate_RawCheckResult */
        TRY(anim_cr(h,m,a0,count));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Find_SonicTails */
        s3k_find_sonic_tails(m,a0,&d0,&d1,&d2,&d3,&a1);h->a1=a1;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_66094 */
        sub_66094(m,a0,d0);
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bra.w loc_660BE */
        return react(h,m,a0,MN_off_63F10,count);
    case 0x12:{                                                                                        /* loc_64184 */
        vints=gb(m,MN_V_int_run_count+3u);                                          /* TONGARA-EXTRAS: 68000 time: the move.b's read */
        cpu_time(12,8,(vints&0xfu)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_64184: move.b, andi.b, bne.s */
        if(!(vints&0xfu))cpu_time(4,20);                                            /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        if(!(vints&0xfu))TRY(sfx(h,m,MN_sfx_Roll));                                 /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        if(!(gb(m,MN_V_int_run_count+3u)&0xfu))TRY(sfx(h,m,MN_sfx_Roll));
#endif
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64196: jsr Animate_RawCheckResult */
        TRY(anim_cr(h,m,a0,count));
        uint16_t t=(uint16_t)(gw(m,a0+W2E)-1u);pw(m,a0+W2E,t);
        cpu_time(16,(t&0x8000u)?10:12);                                             /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.w */
        if(t&0x8000u){                                                                                 /* loc_64222 */
            cpu_time(16,20,8,8,16,(gb(m,a0+RF)&1u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: loc_64222: move.b, bset, move.w, move.w, btst, beq.s */
            if(gb(m,a0+RF)&1u)cpu_time(4,4);                                        /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
            cpu_time(12,12,16,8,12);                                                /* TONGARA-EXTRAS: 68000 time: loc_64242: move.w, move.w, addq.w, lea, jmp Set_Raw_Animation */
            pb(m,a0+RT,0x14);pb(m,a0+F38,(uint8_t)(gb(m,a0+F38)|1u));
            uint16_t x=0x800,v=(uint16_t)-0x10;if(gb(m,a0+RF)&1u){x=(uint16_t)-x;v=(uint16_t)-v;}
            pw(m,a0+XV,x);pw(m,a0+0x40,v);pw(m,a0+Y,(uint16_t)(gw(m,a0+Y)+4u));set_raw(m,a0,MN_byte_667C1);return S3K_OK;
        }
        cpu_time(16,t!=43?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if(t==43)cpu_time(20,8,20);                                                 /* TONGARA-EXTRAS: 68000 time: bclr, lea, jsr CreateChild6_Simple */
        if(t==43){pb(m,a0+F38,(uint8_t)(gb(m,a0+F38)&~1u));TRY(child6(m,a0,MN_ChildObjDat_665FC,NULL,NULL));}
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: loc_641BC: lea, bra.w loc_660BE */
        return react(h,m,a0,MN_off_64056,count);
    }
    case 0x14:                                                                                         /* loc_641EC */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_641EC: jsr Animate_RawCheckResult */
        TRY(anim_cr(h,m,a0,count));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_6615A */
        sub_6615a(m,a0);
        cpu_time(12,gw(m,a0+XV)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if(!gw(m,a0+XV))cpu_time(20,16,10);                                         /* TONGARA-EXTRAS: 68000 time: bchg, subq.w, bra.w loc_63EBE */
        if(!gw(m,a0+XV)){pb(m,a0+RF,(uint8_t)(gb(m,a0+RF)^1u));pw(m,a0+Y,(uint16_t)(gw(m,a0+Y)-4u));loc_63ebe(m,a0);return S3K_OK;}
        cpu_time(12,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_6420C: move.w, add.w, jsr MoveSprite2 */
        pw(m,a0+XV,(uint16_t)(gw(m,a0+XV)+gw(m,a0+0x40)));move_sprite(m,a0,1);                          /* loc_6420C */
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bra.w loc_660BE */
        return react(h,m,a0,MN_off_64056,count);
    case 0x16:{                                                                                        /* loc_64258 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64258: jsr Animate_RawCheckResult */
        TRY(anim_cr(h,m,a0,count));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_6615A */
        sub_6615a(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        move_sprite(m,a0,0);
        cpu_time(12,(gw(m,a0+YV)&0x8000u)?10:12);                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w */
        if(gw(m,a0+YV)&0x8000u)cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: locret_6206C: rts */
        if(gw(m,a0+YV)&0x8000u)return S3K_OK;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        TRY(obj_floor(m,a0,&fd));
        cpu_time(4,fd>=0?10:12);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.w */
        if(fd>=0)cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: locret_6206C: rts */
        if(fd>=0)return S3K_OK;
        pw(m,a0+Y,(uint16_t)(gw(m,a0+Y)+(uint16_t)fd));
        int16_t dd=(int16_t)(gw(m,MN_Camera_X_pos)+0xa0u-gw(m,a0+X));
        cpu_time(16,12,8,12,dd<0?8:10);                                             /* TONGARA-EXTRAS: 68000 time: add.w, move.w, addi.w, sub.w, bpl.s */
        if(dd<0)cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(dd<0)dd=(int16_t)-dd;
        cpu_time(8,(uint16_t)dd<0x60u?10:12);                                       /* TONGARA-EXTRAS: 68000 time: loc_64292: cmpi.w, blo.w */
        if((uint16_t)dd<0x60u)return loc_641c4(h,m,a0);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_64066 */
        return loc_64066(h,m,a0);
    }
    case 0x18:                                                                                         /* loc_642F0 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_642F0: jsr sub_6615A */
        sub_6615a(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        move_sprite(m,a0,0);
        cpu_time(12,(gw(m,a0+YV)&0x8000u)?10:12);                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w */
        if(gw(m,a0+YV)&0x8000u)cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: locret_6206C: rts */
        if(gw(m,a0+YV)&0x8000u)return S3K_OK;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        TRY(obj_floor(m,a0,&fd));
        cpu_time(4,fd<0?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(fd>=0)cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if(fd>=0)return S3K_OK;
        cpu_time(16,16,24,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_64356: add.w, move.b, move.l, moveq, jsr Play_SFX */
        pw(m,a0+Y,(uint16_t)(gw(m,a0+Y)+(uint16_t)fd));pb(m,a0+RT,0x1a);pl(m,a0+A34,MN_loc_643A4);       /* loc_64356 */
        TRY(sfx(h,m,MN_sfx_DoorMove));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Set_Raw_Animation */
        set_raw(m,a0,MN_byte_6680A);
        cpu_time(12,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jmp Queue_Kos_Module */
        return s3k_queue_kos_module(m,MN_ArtKosM_HPZKnuxDizzy,(uint16_t)(MN_ArtTile_HPZKnuxDizzy*32u));
    case 0x1a:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64350: jmp Animate_Raw2MultiDelay */
        return anim_r2(h,m,a0,count);                                                            /* loc_64350 */
    case 0x1c:                                                                                         /* loc_6438A */
        vints=gb(m,MN_V_int_run_count+3u);                                          /* TONGARA-EXTRAS: 68000 time: the move.b's read */
        cpu_time(12,8,(vints&0x1fu)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_6438A: move.b, andi.b, bne.s */
        if(!(vints&0x1fu))cpu_time(4,20);                                           /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        if(!(vints&0x1fu))TRY(sfx(h,m,MN_sfx_Collapse));                            /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        if(!(gb(m,MN_V_int_run_count+3u)&0x1fu))TRY(sfx(h,m,MN_sfx_Collapse));
#endif
        {uint16_t t=(uint16_t)(gw(m,a0+W2E)-1u);pw(m,a0+W2E,t);
        cpu_time(16,(t&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_6439C: subq.w, bmi.s */
        if(!(t&0x8000u))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(t&0x8000u))return S3K_OK;}
        cpu_time(16,16,16,8,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_643C6: move.b, move.b, move.w, lea, jsr CreateChild6_Simple */
        pb(m,a0+RT,0x1e);pb(m,a0+FR,6);pw(m,a0+W2E,0xf);                                               /* loc_643C6 */
        {uint32_t c;int made;TRY(child6(m,a0,MN_ChildObjDat_66644,&c,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(made)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: st */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_643E8: rts */
        if(made)pb(m,c+SUB,0xff);}
        return S3K_OK;
    case 0x1e:{                                                                                        /* loc_643BE */
        uint16_t t=(uint16_t)(gw(m,a0+W2E)-1u);pw(m,a0+W2E,t);
        cpu_time(16,(t&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_643BE: subq.w, bmi.s */
        if(!(t&0x8000u))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(t&0x8000u))return S3K_OK;
        cpu_time(16,16,24,16,20,16,16,16,16);                                       /* TONGARA-EXTRAS: 68000 time: loc_643F2: move.b, move.w, move.l, move.b, bclr, move.w, clr.w, clr.w, rts */
        pb(m,a0+RT,0x20);to_knux(m,a0,0x56);pb(m,a0+RF,(uint8_t)(gb(m,a0+RF)&~1u));pw(m,a0+W2E,7);       /* loc_643F2 */
        pw(m,a0+XV,0);pw(m,a0+YV,0);return S3K_OK;
    }
    case 0x20:{                                                                                        /* loc_643EA */
        uint16_t t=(uint16_t)(gw(m,a0+W2E)-1u);pw(m,a0+W2E,t);
        cpu_time(16,(t&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_643EA: subq.w, bmi.s */
        if(!(t&0x8000u))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(t&0x8000u))return S3K_OK;
        cpu_time(16,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: loc_64450: move.b, lea, jmp Set_Raw_Animation */
        pb(m,a0+RT,0x22);set_raw(m,a0,MN_byte_66824);return S3K_OK;                                       /* loc_64450 */
    }
    case 0x22:{                                                                                        /* loc_64422 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64422: jsr Animate_RawCheckResult */
        TRY(anim_cr(h,m,a0,count));
        uint16_t v=(uint16_t)(gw(m,a0+XV)+0x10u);
        cpu_time(12,8,8,v>=0x400u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmpi.w, bhs.s */
        if(v<0x400u)cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
        if(v<0x400u)pw(m,a0+XV,v);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6443A: jsr MoveSprite2 */
        move_sprite(m,a0,1);
        int on=(uint16_t)(gw(m,MN_Camera_X_pos)+0x180u)<gw(m,a0+X);                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,8,12,on?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blo.s */
        if(!on)cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
        if(!((uint16_t)(gw(m,MN_Camera_X_pos)+0x180u)<gw(m,a0+X)))return S3K_OK;
        cpu_time(16,16,24,16,8,20);                                                 /* TONGARA-EXTRAS: 68000 time: loc_64472: move.b, move.w, move.l, move.b, lea, jsr Set_Raw_Animation */
        pb(m,a0+RT,0x24);to_grab(m,a0,0xa);set_raw(m,a0,MN_byte_6687B);                                  /* loc_64472 */
        cpu_time(20,16,16,16,16,20);                                                /* TONGARA-EXTRAS: 68000 time: bset, move.w, move.w, clr.b, clr.w, jsr AllocateObject */
        pb(m,a0+ART,(uint8_t)(gb(m,a0+ART)|0x80u));pw(m,a0+X,0x1620);pw(m,a0+Y,0x3ac);
        pb(m,MN__unkFAB8,0);pw(m,MN_Screen_shake_flag,0);
        TRY(allocate(m,MN_loc_64C70,NULL,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(made)cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_644BE: jsr AllocateObject */
        TRY(allocate(m,MN_loc_64E88,NULL,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(made)cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_644CC: jsr AllocateObject */
        TRY(allocate(m,MN_Obj_IncLevEndXGradual,NULL,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(made)cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_644DA: jsr AllocateObject */
        TRY(allocate(m,MN_Obj_DecLevStartYGradual,NULL,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(made)cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_644E8: move.w, jsr AllocateObject */
        pw(m,MN_Camera_target_max_Y_pos,gw(m,MN_Camera_stored_max_Y_pos));
        TRY(allocate(m,MN_Obj_IncLevEndYGradual,NULL,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(made)cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_644FC: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,MN_ArtKosM_KnuxFinalBossCrane,(uint16_t)(MN_ArtTile_HPZSSZBossCrane*32u)));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp Load_PLC_Raw */
        return s3k_load_plc_raw(m,MN_PLC_KnuxHPZCutsceneShip);
    }
    case 0x24:                                                                                         /* loc_64460 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64460: jsr Animate_RawCheckResult */
        TRY(anim_cr(h,m,a0,count));
        cpu_time(16,(gb(m,MN__unkFAB8)&1u)?10:12);                                  /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
        if(!(gb(m,MN__unkFAB8)&1u))cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(gb(m,MN__unkFAB8)&1u))return S3K_OK;
        cpu_time(16,16,24,16,16,16,4,20);                                           /* TONGARA-EXTRAS: 68000 time: loc_6453C: move.b, move.w, move.l, move.b, move.w, move.w, moveq, jsr Play_SFX */
        pb(m,a0+RT,0x26);to_knux(m,a0,0x9a);pw(m,a0+XV,0xc0);pw(m,a0+YV,(uint16_t)-0x600);               /* loc_6453C */
        TRY(sfx(h,m,MN_sfx_Jump));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp Set_Raw_Animation */
        set_raw(m,a0,MN_byte_667C1);return S3K_OK;
    case 0x26:                                                                                         /* loc_6451E */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6451E: jsr Animate_RawCheckResult */
        TRY(anim_cr(h,m,a0,count));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        move_sprite(m,a0,0);
        cpu_time(12,(gw(m,a0+YV)&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(gw(m,a0+YV)&0x8000u)cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: locret_6453A: rts */
        if(gw(m,a0+YV)&0x8000u)return S3K_OK;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        TRY(obj_floor(m,a0,&fd));
        cpu_time(4,fd<0?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(fd>=0)cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: locret_6453A: rts */
        if(fd>=0)return S3K_OK;
        cpu_time(16,16,16,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_6457C: add.w, move.b, move.b, move.w, rts */
        pw(m,a0+Y,(uint16_t)(gw(m,a0+Y)+(uint16_t)fd));pb(m,a0+RT,0x28);pb(m,a0+FR,0xd6);pw(m,a0+W2E,8);return S3K_OK;   /* loc_6457C */
    case 0x28:{                                                                                        /* loc_64574 */
        uint16_t t=(uint16_t)(gw(m,a0+W2E)-1u);pw(m,a0+W2E,t);
        cpu_time(16,(t&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_64574: subq.w, bmi.s */
        if(!(t&0x8000u))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(t&0x8000u))return S3K_OK;
        cpu_time(16,16,16,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_645B0: move.b, move.w, move.w, moveq, jsr Play_SFX */
        pb(m,a0+RT,0x2a);pw(m,a0+XV,(uint16_t)-0xc0);pw(m,a0+YV,(uint16_t)-0x500);                       /* loc_645B0 */
        TRY(sfx(h,m,MN_sfx_Jump));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp Set_Raw_Animation */
        set_raw(m,a0,MN_byte_667C1);return S3K_OK;
    }
    case 0x2a:                                                                                         /* loc_64594 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64594: jsr Animate_RawCheckResult */
        TRY(anim_cr(h,m,a0,count));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        move_sprite(m,a0,0);
        cpu_time(12,(gw(m,a0+YV)&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(gw(m,a0+YV)&0x8000u)cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: locret_645AE: rts */
        if(gw(m,a0+YV)&0x8000u)return S3K_OK;
        cpu_time(16,gw(m,a0+Y)<0x339u?8:10);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(gw(m,a0+Y)<0x339u)cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_645AE: rts */
        if(gw(m,a0+Y)<0x339u)return S3K_OK;
        cpu_time(16,16,16,24,16,16,8,12);                                           /* TONGARA-EXTRAS: 68000 time: loc_645E0: move.b, move.w, move.w, move.l, move.b, move.w, lea, jmp Set_Raw_Animation */
        pb(m,a0+RT,0x2c);pw(m,a0+Y,0x339);to_grab(m,a0,0xa);pw(m,a0+W2E,0x7f);set_raw(m,a0,MN_byte_66880);return S3K_OK;   /* loc_645E0 */
    case 0x2c:{                                                                                        /* loc_645D4 */
        uint16_t t=(uint16_t)(gw(m,a0+W2E)-1u);pw(m,a0+W2E,t);
        cpu_time(16,(t&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_645D4: subq.w, bmi.s */
        if(!(t&0x8000u))cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawCheckResult */
        if(!(t&0x8000u))return anim_cr(h,m,a0,count);
        cpu_time(16,16,24,16,16,16,8,12);                                           /* TONGARA-EXTRAS: 68000 time: loc_6463C: move.b, move.w, move.l, move.b, clr.w, clr.w, lea, jmp Set_Raw_Animation */
        pb(m,a0+RT,0x2e);to_knux(m,a0,7);pw(m,a0+XV,0);pw(m,a0+YV,0);set_raw(m,a0,MN_byte_6682F);return S3K_OK;   /* loc_6463C */
    }
    case 0x2e:{                                                                                        /* loc_64610 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64610: jsr Animate_RawCheckResult */
        TRY(anim_cr(h,m,a0,count));
        uint16_t v=(uint16_t)(gw(m,a0+XV)+0xcu);
        cpu_time(12,8,8,v>0x300u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmpi.w, bls.s */
        if(v>0x300u)cpu_time(8);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_64628: move.w, jsr MoveSprite2 */
        if(v>0x300u)v=0x300;
        pw(m,a0+XV,v);
        move_sprite(m,a0,1);
        cpu_time(16,gw(m,a0+X)<0x1660u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(gw(m,a0+X)<0x1660u)cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
        if(gw(m,a0+X)<0x1660u)return S3K_OK;
        cpu_time(16,16,24,16,16,16);                                                /* TONGARA-EXTRAS: 68000 time: loc_64670: move.b, move.w, move.l, move.b, move.w, rts */
        pb(m,a0+RT,0x30);to_grab(m,a0,0xd);pw(m,a0+W2E,30-1);return S3K_OK;                              /* loc_64670 */
    }
    case 0x30:{                                                                                        /* loc_64668 */
        uint16_t t=(uint16_t)(gw(m,a0+W2E)-1u);pw(m,a0+W2E,t);
        cpu_time(16,(t&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_64668: subq.w, bmi.s */
        if(!(t&0x8000u))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(t&0x8000u))return S3K_OK;
        cpu_time(16,20,16,24,16,16,16,4,20);                                        /* TONGARA-EXTRAS: 68000 time: loc_646B8: move.b, bset, move.w, move.l, move.b, move.w, move.w, moveq, jsr Play_SFX */
        pb(m,a0+RT,0x32);pb(m,MN__unkFAB8,(uint8_t)(gb(m,MN__unkFAB8)|2u));to_knux(m,a0,0x9a);           /* loc_646B8 */
        pw(m,a0+XV,0x300);pw(m,a0+YV,(uint16_t)-0x500);TRY(sfx(h,m,MN_sfx_Jump));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp Set_Raw_Animation */
        set_raw(m,a0,MN_byte_667C1);return S3K_OK;
    }
    case 0x32:{                                                                                        /* loc_64692 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64692: jsr Animate_RawCheckResult */
        TRY(anim_cr(h,m,a0,count));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        move_sprite(m,a0,0);
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: movea.w, lea, jsr Check_InTheirRange */
        a1=PA(gw(m,MN__unkFAAE));int in;TRY(in_their_range(m,a0,a1,MN_word_646B0,&in));
        cpu_time(in?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(!in)cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
        if(!in)return S3K_OK;
        cpu_time(20,16,16,24,16,16,16,4,20);                                        /* TONGARA-EXTRAS: 68000 time: loc_6471A: bset, move.b, move.w, move.l, move.b, move.w, move.w, moveq, jsr Play_SFX */
        pb(m,a1+ST,(uint8_t)(gb(m,a1+ST)|0x40u));pb(m,a0+RT,0x34);to_knux(m,a0,0x9a);                    /* loc_6471A */
        pw(m,a0+XV,(uint16_t)-0x200);pw(m,a0+YV,(uint16_t)-0x200);TRY(sfx(h,m,MN_sfx_Jump));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp Set_Raw_Animation */
        set_raw(m,a0,MN_byte_667C1);return S3K_OK;
    }
    case 0x34:                                                                                         /* loc_646F6 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_646F6: jsr Animate_RawCheckResult */
        TRY(anim_cr(h,m,a0,count));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        move_sprite(m,a0,0);
        cpu_time(12,(gw(m,a0+YV)&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(gw(m,a0+YV)&0x8000u)cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: locret_64710: rts */
        if(gw(m,a0+YV)&0x8000u)return S3K_OK;
        cpu_time(16,gw(m,a0+Y)<0x3abu?8:10);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(gw(m,a0+Y)<0x3abu)cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_64710: rts */
        if(gw(m,a0+Y)<0x3abu)return S3K_OK;
        cpu_time(16,16,20,16,24,16,16,16,8,12);                                     /* TONGARA-EXTRAS: 68000 time: loc_6478E: move.w, move.b, bclr, move.w, move.l, move.b, clr.w, clr.w, lea, jmp Set_Raw_Animation */
        pw(m,a0+Y,0x3ab);pb(m,a0+RT,0x36);pb(m,a0+ART,(uint8_t)(gb(m,a0+ART)&~0x80u));to_knux(m,a0,7);    /* loc_6478E */
        pw(m,a0+XV,0);pw(m,a0+YV,0);set_raw(m,a0,MN_byte_6682F);return S3K_OK;
    case 0x36:{                                                                                        /* loc_64758 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64758: jsr Animate_RawCheckResult */
        TRY(anim_cr(h,m,a0,count));
        uint16_t v=(uint16_t)(gw(m,a0+XV)+0xcu);
        cpu_time(12,8,8,v>0x300u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmpi.w, bls.s */
        if(v>0x300u)cpu_time(8);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_64770: move.w, jsr MoveSprite2 */
        if(v>0x300u)v=0x300;
        pw(m,a0+XV,v);
        move_sprite(m,a0,1);a1=PA(gw(m,MN__unkFABA));
        int near=(uint16_t)(gw(m,a1+X)-gw(m,a0+X))<0x30u;                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,12,8,near?10:8);                                             /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, sub.w, cmpi.w, blo.s */
        if(!near)cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if(!((uint16_t)(gw(m,a1+X)-gw(m,a0+X))<0x30u))return S3K_OK;
        cpu_time(16,16,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_647EC: move.b, move.w, moveq, jsr Play_SFX */
        pb(m,a0+RT,0x38);pw(m,a0+YV,(uint16_t)-0x600);TRY(sfx(h,m,MN_sfx_Jump));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp Set_Raw_Animation */
        set_raw(m,a0,MN_byte_667C1);return S3K_OK;   /* loc_647EC */
    }
    case 0x38:{                                                                                        /* loc_647C6 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_647C6: jsr Animate_RawCheckResult */
        TRY(anim_cr(h,m,a0,count));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        move_sprite(m,a0,0);
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: movea.w, lea, jsr Check_InTheirRange */
        a1=PA(gw(m,MN__unkFABA));int in;TRY(in_their_range(m,a0,a1,MN_word_647E4,&in));
        cpu_time(in?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(!in)cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
        if(!in)return S3K_OK;
        cpu_time(16,16,24,16,10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_6482A: move.b, move.w, move.l, move.b, bra.s loc_64812 */
        pb(m,a0+RT,0x3a);to_grab(m,a0,0);follow_claw(m,a0);return S3K_OK;                                 /* loc_6482A */
    }
    case 0x3a:                                                                                         /* loc_6480A */
        cpu_time(16,(gb(m,MN__unkFAB8)&0x10u)?10:8);                                /* TONGARA-EXTRAS: 68000 time: loc_6480A: btst, bne.s */
        if(gb(m,MN__unkFAB8)&0x10u)cpu_time(16,16,10);                              /* TONGARA-EXTRAS: 68000 time: loc_6486E: move.b, move.w, bra.s loc_64812 */
        if(gb(m,MN__unkFAB8)&0x10u){pb(m,a0+RT,0x3c);pw(m,a0+W2E,60-1);}                                /* loc_6486E */
        follow_claw(m,a0);return S3K_OK;
    case 0x3c:{                                                                                        /* loc_64846 */
        uint16_t t=(uint16_t)(gw(m,a0+W2E)-1u);pw(m,a0+W2E,t);
        cpu_time(16,(t&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_64846: subq.w, bmi.s */
        if(t&0x8000u)cpu_time(16,16,16,16);                                         /* TONGARA-EXTRAS: 68000 time: loc_6489E: move.b, move.w, move.w, rts */
        if(t&0x8000u){pb(m,a0+RT,0x3e);pw(m,a0+XV,(uint16_t)-0x100);pw(m,a0+YV,(uint16_t)-0x100);return S3K_OK;}   /* loc_6489E */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: moveq */
        uint8_t v=gb(m,MN_V_int_run_count+3u);pb(m,a0+FR,(v&1u)?1:0);               /* TONGARA-EXTRAS: 68000 time: the move.b's read, after the moveq */
        cpu_time(12,10,(v&1u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.b, btst, beq.s */
#else
        uint8_t v=gb(m,MN_V_int_run_count+3u);pb(m,a0+FR,(v&1u)?1:0);
#endif
        if(v&1u)cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(12,8,(v&3u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_6485A: move.b, andi.b, beq.s */
        if(v&3u)cpu_time(4,20);                                                     /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if(v&3u)TRY(sfx(h,m,MN_sfx_GravityMachine));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6486C: bra.s loc_64812 */
        follow_claw(m,a0);return S3K_OK;
    }
    case 0x3e:                                                                                         /* loc_6487C */
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: loc_6487C: moveq */
        vints=gb(m,MN_V_int_run_count+3u);                                          /* TONGARA-EXTRAS: 68000 time: the btst's read */
        cpu_time(16,(vints&1u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(vints&1u)cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_64888: move.b, jsr MoveSprite_LightGravity */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        pb(m,a0+FR,(vints&1u)?1:0);move_sprite_light_gravity(m,a0);                 /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        pb(m,a0+FR,(gb(m,MN_V_int_run_count+3u)&1u)?1:0);move_sprite_light_gravity(m,a0);
#endif
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        TRY(obj_floor(m,a0,&fd));
        cpu_time(4,fd<0?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(fd>=0)cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if(fd>=0)return S3K_OK;
        cpu_time(16,16,20,16,16,24,8,12);                                           /* TONGARA-EXTRAS: 68000 time: loc_648B8: add.w, move.b, bset, clr.w, clr.w, move.l, lea, jmp Set_Raw_Animation */
        pw(m,a0+Y,(uint16_t)(gw(m,a0+Y)+(uint16_t)fd));pb(m,a0+RT,0x40);pb(m,MN__unkFAB8,(uint8_t)(gb(m,MN__unkFAB8)|0x20u));   /* loc_648B8 */
        pw(m,a0+XV,0);pw(m,a0+YV,0);pl(m,a0+A34,MN_loc_648EA);set_raw(m,a0,MN_byte_667E7);return S3K_OK;
    case 0x40:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_648B2: jmp Animate_Raw2MultiDelay */
        return anim_r2(h,m,a0,count);                                                            /* loc_648B2 */
    case 0x42:                                                                                         /* loc_648E2 */
        cpu_time(12,gb(m,MN__unkFAAC)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_648E2: tst.b, bne.s */
        if(!gb(m,MN__unkFAAC))cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
        if(!gb(m,MN__unkFAAC))return S3K_OK;
        cpu_time(16,16,16,8,12,12,4,20);                                            /* TONGARA-EXTRAS: 68000 time: loc_648FA: move.b, move.w, clr.b, move.w, move.w, move.w, moveq, jsr Play_SFX */
        pb(m,a0+RT,0x44);pw(m,a0+W2E,0x10);pb(m,MN_Scroll_lock,0);                                      /* loc_648FA */
        pw(m,MN_Camera_target_max_Y_pos,0x5c0);pw(m,MN_Camera_stored_max_Y_pos,0x5c0);
        TRY(sfx(h,m,MN_sfx_BigRumble));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        TRY(allocate(m,MN_Obj_IncLevEndYGradual,NULL,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(made)cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6492C: bsr.w loc_64930 */
        TRY(loc_64930(h,m,a0));return loc_64930(h,m,a0);                                                 /* bsr.w loc_64930 falls into loc_64930 */
    case 0x44:{                                                                                        /* loc_648F2 */
        uint16_t t=(uint16_t)(gw(m,a0+W2E)-1u);pw(m,a0+W2E,t);
        cpu_time(16,(t&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_648F2: subq.w, bmi.s */
        if(!(t&0x8000u))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(t&0x8000u))return S3K_OK;
        cpu_time(16,16,16,16,8,12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_64964: move.b, move.b, st, move.w, lea, jmp CreateChild6_Simple */
        pb(m,a0+RT,0x46);pb(m,a0+FR,2);pb(m,MN_Events_fg_4,0xff);pw(m,MN_Screen_shake_flag,0x14);          /* loc_64964 */
        return child6(m,a0,MN_ChildObjDat_6663E,NULL,NULL);
    }
    case 0x46:                                                                                         /* loc_64952 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64952: jsr MoveSprite */
        move_sprite(m,a0,0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        TRY(obj_floor(m,a0,&fd));
        cpu_time(4,fd<0?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(fd>=0)cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if(fd>=0)return S3K_OK;
        cpu_time(16,16,16,16,24,8,12);                                              /* TONGARA-EXTRAS: 68000 time: loc_6498A: add.w, move.b, clr.w, clr.w, move.l, lea, jmp Set_Raw_Animation */
        pw(m,a0+Y,(uint16_t)(gw(m,a0+Y)+(uint16_t)fd));pb(m,a0+RT,0x48);pw(m,a0+XV,0);pw(m,a0+YV,0);        /* loc_6498A */
        pl(m,a0+A34,MN_loc_649B4);set_raw(m,a0,MN_byte_6680A);return S3K_OK;
    case 0x48:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64984: jmp Animate_Raw2MultiDelay */
        return anim_r2(h,m,a0,count);                                                            /* loc_64984 */
    case 0x4a:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_649AE: jmp Animate_Raw2MultiDelay */
        return anim_r2(h,m,a0,count);                                                            /* loc_649AE */
    case 0x4c:{                                                                                        /* loc_649D6 */
        uint16_t t=(uint16_t)(gw(m,a0+W2E)-1u);pw(m,a0+W2E,t);
        cpu_time(16,(t&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_649D6: subq.w, bmi.s */
        if(!(t&0x8000u))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(t&0x8000u))return S3K_OK;
        cpu_time(16,20,16,8,12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_64A1C: move.b, bset, clr.w, lea, jmp Set_Raw_Animation */
        pb(m,a0+RT,0x4e);pb(m,a0+RF,(uint8_t)(gb(m,a0+RF)|1u));pw(m,a0+XV,0);set_raw(m,a0,MN_byte_6682F);return S3K_OK;   /* loc_64A1C */
    }
    case 0x4e:                                                                                         /* loc_64A00 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64A00: jsr Animate_RawCheckResult */
        TRY(anim_cr(h,m,a0,count));
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: subi.w, jsr MoveSprite2 */
        pw(m,a0+XV,(uint16_t)(gw(m,a0+XV)-0xcu));move_sprite(m,a0,1);
        cpu_time(16,gw(m,a0+X)>0x1810u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bls.s */
        if(gw(m,a0+X)>0x1810u)cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
        if(gw(m,a0+X)>0x1810u)return S3K_OK;
        cpu_time(16,20,16,24,16,24,8,12);                                           /* TONGARA-EXTRAS: 68000 time: loc_64A3C: move.b, bclr, move.w, move.l, move.b, move.l, lea, jmp Set_Raw_Animation */
        pb(m,a0+RT,0x50);pb(m,a0+RF,(uint8_t)(gb(m,a0+RF)&~1u));to_grab(m,a0,0xe);pl(m,a0+A34,MN_loc_64A8E);   /* loc_64A3C */
        set_raw(m,a0,MN_byte_668AF);return S3K_OK;
    case 0x50:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64A36: jmp Animate_Raw2MultiDelay */
        return anim_r2(h,m,a0,count);                                                            /* loc_64A36 */
    case 0x52:                                                                                         /* loc_64A6E */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64A6E: jsr Animate_Raw2MultiDelay */
        TRY(raw2_multi_delay(h,m,a0,count,&d2r));
        cpu_time(d2r!=1?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: beq.s */
        if(d2r!=1)cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: locret_64A8C: rts */
        if(d2r!=1)return S3K_OK;                                                                        /* beq.s locret */
        cpu_time(16,gb(m,a0+AF)!=6u?10:12);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.w */
        if(gb(m,a0+AF)!=6u)cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_64A8C: rts */
        else cpu_time(16,4,20);                                                     /* TONGARA-EXTRAS: 68000 time: st, moveq, jsr Play_SFX */
        if(gb(m,a0+AF)!=6u)return S3K_OK;
        pb(m,MN__unkFAA2,0xff);
        {   S3kResult played=sfx(h,m,MN_sfx_Collapse);
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            return played;
        }
    case 0x54:                                                                                         /* loc_64AC0 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64AC0: jsr Animate_RawCheckResult */
        TRY(anim_cr(h,m,a0,count));
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: subi.w, jsr MoveSprite2 */
        pw(m,a0+XV,(uint16_t)(gw(m,a0+XV)-0xcu));move_sprite(m,a0,1);
        cpu_time(12,8,12,(uint16_t)(gw(m,MN_Camera_X_pos)-0x40u)>=gw(m,a0+X)?10:8); /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, cmp.w, bhs.s */
        if(!((uint16_t)(gw(m,MN_Camera_X_pos)-0x40u)>=gw(m,a0+X)))cpu_time(16);     /* TONGARA-EXTRAS: 68000 time: rts */
        if(!((uint16_t)(gw(m,MN_Camera_X_pos)-0x40u)>=gw(m,a0+X)))return S3K_OK;
        cpu_time(16,16,24,16,20,16,16,16,20);                                       /* TONGARA-EXTRAS: 68000 time: loc_64B22: move.b, move.w, move.l, clr.b, bclr, move.w, move.w, move.w, jsr AllocateObject */
        pb(m,a0+RT,0x56);pw(m,a0+P44,4);pl(m,a0+MAP,MN_Map_SSZKnucklesTired);pb(m,a0+FR,0);               /* loc_64B22 */
        pb(m,a0+RF,(uint8_t)(gb(m,a0+RF)&~1u));pw(m,a0+X,0x161c);pw(m,a0+Y,0x62c);pw(m,MN_Camera_stored_min_X_pos,0x1520);
        TRY(allocate(m,MN_Obj_DecLevStartXGradual,NULL,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(made)cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_64B60: lea, jmp Set_Raw_Animation */
        set_raw(m,a0,MN_byte_6671F);return S3K_OK;
    case 0x56:{                                                                                        /* loc_64B10 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64B10: jsr Animate_RawMultiDelay */
        uint32_t a=a0;int changed;TRY(s3k_animate_raw_multi_delay(m,&a,0,1,count,run,h,&changed));
        cpu_time(16,(gb(m,MN__unkFAB8)&0x40u)?10:12);                               /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
        if(!(gb(m,MN__unkFAB8)&0x40u))cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(gb(m,MN__unkFAB8)&0x40u))return S3K_OK;
        cpu_time(16,16,24,16,16,16,4,20);                                           /* TONGARA-EXTRAS: 68000 time: loc_64B80: move.b, move.w, move.l, move.b, move.w, move.w, moveq, jsr Play_SFX */
        pb(m,a0+RT,0x58);to_knux(m,a0,0x9a);pw(m,a0+XV,(uint16_t)-0x1e0);pw(m,a0+YV,(uint16_t)-0x600);    /* loc_64B80 */
        TRY(sfx(h,m,MN_sfx_Jump));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp Set_Raw_Animation */
        set_raw(m,a0,MN_byte_667C1);return S3K_OK;
    }
    case 0x58:                                                                                         /* loc_64B6A */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64B6A: jsr Animate_RawCheckResult */
        TRY(anim_cr(h,m,a0,count));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        move_sprite(m,a0,0);
        cpu_time(16,gw(m,a0+X)>0x15c0u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bls.s */
        if(gw(m,a0+X)>0x15c0u)cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
        if(gw(m,a0+X)>0x15c0u)return S3K_OK;
        cpu_time(16,16,16,16,24,16,20,8,12);                                        /* TONGARA-EXTRAS: 68000 time: loc_64BC6: move.b, move.w, move.w, move.w, move.l, clr.b, bclr, lea, jmp Set_Raw_Animation */
        pb(m,a0+RT,0x5a);pw(m,a0+X,0x15c0);pw(m,a0+Y,0x600);pw(m,a0+P44,4);pl(m,a0+MAP,MN_Map_SSZKnucklesTired);   /* loc_64BC6 */
        pb(m,a0+FR,0);pb(m,a0+RF,(uint8_t)(gb(m,a0+RF)&~1u));set_raw(m,a0,MN_byte_6671F);return S3K_OK;
    case 0x5a:{                                                                                        /* loc_64BB8 */
        cpu_time(16,(gb(m,MN__unkFAB8)&0x80u)?10:8);                                /* TONGARA-EXTRAS: 68000 time: loc_64BB8: btst, bne.s */
        if(gb(m,MN__unkFAB8)&0x80u){
            cpu_time(16,16,24,16,8,12);                                             /* TONGARA-EXTRAS: 68000 time: loc_64C00: move.b, move.w, move.l, move.b, lea, jmp Set_Raw_Animation */
            pb(m,a0+RT,0x5c);to_knux(m,a0,0x9a);set_raw(m,a0,MN_byte_667C1);return S3K_OK;               /* loc_64C00 */
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawMultiDelay */
        uint32_t a=a0;int changed;return s3k_animate_raw_multi_delay(m,&a,0,1,count,run,h,&changed);
    }
    case 0x5c:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64BFA: jmp Animate_RawCheckResult */
        return anim_cr(h,m,a0,count);                                                            /* loc_64BFA */
    }
    return S3K_UNMAPPED;
}

/* ---- CutsceneKnux_HPZ, loc_63D1A, loc_63DE0 --------------------------------------------------------------------- */
static S3kResult knux_init(Host *h,S3kMemory *m,uint32_t a0){                                          /* CutsceneKnux_HPZ */
    cpu_time(4,20,8,12,4);                                                          /* TONGARA-EXTRAS: 68000 time: CutsceneKnux_HPZ: movea.l, move.l, lea, move.w, moveq */
    for(unsigned i=0;i<37u;i++)cpu_time(12,i<36u?10:14);                            /* TONGARA-EXTRAS: 68000 time: loc_63D0E: move.w, dbf */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    uint32_t a2=MN_Dynamic_object_RAM+74u*45u;pl(m,a0,MN_loc_63D1A);pw(m,MN__unkFAA4,(uint16_t)a2);
    for(unsigned i=0;i<74u;i++)pb(m,a2+i,gb(m,a0+i));                                                  /* the object moves to slot 45 */
    (void)h;return s3k_delete_sprite(m,a0);
}
static S3kResult knux_setup(Host *h,S3kMemory *m,uint32_t a0){                                         /* loc_63D1A */
    int gone=gb(m,P1+CHR)==2u && !dcrsdk_game_genie(m,DCRSDK_GG_KNUCKLES_FIGHTS_KNUCKLES); /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,gone?10:12);                                                        /* TONGARA-EXTRAS: 68000 time: loc_63D1A: cmpi.b, beq.w */
    if(gone)cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: CutsceneKnux_Delete: jmp Delete_Current_Sprite */
#if S3K_TONGARA_EXTRAS                                                              /* TONGARA-EXTRAS: Game Genie codes */
    if(gone)return s3k_delete_sprite(m,a0);                                         /* TONGARA-EXTRAS: CutsceneKnux_Delete, unless a code keeps him */
#else                                                                               /* TONGARA-EXTRAS */
    if(gb(m,P1+CHR)==2u)return s3k_delete_sprite(m,a0);                                               /* CutsceneKnux_Delete */
#endif                                                                              /* TONGARA-EXTRAS */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Check_CameraInRange */
    int alive;TRY(s3k_boss_check_camera_in_range(m,a0,MN_word_63CEC,MN_loc_63D1A+20u,&alive));
    if(!alive)return S3K_OK;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_85D6A */
    TRY(s3k_boss_arena_start(m,a0,MN_word_63CEC+8u,h->bus,h->user));                                  /* sub_85D6A */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    uint32_t a1;int made;TRY(allocate(m,MN_loc_85CA4,&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(made)cpu_time(20,24,16,16,20);                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.b, move.w, move.b */
    cpu_time(20,24,16,16,16,16,16,16,16,20,16,16,24,16,8,8,4);                      /* TONGARA-EXTRAS: 68000 time: loc_63D5C: move.l, move.l, move.w, move.w, move.b, move.b, move.b, move.b, move.b, bset, move.b, move.b, move.l, clr.w, lea, lea, moveq */
    for(unsigned i=0;i<8u;i++)cpu_time(20,i<7u?10:14);                              /* TONGARA-EXTRAS: 68000 time: loc_63DBC: move.l, dbf */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr PalLoad_Line1 */
    if(made){pl(m,a1+A34,MN_loc_63DD4);pb(m,a1+38,MN_mus_Knuckles);pw(m,a1+W2E,2*60);pb(m,a1+39,gb(m,a0+39));}
    pl(m,a0,MN_loc_63DE0);pl(m,a0+MAP,MN_Map_Knuckles);pw(m,a0+ART,(uint16_t)(0x2000u|MN_ArtTile_CutsceneKnux));
    pw(m,a0+PRI,0x100);pb(m,a0+WID,0x18);pb(m,a0+HGT,0x18);pb(m,a0+YR,0x13);pb(m,a0+XR,9);pb(m,a0+RF,4);
    pb(m,a0+RF,(uint8_t)(gb(m,a0+RF)|1u));pb(m,a0+FR,0xd8);pb(m,a0+COLP,8);pl(m,a0+A30,MN_byte_66771);pw(m,a0+P44,0);
    for(unsigned i=0;i<32u;i++)pb(m,MN_Target_palette_line_2+i,gb(m,MN_Normal_palette_line_2+i));
    uint32_t pal=MN_Pal_CutsceneKnux;TRY(s3k_pal_load_line1(m,&pal));
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    pw(m,MN_Normal_palette_line_2+0xcu,0x88);return S3K_OK;
}
static S3kResult knux_run(Host *h,S3kMemory *m,uint32_t a0,uint16_t *count){                           /* loc_63DE0 */
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_63DE0: moveq, move.b, move.w, jsr */
    TRY(knux_state(h,m,a0,count));
    uint16_t d0=gw(m,a0+P44);
    cpu_time(12,14,22);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr */
    switch(d0){
    case 0:
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_63E06: bra.w Knuckles_Load_PLC_661E0 */
        TRY(knuckles_load_plc_661e0(m,a0));break;                                                   /* loc_63E06 */
    case 2:{
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_63E0A: lea, jmp Perform_DPLC */
        uint32_t t=MN_DPLCPtr_HPZKnucklesGrab;TRY(s3k_perform_dplc(m,a0,&t));break;}                 /* loc_63E0A */
    case 4:{
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_63E14: lea, jmp Perform_DPLC */
        uint32_t t=MN_DPLCPtr_SSZKnucklesTired;TRY(s3k_perform_dplc(m,a0,&t));break;}                /* loc_63E14 */
    default:return S3K_UNMAPPED;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}

/* ---- scene controller (loc_64C70 ...) ---------------------------------------------------------------------------- */
#define LOCKED_RIGHT 0x0808u
#define LOCKED_LEFT 0x0404u
static S3kResult scene(Host *h,S3kMemory *m,uint32_t a0,uint32_t code){
    uint32_t a1=P1;int made;
    switch(code){
    case MN_loc_64C70:                                                                                 /* loc_64C70 */
        cpu_time(8,16,gw(m,a1+X)<0x14d0u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_64C70: lea, cmpi.w, blo.s */
        if(gw(m,a1+X)<0x14d0u)cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_64CA4: rts */
        if(gw(m,a1+X)<0x14d0u)return S3K_OK;
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, jsr Stop_Object */
        pl(m,a0,MN_loc_64CA6);stop_object(m,a1);
        cpu_time(16,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: st, clr.w, jsr AllocateObject */
        pb(m,MN_Ctrl_1_locked,0xff);pw(m,MN_Ctrl_1_logical,0);
        TRY(allocate(m,MN_loc_863C0,NULL,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(made)cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_64C9E: move.w, rts */
        pw(m,MN_Camera_target_max_Y_pos,0x300);return S3K_OK;
    case MN_loc_64CA6:{                                                                                /* loc_64CA6 */
        cpu_time(8,16,(gb(m,a1+ST)&2u)?10:12);                                      /* TONGARA-EXTRAS: 68000 time: loc_64CA6: lea, btst, bne.w */
        if(gb(m,a1+ST)&2u)cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_6206C: rts */
        if(gb(m,a1+ST)&2u)return S3K_OK;
        pw(m,MN_Ctrl_1_logical,LOCKED_RIGHT);
        cpu_time(16,16,gw(m,a1+X)<0x15a8u?10:12);                                   /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blo.w */
        if(gw(m,a1+X)<0x15a8u)cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_6206C: rts */
        if(gw(m,a1+X)<0x15a8u)return S3K_OK;
        cpu_time(20,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, st, jsr AllocateObject */
        pl(m,a0,MN_loc_64D1A);pb(m,MN_Scroll_lock,0xff);
        uint32_t c;int made;TRY(allocate(m,MN_Obj_Song_Fade_Transition,&c,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(made)cpu_time(20,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
        cpu_time(8,16,16,16,16,gb(m,a1+CHR)==1u?8:10);                              /* TONGARA-EXTRAS: 68000 time: loc_64CE2: lea, clr.b, move.b, move.b, cmpi.b, bne.s */
        if(gb(m,a1+CHR)==1u)cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_64D04: move.b, clr.w, jsr Stop_Object */
        if(made)pb(m,c+SUB,MN_mus_Miniboss);
        pb(m,MN_Ctrl_1_locked,0);pb(m,a1+OC,0x83);pb(m,a1+FR,0xc4);if(gb(m,a1+CHR)==1u)pb(m,a1+FR,0xb0);
        pb(m,a1+ANI,7);pw(m,MN_Ctrl_1_logical,0);stop_object(m,a1);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Player_Load_PLC */
        return player_load_plc(m);
    }
    case MN_loc_64D1A:{                                                                                /* loc_64D1A */
        uint16_t d0=(uint16_t)(gw(m,MN_Camera_X_pos)+2u);pw(m,MN_Camera_X_pos,d0);
        cpu_time(12,4,12,8,d0<0x1580u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_64D1A: move.w, addq.w, move.w, cmpi.w, blo.s */
        if(!(d0<0x1580u))cpu_time(20,20);                                           /* TONGARA-EXTRAS: 68000 time: move.l, bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_64D36: rts */
        if(d0<0x1580u)return S3K_OK;
        pl(m,a0,MN_loc_64D38);pb(m,MN__unkFAB8,(uint8_t)(gb(m,MN__unkFAB8)|1u));return S3K_OK;
    }
    case MN_loc_64D38:                                                                                 /* loc_64D38 */
        cpu_time(16,(gb(m,MN__unkFAB8)&2u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_64D38: btst, beq.s */
        if(gb(m,MN__unkFAB8)&2u)cpu_time(20,8,16,16,16);                            /* TONGARA-EXTRAS: 68000 time: move.l, lea, move.b, st, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_64D5A: rts */
        if(!(gb(m,MN__unkFAB8)&2u))return S3K_OK;
        pl(m,a0,MN_loc_64D5C);pb(m,a1+OC,0);pb(m,MN_Ctrl_1_locked,0xff);pw(m,MN_Ctrl_1_logical,LOCKED_RIGHT);return S3K_OK;
    case MN_loc_64D5C:{                                                                                /* loc_64D5C */
        uint16_t d0=gw(m,a1+XV);
        cpu_time(8,12,8,d0>0x300u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_64D5C: lea, move.w, cmpi.w, bls.s */
        if(d0>0x300u)cpu_time(8);                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,12,4,24,24,8,12);                                               /* TONGARA-EXTRAS: 68000 time: loc_64D6E: move.w, move.w, ext.l, lsl.l, add.l, move.w, cmp.w */
        if(d0>0x300u)d0=0x300;
        pw(m,a1+XV,d0);pw(m,a1+GV,d0);
        pl(m,MN_Camera_X_pos,gl(m,MN_Camera_X_pos)+(uint32_t)((int32_t)(int16_t)d0*256));
        d0=0x17d0;
        cpu_time(d0>gw(m,MN_Camera_X_pos)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: bhi.s */
        if(!(d0>gw(m,MN_Camera_X_pos)))cpu_time(20,12,12,12,20,16,16);              /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, move.w, clr.b, clr.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_64DA8: rts */
        if(d0>gw(m,MN_Camera_X_pos))return S3K_OK;                                           /* bhi */
        pl(m,a0,MN_loc_64DAA);pw(m,MN_Camera_X_pos,d0);pw(m,MN_Camera_min_X_pos,d0);pw(m,MN_Camera_max_X_pos,d0);
        pw(m,MN_Camera_min_Y_pos,gw(m,MN_Camera_max_Y_pos));pb(m,MN_Ctrl_1_locked,0);pb(m,MN_Ctrl_2_locked,0);return S3K_OK;
    }
    case MN_loc_64DAA:                                                                                 /* loc_64DAA */
        cpu_time(16,(gb(m,MN__unkFAB8)&0x20u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_64DAA: btst, beq.s */
        if(!(gb(m,MN__unkFAB8)&0x20u))cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: locret_64DCA: rts */
        if(!(gb(m,MN__unkFAB8)&0x20u))return S3K_OK;
        cpu_time(20,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, st, jsr AllocateObject */
        pl(m,a0,MN_loc_64DCC);pb(m,MN_Ctrl_1_locked,0xff);TRY(allocate(m,MN_loc_863C0,NULL,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(made)cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_64DCA: rts */
        return S3K_OK;
    case MN_loc_64DCC:                                                                                 /* loc_64DCC */
        cpu_time(8,16,(gb(m,a1+ST)&2u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_64DCC: lea, btst, bne.s */
        if(!(gb(m,a1+ST)&2u))cpu_time(20);                                          /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_64DDE: rts */
        if(gb(m,a1+ST)&2u)return S3K_OK;
        pl(m,a0,MN_loc_64DE0);return S3K_OK;
    case MN_loc_64DE0:{                                                                                /* loc_64DE0 */
        uint16_t d0=LOCKED_RIGHT,x=gw(m,a1+X);int16_t d1=(int16_t)(x-0x1892u);
        cpu_time(8,8,12,8,x<0x1892u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_64DE0: lea, move.w, move.w, subi.w, bcs.s */
        if(!(x<0x1892u))cpu_time(8);                                                /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,4,d1<0?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_64DF6: move.w, tst.w, bpl.s */
        if(d1<0)cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(!(x<0x1892u))d0=LOCKED_LEFT;                                                                /* bcs.s keeps right */
        pw(m,MN_Ctrl_1_logical,d0);if(d1<0)d1=(int16_t)-d1;
        cpu_time(8,(uint16_t)d1>4u?10:12);                                          /* TONGARA-EXTRAS: 68000 time: loc_64E00: cmpi.w, bhi.w */
        if((uint16_t)d1>4u)cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_6206C: rts */
        if((uint16_t)d1>4u)return S3K_OK;
        cpu_time(20,16,16,16,20);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w, st, clr.w, jsr Stop_Object */
        pl(m,a0,MN_loc_64E28);pw(m,a0+W2E,0x3f);pb(m,MN__unkFAAC,0xff);pw(m,MN_Ctrl_1_logical,0);stop_object(m,a1);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Player_Load_PLC */
        return player_load_plc(m);
    }
    case MN_loc_64E28:{                                                                                /* loc_64E28 */
        uint16_t t=(uint16_t)(gw(m,a0+W2E)-1u);pw(m,a0+W2E,t);
        cpu_time(16,(t&0x8000u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_64E28: subq.w, bpl.s */
        if(t&0x8000u)cpu_time(20,8,20,20);                                          /* TONGARA-EXTRAS: 68000 time: move.l, lea, bset, bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_64E44: rts */
        if(!(t&0x8000u))return S3K_OK;
        pl(m,a0,MN_loc_64E46);pb(m,a1+RF,(uint8_t)(gb(m,a1+RF)|1u));pb(m,a1+ST,(uint8_t)(gb(m,a1+ST)|1u));return S3K_OK;
    }
    case MN_loc_64E46:                                                                                 /* loc_64E46 */
        cpu_time(8,16,gw(m,a1+Y)<0x580u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_64E46: lea, cmpi.w, blo.s */
        if(!(gw(m,a1+Y)<0x580u))cpu_time(16,(gb(m,a1+ST)&2u)?10:8);                 /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if(!(gw(m,a1+Y)<0x580u)&&!(gb(m,a1+ST)&2u))cpu_time(20,16,16);              /* TONGARA-EXTRAS: 68000 time: move.l, clr.b, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_64E6A: rts */
        if(gw(m,a1+Y)<0x580u)return S3K_OK;
        if(gb(m,a1+ST)&2u)return S3K_OK;
        pl(m,a0,MN_loc_64E6C);pb(m,MN_Ctrl_1_locked,0);pw(m,MN_Camera_min_Y_pos,0x5c0);return S3K_OK;
    case MN_loc_64E6C:                                                                                 /* loc_64E6C */
        cpu_time(8,16,gw(m,a1+X)>=0x1660u?10:12);                                   /* TONGARA-EXTRAS: 68000 time: loc_64E6C: lea, cmpi.w, bhs.w */
        if(gw(m,a1+X)>=0x1660u)cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: locret_6206C: rts */
        else cpu_time(20,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, clr.b, rts */
        if(gw(m,a1+X)>=0x1660u)return S3K_OK;
        pl(m,a0,MN_locret_64E86);pb(m,MN_Ctrl_2_locked,0);return S3K_OK;
    }
    (void)h;return S3K_UNMAPPED;
}

/* ---- Robotnik's ship (loc_64E88 ...) ------------------------------------------------------------------------------ */
static S3kResult ship(Host *h,S3kMemory *m,uint32_t a0,uint32_t code,uint16_t *count){
    int turned;
    switch(code){
    case MN_loc_64E88:                                                                                 /* loc_64E88 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_64E88: lea, jsr SetUp_ObjAttributes */
        TRY(attributes(m,a0,MN_ObjDat3_664EE,1));
        cpu_time(12,20,20,16,16,12,20);                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.l, bset, move.w, move.w, lea, jsr CreateChild1_Normal */
        pw(m,MN__unkFAAE,(uint16_t)a0);pl(m,a0,MN_loc_64EC4);
        pb(m,a0+RF,(uint8_t)(gb(m,a0+RF)|1u));pw(m,a0+X,0x1640);pw(m,a0+Y,0x2d0);
        TRY(child1(m,a0,MN_Child1_MakeRoboHead4));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        TRY(child1(m,a0,MN_ChildObjDat_66608));
        /* fall through */
    case MN_loc_64EC4:                                                                                 /* loc_64EC4 */
        cpu_time(16,(gb(m,a0+F38)&4u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_64EC4: btst, beq.s */
        if(gb(m,a0+F38)&4u)cpu_time(20,16,16,16,24);                                /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, move.l */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64EEC: jmp Draw_Sprite */
        if(gb(m,a0+F38)&4u){
            pl(m,a0,MN_loc_64EF2);pw(m,a0+XV,0x100);pw(m,a0+YV,0x180);pw(m,a0+W2E,0x40);pl(m,a0+A34,MN_loc_64F04);
        }
        return s3k_draw_sprite(m,a0);
    case MN_loc_64EF2:{                                                                                /* loc_64EF2 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64EF2: jsr MoveSprite2 */
        move_sprite(m,a0,1);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
        uint32_t a=a0;TRY(s3k_object_wait(m,&a,count,run,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);
    }
    case MN_loc_64F20:                                                                                 /* loc_64F20 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64F20: jsr Swing_UpAndDown */
        TRY(s3k_swing(m,a0,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite(m,a0,1);
        cpu_time(16,(gb(m,a0+ST)&0x40u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if(!(gb(m,a0+ST)&0x40u))cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: addq.w */
        if(!(gb(m,a0+ST)&0x40u))pw(m,a0+X,(uint16_t)(gw(m,a0+X)+2u));
        cpu_time(16,gw(m,a0+X)<0x1890u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_64F38: cmpi.w, blo.s */
        if(gw(m,a0+X)>=0x1890u){
            cpu_time(20,20,16,16,16,8,20);                                          /* TONGARA-EXTRAS: 68000 time: move.l, bset, clr.w, move.b, move.b, lea, jsr CreateChild3_NormalRepeated */
            pl(m,a0,MN_loc_64F70);pb(m,a0+F38,(uint8_t)(gb(m,a0+F38)|0x10u));pw(m,a0+XV,0);pb(m,a0+COLF,0xf);pb(m,a0+COLP,0xff);
            uint32_t last;int failed;TRY(s3k_create_child3_normal_repeated(m,a0,MN_ChildSpriteDat_66624,&last,&failed));
        }
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64F66: bsr.w sub_66348 */
        TRY(sub_66348(h,m,a0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);
    case MN_loc_64F70:                                                                                 /* loc_64F70 */
        cpu_time(12,8,8,(gb(m,MN__unkFAB8)&0xcu)==0xcu?8:10);                       /* TONGARA-EXTRAS: 68000 time: loc_64F70: move.b, andi.b, cmpi.b, bne.s */
        if((gb(m,MN__unkFAB8)&0xcu)==0xcu)cpu_time(20,20);                          /* TONGARA-EXTRAS: 68000 time: move.l, bset */
        if((gb(m,MN__unkFAB8)&0xcu)==0xcu){pl(m,a0,MN_loc_64FA0);pb(m,MN__unkFAB8,(uint8_t)(gb(m,MN__unkFAB8)|0x10u));}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64F8A: jsr Swing_UpAndDown */
        TRY(s3k_swing(m,a0,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite(m,a0,1);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_66372 */
        TRY(sub_66372(h,m,a0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
        return s3k_draw_and_touch_sprite(m,a0);   /* loc_64F8A */
    case MN_loc_64FA0:                                                                                 /* loc_64FA0 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64FA0: jsr Swing_UpAndDown */
        TRY(s3k_swing(m,a0,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite(m,a0,1);
        cpu_time(16,(gb(m,MN__unkFAB8)&0x20u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(gb(m,MN__unkFAB8)&0x20u){
            cpu_time(20,16,20,12,20);                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, bclr, lea, jsr CreateChild1_Normal */
            pl(m,a0,MN_loc_64FDC);pw(m,a0+XV,0x190);pb(m,a0+F38,(uint8_t)(gb(m,a0+F38)&~0x10u));TRY(child1(m,a0,MN_Child1_MakeRoboShipFlame));
        }
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64FD2: bsr.w sub_66372 */
        TRY(sub_66372(h,m,a0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
        return s3k_draw_and_touch_sprite(m,a0);                                   /* loc_64FD2 */
    case MN_loc_64FDC:                                                                                 /* loc_64FDC */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_64FDC: jsr Swing_UpAndDown */
        TRY(s3k_swing(m,a0,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite(m,a0,1);
        cpu_time(12,8,12,(uint16_t)(gw(m,MN_Camera_X_pos)+0x200u)>=gw(m,a0+X)?8:10);/* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blo.s */
        if((uint16_t)(gw(m,MN_Camera_X_pos)+0x200u)>=gw(m,a0+X))cpu_time(18);       /* TONGARA-EXTRAS: 68000 time: bsr.w sub_66372 */
        if((uint16_t)(gw(m,MN_Camera_X_pos)+0x200u)>=gw(m,a0+X)){TRY(sub_66372(h,m,a0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
        return s3k_draw_and_touch_sprite(m,a0);}   /* bhs fails: blo.s loc_65000 */
        cpu_time(20,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_65000: ori.b, movea.w, jsr Delete_Referenced_Sprite */
        pb(m,a0+F38,(uint8_t)(gb(m,a0+F38)|0x30u));delete_referenced(m,PA(gw(m,MN__unkFABA)));
        cpu_time(16,16,12,8,20);                                                    /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, lea, move.w, jsr Queue_Kos_Module */
        pw(m,MN__unkFABA,0);   /* loc_65000 */
        pw(m,MN_Palette_cycle_counter1,0);TRY(s3k_queue_kos_module(m,MN_ArtKosM_Teleporter,(uint16_t)(MN_ArtTile_HPZTeleporter*32u)));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
        return s3k_go_delete_sprite(m,a0);
    }
    return S3K_UNMAPPED;
}

/* ---- dust, crane, claw, debris, explosions, stars ---------------------------------------------------------------- */
static void bset_art_high(S3kMemory *m,uint32_t a){if(a>=0xffff8000u)pb(m,a+ART,(uint8_t)(gb(m,a+ART)|0x80u));}   /* bset #7,art_tile(an) */
static S3kResult refresh_adjusted(S3kMemory *m,uint32_t a0){return s3k_refresh_child_position_adjusted(m,a0);}
static void claw_child_dy(S3kMemory *m,uint32_t a0){                                                    /* move.b y_vel(a0),d2 ... move.b d3,child_dy(a0) */
    cpu_time(12,12,4,12);                                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.b, add.b, move.b */
    pb(m,a0+DY,(uint8_t)(gb(m,a0+0x3a)+gb(m,a0+YV)));
}
static S3kResult scenery(Host *h,S3kMemory *m,uint32_t a0,uint32_t code,uint16_t *count){
    switch(code){
    case MN_loc_64C24:{                                                                                /* loc_64C24 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_64C24: lea, jsr SetUp_ObjAttributes */
        TRY(attributes(m,a0,MN_ObjDat3_664E2,1));
        uint32_t a1=PA(gw(m,a0+P46));
        cpu_time(12,16,(gb(m,a1+F38)&1u)?10:12);                                    /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.w */
        if(gb(m,a1+F38)&1u)cpu_time(12);                                            /* TONGARA-EXTRAS: 68000 time: CutsceneKnux_Delete: jmp Delete_Current_Sprite */
        if(gb(m,a1+F38)&1u)return s3k_delete_sprite(m,a0);                                               /* CutsceneKnux_Delete */
        cpu_time(20,20,20,16,(gb(m,a1+RF)&1u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bclr, btst, beq.s */
        if(gb(m,a1+RF)&1u)cpu_time(20);                                             /* TONGARA-EXTRAS: 68000 time: bset */
        pw(m,a0+X,gw(m,a1+X));pw(m,a0+Y,gw(m,a1+Y));pb(m,a0+RF,(uint8_t)(gb(m,a0+RF)&~1u));
        if(gb(m,a1+RF)&1u)pb(m,a0+RF,(uint8_t)(gb(m,a0+RF)|1u));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_64C5C: lea, jsr Animate_RawNoSST */
        TRY(anim_nosst(h,m,a0,MN_byte_6683A,count));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_66236 */
        TRY(sub_66236(m,a0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);
    }
    case MN_loc_6502E:                                                                                 /* loc_6502E */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6502E: lea, jsr SetUp_ObjAttributes */
        TRY(attributes(m,a0,MN_ObjDat3_664FA,1));
        cpu_time(20,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, lea, jmp CreateChild1_Normal */
        pl(m,a0,MN_loc_65048);return child1(m,a0,MN_ChildObjDat_66610);
    case MN_loc_65048:                                                                                 /* loc_65048 */
        cpu_time(16,(gb(m,MN__unkFAB8)&1u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_65048: btst, bne.s */
        if(!(gb(m,MN__unkFAB8)&1u))cpu_time(20);                                    /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
        if(!(gb(m,MN__unkFAB8)&1u)){TRY(refresh_adjusted(m,a0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
        return s3k_child_draw_sprite(m,a0);}
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_6505C: move.l, move.b */
        pl(m,a0,MN_loc_65068);pb(m,a0+0x3a,gb(m,a0+DY));
        /* fall through */
    case MN_loc_65068:{                                                                                /* loc_65068 */
        uint16_t d0=gw(m,MN__unkFABA);
        cpu_time(12,d0?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_65068: move.w, beq.s */
        if(d0){
            uint32_t a1=PA(d0);uint16_t t=(uint16_t)(gw(m,a1+Y)-0x18u);
            cpu_time(4,12,8,12,t<=gw(m,a0+Y)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, subi.w, cmp.w, bls.s */
            if(t<=gw(m,a0+Y)){                                                                          /* loc_650A6 */
                cpu_time(20,16,16,4,20);                                            /* TONGARA-EXTRAS: 68000 time: loc_650A6: move.l, move.b, move.w, moveq, jsr Play_SFX */
                pl(m,a0,MN_loc_650D4);pb(m,a0+FR,2);pw(m,MN_Screen_shake_flag,0x14);TRY(sfx(h,m,MN_sfx_BigRumble));
                cpu_time(8,20);                                                     /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
                TRY(child6(m,a0,MN_ChildObjDat_6661E,NULL,NULL));
                cpu_time(8,20);                                                     /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
                TRY(child6(m,a0,MN_ChildObjDat_66638,NULL,NULL));
                goto loc_650d4;
            }
            uint16_t v=(uint16_t)(gw(m,a0+YV)+0x80u);
            cpu_time(12,8,(v&0x8000u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, bmi.s */
            if(!(v&0x8000u))cpu_time(12);                                           /* TONGARA-EXTRAS: 68000 time: move.w */
            if(!(v&0x8000u))pw(m,a0+YV,v);
            claw_child_dy(m,a0);
        }
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6509A: jsr Refresh_ChildPositionAdjusted */
        TRY(refresh_adjusted(m,a0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
        return s3k_child_draw_sprite(m,a0);                                  /* loc_6509A */
    }
    case MN_loc_650D4:
    loc_650d4:{                                                                                        /* loc_650D4 */
        uint16_t d2=(uint16_t)(gw(m,a0+YV)-0x80u);
        cpu_time(12,8,(d2&0x8000u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_650D4: move.w, subi.w, bpl.s */
        if(d2&0x8000u){
            cpu_time(20,4,12,20,12,20);                                             /* TONGARA-EXTRAS: 68000 time: move.l, moveq, movea.w, bset, movea.w, bset */
            pl(m,a0,MN_loc_6510C);d2=0;uint32_t a1=PA(gw(m,a0+P46));pb(m,a1+F38,(uint8_t)(gb(m,a1+F38)|4u));
            bset_art_high(m,PA(gw(m,MN__unkFABA)));
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_650FA: move.w */
        pw(m,a0+YV,d2);claw_child_dy(m,a0);
    }
        /* fall through */
    case MN_loc_6510C:{                                                                                /* loc_6510C */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6510C: jsr Refresh_ChildPositionAdjusted */
        TRY(refresh_adjusted(m,a0));uint16_t d0=gw(m,MN__unkFABA);
        cpu_time(12,d0?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if(d0)cpu_time(4,20,12,12,4,4,4,12);                                        /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, move.w, move.b, ext.w, neg.w, add.w, move.w */
        if(d0){
            uint32_t a1=PA(d0);pw(m,a1+X,gw(m,a0+X));
            int16_t d1=(int16_t)(int8_t)gb(m,MN__unkFABD);d1=(int16_t)-d1;pw(m,a1+Y,(uint16_t)(gw(m,a0+Y)+(uint16_t)d1));
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_65132: jmp Child_Draw_Sprite */
        return s3k_child_draw_sprite(m,a0);
    }
    case MN_loc_65138:                                                                                 /* loc_65138 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_65138: lea, jsr SetUp_ObjAttributes3 */
        TRY(attributes(m,a0,MN_word_66506,3));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        pl(m,a0,MN_loc_65148);
        /* fall through */
    case MN_loc_65148:{                                                                                /* loc_65148 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_65148: jsr Refresh_ChildPositionAdjusted */
        TRY(refresh_adjusted(m,a0));
        cpu_time(12,4,12,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, move.b, jmp Child_Draw_Sprite */
        pb(m,a0+FR,(uint8_t)(gb(m,PA(gw(m,a0+P46))+FR)+1u));return s3k_child_draw_sprite(m,a0);
    }
    case MN_loc_6515E:                                                                                 /* loc_6515E */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6515E: lea, jsr SetUp_ObjAttributes3 */
        TRY(attributes(m,a0,MN_word_6650C,3));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        pl(m,a0,MN_loc_6516E);
        /* fall through */
    case MN_loc_6516E:{                                                                                /* loc_6516E */
        cpu_time(12,12,14,4,12,20);                                                 /* TONGARA-EXTRAS: 68000 time: loc_6516E: movea.w, move.b, lsr.b, addq.b, move.b, jsr Refresh_ChildPosition */
        uint8_t d0=gb(m,PA(gw(m,a0+P46))+YV);d0=(uint8_t)((d0>>4)+4u);pb(m,a0+FR,d0);
        TRY(s3k_refresh_child_position(m,a0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
        return s3k_child_draw_sprite(m,a0);
    }
    case MN_loc_6518A:                                                                                 /* loc_6518A */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6518A: lea, jsr SetUp_ObjAttributes */
        TRY(attributes(m,a0,MN_ObjDat3_66512,1));
        cpu_time(20,20,4,12,4,12);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, addi.w, moveq, move.b, add.w, move.w */
        pl(m,a0,MN_loc_651AC);pw(m,a0+Y,(uint16_t)(gw(m,a0+Y)+0x30u));
        pw(m,a0+W2E,(uint16_t)(2u*gb(m,a0+SUB)));
        /* fall through */
    case MN_loc_651AC:{                                                                                /* loc_651AC */
        uint16_t t=(uint16_t)(gw(m,a0+W2E)-1u);pw(m,a0+W2E,t);
        cpu_time(16,(t&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_651AC: subq.w, bmi.s */
        if(!(t&0x8000u))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(t&0x8000u))return S3K_OK;
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_651B4: move.l, jsr Random_Number */
        pl(m,a0,MN_loc_651E2);                                                                          /* loc_651B4 */
        uint32_t seed=gl(m,MN_RNG_seed),d0=s3k_random_number(&seed);pl(m,MN_RNG_seed,seed);
        cpu_time(8,8,16,4,8,8,16,24);                                               /* TONGARA-EXTRAS: 68000 time: andi.w, subi.w, add.w, swap, andi.w, subi.w, add.w, move.l */
        pw(m,a0+X,(uint16_t)(gw(m,a0+X)+(uint16_t)((d0&0x3fu)-0x20u)));
        pw(m,a0+Y,(uint16_t)(gw(m,a0+Y)+(uint16_t)(((d0>>16)&0x3fu)-0x20u)));
        pl(m,a0+A34,MN_loc_651F2);
    }
        /* fall through */
    case MN_loc_651E2:                                                                                 /* loc_651E2 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_651E2: lea, jsr Animate_RawNoSST */
        TRY(anim_nosst(h,m,a0,MN_byte_66843,count));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);
    case MN_loc_6520A:                                                                                 /* loc_6520A */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6520A: lea, jsr Animate_RawNoSST */
        TRY(anim_nosst(h,m,a0,MN_byte_6684A,count));
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: subi.w, jsr MoveSprite2 */
        pw(m,a0+YV,(uint16_t)(gw(m,a0+YV)-0x80u));move_sprite(m,a0,1);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);
    case MN_loc_65226:{                                                                                /* loc_65226 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_65226: lea, jsr SetUp_ObjAttributes */
        TRY(attributes(m,a0,MN_ObjDat3_6651E,1));
        cpu_time(20,4,12,4,22,22,8,22,24,16);                                       /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, move.w, move.w, move.w, lsr.w, move.b, move.l, rts */
        pl(m,a0,MN_loc_65276);
        uint16_t d0=gb(m,a0+SUB),w;TRY(rom16(m,MN_byte_65262+d0,&w));pw(m,a0+DX,w);
        TRY(rom16(m,MN_word_6526C+d0,&w));pw(m,a0+W2E,w);
        uint8_t f;TRY(rom8(m,MN_RawAni_6525C+(d0>>1),&f));pb(m,a0+FR,f);pl(m,a0+A34,MN_loc_65288);return S3K_OK;
    }
    case MN_loc_65276:{                                                                                /* loc_65276 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_65276: jsr Refresh_ChildPosition */
        TRY(s3k_refresh_child_position(m,a0));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
        uint32_t a=a0;TRY(s3k_object_wait(m,&a,count,run,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteXY */
        return sprite_check_delete_xy(m,a0);
    }
    case MN_loc_65296:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_65296: jsr MoveSprite */
        move_sprite(m,a0,0);                                                                           /* loc_65296 */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteXY */
        return sprite_check_delete_xy(m,a0);
    case MN_loc_652A2:{                                                                                /* loc_652A2 */
        cpu_time(20,4,12,12,12,8,12,8,8,4,4,12,8,4,4,12,10,12,16);                  /* TONGARA-EXTRAS: 68000 time: loc_652A2: move.l, moveq, move.b, lea, move.w, addi.w, move.w, addi.w, move.b, ext.w, add.w, move.w, move.b, ext.w, add.w, move.w, lsl.w, move.w, rts */
        pl(m,a0,MN_loc_652FE);uint16_t d0=gb(m,a0+SUB);uint8_t b0,b1;
        TRY(rom8(m,MN_byte_652DE+d0,&b0));TRY(rom8(m,MN_byte_652DE+d0+1u,&b1));
        pw(m,a0+X,(uint16_t)(gw(m,MN_Camera_X_pos)+0x140u+(uint16_t)(int16_t)(int8_t)b0));
        pw(m,a0+Y,(uint16_t)(gw(m,MN_Camera_Y_pos)+0xc0u+(uint16_t)(int16_t)(int8_t)b1));
        pw(m,a0+W2E,(uint16_t)(d0<<2));return S3K_OK;
    }
    case MN_loc_652FE:{                                                                                /* loc_652FE */
        uint16_t t=(uint16_t)(gw(m,a0+W2E)-1u);pw(m,a0+W2E,t);
        cpu_time(16,(t&0x8000u)?12:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_652FE: subq.w, bpl.w */
        if(!(t&0x8000u))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_6206C: rts */
        if(!(t&0x8000u))return S3K_OK;               /* bpl.w locret */
        cpu_time(12,12,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.b, jsr (a1) */
        pl(m,a0,MN_Obj_Explosion);pb(m,a0+RT,2);TRY(s3k_explosion_init(m,a0,h->bus,h->user));
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: bset, rts */
        bset_art_high(m,a0);return S3K_OK;
    }
    case MN_loc_6531E:{                                                                                /* loc_6531E */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6531E: lea, jsr SetUp_ObjAttributes */
        TRY(attributes(m,a0,MN_ObjDat3_6652A,1));
        cpu_time(20,16,8,12,gb(m,a0+SUB)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.w, lea, tst.b, beq.s */
        if(gb(m,a0+SUB))cpu_time(8);                                                /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_65342: jmp CreateChild8_TreeListRepeated */
        pl(m,a0,MN_loc_65348);pw(m,a0+W2E,4*60);
        return child8(m,a0,gb(m,a0+SUB)?MN_ChildObjDat3_66632:MN_ChildObjDat3_6662C);
    }
    case MN_loc_65348:{                                                                                /* loc_65348 */
        uint16_t t=(uint16_t)(gw(m,a0+W2E)-1u);pw(m,a0+W2E,t);
        cpu_time(16,t?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: loc_65348: subq.w, bne.s */
        if(!t)cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: bset */
        if(!t)pb(m,a0+F38,(uint8_t)(gb(m,a0+F38)|0x80u));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_65354: jsr Refresh_ChildPositionAdjusted */
        TRY(refresh_adjusted(m,a0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
        return s3k_child_draw_sprite(m,a0);
    }
    case MN_loc_655B2:                                                                                 /* loc_655B2 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_655B2: lea, jsr SetUp_ObjAttributes */
        TRY(attributes(m,a0,MN_ObjDat3_6653C,1));
        cpu_time(20,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
        pl(m,a0,MN_loc_655CE);pw(m,a0+X,0x17f0);pw(m,a0+Y,0x660);
        /* fall through */
    case MN_loc_655CE:{                                                                                /* loc_655CE */
        cpu_time(4,4,4,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_655CE: moveq, moveq, moveq, move.w, jsr SolidObjectFull */
        S3kSolidResult r;TRY(s3k_solid_object_full(m,a0,0x1b,0x20,0x20,gw(m,a0+X),0,h->bus,h->user,&r));
        cpu_time(12,gb(m,MN__unkFAA2)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if(gb(m,MN__unkFAA2)){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
        TRY(child6(m,a0,MN_ChildObjDat_6664A,NULL,NULL));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Go_Delete_Sprite */
        TRY(s3k_go_delete_sprite(m,a0));}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_655F4: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);
    }
    case MN_loc_65602:{                                                                                /* loc_65602 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_65602: lea, jsr SetUp_ObjAttributes3 */
        TRY(attributes(m,a0,MN_word_66548,3));
        cpu_time(20,20,10);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, bset, bra.w loc_662C0 */
        pl(m,a0,MN_loc_6561C);pb(m,a0+RF,(uint8_t)(gb(m,a0+RF)|0x80u));
        uint16_t d0=gb(m,a0+SUB),d3=d0;uint8_t b0,b1;TRY(rom8(m,MN_byte_66308+d0,&b0));TRY(rom8(m,MN_byte_66308+d0+1u,&b1));   /* loc_662C0 */
        pw(m,a0+X,(uint16_t)(gw(m,a0+X)+(uint16_t)(int16_t)(int8_t)b0));
        int16_t d2=(int16_t)(int8_t)b1;pw(m,a0+Y,(uint16_t)(gw(m,a0+Y)+(uint16_t)d2));
        cpu_time(4,12,4,12,8,4,16,8,4,16,8,4,12,8,14,4,4,12,8,8,8,4,d2<0?8:10);     /* TONGARA-EXTRAS: 68000 time: loc_662C0: moveq, move.b, move.w, lea, move.b, ext.w, add.w, move.b, ext.w, add.w, lsr.w, addq.b, move.b, move.w, lsl.w, neg.w, add.w, move.w, lsl.w, andi.w, addi.w, tst.w, bpl.s */
        if(d2<0)cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_66302: move.w, rts */
        d0=(uint16_t)(d0>>1);pb(m,a0+FR,(uint8_t)(d0+7u));
        d0=(uint16_t)-0x200;d3=(uint16_t)(d3<<4);d3=(uint16_t)-d3;d0=(uint16_t)(d0+d3);pw(m,a0+XV,d0);
        d3=(uint16_t)(d3<<1);d3&=0x180u;d3=(uint16_t)(d3+0x80u);if(d2<0)d3=(uint16_t)-d3;pw(m,a0+YV,d3);return S3K_OK;
    }
    case MN_loc_6561C:                                                                                 /* loc_6561C */
        cpu_time(12,(gb(m,a0+RF)&0x80u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_6561C: tst.b, bpl.s */
        if(gb(m,a0+RF)&0x80u)cpu_time(20);                                          /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity */
        if(gb(m,a0+RF)&0x80u){move_sprite_light_gravity(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6562E: jsr Displace_PlayerOffObject */
        TRY(displace_player(m,a0,h,count));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        return s3k_delete_sprite(m,a0);                              /* loc_6562E */
    case MN_loc_6563A:                                                                                 /* loc_6563A */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6563A: lea, jsr SetUp_ObjAttributes */
        TRY(attributes(m,a0,MN_ObjDat3_6654E,1));
        cpu_time(20,16,12,gb(m,a0+SUB)?12:10);                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w, tst.b, beq.w */
        if(!gb(m,a0+SUB))cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: locret_6206C: rts */
        else cpu_time(20,10);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, bra.w loc_65692 */
        pl(m,a0,MN_loc_65662);pw(m,a0+W2E,0x63);
        if(!gb(m,a0+SUB))return S3K_OK;
        pl(m,a0,MN_Wait_Draw);goto loc_65692;
    case MN_loc_65662:{                                                                                /* loc_65662 */
        uint16_t t=(uint16_t)(gw(m,a0+W2E)-1u);pw(m,a0+W2E,t);
        cpu_time(16,(t&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_65662: subq.w, bmi.s */
        if(t&0x8000u)cpu_time(20,16,16,24,16);                                      /* TONGARA-EXTRAS: 68000 time: loc_65678: move.l, clr.b, move.w, move.l, rts */
        if(t&0x8000u){pl(m,a0,MN_Wait_Draw);pb(m,a0+FR,0);pw(m,a0+W2E,0x3f);pl(m,a0+A34,MN_loc_65692);return S3K_OK;}   /* loc_65678 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSST */
        TRY(anim_nosst(h,m,a0,MN_byte_66875,count));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);
    }
    }
    return S3K_UNMAPPED;
loc_65692:
    cpu_time(16,16,24,16);                                                          /* TONGARA-EXTRAS: 68000 time: loc_65692: move.b, move.w, move.l, rts */
    pb(m,a0+FR,5);pw(m,a0+W2E,0xb);pl(m,a0+A34,MN_Go_Delete_Sprite);return S3K_OK;
}

/* ---- the swinging crane arms (loc_65360 ...) --------------------------------------------------------------------- */
static S3kResult arm_circle(Host *h,S3kMemory *m,uint32_t a0,uint32_t code,uint16_t *count);
static S3kResult loc_6546e(Host *h,S3kMemory *m,uint32_t a0){                                          /* loc_6546E */
    (void)h;
    cpu_time(16,(gb(m,a0+F38)&4u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_6546E: btst, bne.s */
    if(!(gb(m,a0+F38)&4u))cpu_time(4,20);                                           /* TONGARA-EXTRAS: 68000 time: moveq, jsr MoveSprite_CircularSimple */
    if(!(gb(m,a0+F38)&4u)){TRY(s3k_move_sprite_circular_simple(m,a0,5));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return s3k_child_draw_sprite(m,a0);}
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_65484: bsr.w sub_662A6 */
    sub_662a6(m,a0);
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr MoveSprite_AtAngleLookup */
    TRY(s3k_move_sprite_at_angle_lookup(m,a0,MN_AngleLookup_1));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return s3k_child_draw_sprite(m,a0);   /* loc_65484 */
}
/* d2 = byte difference like "sub.b ...,d2": returns the byte plus the N, V and Z flags it produced */
typedef struct{uint8_t r;int n,v,z;} SubB;
static SubB sub_b(uint8_t a,uint8_t b){SubB s;s.r=(uint8_t)(a-b);s.n=(s.r&0x80u)!=0;s.v=(((a^b)&(a^s.r))&0x80u)!=0;s.z=s.r==0;return s;}
static S3kResult arm_circle(Host *h,S3kMemory *m,uint32_t a0,uint32_t code,uint16_t *count){
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    (void)count;
    switch(code){
    case MN_loc_65360:                                                                                 /* loc_65360 */
        cpu_time(20,16,16,10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_65360: bset, move.b, move.b, bra.w loc_65382 */
        pb(m,a0+F38,(uint8_t)(gb(m,a0+F38)|8u));pb(m,a0+0x3c,0x40);pb(m,a0+0x40,1);goto loc_65382;
    case MN_loc_65376:
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_65376: move.b, move.b */
        pb(m,a0+0x3c,(uint8_t)-0x40);pb(m,a0+0x40,(uint8_t)-1);                           /* loc_65376 */
    loc_65382:{                                                                                        /* loc_65382 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_65382: lea, jsr SetUp_ObjAttributes3 */
        TRY(attributes(m,a0,MN_word_66536,3));
        cpu_time(20,20,4,12,4,8,16,(gb(m,a0+F38)&8u)?8:10);                         /* TONGARA-EXTRAS: 68000 time: move.l, move.b, moveq, move.b, move.w, lsr.w, btst, beq.s */
        if(gb(m,a0+F38)&8u)cpu_time(8);                                             /* TONGARA-EXTRAS: 68000 time: addi.w */
        cpu_time(22,8,gb(m,a0+SUB)!=0x12u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_653AE: move.b, cmpi.b, bne.s */
        if(gb(m,a0+SUB)==0x12u)cpu_time(20);                                        /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(4,8,4,12,10,8,4,12,12,16);                                         /* TONGARA-EXTRAS: 68000 time: loc_653C0: move.w, addi.b, add.b, move.b, lsl.w, subi.w, neg.w, move.w, move.w, rts */
        pl(m,a0,MN_loc_653F2);pb(m,a0+0x26,gb(m,a0+0x3c));
        uint16_t d0=gb(m,a0+SUB),d1=(uint16_t)(d0>>1);
        if(gb(m,a0+F38)&8u)d1=(uint16_t)(d1+0xau);
        uint8_t b;TRY(rom8(m,MN_byte_653DE+d1,&b));pb(m,a0+0x31,b);
        if((uint8_t)d0==0x12u)pb(m,a0+F38,(uint8_t)(gb(m,a0+F38)|4u));
        uint8_t e=(uint8_t)(d0+0x10u);e=(uint8_t)(e+e);pb(m,a0+0x30,e);
        d0=(uint16_t)(d0<<2);d0=(uint16_t)(d0-0x48u);d0=(uint16_t)-d0;pw(m,a0+W2E,d0);pw(m,a0+0x32,d0);return S3K_OK;
    }
    case MN_loc_653F2:{                                                                                /* loc_653F2 */
        uint16_t t=(uint16_t)(gw(m,a0+W2E)-1u);pw(m,a0+W2E,t);
        cpu_time(20,(t&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_653F2: subi.w, bmi.s */
        if(!(t&0x8000u))cpu_time(18);                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6628C */
        if(!(t&0x8000u)){sub_6628c(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite_Circular */
        return move_sprite_circular(m,a0);}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_65404: move.l */
        pl(m,a0,MN_loc_6540A);                                                                         /* loc_65404 */
    }
        /* fall through */
    case MN_loc_6540A:{                                                                                /* loc_6540A */
        uint16_t d0=(uint16_t)(gw(m,a0+0x3a)+0x20u);int store=1;
        cpu_time(12,8,8,d0<0x800u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_6540A: move.w, addi.w, cmpi.w, blo.s */
        if(d0>=0x800u){                                                             /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,(gb(m,a0+F38)&4u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if(gb(m,a0+F38)&4u)cpu_time(8,d0<0xc00u?10:8);                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
            if(!(gb(m,a0+F38)&4u)||!(d0<0xc00u))cpu_time(20,20);                    /* TONGARA-EXTRAS: 68000 time: loc_65426: move.l, move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(d0>=0x800u){
            if(!(gb(m,a0+F38)&4u)||!(d0<0xc00u)){pl(m,a0,MN_loc_65452);pw(m,a0+W2E,gw(m,a0+0x32));}   /* loc_65426 */
            (void)store;
        }
        cpu_time(12,18);                                                            /* TONGARA-EXTRAS: 68000 time: loc_65432: move.w, bsr.w sub_6628C */
        pw(m,a0+0x3a,d0);sub_6628c(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_Circular */
        TRY(move_sprite_circular(m,a0));                               /* loc_65432 */
        cpu_time(16,(gb(m,a0+F38)&4u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(gb(m,a0+F38)&4u)cpu_time(18);                                            /* TONGARA-EXTRAS: 68000 time: bsr.w sub_662A6 */
        if(gb(m,a0+F38)&4u)sub_662a6(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6544C: jmp Child_Draw_Sprite */
        return s3k_child_draw_sprite(m,a0);
    }
    case MN_loc_65452:{                                                                                /* loc_65452 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_65452: bsr.w sub_6628C */
        sub_6628c(m,a0);uint32_t a1=PA(gw(m,a0+P44));
        cpu_time(12,16,(gb(m,a1+F38)&0x80u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
        if(gb(m,a1+F38)&0x80u){uint16_t t=(uint16_t)(gw(m,a0+W2E)-1u);pw(m,a0+W2E,t);
        cpu_time(16,(t&0x8000u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if(t&0x8000u)cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: move.l */
        if(t&0x8000u)pl(m,a0,MN_loc_6549A);}
        return loc_6546e(h,m,a0);
    }
    case MN_loc_6549A:{                                                                                /* loc_6549A */
        uint8_t d0=gb(m,a0+0x3c),d1=4;SubB s=sub_b(gb(m,a0+0x31),d0);uint8_t d2=s.r;
        cpu_time(12,4,12,4,s.z?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_6549A: move.b, moveq, move.b, sub.b, beq.s */
        if(!s.z){
            int gt=(s.n==s.v);
            cpu_time(gt?6:4,s.n?8:10);                                              /* TONGARA-EXTRAS: 68000 time: sgt, bpl.s */
            if(s.n)cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: neg.b */
            if(s.n)d2=(uint8_t)(0u-d2);                                                /* sgt d3 / bpl.s: N of the sub.b */
            cpu_time(8,d2<4u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_654AE: cmpi.b, blo.s */
            if(d2>=4u){
                cpu_time(4,gt?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
                if(!gt)cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.b */
                cpu_time(4,12,10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_654BA: add.b, move.b, bra.s loc_6546E */
                if(!gt)d1=(uint8_t)(0u-d1);
                d0=(uint8_t)(d0+d1);pb(m,a0+0x3c,d0);return loc_6546e(h,m,a0);
            }
        }
        cpu_time(20,12,gb(m,a0+SUB)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_654C2: move.l, tst.b, bne.s */
        pl(m,a0,MN_loc_654E2);                                                                         /* loc_654C2 */
        if(!gb(m,a0+SUB)){uint32_t a1=PA(gw(m,a0+P44));
        cpu_time(12,4,12,gb(m,a1+SUB)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: movea.w, moveq, tst.b, beq.s */
        if(gb(m,a1+SUB))cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: loc_654DC: bset */
        unsigned bit=gb(m,a1+SUB)?3u:2u;pb(m,MN__unkFAB8,(uint8_t)(gb(m,MN__unkFAB8)|(1u<<bit)));}
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_654E0: bra.s loc_6546E */
        return loc_6546e(h,m,a0);
    }
    case MN_loc_654E2:                                                                                 /* loc_654E2 */
        cpu_time(16,(gb(m,MN__unkFAB8)&0x10u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_654E2: btst, beq.s */
        if(gb(m,MN__unkFAB8)&0x10u)cpu_time(20,16);                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_654F6: bra.w loc_6546E */
        if(gb(m,MN__unkFAB8)&0x10u){pl(m,a0,MN_loc_654FA);pw(m,a0+W2E,60-1);}
        return loc_6546e(h,m,a0);
    case MN_loc_654FA:{                                                                                /* loc_654FA */
        cpu_time(16,(gb(m,a0+F38)&4u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_654FA: btst, bne.s */
        if(!(gb(m,a0+F38)&4u)){
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr MoveSprite_CircularSimple */
        TRY(s3k_move_sprite_circular_simple(m,a0,5));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_65538 */
        }
        else{
            uint16_t d0=0;uint32_t a1=PA(gw(m,a0+P44));
            cpu_time(4,12,12,gb(m,a1+SUB)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_6550E: moveq, movea.w, tst.b, beq.s */
            if(gb(m,a1+SUB))cpu_time(4);                                            /* TONGARA-EXTRAS: 68000 time: addq.w */
            if(gb(m,a1+SUB))d0=(uint16_t)(d0+2u);
            vints=gb(m,MN_V_int_run_count+3u);                                      /* TONGARA-EXTRAS: 68000 time: the btst's read */
            cpu_time(16,(vints&1u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_6551C: btst, beq.s */
            if(vints&1u)cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: addq.w */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
            if(vints&1u)d0=(uint16_t)(d0+1u);                                       /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
            if(gb(m,MN_V_int_run_count+3u)&1u)d0=(uint16_t)(d0+1u);
#endif
            cpu_time(22,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: loc_65526: move.b, lea, jsr MoveSprite_AtAngleLookup */
            uint8_t b;TRY(rom8(m,MN_RawAni_65550+d0,&b));pb(m,a0+FR,b);
            TRY(s3k_move_sprite_at_angle_lookup(m,a0,MN_AngleLookup_1));
        }
        uint16_t t=(uint16_t)(gw(m,a0+W2E)-1u);pw(m,a0+W2E,t);                                           /* loc_65538 */
        cpu_time(16,(t&0x8000u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_65538: subq.w, bpl.s */
        if(t&0x8000u)cpu_time(20,20);                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        if(t&0x8000u){pl(m,a0,MN_loc_65554);pw(m,a0+W2E,gw(m,a0+0x32));}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6554A: jmp Child_Draw_Sprite */
        return s3k_child_draw_sprite(m,a0);
    }
    case MN_loc_65554:{                                                                                /* loc_65554 */
        uint16_t t=(uint16_t)(gw(m,a0+W2E)-1u);pw(m,a0+W2E,t);
        cpu_time(16,(t&0x8000u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_65554: subq.w, bpl.s */
        if(t&0x8000u)cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_65560: bra.w loc_6546E */
        if(t&0x8000u)pl(m,a0,MN_loc_65564);
        return loc_6546e(h,m,a0);
    }
    case MN_loc_65564:{                                                                                /* loc_65564 */
        uint8_t d0=gb(m,a0+0x3c),d1=2;SubB s=sub_b(gb(m,a0+0x26),d0);uint8_t d2=s.r;
        cpu_time(12,4,12,4,s.z?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_65564: move.b, moveq, move.b, sub.b, beq.s */
        if(!s.z){
            int gt=(s.n==s.v);
            cpu_time(gt?6:4,s.n?8:10);                                              /* TONGARA-EXTRAS: 68000 time: sgt, bpl.s */
            if(s.n)cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: neg.b */
            if(s.n)d2=(uint8_t)(0u-d2);
            d2=(uint8_t)(d2-1u);                                                                       /* subq.b #1,d2 / beq.s loc_6558C */
            cpu_time(4,d2?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_65578: subq.b, beq.s */
            if(d2){
                cpu_time(4,gt?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
                if(!gt)cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.b */
                cpu_time(4,12,10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_65582: add.b, move.b, bra.w loc_6546E */
                if(!gt)d1=(uint8_t)(0u-d1);
                d0=(uint8_t)(d0+d1);pb(m,a0+0x3c,d0);return loc_6546e(h,m,a0);
            }
        }
        cpu_time(20,16,4,16,(gb(m,a0+F38)&8u)?10:8);                                /* TONGARA-EXTRAS: 68000 time: loc_6558C: move.l, clr.b, moveq, btst, bne.s */
        if(!(gb(m,a0+F38)&8u))cpu_time(4);                                          /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_655A2: move.b, bra.w loc_6546E */
        pl(m,a0,MN_loc_655AA);pb(m,a0+0x39,0);                                                         /* loc_6558C */
        pb(m,a0+0x40,(gb(m,a0+F38)&8u)?1:(uint8_t)-1);return loc_6546e(h,m,a0);
    }
    case MN_loc_655AA:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_655AA: bsr.w sub_6628C */
        sub_6628c(m,a0);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_6546E */
        return loc_6546e(h,m,a0);                                         /* loc_655AA */
    }
    return S3K_UNMAPPED;
}

/* Sky Sanctuary's eleven Knuckles arrival/button states reuse the HPZ animation
   and PLC helpers. This is the NPC scene, separate from the playable finale. */
static S3kResult ssz_knux_state(Host *h,S3kMemory *m,uint32_t a0,uint16_t *count){
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    switch(gb(m,a0+RT)){
    case 0:{uint32_t table=SZ_ObjSlot_CutsceneKnux;int allocated;
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributesSlotted */
        TRY(s3k_set_up_obj_attributes_slotted(m,a0,&table,&allocated));if(!allocated)return S3K_OK;
        cpu_time(16,16,8,8,4);                                                      /* TONGARA-EXTRAS: 68000 time: clr.b, move.w, lea, lea, moveq */
        for(unsigned i=0;i<8;i++)cpu_time(20,i<7u?10:14);                           /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp PalLoad_Line1 */
        pb(m,MN__unkFAB8,0);pw(m,a0+PRI,0x80);for(unsigned i=0;i<32;i++)pb(m,MN_Target_palette_line_2+i,gb(m,MN_Normal_palette_line_2+i));uint32_t pal=MN_Pal_CutsceneKnux;return s3k_pal_load_line1(m,&pal);}
    case 2:{int d2,custom;
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSSTCheckResult */
        TRY(raw_check_result_table(h,m,a0,MN_byte_667C1,count,&d2,&custom));
        cpu_time(16,gb(m,MN__unkFAB8)&1u?12:10);                                    /* TONGARA-EXTRAS: 68000 time: btst, beq.w */
        if(!(gb(m,MN__unkFAB8)&1u))cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,16,16,12,8,12);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, lea, move.w, jmp Queue_Kos_Module */
        if(!(gb(m,MN__unkFAB8)&1u))return S3K_OK;
        pb(m,a0+RT,4);pb(m,a0+FR,0x56);pb(m,a0+YR,0x33);return s3k_queue_kos_module(m,SZ_ArtKosM_SSZDeathEggSmall,(uint16_t)(SZ_ArtTile_SSZDeathEggSmall*32u));}
    case 4:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity */
        move_sprite_light_gravity(m,a0);int16_t distance;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        TRY(obj_floor(m,a0,&distance));
        cpu_time(4,distance>=0?10:12);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.w */
        if(distance>=0)cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,16,16,20);                                                 /* TONGARA-EXTRAS: 68000 time: add.w, move.b, move.w, jsr AllocateObject */
        if(distance>=0)return S3K_OK;
        pw(m,a0+Y,(uint16_t)(gw(m,a0+Y)+distance));pb(m,a0+RT,6);pw(m,a0+W2E,5);int made;TRY(allocate(m,SZ_loc_66072,NULL,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(made)cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild6_Simple */
        return child6(m,a0,SZ_ChildObjDat_665F6,NULL,NULL);}
    case 6:
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX_Continuous */
        vints=gb(m,MN_V_int_run_count+3u);                                          /* TONGARA-EXTRAS: 68000 time: the move.b's read */
        cpu_time(12,8,vints&15u?10:12);                                             /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.w */
        if(vints&15u)cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: jmp Play_SFX */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        if(!(vints&15u))TRY(sfx(h,m,SZ_sfx_DeathEggRiseQuiet));                     /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        if(!(gb(m,MN_V_int_run_count+3u)&15u))TRY(sfx(h,m,SZ_sfx_DeathEggRiseQuiet));
#endif
        cpu_time(16,gw(m,a0+W2E)?10:12);                                            /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
        if(gw(m,a0+W2E))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,20,20,16,8,12);                                            /* TONGARA-EXTRAS: 68000 time: move.b, bset, bset, clr.b, lea, jmp Set_Raw_Animation */
        pw(m,a0+W2E,(uint16_t)(gw(m,a0+W2E)-1u));if(!(gw(m,a0+W2E)&0x8000u))return S3K_OK;
        pb(m,a0+RT,8);pb(m,a0+RF,(uint8_t)(gb(m,a0+RF)|1u));pb(m,a0+F38,(uint8_t)(gb(m,a0+F38)|64u));pb(m,a0+FR,0);set_raw(m,a0,SZ_byte_66719);return S3K_OK;
    case 8:{
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX_Continuous */
        vints=gb(m,MN_V_int_run_count+3u);                                          /* TONGARA-EXTRAS: 68000 time: the move.b's read */
        cpu_time(12,8,vints&15u?10:12);                                             /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.w */
        if(vints&15u)cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: jmp Play_SFX */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        if(!(vints&15u))TRY(sfx(h,m,SZ_sfx_DeathEggRiseQuiet));                     /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        if(!(gb(m,MN_V_int_run_count+3u)&15u))TRY(sfx(h,m,SZ_sfx_DeathEggRiseQuiet));
#endif
        cpu_time(16,gb(m,MN__unkFAB8)&2u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if(!(gb(m,MN__unkFAB8)&2u))cpu_time(12);                                    /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawMultiDelay */
        else cpu_time(16,16,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, clr.b, move.w, rts */
        if(!(gb(m,MN__unkFAB8)&2u)){uint32_t a=a0;int changed;return s3k_animate_raw_multi_delay(m,&a,0,1,count,run,h,&changed);}pb(m,a0+RT,10);pb(m,a0+FR,0);pw(m,a0+W2E,5);return S3K_OK;}
    case 10:
        cpu_time(16,gw(m,a0+W2E)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if(!gw(m,a0+W2E))cpu_time(16,20,20,16,16);                                  /* TONGARA-EXTRAS: 68000 time: move.b, bclr, bclr, move.b, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        pw(m,a0+W2E,(uint16_t)(gw(m,a0+W2E)-1u));if(!(gw(m,a0+W2E)&0x8000u))return S3K_OK;pb(m,a0+RT,12);pb(m,a0+RF,(uint8_t)(gb(m,a0+RF)&~1u));pb(m,a0+F38,(uint8_t)(gb(m,a0+F38)&~64u));pb(m,a0+FR,0x56);pw(m,a0+W2E,5);return S3K_OK;
    case 12:
        cpu_time(16,gw(m,a0+W2E)?10:12);                                            /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
        if(gw(m,a0+W2E))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,16,16,16,8,12);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.w, lea, jmp Set_Raw_Animation */
        pw(m,a0+W2E,(uint16_t)(gw(m,a0+W2E)-1u));if(!(gw(m,a0+W2E)&0x8000u))return S3K_OK;pb(m,a0+RT,14);pb(m,a0+YR,0x13);pw(m,a0+XV,0x200);pw(m,a0+YV,0xfd00);set_raw(m,a0,MN_byte_667C1);return S3K_OK;
    case 14:case 18:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawCheckResult */
        uint8_t phase=gb(m,a0+RT);TRY(anim_cr(h,m,a0,count));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        move_sprite(m,a0,0);
        cpu_time(12,sw(m,a0+YV)<0?10:12);                                           /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w */
        if(sw(m,a0+YV)<0)cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: locret_6206C: rts */
        if(sw(m,a0+YV)<0)return S3K_OK;
        int16_t distance;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        TRY(obj_floor(m,a0,&distance));
        cpu_time(4,distance>=0?10:12);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.w */
        if(distance>=0)cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_6206C: rts */
        if(distance>=0)return S3K_OK;
        pw(m,a0+Y,(uint16_t)(gw(m,a0+Y)+distance));pb(m,a0+RF,(uint8_t)(gb(m,a0+RF)&~1u));
        if(phase==14)cpu_time(16,16,16,16,20,8,12);                                 /* TONGARA-EXTRAS: 68000 time: add.w, move.b, move.w, clr.w, bclr, lea, jmp Set_Raw_Animation */
        if(phase==14){pb(m,a0+RT,16);pw(m,a0+XV,0x300);pw(m,a0+YV,0);set_raw(m,a0,SZ_byte_66824);return S3K_OK;}
        cpu_time(16,16,16,20,20,16,16,4,20);                                        /* TONGARA-EXTRAS: 68000 time: add.w, move.b, move.w, bclr, bset, move.b, st, moveq, jsr Play_SFX */
        pb(m,a0+RT,20);pw(m,a0+PRI,0x200);pb(m,a0+F38,(uint8_t)(gb(m,a0+F38)|64u));pb(m,a0+FR,1);pb(m,SZ_Events_bg+8u,255);TRY(sfx(h,m,SZ_sfx_Switch));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp Set_Raw_Animation */
        set_raw(m,a0,SZ_byte_6671F);return S3K_OK;
    }
    case 16:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_658BA: jsr Animate_RawCheckResult */
        TRY(anim_cr(h,m,a0,count));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite(m,a0,1);
        cpu_time(16,gw(m,a0+X)<0x2a8u?10:12);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
        if(gw(m,a0+X)<0x2a8u)cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_6206C: rts */
        else cpu_time(16,16,16,16,8,12);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.w, lea, jmp Set_Raw_Animation */
        if(gw(m,a0+X)<0x2a8u)return S3K_OK;
        pb(m,a0+RT,18);pb(m,a0+YR,0x1b);pw(m,a0+XV,0x480);pw(m,a0+YV,0xfa00);set_raw(m,a0,MN_byte_667C1);return S3K_OK;
    case 20:{
        uint16_t dx=(uint16_t)(gw(m,a0+X)-gw(m,P1+X)),dy=(uint16_t)(gw(m,a0+Y)-gw(m,P1+Y));int right=(dx&0x8000u)!=0;
        int below=(dy&0x8000u)!=0;                                                  /* TONGARA-EXTRAS: 68000 time */
        int s1=!(gb(m,a0+F38)&8u);                                                  /* TONGARA-EXTRAS: 68000 time */
        cpu_time(18,16,s1?12:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_6594A: bsr.w sub_65FDE, sub_65FDE: btst, bne.w */
        if(s1){                                                                     /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,20,4,4,12,12,right?8:10);                                    /* TONGARA-EXTRAS: 68000 time: lea, jsr Find_OtherObject, Find_OtherObject: moveq, moveq, move.w, sub.w, bpl.s */
            if(right)cpu_time(4,4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
            cpu_time(4,12,12,below?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_84BAE: moveq, move.w, sub.w, bpl.s */
            if(below)cpu_time(4,4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_84BBE: rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(right)dx=(uint16_t)(0u-dx);
        if(dy&0x8000u)dy=(uint16_t)(0u-dy);
        int s2=s1&&dy<0x20u;                                                        /* TONGARA-EXTRAS: 68000 time */
        int s3=s2&&(uint16_t)(dx-0x30u)<0x20u;                                      /* TONGARA-EXTRAS: 68000 time */
        int s4=s3&&right;                                                           /* TONGARA-EXTRAS: 68000 time */
        int s5=s4&&(gb(m,P1+RF)&1u);                                                /* TONGARA-EXTRAS: 68000 time */
        if(s1)cpu_time(8,s2?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w */
        if(s2)cpu_time(8,8,s3?12:10);                                               /* TONGARA-EXTRAS: 68000 time: subi.w, cmpi.w, bhs.w */
        if(s3)cpu_time(4,s4?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
        if(s4)cpu_time(16,s5?12:10);                                                /* TONGARA-EXTRAS: 68000 time: btst, beq.w */
        if(s5)cpu_time(16,gb(m,P1+ANI)==8?12:10);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.w */
        if(s5&&gb(m,P1+ANI)==8)cpu_time(8,12);                                      /* TONGARA-EXTRAS: 68000 time: lea, jmp Set_Raw_Animation */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: locret_6206C: rts */
        if(!(gb(m,a0+F38)&8u)&&dy<0x20u&&(uint16_t)(dx-0x30u)<0x20u&&right&&(gb(m,P1+RF)&1u)&&gb(m,P1+ANI)==8)set_raw(m,a0,SZ_byte_6672A);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        uint32_t a=a0;int changed;TRY(s3k_animate_raw_multi_delay(m,&a,0,1,count,run,h,&changed));
        int32_t difference=(int32_t)(int16_t)(gw(m,MN_Camera_X_pos)-0x80u)-(int16_t)gw(m,a0+X);
        uint16_t relative=(uint16_t)(gw(m,a0+Y)-gw(m,MN_Camera_Y_pos)+0x80u);
        cpu_time(12,8,12,difference>0?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, cmp.w, bgt.s */
        if(difference<=0)cpu_time(12,12,8,8,relative<=0x200u?10:12);                /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bls.w */
        if(difference<=0&&relative<=0x200u)cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: locret_6206C: rts */
        if(difference<=0&&relative<=0x200u)return S3K_OK;
        cpu_time(16,16,16,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_65976: move.b, move.w, move.w, jsr Save_Level_Data */
        pb(m,SZ_Last_star_post_hit,1);pw(m,SZ_Saved_X_pos,0x140);pw(m,SZ_Saved_Y_pos,0xc6c);TRY(s3k_save_level_data(m));
        cpu_time(8,8,4);                                                            /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
        for(unsigned i=0;i<8;i++)cpu_time(20,i<7u?10:14);                           /* TONGARA-EXTRAS: 68000 time: loc_65998: move.l, dbf */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr Load_PLC_Raw */
        for(unsigned i=0;i<32;i++)pb(m,MN_Normal_palette_line_2+i,gb(m,MN_Target_palette_line_2+i));
        TRY(s3k_load_plc_raw(m,SZ_PLC_Monitors));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Remove_From_TrackingSlot */
        TRY(s3k_remove_from_tracking_slot(m,a0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
        return s3k_go_delete_sprite(m,a0);
    }
    default:return S3K_UNMAPPED;
    }
}
static S3kResult ssz_knux(Host *h,S3kMemory *m,uint32_t a0,uint16_t *count){
    int initial=gb(m,a0+RT)==0;
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    TRY(ssz_knux_state(h,m,a0,count));if(initial&&!gl(m,a0))return S3K_OK;
    cpu_time(16,gb(m,a0+F38)&64u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if(!(gb(m,a0+F38)&64u))cpu_time(24,18);                                         /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w Knuckles_Load_PLC_661E0 */
    else cpu_time(24,8,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, lea, jsr Perform_DPLC */
    if(!(gb(m,a0+F38)&64u)){pl(m,a0+MAP,MN_Map_Knuckles);TRY(knuckles_load_plc_661e0(m,a0));}
    else {pl(m,a0+MAP,SZ_Map_SSZKnucklesTired);uint32_t table=MN_DPLCPtr_SSZKnucklesTired;TRY(s3k_perform_dplc(m,a0,&table));}
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
static void ssz_bg_adjust(S3kMemory *m,uint32_t a0){
    cpu_time(12,16,12,4,24,16,8,16,4,12,10,4,12,16);                                /* TONGARA-EXTRAS: 68000 time: MoveSprite_SSZBGAdjust: move.w to rts */
    pw(m,a0+X,(uint16_t)(gw(m,a0+X)+gw(m,SZ__unkFA84)));
    uint32_t y=gl(m,a0+YV)+(uint32_t)((int32_t)sw(m,a0+0x40)*256);pl(m,a0+YV,y);
    pw(m,a0+Y,(uint16_t)((y>>16)-(uint16_t)(sw(m,SZ__unkEE9C)>>2)));
}
static S3kResult ssz_scenery(Host *h,S3kMemory *m,uint32_t a0,uint32_t code,uint16_t *count){
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    switch(code){
    case SZ_loc_659CC:
        TRY(attributes(m,a0,SZ_ObjDat3_664AA,1));pl(m,a0,SZ_loc_65A30);pw(m,a0+X,0x200);pw(m,a0+Y,0xc68);pw(m,a0+YV,0xc68);pw(m,a0+0x40,0xffc0);pw(m,a0+W2E,0x100);pl(m,MN_RNG_seed,gl(m,MN_V_int_run_count));TRY(child1(m,a0,SZ_ChildObjDat_665C4));
        for(unsigned i=0;i<32;i++)pb(m,SZ_Target_palette_line_4+i,gb(m,SZ_Normal_palette_line_4+i));
        for(unsigned i=0;i<16;i++){uint16_t color;TRY(rom16(m,SZ_Pal_KnuxSSZEnd+2u*i,&color));if(color)pw(m,SZ_Normal_palette_line_4+2u*i,color);}
        /* fall through */
    case SZ_loc_65A30:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_SSZBGAdjust */
        ssz_bg_adjust(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Draw_Sprite */
        TRY(s3k_draw_sprite(m,a0));
        cpu_time(16,gw(m,a0+W2E)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if(!gw(m,a0+W2E))cpu_time(20);                                              /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        pw(m,a0+W2E,(uint16_t)(gw(m,a0+W2E)-1u));if(gw(m,a0+W2E)&0x8000u)pl(m,a0,SZ_loc_65A4A);return S3K_OK;
    case SZ_loc_65A4A:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_66054 */
        vints=gb(m,MN_V_int_run_count+3u);                                          /* TONGARA-EXTRAS: 68000 time: the move.b's read */
        cpu_time(12,8,vints&31u?10:12);                                             /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, bne.w */
        if(vints&31u)cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(4,20);                                                        /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        if(!(vints&31u)){TRY(sfx(h,m,SZ_sfx_MissileShoot));                         /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        if(!(gb(m,MN_V_int_run_count+3u)&31u)){TRY(sfx(h,m,SZ_sfx_MissileShoot));
#endif
            cpu_time(8,12);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild6_Simple */
            TRY(child6(m,a0,SZ_ChildObjDat_665F0,NULL,NULL));}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_SSZBGAdjust */
        ssz_bg_adjust(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Draw_Sprite */
        TRY(s3k_draw_sprite(m,a0));
        int above=(uint16_t)(gw(m,MN_Camera_Y_pos)-0x38u)<=gw(m,a0+Y);              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,8,12,above?10:12);                                              /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, cmp.w, bls.w */
        if(above)cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(20,20,8,8,4);                                                 /* TONGARA-EXTRAS: 68000 time: bset, bset, lea, lea, moveq */
        if(!above)for(unsigned i=0;i<8;i++)cpu_time(20,i<7u?10:14);                 /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        if(!above)cpu_time(12);                                                     /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
        if((uint16_t)(gw(m,MN_Camera_Y_pos)-0x38u)<=gw(m,a0+Y))return S3K_OK;
        pb(m,a0+F38,(uint8_t)(gb(m,a0+F38)|32u));pb(m,MN__unkFAB8,(uint8_t)(gb(m,MN__unkFAB8)|2u));for(unsigned i=0;i<32;i++)pb(m,SZ_Normal_palette_line_4+i,gb(m,SZ_Target_palette_line_4+i));return s3k_go_delete_sprite(m,a0);
    case SZ_loc_65A8C:{
        uint8_t phase=gb(m,a0+RT);uint32_t a=a0;int changed;
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
        if(phase==0)cpu_time(8,20);                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributesSlotted */
        if(phase==0){uint32_t table=SZ_ObjSlot_664B6;int allocated;TRY(s3k_set_up_obj_attributes_slotted(m,a0,&table,&allocated));if(!allocated)return S3K_OK;
            cpu_time(24,20,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
            pl(m,a0+A30,SZ_byte_66739);pw(m,a0+YV,gw(m,a0+Y));pw(m,a0+W2E,0x190);phase=2;}
        if(phase==2){
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
            TRY(s3k_animate_raw_multi_delay(m,&a,0,1,count,run,h,&changed));
            cpu_time(16,gw(m,a0+W2E)?10:12);                                        /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
            if(!gw(m,a0+W2E))cpu_time(16,16,16);                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            pw(m,a0+W2E,(uint16_t)(gw(m,a0+W2E)-1u));if(gw(m,a0+W2E)&0x8000u){pb(m,a0+RT,4);pw(m,a0+0x40,0x10);pw(m,a0+W2E,0x180);}}
        else if(phase==4){
            cpu_time(16,gw(m,a0+W2E)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
            if(!gw(m,a0+W2E))cpu_time(20);                                          /* TONGARA-EXTRAS: 68000 time: jsr Remove_From_TrackingSlot */
            pw(m,a0+W2E,(uint16_t)(gw(m,a0+W2E)-1u));if(gw(m,a0+W2E)&0x8000u){TRY(s3k_remove_from_tracking_slot(m,a0));
                cpu_time(12);                                                       /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
                TRY(s3k_go_delete_sprite(m,a0));}else{
                cpu_time(12);                                                       /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawMultiDelay */
                TRY(s3k_animate_raw_multi_delay(m,&a,0,1,count,run,h,&changed));}}else return S3K_UNMAPPED;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_SSZBGAdjust */
        ssz_bg_adjust(m,a0);
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
        uint32_t table=SZ_DPLCPtr_SSZDeathEggCloud;TRY(s3k_perform_dplc(m,a0,&table));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);
    }
    case SZ_loc_65B0E:TRY(attributes(m,a0,SZ_ObjDat3_664C8,1));pl(m,a0,SZ_loc_65B24);pw(m,a0+YV,gw(m,a0+Y));/* fall through */
    case SZ_loc_65B24:
        cpu_time(16,16,gb(m,MN__unkFAB8)&4u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: st, btst, bne.s */
        if(gb(m,MN__unkFAB8)&4u)cpu_time(12);                                       /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_SSZBGAdjust */
        pb(m,SZ_Spritemask_flag,255);if(gb(m,MN__unkFAB8)&4u)return s3k_go_delete_sprite(m,a0);ssz_bg_adjust(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);
    case SZ_loc_65B42:TRY(attributes(m,a0,SZ_word_664D4,3));pl(m,a0,SZ_loc_65B5A);pl(m,a0+A34,MN_Go_Delete_Sprite);/* fall through */
    case SZ_loc_65B5A:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
        TRY(s3k_refresh_child_position(m,a0));uint32_t a=a0;int changed;
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSSTMultiDelay */
        TRY(s3k_animate_raw_multi_delay(m,&a,SZ_byte_66760,0,count,run,h,&changed));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);}
    case SZ_loc_65B70:{
        TRY(attributes(m,a0,SZ_word_664DA,2));pl(m,a0,SZ_loc_65BAE);uint32_t seed=gl(m,MN_RNG_seed),random=s3k_random_number(&seed);pl(m,MN_RNG_seed,seed);int16_t dx=(int16_t)((random&63u)-32u);pw(m,a0+XV,dx<0?0xff00u:0x100u);pw(m,a0+X,(uint16_t)(gw(m,a0+X)+dx));pw(m,a0+Y,(uint16_t)(gw(m,a0+Y)+((random>>16)&31u)));pw(m,a0+YV,0x100);
        }
    /* fall through */
    case SZ_loc_65BAE:pb(m,a0+FR,(gb(m,MN_V_int_run_count+3u)&1u)?5:4);pw(m,a0+YV,(uint16_t)(gw(m,a0+YV)-16u));move_sprite(m,a0,1);return s3k_sprite_check_delete(m,a0,0,0,1);
    default:return S3K_UNMAPPED;
    }
}
/* ---- dispatcher ------------------------------------------------------------------------------------------------- */
static S3kResult run(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter){
    Host *h=user;uint32_t a0=*address;code&=0xffffffu;
    switch(code){
    case SZ_loc_659CC:case SZ_loc_65A30:case SZ_loc_65A4A:case SZ_loc_65A8C:case SZ_loc_65B0E:case SZ_loc_65B24:case SZ_loc_65B42:case SZ_loc_65B5A:case SZ_loc_65B70:case SZ_loc_65BAE:return ssz_scenery(h,m,a0,code,counter);
    case SZ_CutsceneKnux_SSZ:return ssz_knux(h,m,a0,counter);
    case SZ_loc_66072:
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.l */
        pw(m,a0+0x3a,gw(m,MN_Camera_X_pos));pl(m,a0,SZ_loc_6607E);/* fall through */
    case SZ_loc_6607E:{
        cpu_time(12,12,12,4,8,12,16);                                               /* TONGARA-EXTRAS: 68000 time: move.w to rts */
        uint16_t x=gw(m,MN_Camera_X_pos),previous=gw(m,a0+0x3a);pw(m,a0+0x3a,x);pw(m,SZ__unkFA84,(uint16_t)((int16_t)(x-previous)>>1));return S3K_OK;}
    case SZ_Obj_SSZCutsceneButton:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(attributes(m,a0,SZ_ObjDat_SSZCutsceneButton,1));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        pl(m,a0,SZ_loc_659C6);/* fall through */
    case SZ_loc_659C6:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_659C6: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,a0);
    case MN_CutsceneKnux_HPZ:return knux_init(h,m,a0);
    case MN_loc_63D1A:return knux_setup(h,m,a0);
    case MN_loc_63DE0:return knux_run(h,m,a0,counter);
    case MN_loc_85CA4:return s3k_boss_arena_run(m,a0,h->bus,h->user,run,h);                             /* jmp loc_85CA4 object */
    case MN_loc_63DD4:
        cpu_time(20,12);                                                            /* TONGARA-EXTRAS: 68000 time: loc_63DD4: bset, jmp Go_Delete_Sprite */
        pb(m,MN__unkFAB8,(uint8_t)(gb(m,MN__unkFAB8)|1u));return s3k_go_delete_sprite(m,a0);
    /* $34 callbacks and table targets of the Knuckles routines */
    case MN_loc_63EBE:loc_63ebe(m,a0);return S3K_OK;
    case MN_loc_6401C:                                                                                 /* loc_6401C */
        cpu_time(16,16,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_6401C: move.b, move.w, moveq, jsr Play_SFX */
        pb(m,a0+RT,0xa);pw(m,a0+YV,(uint16_t)-0x600);TRY(sfx(h,m,MN_sfx_Jump));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp Set_Raw_Animation */
        set_raw(m,a0,MN_byte_667C1);return S3K_OK;
    case MN_loc_643A4:                                                                                 /* loc_643A4 */
        cpu_time(16,16,16,8,12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_643A4: move.b, move.w, st, lea, jmp CreateChild6_Simple */
        pb(m,a0+RT,0x1c);pw(m,a0+W2E,0x7f);pb(m,MN_Screen_shake_flag,0xff);return child6(m,a0,MN_ChildObjDat_66602,NULL,NULL);
    case MN_loc_648EA:
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_648EA: move.b, rts */
        pb(m,a0+RT,0x42);return S3K_OK;                                                  /* loc_648EA */
    case MN_loc_649B4:                                                                                 /* loc_649B4 */
        cpu_time(16,24,8,20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_649B4: move.b, move.l, lea, jsr Set_Raw_Animation */
        pb(m,a0+RT,0x4a);pl(m,a0+A34,MN_loc_649DE);set_raw(m,a0,MN_byte_6684F);
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild6_Simple */
        return child6(m,a0,MN_ChildObjDat_66644,NULL,NULL);
    case MN_loc_649DE:
        cpu_time(16,16,24,16,16,16);                                                /* TONGARA-EXTRAS: 68000 time: loc_649DE: move.b, move.w, move.l, move.b, move.w, rts */
        pb(m,a0+RT,0x4c);to_knux(m,a0,0x56);pw(m,a0+W2E,7);return S3K_OK;                /* loc_649DE */
    case MN_loc_64A8E:                                                                                 /* loc_64A8E */
        cpu_time(16,20,24,16,24,16,8,12);                                           /* TONGARA-EXTRAS: 68000 time: loc_64A8E: move.b, bset, move.l, move.w, move.l, move.b, lea, jmp Set_Raw_Animation */
        pb(m,a0+RT,0x52);pb(m,a0+RF,(uint8_t)(gb(m,a0+RF)|1u));pl(m,a0+A34,MN_loc_64AE2);to_knux(m,a0,0x56);
        set_raw(m,a0,MN_byte_66885);return S3K_OK;
    case MN_loc_64AE2:                                                                                 /* loc_64AE2 */
        cpu_time(16,20,16,24,16,16,8,12);                                           /* TONGARA-EXTRAS: 68000 time: loc_64AE2: move.b, bset, move.w, move.l, move.b, clr.w, lea, jmp Set_Raw_Animation */
        pb(m,a0+RT,0x54);pb(m,a0+RF,(uint8_t)(gb(m,a0+RF)|1u));to_knux(m,a0,7);pw(m,a0+XV,0);set_raw(m,a0,MN_byte_6682F);return S3K_OK;
    case MN_loc_63F7A:return loc_63f7a(h,m,a0);
    case MN_loc_63FF8:return loc_63ff8(h,m,a0);
    case MN_loc_6429E:return loc_6429e(h,m,a0);
    case MN_loc_660A6:return loc_660a6(h,m,a0);
    case MN_loc_660AE:return loc_660ae(h,m,a0);
    case MN_Go_Delete_Sprite:return s3k_go_delete_sprite(m,a0);
    case MN_locret_64E86:
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_64E86: rts */
        return S3K_OK;
    case MN_loc_64C70:case MN_loc_64CA6:case MN_loc_64D1A:case MN_loc_64D38:case MN_loc_64D5C:case MN_loc_64DAA:
    case MN_loc_64DCC:case MN_loc_64DE0:case MN_loc_64E28:case MN_loc_64E46:case MN_loc_64E6C:return scene(h,m,a0,code);
    case MN_loc_64E88:case MN_loc_64EC4:case MN_loc_64EF2:case MN_loc_64F20:case MN_loc_64F70:case MN_loc_64FA0:
    case MN_loc_64FDC:return ship(h,m,a0,code,counter);
    case MN_loc_64C24:case MN_loc_6502E:case MN_loc_65048:case MN_loc_65068:case MN_loc_650D4:case MN_loc_6510C:
    case MN_loc_65138:case MN_loc_65148:case MN_loc_6515E:case MN_loc_6516E:case MN_loc_6518A:case MN_loc_651AC:
    case MN_loc_651E2:case MN_loc_6520A:case MN_loc_65226:case MN_loc_65276:case MN_loc_65296:case MN_loc_652A2:
    case MN_loc_652FE:case MN_loc_6531E:case MN_loc_65348:case MN_loc_655B2:case MN_loc_655CE:case MN_loc_65602:
    case MN_loc_6561C:case MN_loc_6563A:case MN_loc_65662:return scenery(h,m,a0,code,counter);
    case MN_loc_65360:case MN_loc_65376:case MN_loc_653F2:case MN_loc_6540A:case MN_loc_65452:case MN_loc_6549A:
    case MN_loc_654E2:case MN_loc_654FA:case MN_loc_65554:case MN_loc_65564:case MN_loc_655AA:return arm_circle(h,m,a0,code,counter);
    /* callbacks that only set up state */
    case MN_loc_651F2:                                                                                 /* loc_651F2 */
        cpu_time(20,24,16,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_651F2: move.l, move.l, clr.b, clr.b, rts */
        pl(m,a0,MN_loc_6520A);pl(m,a0+A34,MN_Go_Delete_Sprite);pb(m,a0+AF,0);pb(m,a0+AT,0);return S3K_OK;
    case MN_loc_65288:
        cpu_time(20,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_65288: move.l, bset, rts */
        pl(m,a0,MN_loc_65296);pb(m,a0+ART,(uint8_t)(gb(m,a0+ART)|0x80u));return S3K_OK;    /* loc_65288 */
    case MN_loc_65692:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_65692: move.b, move.w, move.l, rts */
        pb(m,a0+FR,5);pw(m,a0+W2E,0xb);pl(m,a0+A34,MN_Go_Delete_Sprite);return S3K_OK;    /* loc_65692 */
    case MN_loc_64F04:                                                                                 /* loc_64F04 */
        cpu_time(20,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_64F04: move.l, clr.w, jsr Swing_Setup1 */
        pl(m,a0,MN_loc_64F20);pw(m,a0+XV,0);TRY(s3k_swing_setup1(m,a0));
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        return child1(m,a0,MN_Child1_MakeRoboShipFlame);
    case MN_Wait_Draw:{
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: Wait_Draw: jsr Obj_Wait */
        uint32_t a=a0;TRY(s3k_object_wait(m,&a,counter,run,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);}
    }
    {   int handled;S3kResult r=s3k_level_object_call(m,code,a0,h->bus,h->user,&handled);return handled?r:S3K_UNMAPPED;   }
}

static int owns(S3kMemory *m,uint32_t code,uint32_t object){
    switch(code){
    case SZ_loc_659CC:case SZ_loc_65A30:case SZ_loc_65A4A:case SZ_loc_65A8C:case SZ_loc_65B0E:case SZ_loc_65B24:case SZ_loc_65B42:case SZ_loc_65B5A:case SZ_loc_65B70:case SZ_loc_65BAE:return 1;
    case SZ_CutsceneKnux_SSZ:case SZ_loc_66072:case SZ_loc_6607E:case SZ_Obj_SSZCutsceneButton:case SZ_loc_659C6:return 1;
    case MN_CutsceneKnux_HPZ:case MN_loc_63D1A:case MN_loc_63DE0:case MN_loc_64C24:case MN_loc_64C70:case MN_loc_64CA6:
    case MN_loc_64D1A:case MN_loc_64D38:case MN_loc_64D5C:case MN_loc_64DAA:case MN_loc_64DCC:case MN_loc_64DE0:
    case MN_loc_64E28:case MN_loc_64E46:case MN_loc_64E6C:case MN_locret_64E86:case MN_loc_64E88:case MN_loc_64EC4:
    case MN_loc_64EF2:case MN_loc_64F20:case MN_loc_64F70:case MN_loc_64FA0:case MN_loc_64FDC:case MN_loc_6502E:
    case MN_loc_65048:case MN_loc_65068:case MN_loc_650D4:case MN_loc_6510C:case MN_loc_65138:case MN_loc_65148:
    case MN_loc_6515E:case MN_loc_6516E:case MN_loc_6518A:case MN_loc_651AC:case MN_loc_651E2:case MN_loc_6520A:
    case MN_loc_65226:case MN_loc_65276:case MN_loc_65296:case MN_loc_652A2:case MN_loc_652FE:case MN_loc_6531E:
    case MN_loc_65348:case MN_loc_65360:case MN_loc_65376:case MN_loc_653F2:case MN_loc_6540A:case MN_loc_65452:
    case MN_loc_6549A:case MN_loc_654E2:case MN_loc_654FA:case MN_loc_65554:case MN_loc_65564:case MN_loc_655AA:
    case MN_loc_655B2:case MN_loc_655CE:case MN_loc_65602:case MN_loc_6561C:case MN_loc_6563A:case MN_loc_65662:return 1;
    case MN_loc_85CA4:return gl(m,object+A34)==MN_loc_63DD4;
    case MN_Wait_Draw:{uint32_t cb=gl(m,object+A34);return cb==MN_loc_65692||cb==MN_Go_Delete_Sprite;}
    }
    return 0;
}

S3kResult s3k_mhz_mn_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    code&=0xffffffu;object=PA(object);*handled=0;
    if(!owns(m,code,object))return S3K_OK;
    *handled=1;Host h={bus,user,0};uint16_t count=0;return run(&h,m,code,&object,&count);
}
