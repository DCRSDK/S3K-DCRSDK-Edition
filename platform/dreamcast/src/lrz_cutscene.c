/* Original LRZ2 Knuckles/boulder scene and boss-area handoff. */
#include "s3k.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_knux.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void put(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
static S3kResult spawn(S3kMemory *m,uint32_t code,uint32_t *child,int *found){uint32_t a;uint16_t count;TRY(s3k_allocate_object(m,&a,&count,found));if(*found){s3k_put32(R(a),code);if(child)*child=a;}return S3K_OK;}
static S3kResult in_range(S3kMemory *m,uint32_t a,uint32_t player,uint32_t table,int *inside){const uint8_t *p;TRY(s3k_rom_slice(&m->rom,table,8,&p));*inside=0;for(unsigned i=0;i<2;i++){uint16_t low=(uint16_t)(w(m,a+16u+4u*i)+s3k_be16(p+4u*i)),high=(uint16_t)(low+s3k_be16(p+4u*i+2u));int16_t pos=s3k_signed16(w(m,player+16u+4u*i));
    cpu_time(12,12,8,4,pos<s3k_signed16(low)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: Check_InMyRange: move.w, move.w, add.w, cmp.w, blt.s */
    if(pos>=s3k_signed16(low))cpu_time(8,4,pos>=s3k_signed16(high)?10:8);           /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bge.s */
    if(pos<s3k_signed16(low)||pos>=s3k_signed16(high))cpu_time(4,16);               /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    if(pos<s3k_signed16(low)||pos>=s3k_signed16(high))return S3K_OK;}
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    *inside=1;return S3K_OK;}
static uint8_t angle(S3kMemory *m,uint32_t a,uint32_t p){uint16_t dx=(uint16_t)(w(m,p+16)-w(m,a+16)),dy=(uint16_t)(w(m,p+20)-w(m,a+20));unsigned index=0;
    cpu_time(4,4,4,4,4,12,12,12,(dx&0x8000u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: sub_8622C: moveq to sub.w, bpl.s */
    if(dx&0x8000u)cpu_time(4,4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w, moveq */
    cpu_time(12,(dy&0x8000u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: sub.w, bpl.s */
    if(dy&0x8000u)cpu_time(4,4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w, moveq */
    if(dx&0x8000u){dx=(uint16_t)(0u-dx);index+=8;}if(dy&0x8000u){dy=(uint16_t)(0u-dy);index+=4;}
    cpu_time(4,dy<dx?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
    if(dy<dx)cpu_time(6,4);                                                         /* TONGARA-EXTRAS: 68000 time: exg, moveq */
    if(dy<dx){uint16_t t=dx;dx=dy;dy=t;index+=2;}
    cpu_time(4,dy?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts, or lsl.w */
    if(dy)cpu_divu((uint16_t)(dx<<5),dy,0);                                         /* TONGARA-EXTRAS: 68000 time: divu.w */
    if(dy)cpu_time(4,4,14,14);                                                      /* TONGARA-EXTRAS: 68000 time: add.w, add.w, move.w, jmp */
    if(dy&&(index==2u||index==4u||index==14u))cpu_time(8,4,16);                     /* TONGARA-EXTRAS: 68000 time: subi.w, neg.w, rts */
    if(dy&&(index==6u||index==10u||index==12u))cpu_time(8,16);                      /* TONGARA-EXTRAS: 68000 time: addi.w, rts */
    if(dy&&index==8u)cpu_time(4,16);                                                /* TONGARA-EXTRAS: 68000 time: neg.w, rts */
    if(dy&&index==0u)cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
    uint16_t q=dy?(uint16_t)((uint16_t)(dx<<5)/dy):0;switch(index){case 2:q=(uint16_t)(64u-q);break;case 4:q=(uint16_t)(128u-q);break;case 6:q=(uint16_t)(64u+q);break;case 8:q=(uint16_t)(0u-q);break;case 10:q=(uint16_t)(192u+q);break;case 12:q=(uint16_t)(128u+q);break;case 14:q=(uint16_t)(192u-q);break;default:break;}return (uint8_t)q;}
S3kResult s3k_lrz_boulder_spin(S3kMemory *m,uint32_t a){if(!m)return S3K_BAD_ARGUMENT;uint8_t *o=R(a);
    cpu_time(16,((uint8_t)(o[36]-1u)&128u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: sub_65ED4: subq.b, bpl.s */
    if((uint8_t)(o[36]-1u)&128u)cpu_time(16,12,4,12,8,12,8,4,12);                   /* TONGARA-EXTRAS: 68000 time: move.b to move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    o[36]--;if(o[36]&128u){o[36]=4;o[35]++;o[4]=(uint8_t)((o[4]&252u)|(o[35]&3u));}return S3K_OK;}
S3kResult s3k_lrz_boulder_players(S3kMemory *m,uint32_t a){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=R(a);for(unsigned i=0;i<2;i++){uint32_t paddr=i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1;uint8_t *p=R(paddr);
        cpu_time(8,4,4,4,18,12,(o[56]&(1u<<i))?10:8);                               /* TONGARA-EXTRAS: 68000 time: lea, moveq, moveq, moveq, bsr.w sub_65F84, btst, bne.s */
        if(!(o[56]&(1u<<i)))cpu_time(8,20);                                         /* TONGARA-EXTRAS: 68000 time: lea, jsr Check_InMyRange */
        if(!(o[56]&(1u<<i))){int inside;TRY(in_range(m,a,paddr,0x65fd6u,&inside));
            cpu_time(inside?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: beq.s */
            if(inside)cpu_time(16,8,16,16,16,12,16,16,16,12,20);                    /* TONGARA-EXTRAS: 68000 time: bset to jsr Player_Load_PLC2 */
            if(inside){o[56]|=(uint8_t)(1u<<i);*R(0xffffee0au)=0;*R(0xfffffe1eu)=0;p[46]=0x83;p[34]=(uint8_t)(i?0x8a:0x8d);p[32]=p[36]=p[35]=0;TRY(s3k_knux_player_load_plc(m,paddr,1));
                cpu_time(12,4,4,20);                                                /* TONGARA-EXTRAS: 68000 time: movea.l, movea.l, movea.l, jsr sub_8622C */
                o[60+i]=angle(m,a,paddr);
                cpu_time(8,14);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.b */
            }}
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
    }
    for(unsigned i=0;i<2;i++){
        cpu_time(8,4,4);                                                            /* TONGARA-EXTRAS: 68000 time: lea, moveq, moveq */
        if(i==0u)cpu_time(18);                                                      /* TONGARA-EXTRAS: 68000 time: bsr.w sub_65F2E */
        cpu_time(12,(o[56]&(1u<<i))?12:10);                                         /* TONGARA-EXTRAS: 68000 time: sub_65F2E: btst, beq.w */
        if(!(o[56]&(1u<<i)))cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(o[56]&(1u<<i)))continue;
        uint8_t *p=R(i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);
        cpu_time(16,((uint8_t)(p[36]-1u)&128u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
        if((uint8_t)(p[36]-1u)&128u)cpu_time(16,12,16,8,12,8,4,12);                 /* TONGARA-EXTRAS: 68000 time: move.b to move.b */
        cpu_time(14,18,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, jsr GetSineCosine */
        p[36]--;if(p[36]&128u){p[36]=8;uint8_t frame=p[35]++;p[4]=(uint8_t)((p[4]&252u)|(frame&3u));}uint8_t turn=o[60+i];o[60+i]=(uint8_t)(turn+2u);int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,turn,&sine,&cosine));
        cpu_time(12,12,12,12,4,4,12,12,16);                                         /* TONGARA-EXTRAS: 68000 time: asr.w to rts */
        int32_t x=sine>=0?sine/8:-((-sine+7)/8),y=cosine>=0?cosine/8:-((-cosine+7)/8);s3k_put16(p+16,(uint16_t)(w(m,a+16)+x));s3k_put16(p+20,(uint16_t)(w(m,a+20)+y));}return S3K_OK;
}
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *count){(void)count;(void)user;int handled;return s3k_lrz_cutscene_call(m,code,*a,NULL,NULL,&handled);}
static S3kResult animate(S3kMemory *m,uint32_t a,uint32_t table){uint16_t count=0;int changed;return s3k_animate_raw2_multi_delay(m,a,table,&count,callback,NULL,&changed);}
S3kResult s3k_lrz_cutscene_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x63a6au||code==0x63a96u||code==0x63acau||code==0x63ae8u||code==0x63af2u||code==0x63b10u||code==0x63b1au||code==0x63b20u||code==0x63b22u||code==0x63b40u||code==0x63b9cu||code==0x63bbeu||code==0x63bf4u||code==0x63c14u||code==0x63c3eu||code==0x63c66u||code==0x63c80u||code==0x63cacu;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a),*p=R(S3K_RAM_PLAYER_1);uint32_t child=0;int found;
    if(code==0x63a6au||code==0x63b22u)cpu_time(16,p[56]==2?10:12);                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
    if((code==0x63a6au||code==0x63b22u)&&p[56]==2)cpu_time(12);                     /* TONGARA-EXTRAS: 68000 time: CutsceneKnux_Delete: jmp Delete_Current_Sprite */
    if(code==0x63a6au&&p[56]!=2)cpu_time(4,12,14,22);                               /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    if(code==0x63a6au){if(p[56]==2)return s3k_delete_sprite(m,a);static const uint32_t states[]={0x63a96,0x63aca,0x63ae8,0x63b10,0x63b20};if((o[5]&1u)||o[5]>8)return S3K_UNMAPPED;int used;TRY(s3k_lrz_cutscene_call(m,states[o[5]/2],a,bus,user,&used));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Knuckles_Load_PLC_661E0 */
        TRY(s3k_cutscene_knuckles_load_plc(m,a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    switch(code){
    case 0x63a96:{uint32_t table=0x663bau;int allocated;
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributesSlotted */
        TRY(s3k_set_up_obj_attributes_slotted(m,a,&table,&allocated));
        cpu_time(20,24,16,16,16,8,12);                                              /* TONGARA-EXTRAS: 68000 time: bset, move.l, move.b, move.w, move.w, lea, jmp PalLoad_Line1 */
        o[4]|=1;s3k_put32(o+12,0x14a8d6);o[34]=0x56;s3k_put16(o+16,0x3a38);s3k_put16(o+20,0xec);table=0x66912;return s3k_pal_load_line1(m,&table);}
    case 0x63aca:
        cpu_time(16,(*R(0xfffffab8u)&2u)?12:10);                                    /* TONGARA-EXTRAS: 68000 time: btst, beq.w */
        if(!(*R(0xfffffab8u)&2u))cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if(*R(0xfffffab8u)&2u)cpu_time(16,16,24,8,12);                              /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.l, lea, jmp Animate_Raw2NoSSTMultiDelay */
        if(!(*R(0xfffffab8u)&2u))return S3K_OK;
        o[5]=4;o[34]=0xde;s3k_put32(o+52,0x63af2);return animate(m,a,0x66891);
    case 0x63ae8:
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp Animate_Raw2NoSSTMultiDelay */
        return animate(m,a,0x66891);
    case 0x63af2:
        cpu_time(16,20,24,8,12,16,16,16,16);                                        /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.l, lea, jmp Set_Raw_Animation, move.l, clr.b, clr.b, rts */
        o[5]=6;*R(0xfffffab8u)|=4;s3k_put32(o+52,0x63b1a);s3k_put32(o+48,0x668a7);o[35]=o[36]=0;return S3K_OK;
    case 0x63b10:
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp Animate_Raw2NoSSTMultiDelay */
        return animate(m,a,0x668a7);
    case 0x63b1a:
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, rts */
        o[5]=8;return S3K_OK;
    case 0x63b20:
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case 0x63b22:if(p[56]==2)return s3k_delete_sprite(m,a);
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, jsr AllocateObject */
        s3k_put32(o,0x63b40);TRY(spawn(m,0x863c0,NULL,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        /* fall through */
    case 0x63b40:{int inside;
        cpu_time(8,8,20);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Check_InMyRange */
        TRY(in_range(m,a,S3K_RAM_PLAYER_1,0x63b94,&inside));
        cpu_time(inside?12:10);                                                     /* TONGARA-EXTRAS: 68000 time: beq.w */
        if(!inside)cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
        if(!inside)return S3K_OK;
        cpu_time(20,20,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, jsr AllocateObject */
        s3k_put32(o,0x63b9c);put(m,S3K_RAM_CAMERA_MIN_X,w(m,S3K_RAM_CAMERA_X));TRY(spawn(m,0x61d4c,&child,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
        cpu_time(18,20);                                                            /* TONGARA-EXTRAS: 68000 time: bsr.w sub_65DD6, jsr AllocateObject */
        if(found)*R(child+44)=0x24;
        TRY(spawn(m,0x85b30,&child,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: rts, jsr AllocateObject */
        if(found)*R(child+44)=0x1f;
        TRY(spawn(m,0x63c3e,NULL,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(12,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jmp Queue_Kos_Module */
        return s3k_queue_kos_module(m,0x172214,0xa000);}
    case 0x63b9c:
        cpu_time(8,16,w(m,S3K_RAM_PLAYER_1+16)<0x39b0?10:8);                        /* TONGARA-EXTRAS: 68000 time: lea, cmpi.w, blo.s */
        if(w(m,S3K_RAM_PLAYER_1+16)>=0x39b0)cpu_time(20,16,20,16,16,16,16,16);      /* TONGARA-EXTRAS: 68000 time: move.l, st, jsr Stop_Object, clr.w, clr.w, clr.w, rts, clr.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(w(m,S3K_RAM_PLAYER_1+16)<0x39b0)return S3K_OK;
        s3k_put32(o,0x63bbe);*R(0xfffff7cau)=255;s3k_put16(p+24,0);s3k_put16(p+26,0);s3k_put16(p+28,0);put(m,0xfffff602u,0);return S3K_OK;
    case 0x63bbe:
        cpu_time(8,16,(p[42]&2u)?10:12);                                            /* TONGARA-EXTRAS: 68000 time: lea, btst, bne.w */
        if(p[42]&2u)cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(p[42]&2u))cpu_time(20,20,16,16,16,16,16,16);                           /* TONGARA-EXTRAS: 68000 time: move.l to rts */
        if(p[42]&2u)return S3K_OK;
        s3k_put32(o,0x63bf4);*R(0xfffffab8u)|=1;put(m,S3K_RAM_CAMERA_MIN_X,0);*R(0xffffee0au)=255;*R(0xfffff7cau)=0;p[46]=0x81;p[32]=7;return S3K_OK;
    case 0x63bf4:{uint16_t y=(uint16_t)(w(m,S3K_RAM_CAMERA_Y)-2u);
        cpu_time(12,4,12,8,y>0x90?10:12);                                           /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, move.w, cmpi.w, bhi.w */
        if(y>0x90)cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
        if(y<=0x90)cpu_time(20,20,16);                                              /* TONGARA-EXTRAS: 68000 time: move.l, bset, rts */
        put(m,S3K_RAM_CAMERA_Y,y);if(y<=0x90){s3k_put32(o,0x63c14);*R(0xfffffab8u)|=2;}return S3K_OK;}
    case 0x63c14:
        cpu_time(16,w(m,S3K_RAM_PLAYER_1+20)<0x4c0?10:12);                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
        if(w(m,S3K_RAM_PLAYER_1+20)<0x4c0)cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: rts */
        if(w(m,S3K_RAM_PLAYER_1+20)>=0x4c0)cpu_time(16,20,28,20,8,12);              /* TONGARA-EXTRAS: 68000 time: st, move.w, move.l, move.b, move.w, jmp StartNewLevel */
        if(w(m,S3K_RAM_PLAYER_1+20)<0x4c0)return S3K_OK;
        *R(0xffffee5eu)=255;put(m,0xffffef5eu,w(m,S3K_RAM_RING_COUNT));s3k_put32(R(0xffffef60u),s3k_be32(R(0xfffffe22u)));*R(0xffffff96u)=p[43];return s3k_start_new_level(m,0x1600);
    case 0x63c3e:{uint32_t table=0x6647a;
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(s3k_set_up_obj_attributes(m,a,&table,1));
        cpu_time(20,16,16,16,12,16);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b, move.w, rts */
        s3k_put32(o,0x63c66);s3k_put16(o+16,0x3a08);s3k_put16(o+20,0xe2);o[30]=31;s3k_put16(o+70,(uint16_t)a);return S3K_OK;}
    case 0x63c66:
        cpu_time(16,(*R(0xfffffab8u)&4u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(*R(0xfffffab8u)&4u)cpu_time(20,16);                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        if(*R(0xfffffab8u)&4u){s3k_put32(o,0x63c80);s3k_put16(o+24,0xfe00);}return s3k_draw_sprite(m,a);
    default:break;
    }
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX_Continuous */
    int quiet=(*R(S3K_RAM_VINT_COUNT+3u)&15u)!=0;(void)quiet;                       /* TONGARA-EXTRAS: 68000 time: the move.b's read */
    cpu_time(12,8,quiet?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.w */
    cpu_time(quiet?16:12);                                                          /* TONGARA-EXTRAS: 68000 time: rts or jmp Play_SFX */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if(!quiet)TRY(s3k_play_sfx(m,0x69,bus,user));                                   /* TONGARA-EXTRAS: the move.b's read, not one after its cost */
#else
    if(!(*R(S3K_RAM_VINT_COUNT+3u)&15u))TRY(s3k_play_sfx(m,0x69,bus,user));
#endif
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_65ED4 */
    TRY(s3k_lrz_boulder_spin(m,a));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_65EFE */
    TRY(s3k_lrz_boulder_players(m,a));
    if(code==0x63c80){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)o);int16_t distance;uint8_t angle_value;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        TRY(s3k_object_floor_distance(m,a,0,0,&distance,&angle_value));
        cpu_time(4,distance<0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(distance>=0)cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: move.l */
        if(distance>=0)s3k_put32(o,0x63cac);}
    else{
        cpu_time(20,4);                                                             /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity, moveq */
        s3k_move_sprite_custom_gravity((S3kObject *)o,0x20);
        cpu_time(12,(s3k_be16(o+26)&0x8000u)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(!(s3k_be16(o+26)&0x8000u)){int16_t distance;uint8_t angle_value;
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
            TRY(s3k_object_floor_distance(m,a,0,0,&distance,&angle_value));
            cpu_time(4,distance>=0?10:8);                                           /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
            if(distance<0)cpu_time(16,16,4,20);                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, jsr Play_SFX */
            if(distance<0){s3k_put16(o+26,0xff00);put(m,0xffffeeccu,0x14);TRY(s3k_play_sfx(m,0x59,bus,user));}}}
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a);
}
