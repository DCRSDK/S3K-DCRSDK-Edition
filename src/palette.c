#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS: Angel Island opening palette fix */
#define RAM(m,s) ((m)->ram+((s)&65535u))
/* Obj_FadeSelected[From/To]Black: all three components step each update,
 * unlike the ordinary full-screen fade's ordered component steps. */
S3kResult s3k_palette_selected_object(S3kMemory *m,uint32_t object,int from_black,int initialize){
    if(!m || (from_black!=0 && from_black!=1))return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    if(initialize)cpu_time(20,16,16);                                               /* TONGARA-EXTRAS: 68000 time: Obj_FadeSelectedToBlack: move.l, move.b, st */
    if(initialize){s3k_put32(o,from_black?0x855c2:0x8555e);o[57]=7;*RAM(m,0xfffffabfu)=255;}
    uint16_t timer=(uint16_t)(s3k_be16(o+46)-1u);s3k_put16(o+46,timer);
    cpu_time(16,(timer&32768u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if(!(timer&32768u))cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    if(!(timer&32768u))return S3K_OK;
    if(from_black)cpu_time(20,12,12,12,4,4);                                        /* TONGARA-EXTRAS: 68000 time: move.w, movea.w, movea.w, move.w, moveq, moveq */
    else cpu_time(20,12,12,4,4);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, movea.w, move.w, moveq, moveq */
    s3k_put16(o+46,s3k_be16(o+58));uint16_t destination=s3k_be16(o+48),source=s3k_be16(o+50);
    unsigned count=(unsigned)s3k_be16(o+60)+1u;
    for(unsigned i=0;i<count;i++,destination=(uint16_t)(destination+2u),source=(uint16_t)(source+2u)){
        uint8_t blue=*RAM(m,destination)&14u,green=*RAM(m,(uint16_t)(destination+1u))&224u,red=*RAM(m,(uint16_t)(destination+1u))&14u;
        if(!from_black){                                                            /* TONGARA-EXTRAS: 68000 time */
            cpu_time(18,8,4,blue?8:10);                                             /* TONGARA-EXTRAS: 68000 time: bsr.w DecColor_Obj, move.b, and.b, beq.s */
            if(blue)cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: subq.b */
            cpu_time(8,8,4,4,green?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, and.b, beq.s */
            if(green)cpu_time(8);                                                   /* TONGARA-EXTRAS: 68000 time: subi.b */
            cpu_time(4,red?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: and.b, beq.s */
            if(red)cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: subq.b */
            cpu_time(4,8,16,i+1u<count?10:14);                                      /* TONGARA-EXTRAS: 68000 time: or.b, move.b, rts, dbf */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(from_black){
            uint8_t high,low;uint32_t at=(uint32_t)s3k_signed16(source);S3kResult result=s3k_read8(m,at,&high);if(result!=S3K_OK)return result;
            result=s3k_read8(m,at+1u,&low);if(result!=S3K_OK)return result;
            cpu_time(18,8,4,8,4,4,blue<(high&14u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: bsr.w IncColor_Obj, move.b, and.b, move.b, and.b, cmp.b, bhs.s */
            if(blue<(high&14u))cpu_time(4);                                         /* TONGARA-EXTRAS: 68000 time: addq.b */
            cpu_time(8,8,4,4,8,4,4,4,green<(low&224u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, and.b, move.b, move.b, and.b, cmp.b, bhs.s */
            if(green<(low&224u))cpu_time(8);                                        /* TONGARA-EXTRAS: 68000 time: addi.b */
            cpu_time(4,4,4,red<(low&14u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: and.b, and.b, cmp.b, bhs.s */
            if(red<(low&14u))cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: addq.b */
            cpu_time(4,8,16,i+1u<count?10:14);                                      /* TONGARA-EXTRAS: 68000 time: or.b, move.b, rts, dbf */
            if(blue<(high&14u))blue=(uint8_t)(blue+2u);
            if(green<(low&224u))green=(uint8_t)(green+32u);
            if(red<(low&14u))red=(uint8_t)(red+2u);
        }else{if(blue)blue=(uint8_t)(blue-2u);if(green)green=(uint8_t)(green-32u);if(red)red=(uint8_t)(red-2u);}
        *RAM(m,destination)=blue;*RAM(m,(uint16_t)(destination+1u))=(uint8_t)(green|red);
    }
    o[57]=(uint8_t)(o[57]-1u);
    cpu_time(16,(o[57]&128u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if(!(o[57]&128u))cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if(!(o[57]&128u))return S3K_OK;
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: clr.b, jsr Go_Delete_Sprite */
    *RAM(m,0xfffffabfu)=0;S3kResult deleted=s3k_go_delete_sprite(m,object);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return deleted;
}
S3kResult s3k_pal_load_line1(S3kMemory *m,uint32_t *table) {
    if (!m || !table) return S3K_BAD_ARGUMENT;
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: PalLoad_Line1: lea, moveq */
    for (unsigned i=0;i<8u;i++) cpu_time(20,i<7u?10:14);                            /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    for (unsigned i=0;i<8u;i++) {
        uint8_t data[4];for (unsigned j=0;j<4u;j++) {
            S3kResult e=s3k_read8(m,*table+j,data+j);if (e!=S3K_OK) return e;
        }
        *table+=4u;for (unsigned j=0;j<4u;j++) *RAM(m,S3K_RAM_NORMAL_PALETTE+32u+i*4u+j)=data[j];
    }
    return S3K_OK;
}

uint16_t s3k_pal_add_color(uint16_t current,uint16_t target) {
    if (current==target) return current;
    uint16_t next=(uint16_t)(current+0x200u);
    if (next<=target) return next;
    next=(uint16_t)(current+0x20u);
    return next<=target?next:(uint16_t)(current+2u);
}
uint16_t s3k_pal_dec_color(uint16_t current) {
    if (current&0x00eu) return (uint16_t)(current-2u);
    if (current&0x0e0u) return (uint16_t)(current-0x20u);
    if (current&0xe00u) return (uint16_t)(current-0x200u);
    return current;
}
uint16_t s3k_pal_add_color2(uint16_t current) {
    if ((current&0x00eu)!=0x00eu) return (uint16_t)(current+2u);
    if ((current&0x0e0u)!=0x0e0u) return (uint16_t)(current+0x20u);
    if ((current&0xe00u)!=0xe00u) return (uint16_t)(current+0x200u);
    return current;
}
uint16_t s3k_pal_dec_color2(uint16_t current,uint16_t target) {
    unsigned blue=(current>>8)&14u,green=current&0xe0u,red=current&14u;
    if (blue>((target>>8)&14u)) blue-=2;
    if (green>(target&0xe0u)) green-=0x20;
    if (red>(target&14u)) red-=2;
    /* Original byte stores discard all non-color bits, even at the target. */
    return (uint16_t)((blue<<8)|green|red);
}
static S3kResult range(S3kMemory *m,unsigned *index,unsigned *count) {
    if (!m) return S3K_BAD_ARGUMENT;
    *index=RAM(m,S3K_RAM_FADE_INFO)[0];*count=(unsigned)RAM(m,S3K_RAM_FADE_INFO)[1]+1;
    if ((*index&1u) || *index+2*(*count)>128) return S3K_BAD_ARGUMENT;
    return S3K_OK;
}
S3kResult s3k_pal_fill_white(S3kMemory *m) {
    unsigned index,count;S3kResult e=range(m,&index,&count);if (e!=S3K_OK) return e;
    cpu_time(4,8,12,8,8,12);                                                        /* TONGARA-EXTRAS: 68000 time: Pal_FillWhite: moveq, lea, move.b, adda.w, move.w, move.b */
    for (unsigned i=0;i<count;i++) cpu_time(8,i+1u<count?10:14);                    /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: clr.w, rts */
    for (unsigned i=0;i<count;i++) s3k_put16(RAM(m,S3K_RAM_NORMAL_PALETTE)+index+i*2,0xeee);
    s3k_put16(RAM(m,S3K_RAM_FADE_DELAY2),0);
    return S3K_OK;
}
S3kResult s3k_pal_fill_black(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint16_t zone=s3k_be16(RAM(m,S3K_RAM_ZONE_ACT));
    cpu_time(16,zone==0xd01?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.w */
    if (zone!=0xd01) cpu_time(16,zone==0x1701?10:12);                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.w */
#if S3K_TONGARA_EXTRAS   /* TONGARA-EXTRAS */
    if ((zone==0xd01 && !dcrsdk_credits_pending()) || zone==0x1701) return s3k_pal_fill_white(m);   /* TONGARA-EXTRAS: the level select's CREDITS starts from black */
#else   /* TONGARA-EXTRAS */
    if (zone==0xd01 || zone==0x1701) return s3k_pal_fill_white(m);
#endif   /* TONGARA-EXTRAS */
    unsigned index,count;S3kResult e=range(m,&index,&count);if (e!=S3K_OK) return e;
    cpu_time(4,8,12,8,4,12);                                                        /* TONGARA-EXTRAS: 68000 time: moveq, lea, move.b, adda.w, moveq, move.b */
    for (unsigned i=0;i<count;i++) {
        cpu_time(8,12,*RAM(m,S3K_RAM_WATER_FLAG)?8:10);                             /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, beq.s */
        if (*RAM(m,S3K_RAM_WATER_FLAG)) cpu_time(12);                               /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(i+1u<count?10:14);                                                 /* TONGARA-EXTRAS: 68000 time: dbf */
        s3k_put16(RAM(m,S3K_RAM_NORMAL_PALETTE)+index+i*2,0);
        if (*RAM(m,S3K_RAM_WATER_FLAG)) s3k_put16(RAM(m,S3K_RAM_WATER_PALETTE)+index+i*2,0);
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_pal_step(S3kMemory *m,S3kFadeMode mode) {
    if (!m || (unsigned)mode>S3K_FADE_TO_WHITE) return S3K_BAD_ARGUMENT;
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
    if (mode!=S3K_FADE_FROM_WHITE) dcrsdk_title_back_fade((unsigned)mode);        /* TONGARA-EXTRAS: the B label fades with the palette */
#endif
    if (mode==S3K_FADE_FROM_WHITE) {
        uint8_t *p=RAM(m,S3K_RAM_FADE_DELAY2);
        uint16_t timer=(uint16_t)(s3k_be16(p)-1u);s3k_put16(p,timer);
        cpu_time(16,(timer&0x8000u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: Pal_FromWhite: subq.w, bpl.s */
        if (!(timer&0x8000u)) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(timer&0x8000u)) return S3K_OK;
        s3k_put16(p,2);
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
        dcrsdk_title_back_fade((unsigned)mode);                                     /* TONGARA-EXTRAS: the B label: a step only when the palette takes one */
#endif
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.w */
    }
    unsigned index,count;S3kResult e=range(m,&index,&count);if (e!=S3K_OK) return e;
    int water=mode==S3K_FADE_TO_BLACK || mode==S3K_FADE_TO_WHITE || *RAM(m,S3K_RAM_WATER_FLAG);
    for (unsigned plane=0;plane<(water?2u:1u);plane++) {
        uint8_t *current=RAM(m,plane?S3K_RAM_WATER_PALETTE:S3K_RAM_NORMAL_PALETTE)+index;
        uint8_t *target=RAM(m,plane?S3K_RAM_TARGET_WATER_PALETTE:S3K_RAM_TARGET_PALETTE)+index;
        if (mode==S3K_FADE_FROM_BLACK) cpu_time(4,8,8,12,8,8,12);                   /* TONGARA-EXTRAS: 68000 time: Pal_FromBlack up to its loop */
        if (mode==S3K_FADE_TO_BLACK) cpu_time(4,8,12,8,12);                         /* TONGARA-EXTRAS: 68000 time: Pal_ToBlack: moveq, lea, move.b, adda.w, move.b */
        if (mode==S3K_FADE_TO_WHITE) cpu_time(4,8,12,8,12);                         /* TONGARA-EXTRAS: 68000 time: Pal_ToWhite: moveq, lea, move.b, adda.w, move.b */
        if (mode==S3K_FADE_FROM_WHITE) cpu_time(4,8,8,12,8,8,12);                   /* TONGARA-EXTRAS: 68000 time: Pal_FromWhite: moveq, lea, lea, move.b, adda.w, adda.w, move.b */
        for (unsigned i=0;i<count;i++) {
            uint16_t value=s3k_be16(current+i*2),goal=s3k_be16(target+i*2);
            if (mode==S3K_FADE_FROM_BLACK) {                                        /* TONGARA-EXTRAS: 68000 time: bsr.s, Pal_AddColor, dbf */
                cpu_time(18,8,8,4,value==goal?10:8);                                /* TONGARA-EXTRAS: 68000 time */
                if (value==goal) cpu_time(8);                                       /* TONGARA-EXTRAS: 68000 time */
                else if ((uint16_t)(value+0x200u)<=goal) cpu_time(4,8,4,8,8);       /* TONGARA-EXTRAS: 68000 time */
                else if ((uint16_t)(value+0x20u)<=goal) cpu_time(4,8,4,10,4,8,4,8,8); /* TONGARA-EXTRAS: 68000 time */
                else cpu_time(4,8,4,10,4,8,4,10,12);                                /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,i+1u<count?10:14);                                      /* TONGARA-EXTRAS: 68000 time */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if (mode==S3K_FADE_TO_BLACK) {                                          /* TONGARA-EXTRAS: 68000 time: bsr.s, Pal_DecColor, dbf */
                cpu_time(18,8,value?8:10);                                          /* TONGARA-EXTRAS: 68000 time: bsr.s, move.w, beq.s */
                if (!value) cpu_time(8,16);                                         /* TONGARA-EXTRAS: 68000 time: addq.w, rts */
                else {                                                              /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(4,8,value&0x00eu?8:10);                                /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, beq.s (red) */
                    if (value&0x00eu) cpu_time(12,16);                              /* TONGARA-EXTRAS: 68000 time: subq.w, rts */
                    else {                                                          /* TONGARA-EXTRAS: 68000 time */
                        cpu_time(4,8,value&0x0e0u?8:10);                            /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, beq.s (green) */
                        if (value&0x0e0u) cpu_time(16,16);                          /* TONGARA-EXTRAS: 68000 time: subi.w, rts */
                        else {                                                      /* TONGARA-EXTRAS: 68000 time */
                            cpu_time(4,8,value&0xe00u?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, beq.s (blue) */
                            if (value&0xe00u) cpu_time(16,16);                      /* TONGARA-EXTRAS: 68000 time: subi.w, rts */
                            else cpu_time(8,16);                                    /* TONGARA-EXTRAS: 68000 time: addq.w, rts */
                        }                                                           /* TONGARA-EXTRAS: 68000 time */
                    }                                                               /* TONGARA-EXTRAS: 68000 time */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
                cpu_time(i+1u<count?10:14);                                         /* TONGARA-EXTRAS: 68000 time: dbf */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if (mode==S3K_FADE_TO_WHITE) {                                          /* TONGARA-EXTRAS: 68000 time: bsr.s, Pal_AddColor2, dbf */
                cpu_time(18,8,8,value==0xeeeu?10:8);                                /* TONGARA-EXTRAS: 68000 time */
                if (value==0xeeeu) cpu_time(8);                                     /* TONGARA-EXTRAS: 68000 time */
                else if ((value&0x00eu)!=0x00eu) cpu_time(4,8,8,8,12);              /* TONGARA-EXTRAS: 68000 time */
                else if ((value&0x0e0u)!=0x0e0u) cpu_time(4,8,8,10,4,8,8,8,16);     /* TONGARA-EXTRAS: 68000 time */
                else if ((value&0xe00u)!=0xe00u) cpu_time(4,8,8,10,4,8,8,10,4,8,8,8,16); /* TONGARA-EXTRAS: 68000 time */
                else cpu_time(4,8,8,10,4,8,8,10,4,8,8,10,8);                        /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,i+1u<count?10:14);                                      /* TONGARA-EXTRAS: 68000 time */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if (mode==S3K_FADE_FROM_WHITE) {                                        /* TONGARA-EXTRAS: 68000 time: bsr.s, Pal_DecColor2, dbf */
                unsigned high=(value>>8)&14u,green=value&0xe0u,red=value&14u;       /* TONGARA-EXTRAS: 68000 time */
                cpu_time(18,8,8,8,8,4,high>((goal>>8)&14u)?8:10);                   /* TONGARA-EXTRAS: 68000 time: bsr.s, move.b, andi.b, move.b, andi.b, cmp.b, bls.s */
                if (high>((goal>>8)&14u)) cpu_time(4);                              /* TONGARA-EXTRAS: 68000 time: subq.b */
                cpu_time(8,8,4,8,8,4,8,4,green>(goal&0xe0u)?8:10);                  /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, andi.b, move.b, move.b, andi.b, cmp.b, bls.s */
                if (green>(goal&0xe0u)) cpu_time(8);                                /* TONGARA-EXTRAS: 68000 time: subi.b */
                cpu_time(8,8,4,red>(goal&14u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: andi.b, andi.b, cmp.b, bls.s */
                if (red>(goal&14u)) cpu_time(4);                                    /* TONGARA-EXTRAS: 68000 time: subq.b */
                cpu_time(4,8,16,i+1u<count?10:14);                                  /* TONGARA-EXTRAS: 68000 time: or.b, move.b, rts, dbf */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            switch (mode) {
            case S3K_FADE_FROM_BLACK: value=s3k_pal_add_color(value,goal);break;
            case S3K_FADE_TO_BLACK: value=s3k_pal_dec_color(value);break;
            case S3K_FADE_FROM_WHITE: value=s3k_pal_dec_color2(value,goal);break;
            case S3K_FADE_TO_WHITE: value=s3k_pal_add_color2(value);break;
            }
            s3k_put16(current+i*2,value);
        }
        if ((mode==S3K_FADE_FROM_BLACK || mode==S3K_FADE_FROM_WHITE) && !plane) cpu_time(12,water?8:10);   /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    }
    if (mode==S3K_FADE_FROM_BLACK) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if (mode==S3K_FADE_TO_BLACK) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if (mode==S3K_FADE_TO_WHITE) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if (mode==S3K_FADE_FROM_WHITE) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_preview_upload_palette(S3kVdp *v) {
    if (!v || !v->memory) return S3K_BAD_ARGUMENT;
    S3kResult e=s3k_vdp_control_write(v,0xc000);
    if (e==S3K_OK) e=s3k_vdp_control_write(v,0);
    for (unsigned i=0;i<64 && e==S3K_OK;i++)
        e=s3k_vdp_data_write(v,s3k_be16(RAM(v->memory,S3K_RAM_NORMAL_PALETTE)+i*2));
    return e;
}

static S3kResult cycle_copy(S3kMemory *m,uint32_t table,uint16_t index,uint32_t destination,unsigned bytes) {
    uint32_t source=table+(uint32_t)s3k_signed16(index);
    for (unsigned i=0;i<bytes;i++) {
        uint8_t value;S3kResult e=s3k_read8(m,source+i,&value);if (e!=S3K_OK) return e;
        *RAM(m,destination+i)=value;
    }
    return S3K_OK;
}
static uint16_t cycle_advance(S3kMemory *m,uint32_t address,unsigned step,unsigned limit) {
    uint16_t old=s3k_be16(RAM(m,address)),next=(uint16_t)(old+step);
    s3k_put16(RAM(m,address),next>=limit?0:next);return old;
}
static int cycle_tick(S3kMemory *m,uint32_t address,unsigned reload) {
    uint16_t next=(uint16_t)(s3k_be16(RAM(m,address))-1u);s3k_put16(RAM(m,address),next);
    if (!(next&32768u)) return 0;
    s3k_put16(RAM(m,address),(uint16_t)reload);return 1;
}
S3kResult s3k_anpal_aiz1(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    int fire=*RAM(m,S3K_RAM_AIZ1_PALETTE_CYCLE_FLAG)!=0;
    int tick=cycle_tick(m,S3K_RAM_PALETTE_CYCLE_COUNTER1,fire?9:7);
    cpu_time(12,fire?10:8,16,tick?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.b, bne.s, subq.w, bpl.s */
    if (!tick) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (!tick) return S3K_OK;
    uint16_t index;
    if (fire) {
        unsigned sea=0x50,sand=0x3c;
#if DCRSDK_FIX_AIZ_INTRO_PALETTE   /* TONGARA-EXTRAS */
        if (dcrsdk_feature(m,DCRSDK_FEATURE_FIX_AIZ_INTRO_COLOURS)) { sea=0x80;sand=0x60; }   /* TONGARA-EXTRAS: the full sea and sand cycles */
#endif   /* TONGARA-EXTRAS */
        int sea_end=s3k_be16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTER0))+8u>=sea,sand_end=s3k_be16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTERS+2))+6u>=sand; /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,12,16,16,sea_end?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, cmpi.w, blo.s */
        if (sea_end) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,30,30,12,16,16,sand_end?8:10);                                  /* TONGARA-EXTRAS: 68000 time: the sea colours, move.w, addq.w, cmpi.w, blo.s */
        if (sand_end) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,30,22,16);                                                      /* TONGARA-EXTRAS: 68000 time: the sand colours, rts */
        index=cycle_advance(m,S3K_RAM_PALETTE_CYCLE_COUNTER0,8,sea);
        S3kResult e=cycle_copy(m,S3K_ROM_ANPAL_AIZ1_3,index,S3K_RAM_NORMAL_PALETTE+0x64,8);if (e!=S3K_OK) return e;
        index=cycle_advance(m,S3K_RAM_PALETTE_CYCLE_COUNTERS+2,6,sand);
        return cycle_copy(m,S3K_ROM_ANPAL_AIZ1_4,index,S3K_RAM_NORMAL_PALETTE+0x7a,6);
    }
    index=s3k_be16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTER0));
    s3k_put16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTER0),(uint16_t)(index+8u));
    S3kResult e=cycle_copy(m,S3K_ROM_ANPAL_AIZ1_1,index&0x18u,S3K_RAM_NORMAL_PALETTE+0x56,8);if (e!=S3K_OK) return e;
    cpu_time(16,12,16,8,12,30,30,12,*RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTERS)?10:8);   /* TONGARA-EXTRAS: 68000 time: move.w to tst.b, bne.s */
    if (*RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTERS)) cpu_time(16);                       /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTERS)) return S3K_OK;
    int last=s3k_be16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTERS+2))+6u>=0x30u;           /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,16,16,last?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, cmpi.w, blo.s */
    if (last) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,30,22,16);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.w, rts */
    index=cycle_advance(m,S3K_RAM_PALETTE_CYCLE_COUNTERS+2,6,0x30);
    return cycle_copy(m,S3K_ROM_ANPAL_AIZ1_2,index,S3K_RAM_NORMAL_PALETTE+0x78,6);
}
S3kResult s3k_anpal_aiz2(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint16_t x=s3k_be16(RAM(m,S3K_RAM_CAMERA_X));
    int tick=((s3k_be16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTER1))-1u)&32768u)!=0;(void)tick;/* TONGARA-EXTRAS: 68000 time: the counter runs out this frame */
    cpu_time(16,tick?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: AnPal_AIZ2: subq.w, bpl.s */
    if (cycle_tick(m,S3K_RAM_PALETTE_CYCLE_COUNTER1,5)) {
        int wrap=s3k_be16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTERS+2))+6u>=0x30u;/* TONGARA-EXTRAS: 68000 time: the cycle restarts */
        cpu_time(16,12,16,8,12,30,30,12,16,16,wrap?8:10);                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, andi.w, lea, move.l, move.l, move.w, addq.w, cmpi.w, blo.s */
        if (wrap) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,16,x<0x3800u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: lea, cmpi.w, blo.s */
        if (x>=0x3800u) cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(22,22,22,16,16,x>=0x1c0u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, cmpi.w, bhs.s */
        if (x<0x1c0u) cpu_time(22);                                                 /* TONGARA-EXTRAS: 68000 time: move.w */
        uint16_t index=s3k_be16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTER0));
        s3k_put16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTER0),(uint16_t)(index+8u));
        S3kResult e=cycle_copy(m,S3K_ROM_ANPAL_AIZ2_1,index&0x18u,S3K_RAM_NORMAL_PALETTE+0x78,8);if (e!=S3K_OK) return e;
        index=cycle_advance(m,S3K_RAM_PALETTE_CYCLE_COUNTERS+2,6,0x30);
        uint32_t source=x<0x3800u?S3K_ROM_ANPAL_AIZ2_2:S3K_ROM_ANPAL_AIZ2_3;
        e=cycle_copy(m,source,index,S3K_RAM_NORMAL_PALETTE+0x48,2);if (e!=S3K_OK) return e;
        e=cycle_copy(m,source,(uint16_t)(index+2u),S3K_RAM_NORMAL_PALETTE+0x50,2);if (e!=S3K_OK) return e;
        e=cycle_copy(m,source,(uint16_t)(index+4u),S3K_RAM_NORMAL_PALETTE+0x76,2);if (e!=S3K_OK) return e;
        s3k_put16(RAM(m,S3K_RAM_NORMAL_PALETTE+0x5c),0xa0e);
        if (x<0x1c0u) { e=cycle_copy(m,source,(uint16_t)(index+4u),S3K_RAM_NORMAL_PALETTE+0x5c,2);if (e!=S3K_OK) return e; }
    }
    int tick2=((s3k_be16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTERS+8))-1u)&32768u)!=0;/* TONGARA-EXTRAS: 68000 time: the second counter runs out this frame */
    cpu_time(16,tick2?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_22F6: subq.w, bpl.s */
    if (!tick2) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
    if (cycle_tick(m,S3K_RAM_PALETTE_CYCLE_COUNTERS+8,1)) {
        int wrap=s3k_be16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTERS+4))+2u>=0x34u;/* TONGARA-EXTRAS: 68000 time: the cycle restarts */
        cpu_time(16,12,16,16,wrap?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, cmpi.w, blo.s */
        if (wrap) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,16,x<0x3800u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: lea, cmpi.w, blo.s */
        if (x>=0x3800u) cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(22,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        uint16_t index=cycle_advance(m,S3K_RAM_PALETTE_CYCLE_COUNTERS+4,2,0x34);
        return cycle_copy(m,x<0x3800u?S3K_ROM_ANPAL_AIZ2_4:S3K_ROM_ANPAL_AIZ2_5,index,S3K_RAM_NORMAL_PALETTE+0x62,2);
    }
    return S3K_OK;
}

static int super_tick(S3kMemory *m,uint32_t address,unsigned reload) {
    uint8_t *timer=RAM(m,address);*timer=(uint8_t)(*timer-1u);
    if (!(*timer&128u)) return 0;
    *timer=(uint8_t)reload;return 1;
}
static S3kResult super_apply(S3kMemory *m,uint32_t table,uint16_t index,int tails,int underwater) {
    uint32_t offset=tails?0x10u:4u;
    int water=*RAM(m,S3K_RAM_WATER_FLAG)!=0,zone=*RAM(m,S3K_RAM_CURRENT_ZONE);      /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,26,tails?22:18,12);                                                  /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.w, tst.b */
    if (underwater) {                                                               /* TONGARA-EXTRAS: 68000 time */
        cpu_time(water?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: beq.s */
        if (water) {                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,12,zone?8:10);                                              /* TONGARA-EXTRAS: 68000 time: lea, tst.b, beq.s */
            if (zone) cpu_time(16,zone==5?10:8);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
            if (zone && zone!=5) cpu_time(12);                                      /* TONGARA-EXTRAS: 68000 time: lea */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    } else cpu_time(water?12:10);                                                     /* TONGARA-EXTRAS: 68000 time: beq.w */
    if (water) cpu_time(8,26,tails?22:18);                                          /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.w */
    if (!tails) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
    if (tails && water) cpu_time(10);                                               /* TONGARA-EXTRAS: 68000 time: bra.w SuperHyper_PalCycle_SuperSonic */
    S3kResult e=cycle_copy(m,table,index,S3K_RAM_NORMAL_PALETTE+offset,4);if (e!=S3K_OK) return e;
    e=cycle_copy(m,table+(uint32_t)s3k_signed16(index)+4u,0,S3K_RAM_NORMAL_PALETTE+offset+(tails?6u:4u),2);if (e!=S3K_OK) return e;
    if (!*RAM(m,S3K_RAM_WATER_FLAG)) return S3K_OK;
    if (underwater) {
        uint8_t zone=*RAM(m,S3K_RAM_CURRENT_ZONE);
        table=(zone==0u || zone==5u)?S3K_ROM_PAL_SUPER_SONIC_WATER_AIZ:S3K_ROM_PAL_SUPER_SONIC_WATER_HCZ;
    }
    e=cycle_copy(m,table,index,S3K_RAM_WATER_PALETTE+offset,4);if (e!=S3K_OK) return e;
    return cycle_copy(m,table+(uint32_t)s3k_signed16(index)+4u,0,S3K_RAM_WATER_PALETTE+offset+(tails?6u:4u),2);
}
static S3kResult super_sonic_cycle(S3kMemory *m,uint16_t *index) {
    int tick=(((uint8_t)(*RAM(m,S3K_RAM_PALETTE_TIMER)-1u)&128u)!=0);               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,tick?12:10);                                                        /* TONGARA-EXTRAS: 68000 time: SuperHyper_PalCycle_SuperSonic: subq.b, bpl.w */
    if (!tick) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (!super_tick(m,S3K_RAM_PALETTE_TIMER,6)) return S3K_OK;
    *index=s3k_be16(RAM(m,S3K_RAM_PALETTE_FRAME));uint16_t next=(uint16_t)(*index+6u);
    cpu_time(16,12,12,16,16,next<0x36u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.b, lea, move.w, addq.w, cmpi.w, blo.s */
    if (next>=0x36u) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w SuperHyper_PalCycle_SonicApply */
    s3k_put16(RAM(m,S3K_RAM_PALETTE_FRAME),next>=0x36u?0x24:next);
    return super_apply(m,S3K_ROM_PAL_SUPER_SONIC,*index,0,1);
}
S3kResult s3k_super_hyper_pal_cycle(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *status=RAM(m,S3K_RAM_SUPER_PALETTE_STATUS);
    if (!*status) cpu_time(12,10,16);                                               /* TONGARA-EXTRAS: 68000 time: move.b, beq.w, rts */
    if (!*status) return S3K_OK;
    uint16_t mode=s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE)),index=0;
    int tick=(((uint8_t)(*RAM(m,S3K_RAM_PALETTE_TIMER)-1u)&128u)!=0);               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,(*status&128u)?10:12);                                           /* TONGARA-EXTRAS: 68000 time: move.b, beq.w, bmi.w */
    if (!(*status&128u)) cpu_time(4,*status!=1?10:12);                              /* TONGARA-EXTRAS: 68000 time: subq.b, bne.w */
    if (*status==1) {                                                               /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,tick?12:10);                                                    /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.w */
        if (tick) cpu_time(16,16,mode<2u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.w, blo.s */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if (tick && mode>=2u) cpu_time(16,16,16,16,16);                             /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.b, move.b, rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (*status==1) {
        if (!super_tick(m,S3K_RAM_PALETTE_TIMER,1)) return S3K_OK;
        if (mode>=2u) {
            *status=255;s3k_put16(RAM(m,S3K_RAM_PALETTE_FRAME),0);*RAM(m,S3K_RAM_TAILS_PALETTE_FRAME)=0;
            *RAM(m,S3K_RAM_PLAYER_1+46)=0;return S3K_OK;
        }
        index=s3k_be16(RAM(m,S3K_RAM_PALETTE_FRAME));uint16_t next=(uint16_t)(index+6u);s3k_put16(RAM(m,S3K_RAM_PALETTE_FRAME),next);
        cpu_time(12,12,16,16,next<0x24u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: SuperHyper_PalCycle_FadeIn: lea, move.w, addq.w, cmpi.w, blo.s */
        if (next>=0x24u) cpu_time(16,16);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
        if (next>=0x24u) { *status=255;*RAM(m,S3K_RAM_PLAYER_1+46)=0; }
        return super_apply(m,S3K_ROM_PAL_SUPER_SONIC,index,0,1);
    }
    if (!(*status&128u)) {
        cpu_time(16,mode>=2u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: SuperHyper_PalCycle_Revert: cmpi.w, bhs.s */
        if (mode<2u) {
            cpu_time(16,tick?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
            if (!tick) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
            if (!super_tick(m,S3K_RAM_PALETTE_TIMER,3)) return S3K_OK;
            index=s3k_be16(RAM(m,S3K_RAM_PALETTE_FRAME));
            cpu_time(16,12,12,16,index>=6u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: move.b, lea, move.w, subq.w, bhs.s */
            if (index<6u) cpu_time(16,16);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.s SuperHyper_PalCycle_SonicApply */
            s3k_put16(RAM(m,S3K_RAM_PALETTE_FRAME),(uint16_t)(index-6u));
            if (index<6u) { *RAM(m,S3K_RAM_PALETTE_FRAME)=0;*status=0; } /* Original only clears high byte. */
#if DCRSDK_FIX_SUPER_COLOURS
            if (index<6u && dcrsdk_feature(m,DCRSDK_FEATURE_FIX_SUPER_COLOURS)) s3k_put16(RAM(m,S3K_RAM_PALETTE_FRAME),0);   /* TONGARA-EXTRAS: all of it, or the next time he turns Super in the act he starts on Tails' orange */
#endif
            return super_apply(m,S3K_ROM_PAL_SUPER_SONIC,index,0,1);
        }
        cpu_time(4,12,12,12,16,mode>=3u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: SuperHyper_PalCycle_RevertNotSonic: moveq, move.w, move.b, move.b, cmpi.w, bhs.s */
        if (mode>=3u) cpu_time(12,10);                                              /* TONGARA-EXTRAS: 68000 time: lea, bra.w SuperHyper_PalCycle_Apply */
        else cpu_time(12,18);                                                       /* TONGARA-EXTRAS: 68000 time: lea, bsr.w SuperHyper_PalCycle_ApplyTails */
        s3k_put16(RAM(m,S3K_RAM_PALETTE_FRAME),0);*status=0;*RAM(m,S3K_RAM_TAILS_PALETTE_FRAME)=0;
        if (mode>=3u) return super_apply(m,S3K_ROM_PAL_SUPER_KNUX_REVERT,0,0,0);
        S3kResult e=super_apply(m,S3K_ROM_PAL_SUPER_TAILS,0,1,0);if (e!=S3K_OK) return e;
        e=super_sonic_cycle(m,&index);if (e!=S3K_OK) return e;
        cpu_time(12,10);                                                            /* TONGARA-EXTRAS: 68000 time: lea, bra.w SuperHyper_PalCycle_Apply */
        return super_apply(m,S3K_ROM_PAL_SUPER_SONIC,index,0,0);
    }
    cpu_time(16,mode==2u?10:12);                                                    /* TONGARA-EXTRAS: 68000 time: SuperHyper_PalCycle_Normal: cmpi.w, beq.w */
    if (mode!=2u) cpu_time(16,mode==3u?10:12);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.w */
    if (mode!=2u && mode!=3u) cpu_time(12,(*RAM(m,S3K_RAM_SUPER_FLAG)&128u)?10:8);  /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if (mode==2u) {
        int tails_tick=((uint8_t)(*RAM(m,S3K_RAM_TAILS_PALETTE_TIMER)-1u)&128u)!=0;(void)tails_tick; /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,tails_tick?12:10);                                              /* TONGARA-EXTRAS: 68000 time: SuperHyper_PalCycle_NormalTails: subq.b, bpl.w */
        if (super_tick(m,S3K_RAM_TAILS_PALETTE_TIMER,11)) {
            cpu_time(16,12,4,12,16,16,(uint8_t)(*RAM(m,S3K_RAM_TAILS_PALETTE_FRAME)+6u)<0x24u?10:8);/* TONGARA-EXTRAS: 68000 time: move.b, lea, moveq, move.b, addq.b, cmpi.b, blo.s */
            if ((uint8_t)(*RAM(m,S3K_RAM_TAILS_PALETTE_FRAME)+6u)>=0x24u) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: move.b */
            uint8_t *frame=RAM(m,S3K_RAM_TAILS_PALETTE_FRAME);index=*frame;*frame=(uint8_t)(*frame+6u);if (*frame>=0x24u) *frame=0;
            S3kResult e=super_apply(m,S3K_ROM_PAL_SUPER_TAILS,index,1,0);if (e!=S3K_OK) return e;
        }
        return super_sonic_cycle(m,&index);
    }
    if (mode==3u) {
        cpu_time(16,tick?12:10);                                                    /* TONGARA-EXTRAS: 68000 time: SuperHyper_PalCycle_NormalKnuckles: subq.b, bpl.w */
        if (!tick) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
        if (!super_tick(m,S3K_RAM_PALETTE_TIMER,2)) return S3K_OK;
        index=s3k_be16(RAM(m,S3K_RAM_PALETTE_FRAME));uint16_t next=(uint16_t)(index+6u);
        cpu_time(16,12,12,16,16,next<0x3cu?10:8);                                   /* TONGARA-EXTRAS: 68000 time: move.b, lea, move.w, addq.w, cmpi.w, blo.s */
        if (next>=0x3cu) cpu_time(16,16);                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.b */
        if (next>=0x3cu) { next=0;*RAM(m,S3K_RAM_PALETTE_TIMER)=14; }
        s3k_put16(RAM(m,S3K_RAM_PALETTE_FRAME),next);return super_apply(m,S3K_ROM_PAL_SUPER_KNUX,index,0,0);
    }
    if (*RAM(m,S3K_RAM_SUPER_FLAG)&128u) {
        cpu_time(16,tick?12:10);                                                    /* TONGARA-EXTRAS: 68000 time: SuperHyper_PalCycle_HyperSonic: subq.b, bpl.w */
        if (!tick) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
        if (!super_tick(m,S3K_RAM_PALETTE_TIMER,4)) return S3K_OK;
        cpu_time(16,12,12,16,16,(uint16_t)(s3k_be16(RAM(m,S3K_RAM_PALETTE_FRAME))+6u)<0x48u?10:8);/* TONGARA-EXTRAS: 68000 time: move.b, lea, move.w, addq.w, cmpi.w, blo.s */
        if ((uint16_t)(s3k_be16(RAM(m,S3K_RAM_PALETTE_FRAME))+6u)>=0x48u) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: move.w */
        index=cycle_advance(m,S3K_RAM_PALETTE_FRAME,6,0x48);return super_apply(m,S3K_ROM_PAL_HYPER_SONIC,index,0,0);
    }
    return super_sonic_cycle(m,&index);
}

S3kResult s3k_anpal_hcz1(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    int tick=cycle_tick(m,S3K_RAM_PALETTE_CYCLE_COUNTER1,7);
    cpu_time(16,tick?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (!tick) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (!tick) return S3K_OK;
    cpu_time(16,12,*RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTERS)?8:10);                    /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTERS)) cpu_time(16);                       /* TONGARA-EXTRAS: 68000 time: move.w */
    if (*RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTERS)) s3k_put16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTER1),0);
    int wrap=s3k_be16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTER0))+8u>=0x20u;             /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,16,16,wrap?8:10);                                                /* TONGARA-EXTRAS: 68000 time: lea, move.w, addq.w, cmpi.w, blo.s */
    if (wrap) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(30,30,30,30,16);                                                       /* TONGARA-EXTRAS: 68000 time: four move.l, rts */
    uint16_t index=cycle_advance(m,S3K_RAM_PALETTE_CYCLE_COUNTER0,8,0x20);
    S3kResult e=cycle_copy(m,S3K_ROM_ANPAL_HCZ1,index,S3K_RAM_NORMAL_PALETTE+0x46,8);if (e!=S3K_OK) return e;
    return cycle_copy(m,S3K_ROM_ANPAL_HCZ1,index,S3K_RAM_WATER_PALETTE+0x46,8);
}
S3kResult s3k_anpal_lbz(S3kMemory *m,unsigned act) {
    if (!m || act>1u) return S3K_BAD_ARGUMENT;
    int tick=((s3k_be16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTER1))-1u)&32768u)!=0;      /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: lea AnPal_PalLBZ */
    if (!act) cpu_time(10);                                                         /* TONGARA-EXTRAS: 68000 time: AnPal_LBZ1: bra.s */
    cpu_time(16,tick?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (!tick) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (!cycle_tick(m,S3K_RAM_PALETTE_CYCLE_COUNTER1,3)) return S3K_OK;
    int wrap=s3k_be16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTER0))+6u>=0x12u;             /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,12,16,16,wrap?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, cmpi.w, blo.s */
    if (wrap) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(30,22,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, rts */
    uint16_t index=cycle_advance(m,S3K_RAM_PALETTE_CYCLE_COUNTER0,6,0x12);
    return cycle_copy(m,act?S3K_ROM_ANPAL_LBZ2:S3K_ROM_ANPAL_LBZ1,index,S3K_RAM_NORMAL_PALETTE+0x50,6);
}
S3kResult s3k_anpal_cnz(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    S3kResult e;uint16_t index;
    int tick=((s3k_be16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTER1))-1u)&32768u)!=0;(void)tick; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,tick?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (cycle_tick(m,S3K_RAM_PALETTE_CYCLE_COUNTER1,3)) {
        int wrap=s3k_be16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTER0))+6u>=0x60u;         /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,12,12,16,16,wrap?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, lea, move.w, addq.w, cmpi.w, blo.s */
        if (wrap) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(30,22,12,30,22);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w, lea, move.l, move.w */
        index=cycle_advance(m,S3K_RAM_PALETTE_CYCLE_COUNTER0,6,0x60);
        e=cycle_copy(m,S3K_ROM_ANPAL_CNZ1,index,S3K_RAM_NORMAL_PALETTE+0x72,6);if (e!=S3K_OK) return e;
        e=cycle_copy(m,S3K_ROM_ANPAL_CNZ2,index,S3K_RAM_WATER_PALETTE+0x72,6);if (e!=S3K_OK) return e;
    }
    int wrap=s3k_be16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTERS+2))+6u>=0xb4u;           /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,16,16,wrap?8:10);                                                /* TONGARA-EXTRAS: 68000 time: lea, move.w, addq.w, cmpi.w, blo.s */
    if (wrap) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(30,22,12,30,22);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.w, lea, move.l, move.w */
    index=cycle_advance(m,S3K_RAM_PALETTE_CYCLE_COUNTERS+2,6,0xb4);
    e=cycle_copy(m,S3K_ROM_ANPAL_CNZ3,index,S3K_RAM_NORMAL_PALETTE+0x52,6);if (e!=S3K_OK) return e;
    e=cycle_copy(m,S3K_ROM_ANPAL_CNZ4,index,S3K_RAM_WATER_PALETTE+0x52,6);if (e!=S3K_OK) return e;
    tick=((s3k_be16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTERS+8))-1u)&32768u)!=0;        /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,tick?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (cycle_tick(m,S3K_RAM_PALETTE_CYCLE_COUNTERS+8,2)) {
        wrap=s3k_be16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTERS+4))+4u>=0x40u;           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,12,12,16,16,wrap?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, lea, move.w, addq.w, cmpi.w, blo.s */
        if (wrap) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(30,12,30,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, lea, move.l, rts */
        index=cycle_advance(m,S3K_RAM_PALETTE_CYCLE_COUNTERS+4,4,0x40);
        e=cycle_copy(m,S3K_ROM_ANPAL_CNZ5,index,S3K_RAM_NORMAL_PALETTE+0x4e,4);if (e!=S3K_OK) return e;
#if DCRSDK_FIX_CNZ_WATER_LIGHTS
        /* TONGARA-EXTRAS: BUG FIXES: CNZ WATER LIGHTS. The original reads AnPal_PalCNZ_5 again for
         * the water palette; the underwater table it never reads is at $2F96. */
        if (dcrsdk_feature(m,DCRSDK_FEATURE_FIX_CNZ_WATER_LIGHTS))
            return cycle_copy(m,0x2f96u,index,S3K_RAM_WATER_PALETTE+0x4e,4);
#endif
        return cycle_copy(m,S3K_ROM_ANPAL_CNZ5,index,S3K_RAM_WATER_PALETTE+0x4e,4);
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

S3kResult s3k_anpal_icz(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    S3kResult e;uint16_t index;
    int bg_indoor=s3k_be16(RAM(m,S3K_RAM_AIZ_BG_EVENTS+0x16))!=0;                   /* TONGARA-EXTRAS: 68000 time */
    int tick=cycle_tick(m,S3K_RAM_PALETTE_CYCLE_COUNTER1,5);
    cpu_time(16,tick?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (tick) {
        index=cycle_advance(m,S3K_RAM_PALETTE_CYCLE_COUNTER0,4,0x40);
        cpu_time(16,12,12,16,16,index+4u>=0x40u?8:10);                              /* TONGARA-EXTRAS: 68000 time: move.w, lea, move.w, addq.w, cmpi.w, blo.s */
        if (index+4u>=0x40u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(30);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        e=cycle_copy(m,S3K_ROM_ANPAL_ICZ1,index,S3K_RAM_NORMAL_PALETTE+0x5c,4);if (e!=S3K_OK) return e;
    }
    tick=cycle_tick(m,S3K_RAM_PALETTE_CYCLE_COUNTERS+8,9);
    cpu_time(16,tick?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (tick) {
        index=cycle_advance(m,S3K_RAM_PALETTE_CYCLE_COUNTERS+2,4,0x48);
        cpu_time(16,12,12,16,16,index+4u>=0x48u?8:10);                              /* TONGARA-EXTRAS: 68000 time: move.w, lea, move.w, addq.w, cmpi.w, blo.s */
        if (index+4u>=0x48u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,bg_indoor?8:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (bg_indoor) cpu_time(30);                                                /* TONGARA-EXTRAS: 68000 time: move.l */
        if (s3k_be16(RAM(m,S3K_RAM_AIZ_BG_EVENTS+0x16))) {
            e=cycle_copy(m,S3K_ROM_ANPAL_ICZ2,index,S3K_RAM_NORMAL_PALETTE+0x7c,4);if (e!=S3K_OK) return e;
        }
    }
    tick=cycle_tick(m,S3K_RAM_PALETTE_CYCLE_COUNTERS+10,7);
    cpu_time(16,tick?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (!tick) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (tick) {
        index=cycle_advance(m,S3K_RAM_PALETTE_CYCLE_COUNTERS+4,4,0x18);
        cpu_time(16,12,12,16,16,index+4u>=0x18u?8:10);                              /* TONGARA-EXTRAS: 68000 time: move.w, lea, move.w, addq.w, cmpi.w, blo.s */
        if (index+4u>=0x18u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,bg_indoor?8:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (bg_indoor) cpu_time(30);                                                /* TONGARA-EXTRAS: 68000 time: move.l */
        if (s3k_be16(RAM(m,S3K_RAM_AIZ_BG_EVENTS+0x16))) {
            e=cycle_copy(m,S3K_ROM_ANPAL_ICZ3,index,S3K_RAM_NORMAL_PALETTE+0x78,4);if (e!=S3K_OK) return e;
        }
        index=cycle_advance(m,S3K_RAM_PALETTE_CYCLE_COUNTERS+6,4,0x40);
        cpu_time(12,12,16,16,index+4u>=0x40u?8:10);                                 /* TONGARA-EXTRAS: 68000 time: lea, move.w, addq.w, cmpi.w, blo.s */
        if (index+4u>=0x40u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(30,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, rts */
        return cycle_copy(m,S3K_ROM_ANPAL_ICZ4,index,S3K_RAM_NORMAL_PALETTE+0x58,4);
    }
    return S3K_OK;
}

S3kResult s3k_anpal_soz1(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    int tick=cycle_tick(m,S3K_RAM_PALETTE_CYCLE_COUNTERS+10,5);
    cpu_time(16,tick?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (!tick) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (!tick) return S3K_OK;
    uint16_t index=cycle_advance(m,S3K_RAM_PALETTE_CYCLE_COUNTERS+4,8,0x20);
    cpu_time(16,12,12,16,16,index+8u>=0x20u?8:10);                                  /* TONGARA-EXTRAS: 68000 time: move.w, lea, move.w, addq.w, cmpi.w, blo.s */
    if (index+8u>=0x20u) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(30,30,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.l, rts */
    return cycle_copy(m,S3K_ROM_ANPAL_SOZ1,index,S3K_RAM_NORMAL_PALETTE+0x58,8);
}
S3kResult s3k_anpal_soz2(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint32_t base=S3K_RAM_PALETTE_CYCLE_COUNTERS;
    int dark_tick=cycle_tick(m,S3K_RAM_PALETTE_CYCLE_COUNTER1,899);
    cpu_time(16,dark_tick?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (dark_tick) {
        uint8_t *darkness=RAM(m,S3K_RAM_SOZ_DARKNESS_LEVEL);
        cpu_time(16,16,*darkness>=5u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.b, bhs.s */
        if (*darkness<5u) {
            ++*darkness;
            cpu_time(16,16,(*darkness&1u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: addq.b, btst, bne.s */
            if (!(*darkness&1u)) cpu_time(16,16);                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
            if (!(*darkness&1u)) { *RAM(m,base)=2;s3k_put16(RAM(m,base+8),0); }
        }
    }
    int changed=0;
    int lit=*RAM(m,base)!=0;
    cpu_time(12,lit?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    int fade_tick=lit && cycle_tick(m,base+8,3);
    if (lit) cpu_time(16,fade_tick?8:10);                                           /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (fade_tick) {
        int reverse=(*RAM(m,base)&128u)!=0;
        cpu_time(16,12,reverse?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, bmi.s */
        if (!reverse) cpu_time(16,20,16,10);                                        /* TONGARA-EXTRAS: 68000 time: subq.b, addi.w, addq.w, bra.s */
        else cpu_time(16,20,16);                                                    /* TONGARA-EXTRAS: 68000 time: addq.b, subi.w, subq.w */
        cpu_time(12,12,12,8,4);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, lea, lea, lea, moveq */
        for (unsigned i=0;i<11u;i++) cpu_time(12,i<10u?10:14);                      /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
        cpu_time(8,4);                                                              /* TONGARA-EXTRAS: 68000 time: lea, moveq */
        for (unsigned i=0;i<15u;i++) cpu_time(12,i<14u?10:14);                      /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        *RAM(m,base)=(uint8_t)(*RAM(m,base)+(reverse?1u:255u));
        uint16_t light=s3k_be16(RAM(m,base+2)),shade=s3k_be16(RAM(m,base+6));
        light=(uint16_t)(light+(reverse?0xffccu:0x34u));shade=(uint16_t)(shade+(reverse?65535u:1u));
        s3k_put16(RAM(m,base+2),light);s3k_put16(RAM(m,base+6),shade);
        S3kResult e=cycle_copy(m,S3K_ROM_ANPAL_SOZ2_LIGHT,light,S3K_RAM_NORMAL_PALETTE+0x42,22);if (e!=S3K_OK) return e;
        e=cycle_copy(m,S3K_ROM_ANPAL_SOZ2_LIGHT+(uint32_t)s3k_signed16(light)+22u,0,S3K_RAM_NORMAL_PALETTE+0x62,30);if (e!=S3K_OK) return e;
        changed=1;
    }
    uint16_t index=s3k_be16(RAM(m,base+4));
    int tick=cycle_tick(m,base+10,5);
    cpu_time(16,tick?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (changed && tick) cpu_time(10);                                              /* TONGARA-EXTRAS: 68000 time: bra.s */
    if (!changed && !tick) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
    if (!changed && !tick) return S3K_OK;
    if (tick) index=cycle_advance(m,base+4,8,0x20);
    if (tick) cpu_time(16,12,16,16,index+8u>=0x20u?8:10);                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, cmpi.w, blo.s */
    if (tick && index+8u>=0x20u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,12,16,12,30,30,16);                                                 /* TONGARA-EXTRAS: 68000 time: lea, move.w, lsl.w, lea, move.l, move.l, rts */
    uint16_t shade=(uint16_t)(s3k_be16(RAM(m,base+6))<<5);
    return cycle_copy(m,S3K_ROM_ANPAL_SOZ1+(uint32_t)s3k_signed16(shade),index,S3K_RAM_NORMAL_PALETTE+0x58,8);
}

S3kResult s3k_anpal_lrz(S3kMemory *m,unsigned act) {
    if (!m || act>1u) return S3K_BAD_ARGUMENT;
    uint32_t base=S3K_RAM_PALETTE_CYCLE_COUNTERS;S3kResult e;uint16_t index;
    int tick=((uint16_t)(s3k_be16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTER1))-1u)&0x8000u)!=0; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,tick?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (cycle_tick(m,S3K_RAM_PALETTE_CYCLE_COUNTER1,15)) {
        index=cycle_advance(m,S3K_RAM_PALETTE_CYCLE_COUNTER0,8,0x80);
        cpu_time(16,12,16,16,index+8u>=0x80u?8:10);                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, cmpi.w, blo.s */
        if (index+8u>=0x80u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,30,30);                                                         /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.l */
        e=cycle_copy(m,S3K_ROM_ANPAL_LRZ12_1,index,S3K_RAM_NORMAL_PALETTE+0x42,8);if (e!=S3K_OK) return e;
        index=cycle_advance(m,base+2,4,0x1c);
        cpu_time(12,16,16,index+4u>=0x1cu?8:10);                                    /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, cmpi.w, blo.s */
        if (index+4u>=0x1cu) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,30);                                                            /* TONGARA-EXTRAS: 68000 time: lea, move.l */
        e=cycle_copy(m,S3K_ROM_ANPAL_LRZ12_2,index,S3K_RAM_NORMAL_PALETTE+0x62,4);if (e!=S3K_OK) return e;
    }
    tick=((uint16_t)(s3k_be16(RAM(m,base+8))-1u)&0x8000u)!=0;                       /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,tick?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (!tick) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (!cycle_tick(m,base+8,act?15:7)) return S3K_OK;
    index=cycle_advance(m,base+4,act?8:2,act?0x100:0x22);
    unsigned step=act?8u:2u,limit=act?0x100u:0x22u;                                 /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,12,16,16,index+step>=limit?8:10);                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, cmpi.w, blo.s */
    if (index+step>=limit) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: move.w */
    if (!act) cpu_time(12,22,16);                                                   /* TONGARA-EXTRAS: 68000 time: lea, move.w, rts */
    else cpu_time(12,30,30,16);                                                     /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.l, rts */
    if (!act) return cycle_copy(m,S3K_ROM_ANPAL_LRZ1_3,index,S3K_RAM_NORMAL_PALETTE+0x56,2);
    e=cycle_copy(m,S3K_ROM_ANPAL_LRZ2_3,index,S3K_RAM_NORMAL_PALETTE+0x76,4);if (e!=S3K_OK) return e;
    /* Original FixBugs=0 duplicates the first pair instead of the next pair. */
#if DCRSDK_FIX_LRZ2_CRYSTALS
    if (dcrsdk_feature(m,DCRSDK_FEATURE_FIX_LRZ2_CRYSTALS))                         /* TONGARA-EXTRAS: BUG FIXES: LRZ 2 CRYSTALS, the next pair */
        return cycle_copy(m,S3K_ROM_ANPAL_LRZ2_3,index+4u,S3K_RAM_NORMAL_PALETTE+0x7a,4);
#endif
    return cycle_copy(m,S3K_ROM_ANPAL_LRZ2_3,index,S3K_RAM_NORMAL_PALETTE+0x7a,4);
}

S3kResult s3k_anpal_dez(S3kMemory *m,unsigned act) {
    if (!m || act>1u) return S3K_BAD_ARGUMENT;
    uint32_t base=S3K_RAM_PALETTE_CYCLE_COUNTERS;S3kResult e;uint16_t index;
    int tick=((uint16_t)(s3k_be16(RAM(m,base+10))-1u)&0x8000u)!=0;                  /* TONGARA-EXTRAS: 68000 time */
    if (!act) cpu_time(16,tick?8:10);                                               /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (!act && cycle_tick(m,base+10,15)) {
        index=cycle_advance(m,base+4,8,0x30);
        cpu_time(16,12,16,16,index+8u>=0x30u?8:10);                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, cmpi.w, blo.s */
        if (index+8u>=0x30u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,30,30);                                                         /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.l */
        e=cycle_copy(m,S3K_ROM_ANPAL_DEZ1,index,S3K_RAM_NORMAL_PALETTE+0x78,8);if (e!=S3K_OK) return e;
    }
    tick=((uint16_t)(s3k_be16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTER1))-1u)&0x8000u)!=0; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,tick?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (cycle_tick(m,S3K_RAM_PALETTE_CYCLE_COUNTER1,4)) {
        index=cycle_advance(m,S3K_RAM_PALETTE_CYCLE_COUNTER0,4,0x30);
        cpu_time(16,12,16,16,index+4u>=0x30u?8:10);                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, cmpi.w, blo.s */
        if (index+4u>=0x30u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,30);                                                            /* TONGARA-EXTRAS: 68000 time: lea, move.l */
        e=cycle_copy(m,S3K_ROM_ANPAL_DEZ12_1,index,S3K_RAM_NORMAL_PALETTE+0x5a,4);if (e!=S3K_OK) return e;
    }
    tick=((uint16_t)(s3k_be16(RAM(m,base+8))-1u)&0x8000u)!=0;                       /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,tick?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (!tick) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (cycle_tick(m,base+8,19)) {
        index=cycle_advance(m,base+2,10,0x28);
        cpu_time(16,12,20,16,index+10u>=0x28u?8:10);                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addi.w, cmpi.w, blo.s */
        if (index+10u>=0x28u) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,12,8,20,20,12,16);                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, move.l, move.l, move.w, rts */
        return cycle_copy(m,S3K_ROM_ANPAL_DEZ12_2,index,S3K_RAM_NORMAL_PALETTE+0x50,10);
    }
    return S3K_OK;
}

S3kResult s3k_anpal_competition(S3kMemory *m,unsigned stage) {
    if (!m || stage>2u) return S3K_BAD_ARGUMENT;
    uint32_t base=S3K_RAM_PALETTE_CYCLE_COUNTERS;S3kResult e;uint16_t index;
    /* TONGARA-EXTRAS: 68000 time: AnPal_BPZ, AnPal_CGZ and AnPal_EMZ */
    int fires=(((uint16_t)(s3k_be16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTER1))-1u))&32768u)!=0; /* TONGARA-EXTRAS: 68000 time */
    unsigned step=stage==1u?8:stage?2:6,limit=stage==1u?0x50:stage?0x3c:0x12;       /* TONGARA-EXTRAS: 68000 time */
    int wraps=(uint16_t)(s3k_be16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTER0))+step)>=limit; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,fires?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (fires) {                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,12,12,16,16,wraps?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.w, lea, move.w, addq.w, cmpi.w, blo.s */
        if (wraps) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(stage==2u?22:30);                                                  /* TONGARA-EXTRAS: 68000 time: move.l or move.w */
        if (stage<2u) cpu_time(stage?30:22);                                        /* TONGARA-EXTRAS: 68000 time: move.l or move.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (cycle_tick(m,S3K_RAM_PALETTE_CYCLE_COUNTER1,stage==1u?9:7)) {
        if (!stage) {
            index=cycle_advance(m,S3K_RAM_PALETTE_CYCLE_COUNTER0,6,0x12);
            e=cycle_copy(m,S3K_ROM_ANPAL_BPZ1,index,S3K_RAM_NORMAL_PALETTE+0x5a,6);
        } else if (stage==1u) {
            index=cycle_advance(m,S3K_RAM_PALETTE_CYCLE_COUNTER0,8,0x50);
            e=cycle_copy(m,S3K_ROM_ANPAL_CGZ,index,S3K_RAM_NORMAL_PALETTE+0x44,8);
        } else {
            index=cycle_advance(m,S3K_RAM_PALETTE_CYCLE_COUNTER0,2,0x3c);
            e=cycle_copy(m,S3K_ROM_ANPAL_EMZ1+(uint32_t)s3k_signed16(index)+4u,0,S3K_RAM_NORMAL_PALETTE+0x5c,2);
        }
        if (e!=S3K_OK) return e;
    }
    if (stage==1u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if (stage==1u) return S3K_OK;
    int fires2=(((uint16_t)(s3k_be16(RAM(m,base+8))-1u))&32768u)!=0,wraps2=(uint16_t)(s3k_be16(RAM(m,base+2))+(stage?4u:6u))>=(stage?0x34u:0x7eu); /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,fires2?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (fires2) {                                                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,12,12,16,16,wraps2?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.w, lea, move.w, addq.w, cmpi.w, blo.s */
        if (wraps2) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(30);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        if (!stage) cpu_time(22);                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!cycle_tick(m,base+8,stage?31:17)) return S3K_OK;
    index=cycle_advance(m,base+2,stage?4:6,stage?0x34:0x7e);
    return cycle_copy(m,stage?S3K_ROM_ANPAL_EMZ2:S3K_ROM_ANPAL_BPZ2,index,S3K_RAM_NORMAL_PALETTE+(stage?0x72u:0x64u),stage?4:6);
}

S3kResult s3k_anpal_pachinko(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint32_t base=S3K_RAM_PALETTE_CYCLE_COUNTERS;S3kResult e;uint16_t index;
    int tick=cycle_tick(m,S3K_RAM_PALETTE_CYCLE_COUNTER1,0);
    cpu_time(16,tick?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (tick) {
        index=cycle_advance(m,S3K_RAM_PALETTE_CYCLE_COUNTER0,14,0xfc);
        cpu_time(16,12,20,16,(uint16_t)(index+14u)>=0xfcu?8:10);                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addi.w, cmpi.w, blo.s */
        if ((uint16_t)(index+14u)>=0xfcu) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,8,12,20,20,20,12);                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, move.l, move.l, move.l, move.w */
        e=cycle_copy(m,S3K_RAM_CHUNK_TABLE+0x7800u,index,S3K_RAM_NORMAL_PALETTE+0x70,14);if (e!=S3K_OK) return e;
    }
    int tick2=cycle_tick(m,base+8,3);
    cpu_time(16,tick2?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (!tick2) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
    if (!tick2) return S3K_OK;
    index=cycle_advance(m,base+2,10,0x3e8);
    cpu_time(16,12,20,16,(uint16_t)(index+10u)>=0x3e8u?8:10);                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addi.w, cmpi.w, blo.s */
    if ((uint16_t)(index+10u)>=0x3e8u) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,8,12,24,24,16,24,24,16,20,24,16,16);                                /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, move.l, move.l, move.w, move.l, move.l, move.w, move.l, move.l, move.w, rts */
    uint32_t source=S3K_RAM_CHUNK_TABLE+0x78fcu+(uint32_t)s3k_signed16(index);
    e=cycle_copy(m,source+0x50,0,S3K_RAM_NORMAL_PALETTE+0x42,10);if (e!=S3K_OK) return e;
    e=cycle_copy(m,source+0x28,0,S3K_RAM_NORMAL_PALETTE+0x4c,10);if (e!=S3K_OK) return e;
    return cycle_copy(m,source,0,S3K_RAM_NORMAL_PALETTE+0x56,10);
}
S3kResult s3k_anpal_slots(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint32_t base=S3K_RAM_PALETTE_CYCLE_COUNTERS;uint8_t flag=*RAM(m,base);S3kResult e;uint16_t index;
    cpu_time(12,flag&128u?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if (flag&128u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if (flag&128u) return S3K_OK;
    cpu_time(flag?10:8);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (!flag) {
        int tick=cycle_tick(m,S3K_RAM_PALETTE_CYCLE_COUNTER1,3);
        cpu_time(16,tick?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if (!tick) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
        if (!tick) return S3K_OK;
        index=cycle_advance(m,S3K_RAM_PALETTE_CYCLE_COUNTER0,8,0x40);
        cpu_time(16,12,16,16,(uint16_t)(index+8u)>=0x40u?8:10);                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, cmpi.w, blo.s */
        if ((uint16_t)(index+8u)>=0x40u) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,30,30,16,16,16);                                                /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.l, move.w, move.w, rts */
        e=cycle_copy(m,S3K_ROM_ANPAL_SLOTS1,index,S3K_RAM_NORMAL_PALETTE+0x54,8);if (e!=S3K_OK) return e;
        s3k_put16(RAM(m,S3K_RAM_NORMAL_PALETTE+0x5c),0xe02);s3k_put16(RAM(m,S3K_RAM_NORMAL_PALETTE+0x7c),0xe02);return S3K_OK;
    }
    int tick=cycle_tick(m,base+8,0);
    cpu_time(16,tick?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (!tick) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (!tick) return S3K_OK;
    index=cycle_advance(m,base+2,8,0x78);
    cpu_time(16,12,16,16,(uint16_t)(index+8u)>=0x78u?8:10);                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, cmpi.w, blo.s */
    if ((uint16_t)(index+8u)>=0x78u) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,30,30);                                                             /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.l */
    e=cycle_copy(m,S3K_ROM_ANPAL_SLOTS2,index,S3K_RAM_NORMAL_PALETTE+0x54,8);if (e!=S3K_OK) return e;
    index=cycle_advance(m,base+4,2,0xc);
    cpu_time(12,16,16,(uint16_t)(index+2u)>=0xcu?8:10);                             /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, cmpi.w, blo.s */
    if ((uint16_t)(index+2u)>=0xcu) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,22,22,16);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, rts */
    e=cycle_copy(m,S3K_ROM_ANPAL_SLOTS3,index,S3K_RAM_NORMAL_PALETTE+0x5c,2);if (e!=S3K_OK) return e;
    return cycle_copy(m,S3K_ROM_ANPAL_SLOTS3,index,S3K_RAM_NORMAL_PALETTE+0x7c,2);
}

S3kResult s3k_anpal_lrz3(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint32_t base=S3K_RAM_PALETTE_CYCLE_COUNTERS;uint8_t flag=*RAM(m,base);uint16_t index;S3kResult e;
    cpu_time(12,(flag&128u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: AnPal_LRZ3: tst.b, bmi.s */
    if (flag&128u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if (flag&128u) return S3K_OK;
    int tick1=((uint16_t)(s3k_be16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTER1))-1u)&0x8000u)!=0; /* TONGARA-EXTRAS: 68000 time */
    int wrap1=(uint16_t)(s3k_be16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTER0))+8u)>=0x80u; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,tick1?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (tick1) {                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,12,16,16,wrap1?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, cmpi.w, blo.s */
        if (wrap1) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,30,30);                                                         /* TONGARA-EXTRAS: 68000 time: loc_2A78: lea, move.l, move.l */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (cycle_tick(m,S3K_RAM_PALETTE_CYCLE_COUNTER1,15)) {
        index=cycle_advance(m,S3K_RAM_PALETTE_CYCLE_COUNTER0,8,0x80);
        e=cycle_copy(m,S3K_ROM_ANPAL_LRZ12_1,index,S3K_RAM_NORMAL_PALETTE+0x42,8);if (e!=S3K_OK) return e;
    }
    int tick2=flag && ((uint16_t)(s3k_be16(RAM(m,base+8))-1u)&0x8000u)!=0;          /* TONGARA-EXTRAS: 68000 time */
    int wrap2=(uint16_t)(s3k_be16(RAM(m,base+4))+4u)>=0x3cu;                        /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,flag?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_2A8A: tst.b, beq.s */
    if (flag) cpu_time(16,tick2?8:10);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (tick2) {                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,12,16,16,wrap2?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, cmpi.w, blo.s */
        if (wrap2) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,30);                                                            /* TONGARA-EXTRAS: 68000 time: loc_2AB2: lea, move.l */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!flag || !cycle_tick(m,base+8,7)) return S3K_OK;
    index=cycle_advance(m,base+4,4,0x3c);
    return cycle_copy(m,S3K_ROM_ANPAL_LRZ3,index,S3K_RAM_NORMAL_PALETTE+0x78,4);
}
S3kResult s3k_anpal_hpz(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    int busy=*RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTERS)!=0;                             /* TONGARA-EXTRAS: 68000 time */
    int tick=!busy && ((uint16_t)(s3k_be16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTER1))-1u)&0x8000u)!=0; /* TONGARA-EXTRAS: 68000 time */
    int wrap=(uint16_t)(s3k_be16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTER0))+4u)>=0x28u; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,busy?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: AnPal_HPZ: tst.b, bne.s */
    if (!busy) cpu_time(16,tick?8:10);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (tick) {                                                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,12,16,16,wrap?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, cmpi.w, blo.s */
        if (wrap) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,30);                                                            /* TONGARA-EXTRAS: 68000 time: loc_2AE8: lea, move.l */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTERS) || !cycle_tick(m,S3K_RAM_PALETTE_CYCLE_COUNTER1,7)) return S3K_OK;
    uint16_t index=cycle_advance(m,S3K_RAM_PALETTE_CYCLE_COUNTER0,4,0x28);
    return cycle_copy(m,S3K_ROM_ANPAL_HPZ,index,S3K_RAM_NORMAL_PALETTE+0x62,4);
}
S3kResult s3k_anpal_fbz(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,*RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER+1)?10:8);                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!*RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER+1)) cpu_time(20);                       /* TONGARA-EXTRAS: 68000 time: bchg */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!*RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER+1)) *RAM(m,S3K_RAM_FBZ_PALETTE_PHASE)^=1u;
    return S3K_OK;
}

