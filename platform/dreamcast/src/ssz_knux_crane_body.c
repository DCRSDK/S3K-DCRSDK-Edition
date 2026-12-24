/* Source Knuckles finale crane claw, player capture and release. */
#include "s3k.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_knux.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void put(S3kMemory *m,uint32_t a,uint16_t n){s3k_put16(R(a),n);}
static S3kResult draw(S3kMemory *m,uint32_t a){
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return s3k_child_draw_sprite(m,a);}
S3kResult s3k_ssz_knux_crane_body_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x7ccfeu||code==0x7cd22u||code==0x7cd42u||code==0x7cd82u||code==0x7ce1eu||code==0x7ce42u;
    if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a);
    if(code==0x7ccfeu){
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x664fa;TRY(s3k_set_up_obj_attributes(m,a,&table,1));
        cpu_time(16,20,12,12);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.l, lea, jmp CreateChild1_Normal */
        put(m,a+8u,0);s3k_put32(o,0x7cd22);table=0x66610;
        unsigned made;return s3k_create_child1_normal(m,a,&table,&made);
    }
    if(code==0x7cd22u){
        cpu_time(16,*R(0xfffffab8u)&1u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if(*R(0xfffffab8u)&1u)cpu_time(20,20);                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
        if(!(*R(0xfffffab8u)&1u))return draw(m,a);
        s3k_put32(o,0x7cd42);o[58]=o[67];code=0x7cd42;
    }
    if(code==0x7cd42u){
        cpu_time(8,12,8,12,(uint16_t)(w(m,0xffffb014u)-0x10u)>w(m,a+20u)?8:10);     /* TONGARA-EXTRAS: 68000 time: lea, move.w, subi.w, cmp.w, bls.s */
        if((uint16_t)(w(m,0xffffb014u)-0x10u)>w(m,a+20u))cpu_time(12,8,12,12,4,12); /* TONGARA-EXTRAS: 68000 time: move.b to move.b */
        else cpu_time(20,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, bset */
        if((uint16_t)(w(m,0xffffb014u)-0x10u)>w(m,a+20u)){
            o[26]++;o[67]=(uint8_t)(o[58]+o[26]);return draw(m,a);
        }
        s3k_put32(o,0x7cd82);*R(0xfffffab8u)|=2;code=0x7cd82;
    }
    if(code==0x7cd82u){
        uint16_t offset=(uint16_t)(o[58]&0x80u?(int)o[58]-256:(int)o[58]);
        uint32_t parent=(uint32_t)(int32_t)s3k_signed16(w(m,a+70u));
        uint16_t base=(uint16_t)(w(m,parent+20u)+offset);
        uint16_t delta=(uint16_t)(w(m,0xffffb014u)-0x10u-base);
        cpu_time(12,4,12,12,4,8,12,8,4,(delta&0x8000u)?8:10);                       /* TONGARA-EXTRAS: 68000 time: loc_7CD82: move.b, ext.w, movea.w, move.w, add.w, lea, move.w, subi.w, sub.w, bpl.s */
        if(delta&0x8000u)cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: moveq */
        if(delta&0x8000u)delta=0;
        o[26]=(uint8_t)delta;uint8_t dy=(uint8_t)(offset+delta);
        cpu_time(12,4,(dy&0x80u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_7CDA4: move.b, add.b, bpl.s */
        if(dy&0x80u)cpu_time(8);                                                    /* TONGARA-EXTRAS: 68000 time: move.b */
        if(dy&0x80u)dy=0x7f;
        o[67]=dy;
        uint16_t x=w(m,a+16u),left=(uint16_t)(x-12u);
        int low=x<=8u,before=!low&&w(m,0xffffb010u)<left,after=!low&&!before&&w(m,0xffffb010u)>=(uint16_t)(left+24u);   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,8,low?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_7CDB0: move.b, move.w, cmpi.w, bls.s */
        if(!low)cpu_time(12,8,4,before?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, cmp.w, blo.s */
        if(!low&&!before)cpu_time(8,4,after?10:8);                                  /* TONGARA-EXTRAS: 68000 time: addi.w, cmp.w, bhs.s */
        if(!before&&!after)cpu_time(20,20,16,16,16,20,20,16,16,20);                 /* TONGARA-EXTRAS: 68000 time: loc_7CDD2: move.l, bset, move.b, move.b, move.b, bset, bclr, clr.b, clr.b, jsr Player_Load_PLC */
        if(x<=8u||(w(m,0xffffb010u)>=left&&w(m,0xffffb010u)<(uint16_t)(left+24u))){
            s3k_put32(o,0x7ce1e);*R(0xfffffab8u)|=4;o[34]=2;
            *R(0xffffb02eu)=0x83;*R(0xffffb022u)=0xcb;*R(0xffffb004u)|=1;
            *R(0xffffb02au)&=247;*R(0xffffb040u)=0;*R(0xffffb03du)=0;
            TRY(s3k_knux_player_load_plc(m,0xffffb000u,0));
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
            TRY(s3k_play_sfx(m,0x4a,bus,user));
        }
        return draw(m,a);
    }
    if(code==0x7ce1eu){
        uint8_t speed=(uint8_t)(o[26]-1u);
        cpu_time(12,4,(speed&0x80u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_7CE1E: move.b, subq.b, bpl.s */
        if(speed&0x80u)cpu_time(20,20,4);                                           /* TONGARA-EXTRAS: 68000 time: move.l, bset, moveq */
        cpu_time(12,12,4,12);                                                       /* TONGARA-EXTRAS: 68000 time: loc_7CE34: move.b, move.b, add.b, move.b */
        if(speed&0x80u){s3k_put32(o,0x7ce42);*R(0xfffffab8u)|=8;speed=0;}
        o[26]=speed;o[67]=(uint8_t)(o[58]+speed);
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7CE42: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a));
    cpu_time(16,(*R(0xfffffab8u)&0x20u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if(!(*R(0xfffffab8u)&0x20u))cpu_time(8,20,12,8,12);                             /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, addi.w, move.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7CE66: jmp Child_Draw_Sprite */
    if(!(*R(0xfffffab8u)&0x20u)){put(m,0xffffb010u,w(m,a+16u));put(m,0xffffb014u,(uint16_t)(w(m,a+20u)+0x16u));}
    return s3k_child_draw_sprite(m,a);
}
