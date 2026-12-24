/* Ride-grapple initialization and original range-end rider release. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(const uint8_t *o,unsigned a){return s3k_be16(o+a);}
/* A failed allocation leaves the original word reference unchanged. Positive
 * word references view read-only cartridge ROM, as in the shared badnik code. */
static S3kResult reference_word(S3kMemory *m,uint32_t address,uint16_t *value){if(address>=0xff0000u){*value=s3k_be16(RAM(m,address));return S3K_OK;}uint8_t hi,lo;TRY(s3k_read8(m,address,&hi));TRY(s3k_read8(m,address+1u,&lo));*value=(uint16_t)((hi<<8)|lo);return S3K_OK;}
static void reference_put(S3kMemory *m,uint32_t address,uint16_t value){if(address>=0xff0000u)s3k_put16(RAM(m,address),value);}
S3kResult s3k_lbz_ride_grapple_init(S3kMemory *m,uint32_t object){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(16,16,16,16,20,12,8,10,30,24,16,20);                                   /* TONGARA-EXTRAS: 68000 time: Obj_LBZRideGrapple: move.b to jsr AllocateObjectAfterCurrent */
    uint8_t *o=RAM(m,object);o[4]=4;o[7]=16;s3k_put16(o+8,0x80);o[6]=32;s3k_put16(o+56,w(o,16));const uint8_t *range;TRY(s3k_rom_slice(&m->rom,0x2648cu+4u*(o[44]&127u),4,&range));s3k_put32(o+52,s3k_be32(range));s3k_put32(o+12,0x26930);s3k_put16(o+10,0x2433);
    uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,object,&child,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found) cpu_time(20,20,20,28,20,20,20,20,16,16,4,12,4,8);                     /* TONGARA-EXTRAS: 68000 time: move.l to lea */
    if(found){uint8_t *p=RAM(m,child);s3k_put32(p,0x2668e);s3k_put16(p+16,w(o,16));s3k_put16(p+20,w(o,20));s3k_put32(p+12,s3k_be32(o+12));s3k_put16(p+10,w(o,10));p[4]=(uint8_t)(o[4]|64u);s3k_put16(p+8,w(o,8));p[7]=16;p[6]=32;s3k_put16(p+22,6);for(unsigned i=0;i<6;i++){
        cpu_time(16,16,12,i<5u?10:14);                                              /* TONGARA-EXTRAS: 68000 time: loc_2654C: move.w, move.w, move.w, dbf */
        s3k_put16(p+24u+6u*i,w(p,16));s3k_put16(p+26u+6u*i,w(p,20));s3k_put16(p+28u+6u*i,1);}
        cpu_time(16,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
        p[34]=2;s3k_put16(o+60,(uint16_t)child);}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_26566: move.l */
    s3k_put32(o,0x2656c);return S3K_OK;
}
S3kResult s3k_lbz_ride_grapple_release(S3kMemory *m,uint32_t object){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    cpu_time(12,(o[44]&128u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: sub_26654: tst.b, bmi.s */
    if(o[44]&128u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_2668C: rts */
    if(o[44]&128u)return S3K_OK;
    cpu_time(8,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, bsr.s sub_2666A */
    for(unsigned i=0;i<2;i++){
        if(i) cpu_time(8,8);                                                        /* TONGARA-EXTRAS: 68000 time: lea, addq.w */
        cpu_time(8,o[48+i]?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: sub_2666A: tst.b, beq.s */
        if(o[48+i]) cpu_time(20,16,20,16,12,16);                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bset, clr.b, clr.b, move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_2668C: rts */
        if(o[48+i]){uint8_t *p=RAM(m,i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);s3k_put16(p+24,w(o,24));s3k_put16(p+26,0);p[42]|=2;p[46]=0;o[48+i]=0;o[50+i]=0x3c;}}
    return S3K_OK;
}
S3kResult s3k_lbz_ride_grapple_cable(S3kMemory *m,uint32_t object){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);uint16_t length=w(o,58);
    cpu_time(12,w(o,48)?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: sub_2682E: tst.w, beq.s */
    if(w(o,48)) cpu_time(12,8,length==40?8:10);                                     /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, beq.s */
    if(w(o,48) && length!=40) cpu_time(4,10,12);                                    /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s, loc_26864: move.w */
    if(!w(o,48)) cpu_time(12,length?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_26842: move.w, beq.s */
    if(!w(o,48) && length) cpu_time(4,length!=1u?10:8);                             /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
    if(!w(o,48) && length<=1u) cpu_time(16,16,16,16,20);                            /* TONGARA-EXTRAS: 68000 time: loc_2684C: clr.w, clr.b, clr.w, move.w, move.l */
    if(!w(o,48)) cpu_time(12);                                                      /* TONGARA-EXTRAS: 68000 time: loc_26864: move.w */
    if(w(o,48)){if(length!=40)length++;}
    else{if(length)length--;if(!length){s3k_put16(o+38,0);o[64]=0;s3k_put16(o+62,0);s3k_put16(o+24,0);s3k_put32(o,0x2656c);}}
    cpu_mulu(0x33,4);                                                               /* TONGARA-EXTRAS: 68000 time: loc_26868: mulu.w */
    s3k_put16(o+58,length);uint16_t scale=(uint16_t)((uint32_t)length*0x33u),velocity=w(o,24),angle=w(o,38);
    cpu_time(12,velocity?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, bne.s */
    if(!velocity){
        uint16_t step=w(o,62);
        if(!o[64]){
            step=(uint16_t)(step+0x40u);angle=(uint16_t)(angle+step);
            cpu_time(12,8,12,8,12,16,(angle&0x8000u)?10:8);                         /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, move.w, addi.w, move.w, add.w, bmi.s */
            if(!(angle&0x8000u))cpu_time(16,10);                                    /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
            if(!(angle&0x8000u))o[64]=1;
        }else{
            step=(uint16_t)(step-0x40u);angle=(uint16_t)(angle+step);
            cpu_time(12,10,12,8,12,16,(angle&0x8000u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, loc_26892: move.w, subi.w, move.w, add.w, bpl.s */
            if(angle&0x8000u)cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.b */
            if(angle&0x8000u)o[64]=0;
        }
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_268AA: bra.s */
        s3k_put16(o+62,step);
    }else{
        uint16_t target=(uint16_t)((uint16_t)(0u-velocity)<<2);
        int below=s3k_signed16(target)<s3k_signed16(angle),down=below && s3k_signed16(angle)>-0x3000; /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(4,10,12,below?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_268AC: neg.w, asl.w, sub.w, bge.s */
        if(below) cpu_time(16,down?8:10);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, ble.s */
        if(down) cpu_time(20,10);                                                   /* TONGARA-EXTRAS: 68000 time: subi.w, bra.s */
        else cpu_time(16,s3k_signed16(angle)<0x3000?8:10);                          /* TONGARA-EXTRAS: 68000 time: loc_268C6: cmpi.w, bge.s */
        if(!down && s3k_signed16(angle)<0x3000) cpu_time(20);                       /* TONGARA-EXTRAS: 68000 time: addi.w */
        cpu_time(16,12,(velocity&0x8000u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_268D4: move.b, tst.w, bpl.s */
        if(velocity&0x8000u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: loc_268E6: move.w */
        if(s3k_signed16(target)<s3k_signed16(angle) && s3k_signed16(angle)>-0x3000)angle=(uint16_t)(angle-0x180u);else if(s3k_signed16(angle)<0x3000)angle=(uint16_t)(angle+0x180u);
        o[64]=(velocity&0x8000u)?1:0;s3k_put16(o+62,0);
    }
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_268EC: move.b, jsr GetSineCosine */
    s3k_put16(o+38,angle);int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,o[38],&sine,&cosine));
    cpu_muls((int16_t)scale,0);                                                     /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_muls((int16_t)scale,0);                                                     /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(16,16,12,4,8);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.l, movea.w, moveq, lea */
    uint32_t dx=(uint32_t)(sine*s3k_signed16(scale)),dy=(uint32_t)(cosine*s3k_signed16(scale)),x=s3k_be32(o+16),y=s3k_be32(o+20);uint32_t child=(uint32_t)s3k_signed16(w(o,60));
    for(unsigned i=0;i<6;i++){
        cpu_time(4,4,8,8,8,4,4,8,8,i<5u?10:14);                                     /* TONGARA-EXTRAS: 68000 time: loc_2690C: swap to add.l, dbf */
        reference_put(m,child+24u+6u*i,(uint16_t)(x>>16));reference_put(m,child+26u+6u*i,(uint16_t)(y>>16));x+=dx;y+=dy;}
    cpu_time(20,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, rts */
    uint16_t end_x,end_y;TRY(reference_word(m,child+54u,&end_x));TRY(reference_word(m,child+56u,&end_y));reference_put(m,child+16u,end_x);reference_put(m,child+20u,end_y);return S3K_OK;
}
static S3kResult pose(S3kMemory *m,uint8_t *o,uint32_t address){
    uint8_t *p=RAM(m,address),angle=o[38];
    cpu_time(4,12,16,(p[42]&1u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_26768: moveq, move.b, btst, beq.s */
    if(p[42]&1u) cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: neg.b */
    cpu_time(4,14,22,4,12,12,20);                                                   /* TONGARA-EXTRAS: 68000 time: loc_26778: addq.b, lsr.w, move.b, moveq, move.b, move.l, jsr Perform_Player_DPLC */
    if(p[42]&1u)angle=(uint8_t)(0u-angle);
    unsigned index=(uint8_t)(angle+8u)>>4;const uint8_t *frame;TRY(s3k_rom_slice(&m->rom,0x26794u+index,1,&frame));p[34]=*frame;TRY(s3k_perform_player_dplc(m,address,*frame));
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    return S3K_OK;
}
static S3kResult control(S3kMemory *m,uint32_t object,uint32_t address,unsigned index,uint16_t input){
    uint8_t *o=RAM(m,object),*p=RAM(m,address);unsigned attached=48u+index,cooldown=50u+index;
    cpu_time(8,o[attached]?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: sub_266B0: tst.b, beq.w */
    if(o[attached]){
        cpu_time(12,(p[4]&128u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if(p[4]&128u) cpu_time(16,p[5]>=4?10:8);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if(!(p[4]&128u) || p[5]>=4) cpu_time(16,12,16,16);                          /* TONGARA-EXTRAS: 68000 time: loc_26718: clr.b, clr.b, move.b, rts */
        if(!(p[4]&128u) || p[5]>=4){p[46]=0;o[attached]=0;o[cooldown]=60;return S3K_OK;}
        cpu_time(8,(input&0x70u)?12:10);                                            /* TONGARA-EXTRAS: 68000 time: andi.b, beq.w */
        if(input&0x70u) cpu_time(16,12,16,8,(input&0xf00u)?12:10);                  /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, move.b, andi.w, beq.w */
        if((input&0x70u) && (input&0xf00u)) cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: move.b */
        if(input&0x70u) cpu_time(20,16,20,16,16,16,16,20,16);                       /* TONGARA-EXTRAS: 68000 time: loc_266E6: move.w to bset, rts */
        if(input&0x70u){p[46]=0;o[attached]=0;o[cooldown]=(input&0xf00u)?60:18;s3k_put16(p+24,w(o,24));s3k_put16(p+26,0xfc80);p[42]|=6;p[64]=1;p[30]=14;p[31]=7;p[32]=2;return S3K_OK;}
        cpu_time(10,(input&0x400u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_26726: btst, beq.s */
        if(input&0x400u) cpu_time(20);                                              /* TONGARA-EXTRAS: 68000 time: bset */
        if(input&0x400u)p[42]|=1;
        cpu_time(10,(input&0x800u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_26732: btst, beq.s */
        if(input&0x800u) cpu_time(20);                                              /* TONGARA-EXTRAS: 68000 time: bclr */
        if(input&0x800u)p[42]&=254;
        cpu_time(20,12,8,20,16,20,20,20);                                           /* TONGARA-EXTRAS: 68000 time: loc_2673E: move.b to addi.w */
        o[42]=p[42];p[4]=(uint8_t)((p[4]&254u)|(p[42]&1u));uint32_t child=(uint32_t)s3k_signed16(w(o,60));uint16_t x,y;TRY(reference_word(m,child+16u,&x));TRY(reference_word(m,child+20u,&y));s3k_put16(p+16,x);s3k_put16(p+20,(uint16_t)(y+0x24u));return pose(m,o,address);
    }
    cpu_time(12,o[cooldown]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_267A4: tst.b, beq.s */
    if(o[cooldown]) cpu_time(16,o[cooldown]!=1u?10:12);                             /* TONGARA-EXTRAS: 68000 time: subq.b, bne.w */
    if(o[cooldown]>1u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_2682C: rts */
    if(o[cooldown]){o[cooldown]--;if(o[cooldown])return S3K_OK;}
    uint16_t x=(uint16_t)(w(p,16)-w(o,16)+16u),y=(uint16_t)(w(p,20)-w(o,20)-0x18u);
    int dbg=s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))!=0;                            /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(12,12,8,8,x>=32?10:12);                                                /* TONGARA-EXTRAS: 68000 time: loc_267B2: move.w, sub.w, addi.w, cmpi.w, bhs.w */
    if(x<32) cpu_time(12,12,8,8,y>=24?10:12);                                       /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, subi.w, cmpi.w, bhs.w */
    if(x<32 && y<24) cpu_time(12,p[46]?10:8);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(x<32 && y<24 && !p[46]) cpu_time(16,p[5]>=4?10:8);                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if(x<32 && y<24 && !p[46] && p[5]<4) cpu_time(12,dbg?10:8);                     /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(x>=32 || y>=24 || p[46] || p[5]>=4 || dbg) cpu_time(16);                     /* TONGARA-EXTRAS: 68000 time: locret_2682C: rts */
    if(x>=32 || y>=24 || p[46] || p[5]>=4 || s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT)))return S3K_OK;
    cpu_time(20,16,16,16,20,20,20,16,16,16,12,10);                                  /* TONGARA-EXTRAS: 68000 time: move.b to move.b, bra.w loc_26768 */
    o[42]=p[42];s3k_put16(p+24,0);s3k_put16(p+26,0);s3k_put16(p+28,0);s3k_put16(p+16,w(o,16));s3k_put16(p+20,(uint16_t)(w(o,20)+0x24u));p[32]=0x14;p[61]=0;p[46]=3;o[attached]=1;return pose(m,o,address);
}
S3kResult s3k_lbz_ride_grapple_controls(S3kMemory *m,uint32_t object){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(12,8,8,12,18);                                                         /* TONGARA-EXTRAS: 68000 time: sub_26694: movea.w, lea, lea, move.w, bsr.s sub_266B0 */
    TRY(control(m,object,S3K_RAM_PLAYER_2,1,s3k_be16(RAM(m,0xfffff66au))));
    cpu_time(8,8,12);                                                               /* TONGARA-EXTRAS: 68000 time: lea, subq.w, move.w */
    return control(m,object,S3K_RAM_PLAYER_1,0,s3k_be16(RAM(m,0xfffff602u)));
}
static S3kResult draw_or_delete(S3kMemory *m,uint32_t object){
    uint8_t *o=RAM(m,object);uint16_t camera=s3k_be16(RAM(m,S3K_RAM_CAMERA_COARSE_BACK));
    int in_range=(uint16_t)((w(o,16)&0xff80u)-camera)<=0x280,end_in_range=(uint16_t)((w(o,56)&0xff80u)-camera)<=0x280; /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(12,8,12,8,in_range?12:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_26588: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if(!in_range) cpu_time(12,8,12,8,end_in_range?12:10);                           /* TONGARA-EXTRAS: 68000 time: loc_265A2: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if(in_range || end_in_range) cpu_time(12);                                      /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if((uint16_t)((w(o,16)&0xff80u)-camera)<=0x280 || (uint16_t)((w(o,56)&0xff80u)-camera)<=0x280)return s3k_draw_sprite(m,object);
    cpu_time(12,w(o,72)?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_265BC: move.w, beq.s */
    if(w(o,72)) cpu_time(4,16);                                                     /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    cpu_time(12,w(o,60)?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_265C8: move.w, beq.s */
    if(w(o,60)) cpu_time(4,20);                                                     /* TONGARA-EXTRAS: 68000 time: movea.w, jsr Delete_Referenced_Sprite */
    uint16_t respawn=w(o,72);if(respawn)RAM(m,respawn)[0]&=127;uint16_t child=w(o,60);if(child)TRY(s3k_delete_referenced_sprite(m,(uint32_t)s3k_signed16(child)));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_265D6: jmp Delete_Current_Sprite */
    return s3k_delete_sprite(m,object);
}
S3kResult s3k_lbz_ride_grapple_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    (void)bus;(void)user;if(!m || !handled)return S3K_BAD_ARGUMENT;*handled=1;
    if(code==0x2668e) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_2668E: jmp Draw_Sprite */
    if(code==0x2668e)return s3k_draw_sprite(m,object);
    if(code==0x264c0){TRY(s3k_lbz_ride_grapple_init(m,object));code=0x2656c;}
    if(code!=0x2656c && code!=0x265dc){*handled=0;return S3K_OK;}
    uint8_t *o=RAM(m,object);
    if(code==0x265dc){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_265DC: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);uint16_t velocity=w(o,24);
        cpu_time(16,(o[42]&1u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(o[42]&1u){
            velocity=(uint16_t)(velocity-0x20u);
            cpu_time(20,12,(velocity&0x8000u)?10:8);                                /* TONGARA-EXTRAS: 68000 time: subi.w, tst.w, bmi.s */
            if(!(velocity&0x8000u)) cpu_time(20,10);                                /* TONGARA-EXTRAS: 68000 time: subi.w, bra.s */
            if(!(velocity&0x8000u))velocity=(uint16_t)(velocity-0x60u);}
        else{
            velocity=(uint16_t)(velocity+0x20u);
            cpu_time(20,12,(velocity&0x8000u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_265FE: addi.w, tst.w, bpl.s */
            if(velocity&0x8000u) cpu_time(20);                                      /* TONGARA-EXTRAS: 68000 time: addi.w */
            if(velocity&0x8000u)velocity=(uint16_t)(velocity+0x60u);}
        s3k_put16(o+24,velocity);uint16_t position=w(o,16),left=w(o,52),right=w(o,54);
        cpu_time(12,12,4,position>left?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_26610: move.w, move.w, cmp.w, bhi.s */
        if(position<=left){
            cpu_time(12,18);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, bsr.s sub_26654 */
            s3k_put16(o+16,left);TRY(s3k_lbz_ride_grapple_release(m,object));
            cpu_time(12,(w(o,24)&0x8000u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
            if(w(o,24)&0x8000u) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: move.w */
            if(w(o,24)&0x8000u)s3k_put16(o+24,0);}
        cpu_time(12,4,position<right?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_2662E: move.w, cmp.w, blo.s */
        if(position>=right){
            cpu_time(12,18);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, bsr.s sub_26654 */
            s3k_put16(o+16,right);TRY(s3k_lbz_ride_grapple_release(m,object));
            cpu_time(12,(w(o,24)&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
            if(!(w(o,24)&0x8000u)) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: move.w */
            if(!(w(o,24)&0x8000u))s3k_put16(o+24,0);}
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_2682E */
    TRY(s3k_lbz_ride_grapple_cable(m,object));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_26694 */
    TRY(s3k_lbz_ride_grapple_controls(m,object));
    if(code==0x265dc) cpu_time(10);                                                 /* TONGARA-EXTRAS: 68000 time: bra.w loc_26588 */
    if(code==0x2656c) cpu_time(12,w(o,48)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(code==0x2656c && w(o,48)) cpu_time(16,w(o,58)==40?8:10);                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if(code==0x2656c && w(o,48) && w(o,58)==40) cpu_time(20);                       /* TONGARA-EXTRAS: 68000 time: move.l */
    if(code==0x2656c && w(o,48) && w(o,58)==40)s3k_put32(o,0x265dc);
    return draw_or_delete(m,object);
}