S3kResult s3k_anpal_load(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w */
    S3kResult e=s3k_super_hyper_pal_cycle(m);if (e!=S3K_OK) return e;
    cpu_time(4,4,12,8,18,14,14);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, moveq, move.w, ror.b, lsr.w, move.w, jmp */
    uint16_t stage=s3k_be16(RAM(m,S3K_RAM_ZONE_ACT));uint8_t act=(uint8_t)stage;
    unsigned index=(((stage&0xff00u)|(act>>1)|((act<<7)&255u))>>6)/2u;
    switch (index) {
    case 0:return s3k_anpal_aiz1(m);case 1:return s3k_anpal_aiz2(m);
    case 2:return s3k_anpal_hcz1(m);
    case 3:cpu_time(16);return S3K_OK;                                              /* TONGARA-EXTRAS: 68000 time: AnPal_HCZ2: rts */
    case 4:case 5:cpu_time(16);return S3K_OK;                                       /* TONGARA-EXTRAS: 68000 time: AnPal_None (MGZ): rts */
    case 6:case 7:return s3k_anpal_cnz(m);
    case 8:case 9:return s3k_anpal_fbz(m);
    case 14:case 15:cpu_time(16);return S3K_OK;                                     /* TONGARA-EXTRAS: 68000 time: AnPal_None (MHZ): rts */
    case 10:case 11:return s3k_anpal_icz(m);
    case 12:case 13:return s3k_anpal_lbz(m,index-12u);
    case 16:return s3k_anpal_soz1(m);case 17:return s3k_anpal_soz2(m);
    case 18:case 19:return s3k_anpal_lrz(m,index-18u);
    case 20:case 21:cpu_time(16);return S3K_OK;                                     /* TONGARA-EXTRAS: 68000 time: AnPal_None (SSZ): rts */
    case 22:case 23:return s3k_anpal_dez(m,index-22u);
    case 26:case 27:cpu_time(16);return S3K_OK;                                     /* TONGARA-EXTRAS: 68000 time: AnPal_None (ending): rts */
    case 28:case 29:case 32:case 33:cpu_time(16);return S3K_OK;                     /* TONGARA-EXTRAS: 68000 time: AnPal_None (ALZ and DPZ): rts */
    case 30:case 31:return s3k_anpal_competition(m,0);
    case 34:case 35:return s3k_anpal_competition(m,1);
    case 36:case 37:return s3k_anpal_competition(m,2);
    case 38:case 39:cpu_time(16);return S3K_OK;                                     /* TONGARA-EXTRAS: 68000 time: AnPal_None (Gumball): rts */
    case 40:case 41:return s3k_anpal_pachinko(m);
    case 42:case 43:return s3k_anpal_slots(m);
    case 44:return s3k_anpal_lrz3(m);
    case 45:case 47:return s3k_anpal_hpz(m);
    default:return index<48u?S3K_OK:S3K_UNMAPPED;
    }
}
S3kResult s3k_animate_palette(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *timer=RAM(m,S3K_RAM_PALETTE_FADE_TIMER);uint16_t value=s3k_be16(timer);
    cpu_time(12,value&32768u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
    if (value&32768u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (value&32768u) return S3K_OK;
    cpu_time(value?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (!value) cpu_time(12);                                                       /* TONGARA-EXTRAS: 68000 time: jmp */
    if (!value) return s3k_anpal_load(m);
    s3k_put16(timer,(uint16_t)(value-1u));uint16_t stage=s3k_be16(RAM(m,S3K_RAM_ZONE_ACT));
    cpu_time(16,16,stage==0xd01u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: subq.w, cmpi.w, beq.w */
    if (stage!=0xd01u) cpu_time(16,stage==0x1701u?10:12);                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.w */
    if (stage!=0xd01u && stage!=0x1701u) cpu_time(10);                              /* TONGARA-EXTRAS: 68000 time: bra.w */
    return s3k_pal_step(m,(stage==0xd01u || stage==0x1701u)?S3K_FADE_FROM_WHITE:S3K_FADE_FROM_BLACK);
}
/* Pal_FadeToBlack (sonic3k.asm) / Pal_FadeToWhite: whole palette, 22 V-int
 * waits of VInt_ID_12, each followed by one Pal_ToBlack/Pal_ToWhite step on
 * the normal and water palettes and Process_Nem_Queue_Init. */
S3kResult s3k_pal_fade_out(S3kMemory *m,S3kFadeMode mode,S3kWaitVSync wait,void *user) {
    if (!m || !wait || (mode!=S3K_FADE_TO_BLACK && mode!=S3K_FADE_TO_WHITE)) return S3K_BAD_ARGUMENT;
    cpu_time(16,8);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    s3k_put16(RAM(m,S3K_RAM_FADE_INFO),0x40u-1u);                 /* move.w #$40-1,(Palette_fade_info).w */
    for (int d4=0x15;d4>=0;d4--) {                                 /* loc_3BEE / loc_3D3A: dbf d4 */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        *RAM(m,S3K_RAM_VINT_ROUTINE)=(uint8_t)S3K_FADE_VINT_ID;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Wait_VSync */
        S3kResult result=wait(user,m);if (result!=S3K_OK) return result;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.s Pal_ToBlack or Pal_ToWhite */
        result=s3k_pal_step(m,mode);if (result!=S3K_OK) return result;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Process_Nem_Queue_Init */
        result=s3k_nem_queue_init(m);if (result!=S3K_OK) return result;
        cpu_time(d4?10:14);                                                         /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
