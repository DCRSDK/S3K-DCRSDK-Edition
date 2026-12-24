/* Knuckles routes of CNZ and ICZ (tag zb): ICZ1 teleporter intro, CNZ2 teleporter exit,
   Obj_TeleporterBeam family, Gradual_SwingOffset and CNZ2_ScreenEvent. Tables/art stay in the ROM. */
#include "s3k_knux_zb.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_endsign.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
#define MAKE_ART_TILE(addr,pal,pri) ((uint16_t)((((pri)&1u)<<15)|(((pal)&3u)<<13)|((addr)&0x7ffu)))
#define A_FRAME_COUNTER 0xfffffe04u   /* Level_frame_counter (+1 = low byte) */
#define A_CURRENT_ZONE  0xfffffe10u
#define A_CAMERA_Y      0xffffee7cu
#define A_CAMERA_X_COPY 0xffffee80u
#define A_CAMERA_MIN_X  0xffffee14u
#define A_CAMERA_MAX_X  0xffffee16u
#define A_EVENTS_FG     0xffffeec0u   /* Events_routine_fg */
#define A_EVENTS_BG_6   0xffffeed8u   /* Events_bg+$06 */
#define A_SCROLL_LOCK   0xffffee0au
#define A_CTRL1_LOGICAL 0xfffff602u
#define A_CTRL1_LOCKED  0xfffff7cau
#define A_END_OF_LEVEL  0xfffffaaau
#define A_STORED_MAX_X  0xfffffa92u
#define A_KOS_LEFT      0xffffff60u
#define A_NORMAL_PAL2   0xfffffc20u
#define A_TARGET_PAL2   0xfffffca0u
static uint16_t w(const uint8_t *p,unsigned off){return s3k_be16(p+off);}
static void put(uint8_t *p,unsigned off,uint16_t v){s3k_put16(p+off,v);}
static uint16_t mw(S3kMemory *m,uint32_t a){return s3k_be16(RAM(m,a));}
static void mput(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
static uint32_t sx16(uint16_t v){return (uint32_t)(int32_t)(int16_t)v;} /* movea.w sign extension */

/* Gradual_SwingOffset ($465D6) */
uint16_t s3k_knux_zb_gradual_swing_offset(S3kMemory *m,uint32_t object,uint32_t d0,uint32_t d1){
    uint8_t *o=RAM(m,object);uint32_t d2=s3k_be32(o+0x2e);uint32_t sum;
    cpu_time(16,12,o[0x36]?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: Gradual_SwingOffset: move.l, tst.b, beq.s */
    if(o[0x36]){ /* tst.b $36(a0); bne */
        d1=(uint32_t)(0u-d1);
        sum=s3k_be32(o+0x32)+d2;s3k_put32(o+0x32,sum);
        cpu_time(6,24,(sum&0x80000000u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: neg.l, add.l, bmi.s */
        if(!(sum&0x80000000u)) cpu_time(16,24,16,10,12,16);                         /* TONGARA-EXTRAS: 68000 time: move.l, clr.l, clr.b, bra.s, move.w, rts */
        if(!(sum&0x80000000u)){ /* bmi.s loc_4660E not taken: centre reached going down */
            s3k_put32(o+0x2e,d0);s3k_put32(o+0x32,0);o[0x36]=0;
            return w(o,0x32); /* bra.s loc_46612 */
        }
    }else{
        sum=s3k_be32(o+0x32)+d2;s3k_put32(o+0x32,sum);
        cpu_time(24,(sum&0x80000000u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_465F6: add.l, bmi.s */
        if(!(sum&0x80000000u)) cpu_time(sum?10:8);                                  /* TONGARA-EXTRAS: 68000 time: bne.s */
        if((sum&0x80000000u)||sum==0) cpu_time(6,16,24,16,10,12,16);                /* TONGARA-EXTRAS: 68000 time: loc_465FE: neg.l, move.l, clr.l, st, bra.s, move.w, rts */
        if((sum&0x80000000u)||sum==0){ /* bmi.s loc_465FE; bne.s loc_4660E not taken */
            d0=(uint32_t)(0u-d0); /* loc_465FE */
            s3k_put32(o+0x2e,d0);s3k_put32(o+0x32,0);o[0x36]=0xff;
            return w(o,0x32);
        }
    }
    cpu_time(24,12,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_4660E: sub.l, move.w, rts */
    s3k_put32(o+0x2e,s3k_be32(o+0x2e)-d1); /* loc_4660E */
    return w(o,0x32); /* loc_46612 */
}

/* Obj_TeleporterBeamExpand ($459B4); entered with the object already holding its state. */
static S3kResult beam_expand(S3kMemory *m,uint32_t object){
    uint8_t *o=RAM(m,object);
    cpu_time(16,(*RAM(m,A_FRAME_COUNTER+1u)&1u)?12:10);                             /* TONGARA-EXTRAS: 68000 time: Obj_TeleporterBeamExpand: btst, beq.w */
    if(!(*RAM(m,A_FRAME_COUNTER+1u)&1u)) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: rts */
    if(!(*RAM(m,A_FRAME_COUNTER+1u)&1u))return S3K_OK; /* beq.w locret_45A64 (no draw) */
    uint16_t d0=w(o,0x44),d1=(uint16_t)(d0-mw(m,A_CAMERA_Y));
    cpu_time(12,4,12,8,(int16_t)d1>0x68?8:10);                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, sub.w, cmpi.w, ble.s */
    if((int16_t)d1>0x68) cpu_time(12,8);                                            /* TONGARA-EXTRAS: 68000 time: move.w, addi.w */
    if((int16_t)d1>0x68)d0=(uint16_t)(mw(m,A_CAMERA_Y)+0x68u); /* ble.s loc_459D6 */
    put(o,0x14,d0);
    d1=w(o,0x10);uint16_t d2=o[0x46],d3=d2;
    cpu_time(12,12,4,12,4,8,d2>=0x12u?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, move.b, move.w, cmpi.w, blo.s */
    if(d2>=0x12u) cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: moveq */
    if(d2>=0x12u)d2=0x12u; /* blo.s loc_459EE */
    d2=(uint16_t)(d2+6u);d3=(uint16_t)(d3<<3);
    uint8_t zone=*RAM(m,A_CURRENT_ZONE);
    cpu_time(4,12,8,16,zone==0x0au?10:8);                                           /* TONGARA-EXTRAS: 68000 time: addq.w, lsl.w, lea, cmpi.b, beq.s */
    if(zone!=0x0au) cpu_time(16,zone==0x16u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if(zone!=0x0au && zone!=0x16u) cpu_time(8);                                     /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(8,8,8,12,12,12,12,8,12,12,12,12,12,o[5]?8:10);                         /* TONGARA-EXTRAS: 68000 time: adda.w, lea, move.w, sub.w to move.w, tst.b, beq.s */
    uint32_t table=(zone==0x0au||zone==0x16u)?S3K_KZB_WORD_46734:S3K_KZB_WORD_467FC;
    table+=(uint32_t)(int32_t)(int16_t)d3;
    const uint8_t *t;TRY(s3k_rom_slice(&m->rom,table,8,&t));
    put(o,0x18,(uint16_t)(d1-d2));
    put(o,0x1a,(uint16_t)(s3k_be16(t+0)+d0));
    put(o,0x1c,s3k_be16(t+2));
    put(o,0x1e,(uint16_t)(d1+d2));
    put(o,0x20,(uint16_t)(s3k_be16(t+4)+d0));
    put(o,0x22,s3k_be16(t+6));
    if(o[5]) cpu_time(16,(uint8_t)(o[0x46]-1u)&0x80u?8:10);                         /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if(o[5] && ((uint8_t)(o[0x46]-1u)&0x80u)) cpu_time(16,16,20,12,16,10);          /* TONGARA-EXTRAS: 68000 time: move.b, clr.w, move.l, movea.w, clr.b, bra.s */
    if(!o[5]) cpu_time(16,(*RAM(m,A_FRAME_COUNTER+1u)&2u)?8:10);                    /* TONGARA-EXTRAS: 68000 time: loc_45A4A: btst, beq.s */
    if(!o[5] && (*RAM(m,A_FRAME_COUNTER+1u)&2u)) cpu_time(16,o[0x46]>=0x18u?10:8);  /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if(!o[5] && (*RAM(m,A_FRAME_COUNTER+1u)&2u) && o[0x46]<0x18u) cpu_time(16);     /* TONGARA-EXTRAS: 68000 time: addq.b */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_45A5E: jsr Draw_Sprite */
    if(o[5]){ /* routine(a0) != 0: contract beam */
        o[0x46]=(uint8_t)(o[0x46]-1u);
        if(o[0x46]&0x80u){ /* bpl.s not taken */
            o[0x22]=9;put(o,0x16,0);s3k_put32(o,S3K_KZB_DELETE_CURRENT_SPRITE);
            uint32_t parent=sx16(w(o,0x48));RAM(m,parent)[0x38]=0;
        }
    }else if((*RAM(m,A_FRAME_COUNTER+1u)&2u) && o[0x46]<0x18u)o[0x46]++; /* loc_45A4A: expand */
    S3kResult e=s3k_draw_sprite(m,object); /* loc_45A5E */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}

/* Obj_TeleporterBeam ($458B4) .. Obj_TeleporterBeamSpawn ($45916) */
static S3kResult beam_spawn(S3kMemory *m,uint32_t object){
    uint8_t *o=RAM(m,object);
    cpu_time(12,o[0x47]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: Obj_TeleporterBeamSpawn: tst.b, beq.s */
    if(o[0x47]) cpu_time(16,10,16);                                                 /* TONGARA-EXTRAS: 68000 time: subq.b, bra.s, rts */
    if(o[0x47]){o[0x47]--;return S3K_OK;} /* tst.b $47(a0); beq.s loc_45922 */
    cpu_time(16,(*RAM(m,A_FRAME_COUNTER+1u)&1u)?8:10);                              /* TONGARA-EXTRAS: 68000 time: loc_45922: btst, beq.s */
    if(!(*RAM(m,A_FRAME_COUNTER+1u)&1u)) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(8,12,12,4);                                                       /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, subq.w */
    if(!(*RAM(m,A_FRAME_COUNTER+1u)&1u))return S3K_OK; /* locret_45990 */
    unsigned a1=0x18;uint16_t d0=w(o,0x14),d1=(uint16_t)(w(o,0x16)-1u);
    for(;;){ /* loc_45938 */
        cpu_time(16,12,4,d1?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_45938: move.w, move.w, tst.w, bne.s */
        put(o,a1,w(o,0x10));put(o,a1+2u,d0);
        if(d1){ /* tst.w d1; bne.s loc_45960 */
            cpu_time(16,8,8);                                                       /* TONGARA-EXTRAS: 68000 time: loc_45960: move.b, subi.w, addq.w */
            o[a1+5u]=2;d0=(uint16_t)(d0-0x20u);a1+=6u;
        }else{
            o[0x46]^=0xffu;
            cpu_time(20,o[0x46]?8:10);                                              /* TONGARA-EXTRAS: 68000 time: eori.b, beq.s */
            if(o[0x46]) cpu_time(16,10);                                            /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
            else cpu_time(16,16,10);                                                /* TONGARA-EXTRAS: 68000 time: loc_45954: move.b, addq.w, bra.s */
            if(o[0x46])o[a1+5u]=1;
            else{o[a1+5u]=2;put(o,0x16,(uint16_t)(w(o,0x16)+1u));}
        }
        cpu_time(d1?10:14);                                                         /* TONGARA-EXTRAS: 68000 time: loc_4596C: dbf */
        if(d1==0){break;} /* dbf d1 falls through when d1 was 0 */
        d1--;
    }
    cpu_time(16,w(o,0x16)>=7u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if(w(o,0x16)>=7u) cpu_time(12,o[0x46]?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(w(o,0x16)>=7u && !o[0x46]) cpu_time(20,16);                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_4598A: jsr Draw_Sprite */
    if(w(o,0x16)>=7u && !o[0x46]){s3k_put32(o,S3K_KZB_OBJ_TELEPORTER_BEAM_WAIT);o[0x47]=0x10;}
    S3kResult e=s3k_draw_sprite(m,object); /* loc_4598A */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}
static S3kResult beam_init(S3kMemory *m,uint32_t object){
    uint8_t *o=RAM(m,object);
    cpu_time(20,16,16,16,16,16,24,16,20,20,16,16,*RAM(m,A_CURRENT_ZONE)==3u?8:10);  /* TONGARA-EXTRAS: 68000 time: Obj_TeleporterBeam: move.l to move.b, cmpi.b, bne.s */
    if(*RAM(m,A_CURRENT_ZONE)==3u) cpu_time(16,10);                                 /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
    else cpu_time(16,*RAM(m,A_CURRENT_ZONE)==0x16u?8:10);                           /* TONGARA-EXTRAS: 68000 time: loc_45908: cmpi.b, bne.s */
    if(*RAM(m,A_CURRENT_ZONE)==0x16u) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: move.w */
    s3k_put32(o,S3K_KZB_OBJ_TELEPORTER_BEAM_SPAWN);o[4]=0x44;o[6]=0x80;o[7]=0x18;put(o,8,0x80);
    put(o,0x0a,MAKE_ART_TILE(S3K_KZB_ARTTILE_SSZ_MISC+0x88u,3,1));
    s3k_put32(o+0x0c,S3K_KZB_MAP_SSZHPZ_TELEPORTER);put(o,0x16,1);
    put(o,0x44,w(o,0x14));put(o,0x44,(uint16_t)(w(o,0x44)-0x88u));o[0x47]=0x10;
    uint8_t zone=*RAM(m,A_CURRENT_ZONE);
    if(zone==3)put(o,0x0a,0x24ee);
    else if(zone==0x16)put(o,0x0a,MAKE_ART_TILE(S3K_KZB_ARTTILE_HPZ_TELEPORTER,3,0));
    return beam_spawn(m,object);
}
static S3kResult beam_wait(S3kMemory *m,uint32_t object){
    uint8_t *o=RAM(m,object);
    cpu_time(16,o[0x47]==1u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: Obj_TeleporterBeamWait: subq.b, beq.s */
    if(o[0x47]==1u) cpu_time(20,16);                                                /* TONGARA-EXTRAS: 68000 time: loc_459A8: move.l, move.w */
    else cpu_time(16,(*RAM(m,A_FRAME_COUNTER+1u)&1u)?8:10);                         /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(o[0x47]!=1u && (*RAM(m,A_FRAME_COUNTER+1u)&1u)) cpu_time(12);                /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if(o[0x47]!=1u && !(*RAM(m,A_FRAME_COUNTER+1u)&1u)) cpu_time(16);               /* TONGARA-EXTRAS: 68000 time: rts */
    o[0x47]--;
    if(o[0x47]==0){ /* loc_459A8 */
        s3k_put32(o,S3K_KZB_OBJ_TELEPORTER_BEAM_EXPAND);put(o,0x16,2);
        return beam_expand(m,object);
    }
    if(!(*RAM(m,A_FRAME_COUNTER+1u)&1u))return S3K_OK; /* locret_459A6 */
    return s3k_draw_sprite(m,object);
}

/* Obj_ICZTeleporterCheckDel ($53BD4) */
static S3kResult icz_checkdel(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user){
    uint8_t *o=RAM(m,object);
    cpu_time(16,mw(m,A_CAMERA_X_COPY)>=0x3780u?8:10);                               /* TONGARA-EXTRAS: 68000 time: Obj_ICZTeleporterCheckDel: cmpi.w, blo.s */
    if(mw(m,A_CAMERA_X_COPY)>=0x3780u) cpu_time(8,12,16,12);                        /* TONGARA-EXTRAS: 68000 time: lea, move.w, clr.w, jmp Delete_Current_Sprite */
    else cpu_time(4,4,4,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: loc_53BEE: moveq, moveq, moveq, move.w, jsr SolidObjectFull */
    if(mw(m,A_CAMERA_X_COPY)>=0x3780u){
        mput(m,0xfffffc30u,0x2c);mput(m,0xfffffc34u,0); /* Normal_palette_line_2+$10 / +4 */
        return s3k_delete_sprite(m,object);
    }
    S3kSolidResult r;TRY(s3k_solid_object_full(m,object,0x23,0x10,1,w(o,0x10),0,bus,user,&r));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_53BFE: jmp Draw_Sprite */
    return s3k_draw_sprite(m,object); /* loc_53BFE */
}
/* Obj_ICZTeleporterMain ($53BA2) */
static S3kResult icz_main(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user){
    uint8_t *o=RAM(m,object),*p=RAM(m,S3K_RAM_PLAYER_1);
    cpu_time(8,12,12,20);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_ICZTeleporterMain: lea, move.l, move.l, jsr Gradual_SwingOffset */
    uint16_t d0=s3k_knux_zb_gradual_swing_offset(m,object,0x20000u,0x800u);
    put(p,0x14,(uint16_t)(d0+w(o,0x3e)));
    cpu_time(12,12,16,(s3k_be32(o+0x2e)&0x80000000u)?10:8);                         /* TONGARA-EXTRAS: 68000 time: add.w, move.w, tst.l, bmi.s */
    if(s3k_be32(o+0x2e)&0x80000000u) cpu_time(12);                                  /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    else cpu_time(16,16,20);                                                        /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, move.l */
    if(s3k_be32(o+0x2e)&0x80000000u)return s3k_draw_sprite(m,object); /* bmi.s loc_53BFE */
    p[0x2e]=0;p[0x20]=0;s3k_put32(o,S3K_KZB_OBJ_ICZ_TELEPORTER_CHECKDEL);
    return icz_checkdel(m,object,bus,user);
}
/* Obj_ICZTeleporter ($53AD4) */
static S3kResult icz_teleporter(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user){
    uint8_t *o=RAM(m,object),*p=RAM(m,S3K_RAM_PLAYER_1);
    uint32_t beam;uint16_t counter;int found;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: Obj_ICZTeleporter: jsr AllocateObjectAfterCurrent */
    TRY(s3k_allocate_object_after(m,object,&beam,&counter,&found));
    cpu_time(found?10:8);                                                           /* TONGARA-EXTRAS: 68000 time: beq.s */
    if(!found) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if(found) cpu_time(20,16,16,16,16,16,24,16,16,16,20,12);                        /* TONGARA-EXTRAS: 68000 time: loc_53ADE: move.l to move.w */
    if(found) cpu_time(20,16,16,16,16,16,16,24,20,20,16,20,20,16,12);               /* TONGARA-EXTRAS: 68000 time: move.l to move.w */
    if(found) cpu_time(8,12,16,8,16,16,20);                                         /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, lea, move.b, move.b, bset */
    if(!found)return S3K_OK;
    uint8_t *b=RAM(m,beam);
    s3k_put32(o,S3K_KZB_OBJ_ICZ_TELEPORTER_MAIN);o[4]=4;o[6]=0x10;o[7]=0x20;put(o,8,0x80);
    put(o,0x0a,MAKE_ART_TILE(S3K_KZB_ARTTILE_ICZ_INTRO_SPRITES,1,0));
    s3k_put32(o+0x0c,S3K_KZB_MAP_ICZ_PLATFORMS);put(o,0x10,0x3640);put(o,0x14,0x670);o[0x22]=0x1a;
    put(o,0x3e,w(p,0x14));put(o,0x3c,(uint16_t)beam);
    s3k_put32(b,S3K_KZB_OBJ_TELEPORTER_BEAM_EXPAND);b[4]=0x44;b[5]=0xff;b[6]=0x80;b[7]=0x18;put(b,8,0x80);
    put(b,0x0a,MAKE_ART_TILE(S3K_KZB_ARTTILE_ICZ_TELEPORT-0x12u,1,0));
    s3k_put32(b+0x0c,S3K_KZB_MAP_SSZHPZ_TELEPORTER);put(b,0x10,w(o,0x10));put(b,0x14,w(o,0x14));put(b,0x16,2);
    put(b,0x44,w(o,0x14));put(b,0x44,(uint16_t)(w(b,0x44)-0x80u));b[0x46]=0x18;put(b,0x48,(uint16_t)object);
    mput(m,0xfffffcb0u,0x0ea2);mput(m,0xfffffcb4u,0x0e80); /* Target_palette_line_2+$10 / +$14 */
    p[0x2e]=1;p[0x20]=2;p[0x2a]|=4u;
    return icz_main(m,object,bus,user);
}

/* Obj_CNZTeleporter ($522A0) */
static S3kResult cnz_teleporter(S3kMemory *m,uint32_t object){
    uint8_t *o=RAM(m,object),*p=RAM(m,S3K_RAM_PLAYER_1);
    cpu_time(8,16,w(p,0x10)<0x4a38u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: Obj_CNZTeleporter: lea, cmpi.w, blo.s */
    if(w(p,0x10)<0x4a38u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(16,(p[0x2a]&2u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(w(p,0x10)>=0x4a38u && (p[0x2a]&2u)) cpu_time(8,12,0x4a40u>w(p,0x10)?10:8);   /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhi.s */
    if(w(p,0x10)>=0x4a38u && (p[0x2a]&2u)) cpu_time(0x4a40u>w(p,0x10)?16:12);       /* TONGARA-EXTRAS: 68000 time: rts or move.w */
    if(w(p,0x10)<0x4a38u)return S3K_OK;
    if(p[0x2a]&2u){ /* Status_InAir */
        uint16_t d0=0x4a40;
        if(d0>w(p,0x10))return S3K_OK; /* bhi.s locret_522FE */
        put(p,0x10,d0);
    }
    cpu_time(16,16,16,16,12,8,20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_522C2: clr.w, clr.w, st, clr.w, lea, move.w, jsr Queue_Kos_Module */
    put(p,0x18,0);put(p,0x1c,0);*RAM(m,A_CTRL1_LOCKED)=0xff;mput(m,A_CTRL1_LOGICAL,0);
    TRY(s3k_queue_kos_module(m,S3K_KZB_ART_KOSM_CNZ_TELEPORT,(uint16_t)(S3K_KZB_ARTTILE_CNZ_TELEPORT*32u)));
    cpu_time(8,20,16,16,20,16);                                                     /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.w, move.w, move.l, rts */
    s3k_put32(RAM(m,A_NORMAL_PAL2+2u),0x0eee0ec0u);mput(m,A_NORMAL_PAL2+2u+0xeu,0x0ea2);mput(m,A_NORMAL_PAL2+2u+0x12u,0x0e80);
    s3k_put32(o,S3K_KZB_OBJ_CNZ_TELEPORTER_MAIN);
    return S3K_OK;
}
/* Obj_CNZTeleporterMain ($52300) */
static S3kResult cnz_teleporter_main(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user){
    uint8_t *o=RAM(m,object),*p=RAM(m,S3K_RAM_PLAYER_1);
    cpu_time(12,*RAM(m,A_KOS_LEFT)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: Obj_CNZTeleporterMain: tst.b, bne.s */
    if(*RAM(m,A_KOS_LEFT)) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
    if(*RAM(m,A_KOS_LEFT))return S3K_OK;
    cpu_time(8,16,(p[0x2a]&2u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: lea, btst, bne.s */
    if(p[0x2a]&2u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if(p[0x2a]&2u)return S3K_OK;
    uint32_t beam;uint16_t counter;int found;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
    TRY(s3k_allocate_object_after(m,object,&beam,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(!found) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(12,20,12,8,12,12,16,4,20);                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.w, move.w, move.w, move.w, move.w, moveq, jsr Play_SFX */
    if(!found)return S3K_OK;
    uint8_t *b=RAM(m,beam);
    put(o,0x3c,(uint16_t)beam);s3k_put32(b,S3K_KZB_OBJ_TELEPORTER_BEAM);put(b,0x48,(uint16_t)object);
    put(o,0x10,0x4a40);put(b,0x10,0x4a40);put(b,0x14,0xa38);
    TRY(s3k_play_sfx(m,0x53,bus,user)); /* sfx_Charging */
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, rts */
    s3k_put32(o,S3K_KZB_LOC_5234A);
    return S3K_OK;
}
/* loc_5234A */
static S3kResult cnz_teleporter_beam(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user){
    uint8_t *o=RAM(m,object),*p=RAM(m,S3K_RAM_PLAYER_1),*b=RAM(m,sx16(w(o,0x3c)));
    int8_t size=(int8_t)b[0x46];
    cpu_time(8,12,16,size<8?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_5234A: lea, movea.w, cmpi.b, blt.s */
    if(size>=8) cpu_time(size==8?10:8);                                             /* TONGARA-EXTRAS: 68000 time: beq.s */
    if(size<8) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if(size==8) cpu_time(16,20,16,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_523B6: move.b, bset, move.b, rts */
    if(size>8) cpu_time(16,b[0x46]>=0x18u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if(size<8)return S3K_OK;
    if(size==8){ /* loc_523B6 */
        p[0x2e]=1;p[0x2a]|=4u;p[0x20]=2;return S3K_OK;
    }
    if(b[0x46]>=0x18u){ /* loc_5238E */
        cpu_time(20,16,4,12,12,12,4,20);                                            /* TONGARA-EXTRAS: 68000 time: loc_5238E: move.l, move.b, moveq, move.w, move.b, move.b, moveq, jsr Play_SFX */
        s3k_put32(o,S3K_KZB_LOC_523CA);p[0x2e]=3;put(p,0x14,0);p[0x20]=0;p[0x22]=0;
        TRY(s3k_play_sfx(m,0x73,bus,user)); /* sfx_Transporter */
        cpu_time(16,10,16);                                                         /* TONGARA-EXTRAS: 68000 time: st, bra.s, rts */
        *RAM(m,A_SCROLL_LOCK)=0xff;return S3K_OK;
    }
    cpu_time(16,(*RAM(m,A_FRAME_COUNTER+1u)&1u)?8:10);                              /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(!(*RAM(m,A_FRAME_COUNTER+1u)&1u)) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(16,16,(*RAM(m,A_FRAME_COUNTER+1u)&2u)?8:10);                      /* TONGARA-EXTRAS: 68000 time: subq.w, btst, beq.s */
    if((*RAM(m,A_FRAME_COUNTER+1u)&1u) && !(*RAM(m,A_FRAME_COUNTER+1u)&2u)) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: rts */
    if(!(*RAM(m,A_FRAME_COUNTER+1u)&1u))return S3K_OK;
    put(p,0x14,(uint16_t)(w(p,0x14)-1u));
    if(!(*RAM(m,A_FRAME_COUNTER+1u)&2u))return S3K_OK;
    uint16_t d0=w(p,0x10),x=w(o,0x10);int16_t d1=1;
    cpu_time(4,12,12,d0==x?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, move.w, cmp.w, beq.s */
    if(d0==x) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(d0<x?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: bcs.s */
    if(d0>x) cpu_time(4);                                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
    if(d0!=x) cpu_time(16,10,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_52388: add.w, bra.s, rts */
    if(d0==x)return S3K_OK;
    if(d0>x)d1=-1; /* bcs.s skips the neg.w */
    put(p,0x10,(uint16_t)(w(p,0x10)+(uint16_t)d1));
    return S3K_OK;
}
/* loc_523CA */
static S3kResult cnz_teleporter_exit(S3kMemory *m,S3kZ80Bus bus,void *user){
    mput(m,A_CAMERA_Y,(uint16_t)(mw(m,A_CAMERA_Y)-0x10u));
    cpu_time(20,16,mw(m,A_CAMERA_Y)>=0x780u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: loc_523CA: subi.w, cmpi.w, bhs.s */
    if(mw(m,A_CAMERA_Y)>=0x780u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(4,20);                                                            /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_Music */
    if(mw(m,A_CAMERA_Y)>=0x780u)return S3K_OK;
    TRY(s3k_play_music(m,0xe1,bus,user)); /* cmd_FadeOut */
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, jmp StartNewLevel */
    return s3k_start_new_level(m,0x500u); /* Start Ice Cap */
}

S3kResult s3k_knux_zb_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=1;
    switch(code){
    case S3K_KZB_OBJ_ICZ_TELEPORTER:return icz_teleporter(m,object,bus,user);
    case S3K_KZB_OBJ_ICZ_TELEPORTER_MAIN:return icz_main(m,object,bus,user);
    case S3K_KZB_OBJ_ICZ_TELEPORTER_CHECKDEL:return icz_checkdel(m,object,bus,user);
    case S3K_KZB_OBJ_TELEPORTER_BEAM:return beam_init(m,object);
    case S3K_KZB_OBJ_TELEPORTER_BEAM_SPAWN:return beam_spawn(m,object);
    case S3K_KZB_OBJ_TELEPORTER_BEAM_WAIT:return beam_wait(m,object);
    case S3K_KZB_OBJ_TELEPORTER_BEAM_EXPAND:return beam_expand(m,object);
    case S3K_KZB_OBJ_CNZ_TELEPORTER:return cnz_teleporter(m,object);
    case S3K_KZB_OBJ_CNZ_TELEPORTER_MAIN:return cnz_teleporter_main(m,object,bus,user);
    case S3K_KZB_LOC_5234A:return cnz_teleporter_beam(m,object,bus,user);
    case S3K_KZB_LOC_523CA:return cnz_teleporter_exit(m,bus,user);
    default:*handled=0;return S3K_OK;
    }
}

/* Refresh_PlaneScreenDirect: 15 immediate rows (same as cnz.c's private helper). */
static S3kResult refresh_screen(S3kVdp *v,const S3kTileDraw *draw){
    uint16_t x=mw(v->memory,A_CAMERA_X_COPY),y=mw(v->memory,0xffffee84u);
    cpu_time(4,12,12,16);                                                           /* TONGARA-EXTRAS: 68000 time: Refresh_PlaneScreenDirect: moveq, move.w, move.w, move #$2700,sr */
    cpu_mask(1);                                                                    /* TONGARA-EXTRAS: interrupts masked */
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
    for(unsigned row=0;row<15u;row++){
        cpu_movem_l(5,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Setup_TileRowDraw */
        S3kTileDraw current=*draw;TRY(s3k_setup_tile_row_draw(v->memory,&current,x,y,21));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr VInt_DrawLevel */
        TRY(s3k_vint_draw_level(v));y=(uint16_t)(y+16u);
        cpu_movem_l(5,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(8,row<14u?10:14);                                                  /* TONGARA-EXTRAS: 68000 time: addi.w, dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move #$2300,sr */
    cpu_mask(0);                                                                    /* TONGARA-EXTRAS: interrupts unmasked */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* CNZ2_ScreenEvent ($52110), including the CNZ2_ScreenEvent_Index Knuckles routes loc_5215A / loc_521D2 */
S3kResult s3k_knux_zb_cnz2_screen_event(S3kVdp *v,S3kTileDraw *draw,S3kZ80Bus bus,void *user){
    if(!v || !v->memory || !draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    mput(m,0xffffee84u,(uint16_t)(mw(m,0xffffee84u)+mw(m,0xffffeeceu))); /* Camera_Y_pos_copy += Screen_shake_offset */
    uint16_t px=mw(m,S3K_RAM_PLAYER_1+16u);
    int same_min=mw(m,0xffffee18u)==(px>=0x940u?0u:0x580u);                         /* TONGARA-EXTRAS: 68000 time: Camera_min_Y_pos already set, for the costs */
    cpu_time(12,16,16,px>=0x4600u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: CNZ2_ScreenEvent: move.w, add.w, cmpi.w, bhs.s */
    if(px<0x4600u) cpu_time(4,16,px>=0x940u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, bhs.s */
    if(px<0x940u) cpu_time(8);                                                      /* TONGARA-EXTRAS: 68000 time: move.w */
    if(px<0x4600u) cpu_time(12,same_min?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_5212E: cmp.w, beq.s */
    if(px<0x4600u && !same_min) cpu_time(12);                                       /* TONGARA-EXTRAS: 68000 time: move.w */
    if(px<0x4600u){
        uint16_t d0=(px>=0x940u)?0u:0x580u;
        if(d0!=mw(m,0xffffee18u))mput(m,0xffffee18u,d0);
    }
    cpu_time(12,mw(m,A_EVENTS_BG_6)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_52138: tst.w, beq.s */
    if(mw(m,A_EVENTS_BG_6)) cpu_time(16,10);                                        /* TONGARA-EXTRAS: 68000 time: clr.w, jmp Refresh_PlaneScreenDirect */
    if(mw(m,A_EVENTS_BG_6)){mput(m,A_EVENTS_BG_6,0);return refresh_screen(v,draw);}
    uint16_t phase=mw(m,A_EVENTS_FG);
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: loc_52146: move.w, jmp, bra.w */
    if(phase==0){ /* loc_5215A */
        cpu_time(16,mw(m,S3K_RAM_PLAYER_MODE)==3u?10:8);                            /* TONGARA-EXTRAS: 68000 time: loc_5215A: cmpi.w, beq.s */
        if(mw(m,S3K_RAM_PLAYER_MODE)!=3u) cpu_time(16,10,10);                       /* TONGARA-EXTRAS: 68000 time: move.w, bra.w, CNZ2SE_Normal: jmp DrawTilesAsYouMove */
        if(mw(m,S3K_RAM_PLAYER_MODE)!=3u){mput(m,A_EVENTS_FG,8);return s3k_draw_tiles_as_you_move(m,draw);}
        cpu_time(8,16,mw(m,S3K_RAM_PLAYER_1+16u)<0x4880u?10:12);                    /* TONGARA-EXTRAS: 68000 time: loc_5216C: lea, cmpi.w, blo.w */
        if(mw(m,S3K_RAM_PLAYER_1+16u)>=0x4880u) cpu_time(16,mw(m,S3K_RAM_PLAYER_1+20u)<0xb00u?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(mw(m,S3K_RAM_PLAYER_1+16u)<0x4880u || mw(m,S3K_RAM_PLAYER_1+20u)<0xb00u) cpu_time(10);/* TONGARA-EXTRAS: 68000 time: CNZ2SE_Normal: jmp DrawTilesAsYouMove */
        if(mw(m,S3K_RAM_PLAYER_1+16u)<0x4880u || mw(m,S3K_RAM_PLAYER_1+20u)<0xb00u)return s3k_draw_tiles_as_you_move(m,draw);
        uint32_t a1;uint16_t counter;int found;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        TRY(s3k_allocate_object(m,&a1,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found){
            cpu_time(20,20);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, jsr CreateNewSprite4 */
            s3k_put32(RAM(m,a1),S3K_KZB_OBJ_CNZ_TELEPORTER);
            TRY(s3k_create_new_sprite4(m,&a1,&counter,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found){
                cpu_time(20,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
                cpu_movem_l(4,8);                                                   /* TONGARA-EXTRAS: 68000 time: movem.l */
                cpu_time(12,20);                                                    /* TONGARA-EXTRAS: 68000 time: lea, jsr Load_PLC_Raw */
                s3k_put32(RAM(m,a1),S3K_KZB_OBJ_EGG_CAPSULE);put(RAM(m,a1),0x10,0x4980);put(RAM(m,a1),0x14,0xa20);
                TRY(s3k_load_plc_raw(m,S3K_KZB_PLC_EGG_CAPSULE));
                cpu_movem_l(4,12);                                                  /* TONGARA-EXTRAS: 68000 time: movem.l */
            }
        }
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_521BE: move.w, move.w, clr.b, addq.w */
        mput(m,A_CAMERA_MIN_X,0x4750);mput(m,A_CAMERA_MAX_X,0x48e0);*RAM(m,A_END_OF_LEVEL)=0;
        mput(m,A_EVENTS_FG,4);phase=4;
    }
    if(phase==4){ /* loc_521D2 */
        cpu_time(12,*RAM(m,A_END_OF_LEVEL)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_521D2: tst.b, beq.s */
        if(*RAM(m,A_END_OF_LEVEL)){
            uint32_t a1;uint16_t counter;int found;
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
            TRY(s3k_allocate_object(m,&a1,&counter,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found){
                cpu_time(20,16,4,20);                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, lea, jsr Restore_LevelMusic */
                s3k_put32(RAM(m,a1),S3K_KZB_OBJ_INC_LEV_END_X_GRADUAL);mput(m,A_STORED_MAX_X,0x49a0);
                TRY(s3k_restore_level_music(m,bus,user));
                cpu_time(4,20);                                                     /* TONGARA-EXTRAS: 68000 time: lea, jsr Restore_PlayerControl */
                s3k_restore_player_control(m,S3K_RAM_PLAYER_1);
                cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: addq.w */
                mput(m,A_EVENTS_FG,8);
            }
        }
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: CNZ2SE_Normal: jmp DrawTilesAsYouMove */
    return s3k_draw_tiles_as_you_move(m,draw); /* CNZ2SE_Normal */
}
