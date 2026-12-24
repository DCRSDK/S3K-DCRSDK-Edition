#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */

S3kResult s3k_special_vint_vscroll_copy(S3kVdp *v) {
    if (!v || !v->memory) return S3K_BAD_ARGUMENT;
    cpu_time(8,24,4);                                                         /* TONGARA-EXTRAS: 68000 time: lea, move.l, moveq */
    S3kResult e=s3k_vdp_control_write(v,0x4000);
    if (e==S3K_OK) e=s3k_vdp_control_write(v,0x10);
    for (unsigned i=0;i<40u && e==S3K_OK;i++) {
        if (!(i&1u)) cpu_time(20);                                            /* TONGARA-EXTRAS: 68000 time: move.l */
        e=s3k_vdp_data_write(v,s3k_be16(v->memory->ram+((S3K_RAM_VSCROLL_BUFFER+2u*i)&65535u)));
        if (i&1u) cpu_time(i<39u?10:14);                                      /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    cpu_time(16);                                                             /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}
S3kResult s3k_special_vint_vscroll_on(S3kVdp *v) {
    if (!v || !v->memory) return S3K_BAD_ARGUMENT;
    cpu_time(16,16);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, addq.w */
    S3kResult e=s3k_vdp_control_write(v,0x8b07);if (e!=S3K_OK) return e;
    uint8_t *state=v->memory->ram+(S3K_RAM_SPECIAL_VINT_ROUTINE&65535u);
    s3k_put16(state,(uint16_t)(s3k_be16(state)+4u));
    return s3k_special_vint_vscroll_copy(v);
}
S3kResult s3k_special_vint_vscroll_off(S3kVdp *v) {
    if (!v || !v->memory) return S3K_BAD_ARGUMENT;
    cpu_time(16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, rts */
    S3kResult e=s3k_vdp_control_write(v,0x8b03);
    if (e==S3K_OK) s3k_put16(v->memory->ram+(S3K_RAM_SPECIAL_VINT_ROUTINE&65535u),0);
    return e;
}
static S3kResult lbz_vram_read(S3kVdp*v,uint32_t*target,uint16_t source,unsigned longs){
    cpu_time(4,4,4,12,10,4,16);                                               /* TONGARA-EXTRAS: 68000 time: SpecialVInt_VRAMRead's set up */
    for(unsigned j=0;j<longs;j++)cpu_time(20,j+1u<longs?10:14);               /* TONGARA-EXTRAS: 68000 time: its loop */
    cpu_time(16);                                                             /* TONGARA-EXTRAS: 68000 time: rts */
    uint32_t command=((uint32_t)(source&0x3fffu)<<16)|(source>>14);S3kResult r=s3k_vdp_control_write(v,(uint16_t)(command>>16));if(r!=S3K_OK)return r;r=s3k_vdp_control_write(v,(uint16_t)command);if(r!=S3K_OK)return r;
    for(unsigned i=0;i<longs*2u;i++){uint16_t address=v->address;uint16_t value=(uint16_t)((unsigned)v->vram[address]*256u+v->vram[address^1u]);s3k_put16(v->memory->ram+(*target&65535u),value);*target+=2;v->address=(uint16_t)(address+v->registers[15]);}return S3K_OK;
}
S3kResult s3k_special_vint_lbz2(S3kVdp*v){
    if(!v || !v->memory)return S3K_BAD_ARGUMENT;
    uint8_t*ram=v->memory->ram;uint16_t state=s3k_be16(ram+(S3K_RAM_SPECIAL_VINT_ROUTINE&65535u)),rows=s3k_be16(ram+(S3K_RAM_DRAW_DELAYED_ROWCOUNT&65535u));S3kResult r;uint32_t target=0xfffff580u;
#define LBZ_VTRY(e) do{r=(e);if(r!=S3K_OK)return r;}while(0)
#if S3K_TONGARA_EXTRAS
    if(state==16){uint16_t base=(uint16_t)(0xc000u+(((rows+13u)&31u)<<7));          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,12,8,8,20,8,4,8,4,18);                                     /* TONGARA-EXTRAS: 68000 time: to the first jsr */
        LBZ_VTRY(lbz_vram_read(v,&target,(uint16_t)(base+0x64u),7));                /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,4,18);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, moveq, jsr */
        LBZ_VTRY(lbz_vram_read(v,&target,base,25));target=0xfffff580u;              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,12,20,8,4,18);                                             /* TONGARA-EXTRAS: 68000 time: lea, move.w, lsl.w, addi.w, moveq, jsr */
        LBZ_VTRY(s3k_vint_vram_write(v,&target,(uint16_t)(0x8000u+(rows<<7)),31));rows--;s3k_put16(ram+(S3K_RAM_DRAW_DELAYED_ROWCOUNT&65535u),rows); /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,(rows&0x8000u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if(rows&0x8000u)cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: addq.w */
        if(rows&0x8000u)s3k_put16(ram+(S3K_RAM_SPECIAL_VINT_ROUTINE&65535u),20);    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;}                                                             /* TONGARA-EXTRAS: 68000 time */
    if(state==20 || state==24){uint16_t address=state==20?0xc900:0xc600;uint32_t command=((uint32_t)(address&0x3fffu)<<16)|(address>>14)|0x40000000u; /* TONGARA-EXTRAS: 68000 time */
        cpu_time(28,4,4);                                                     /* TONGARA-EXTRAS: 68000 time: move.l, moveq, moveq */
        LBZ_VTRY(s3k_vdp_control_write(v,(uint16_t)(command>>16)));LBZ_VTRY(s3k_vdp_control_write(v,(uint16_t)command)); /* TONGARA-EXTRAS: 68000 time */
        for(unsigned i=0;i<384;i++){if(!(i&1u))cpu_time(12);LBZ_VTRY(s3k_vdp_data_write(v,0));if((i&3u)==3u)cpu_time(i<383u?10:14);}   /* TONGARA-EXTRAS: 68000 time: move.l, move.l, dbf */
        if(state==20){cpu_time(16,16);LBZ_VTRY(s3k_vdp_control_write(v,0x8320));LBZ_VTRY(s3k_vdp_control_write(v,0x9285));}   /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
        cpu_time(16,16);                                                      /* TONGARA-EXTRAS: 68000 time: clr.w or addq.w, rts */
        s3k_put16(ram+(S3K_RAM_SPECIAL_VINT_ROUTINE&65535u),state==20?0:28);return S3K_OK;} /* TONGARA-EXTRAS: 68000 time */
    if(state==28){                                                                  /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,8,4,18);                                                   /* TONGARA-EXTRAS: 68000 time: lea, move.w, moveq, jsr */
        LBZ_VTRY(lbz_vram_read(v,&target,0x829c,25));                               /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,4,18);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, moveq, jsr */
        LBZ_VTRY(lbz_vram_read(v,&target,0x8280,7));                                /* TONGARA-EXTRAS: 68000 time */
        cpu_time(28,4);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, moveq */
        LBZ_VTRY(s3k_vdp_control_write(v,0x4900));LBZ_VTRY(s3k_vdp_control_write(v,3)); /* TONGARA-EXTRAS: 68000 time */
        for(unsigned i=0;i<384;i++){                                                /* TONGARA-EXTRAS: 68000 time */
            if(!(i%64u))cpu_time(8,4);                                        /* TONGARA-EXTRAS: 68000 time: lea, moveq */
            if(!(i&1u))cpu_time(20);                                          /* TONGARA-EXTRAS: 68000 time: move.l */
            LBZ_VTRY(s3k_vdp_data_write(v,s3k_be16(ram+0xf580u+2u*(i%64u))));       /* TONGARA-EXTRAS: 68000 time */
            if((i&3u)==3u)cpu_time(i%64u<63u?10:14);                          /* TONGARA-EXTRAS: 68000 time: dbf */
            if(i%64u==63u)cpu_time(i<383u?10:14);                             /* TONGARA-EXTRAS: 68000 time: dbf */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, rts */
        LBZ_VTRY(s3k_vdp_control_write(v,0x9200));s3k_put16(ram+(S3K_RAM_SPECIAL_VINT_ROUTINE&65535u),0);return S3K_OK;} /* TONGARA-EXTRAS: 68000 time */
#else
    if(state==16){uint16_t base=(uint16_t)(0xc000u+(((rows+13u)&31u)<<7));LBZ_VTRY(lbz_vram_read(v,&target,(uint16_t)(base+0x64u),7));LBZ_VTRY(lbz_vram_read(v,&target,base,25));target=0xfffff580u;LBZ_VTRY(s3k_vint_vram_write(v,&target,(uint16_t)(0x8000u+(rows<<7)),31));rows--;s3k_put16(ram+(S3K_RAM_DRAW_DELAYED_ROWCOUNT&65535u),rows);if(rows&0x8000u)s3k_put16(ram+(S3K_RAM_SPECIAL_VINT_ROUTINE&65535u),20);return S3K_OK;}
    if(state==20 || state==24){uint16_t address=state==20?0xc900:0xc600;uint32_t command=((uint32_t)(address&0x3fffu)<<16)|(address>>14)|0x40000000u;LBZ_VTRY(s3k_vdp_control_write(v,(uint16_t)(command>>16)));LBZ_VTRY(s3k_vdp_control_write(v,(uint16_t)command));for(unsigned i=0;i<384;i++){LBZ_VTRY(s3k_vdp_data_write(v,0));}if(state==20){LBZ_VTRY(s3k_vdp_control_write(v,0x8320));LBZ_VTRY(s3k_vdp_control_write(v,0x9285));}s3k_put16(ram+(S3K_RAM_SPECIAL_VINT_ROUTINE&65535u),state==20?0:28);return S3K_OK;}
    if(state==28){LBZ_VTRY(lbz_vram_read(v,&target,0x829c,25));LBZ_VTRY(lbz_vram_read(v,&target,0x8280,7));LBZ_VTRY(s3k_vdp_control_write(v,0x4900));LBZ_VTRY(s3k_vdp_control_write(v,3));for(unsigned i=0;i<384;i++){LBZ_VTRY(s3k_vdp_data_write(v,s3k_be16(ram+0xf580u+2u*(i%64u))));}LBZ_VTRY(s3k_vdp_control_write(v,0x9200));s3k_put16(ram+(S3K_RAM_SPECIAL_VINT_ROUTINE&65535u),0);return S3K_OK;}
#endif
#undef LBZ_VTRY
    return S3K_UNMAPPED;
}
S3kResult s3k_special_vint(S3kVdp *v) {
    if (!v || !v->memory) return S3K_BAD_ARGUMENT;
    cpu_time(12,12,14);                                                       /* TONGARA-EXTRAS: 68000 time: lea, move.w, jmp */
    if (s3k_be16(v->memory->ram+(S3K_RAM_SPECIAL_VINT_ROUTINE&65535u))) cpu_time(10);   /* TONGARA-EXTRAS: 68000 time: bra.w */
    switch (s3k_be16(v->memory->ram+(S3K_RAM_SPECIAL_VINT_ROUTINE&65535u))) {
#if S3K_TONGARA_EXTRAS
    case 0:cpu_time(16);return S3K_OK;                                        /* TONGARA-EXTRAS: 68000 time: rts */
#else
    case 0:return S3K_OK;
#endif
    case 4:return s3k_special_vint_vscroll_on(v);
    case 8:return s3k_special_vint_vscroll_copy(v);
    case 12:return s3k_special_vint_vscroll_off(v);
    case 16:case 20:case 24:case 28:return s3k_special_vint_lbz2(v);
    default:return S3K_UNMAPPED;
    }
}

static S3kResult plane_word(S3kMemory *m,uint32_t a,uint16_t *value) {
    uint8_t h,l;S3kResult e=s3k_read8(m,a,&h);if (e!=S3K_OK) return e;
    e=s3k_read8(m,a+1,&l);if (e==S3K_OK) *value=(uint16_t)((unsigned)h*256u+l);return e;
}
/* VInt_VRAMWrite consumes (count+1) longwords at the current VDP increment. */
S3kResult s3k_vint_vram_write(S3kVdp *v,uint32_t *source,uint16_t destination,uint16_t count) {
    if (!v || !v->memory || !source) return S3K_BAD_ARGUMENT;
    cpu_time(4,4,4,12,10,8,4,16);                                             /* TONGARA-EXTRAS: 68000 time: swap, clr.w, swap, lsl.l, lsr.w, ori.w, swap, move.l */
    uint32_t command=((uint32_t)(destination&0x3fffu)<<16)|(destination>>14)|0x40000000u;
    S3kResult e=s3k_vdp_control_write(v,(uint16_t)(command>>16));
    if (e==S3K_OK) e=s3k_vdp_control_write(v,(uint16_t)command);
    for (unsigned i=0;i<(unsigned)count+1u && e==S3K_OK;i++) {
        cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
        for (unsigned half=0;half<2u && e==S3K_OK;half++) {
            uint16_t value;e=plane_word(v->memory,*source,&value);
            if (e==S3K_OK) { *source+=2;e=s3k_vdp_data_write(v,value); }
        }
        cpu_time(i<(unsigned)count?10:14);                                    /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    cpu_time(16);                                                             /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}
/* VInt_DrawLevel_2: row/column packets contain two adjacent tile strips. */
S3kResult s3k_vint_draw_level_buffer(S3kVdp *v,uint32_t source) {
    if (!v || !v->memory) return S3K_BAD_ARGUMENT;
    for (;;) {
        uint16_t destination,count;S3kResult e=plane_word(v->memory,source,&destination);
        if (e!=S3K_OK) return e;
#if S3K_TONGARA_EXTRAS
        if (!destination) {cpu_time(8,10,16,16);return s3k_vdp_control_write(v,0x8f02);}   /* TONGARA-EXTRAS: 68000 time: move.w, beq.s, move.w, rts */
#else
        if (!destination) return s3k_vdp_control_write(v,0x8f02);
#endif
        e=s3k_write8(v->memory,source,0);if (e==S3K_OK) e=s3k_write8(v->memory,source+1,0);
        if (e!=S3K_OK) return e;
        source+=2;e=plane_word(v->memory,source,&count);if (e!=S3K_OK) return e;source+=2;
        cpu_time(8,8,12,8);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, beq.s, clr.w, move.w */
        if (count&32768u) cpu_time(10,8,4,8); else cpu_time(8,8,8,10);       /* TONGARA-EXTRAS: 68000 time: bmi.s, a column's or a row's set up */
        cpu_time(12,4,4,18);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, bsr.s */
        unsigned step=128u;uint16_t increment=0x8f02;
        if (count&32768u) {count&=32767u;step=2;increment=0x8f80;}
        e=s3k_vdp_control_write(v,increment);if (e!=S3K_OK) return e;
        e=s3k_vint_vram_write(v,&source,destination,count);if (e!=S3K_OK) return e;
        cpu_time(4,4,4,18);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, bsr.s */
        e=s3k_vint_vram_write(v,&source,(uint16_t)(destination+step),count);if (e!=S3K_OK) return e;
        cpu_time(10);                                                         /* TONGARA-EXTRAS: 68000 time: bra.s */
    }
}
S3kResult s3k_vint_draw_level(S3kVdp *v) {
    if (!v || !v->memory) return S3K_BAD_ARGUMENT;
    cpu_time(12,8,18);                                                        /* TONGARA-EXTRAS: 68000 time: lea, lea, bsr.s */
    S3kResult e=s3k_vint_draw_level_buffer(v,S3K_RAM_PLANE_BUFFER);if (e!=S3K_OK) return e;
    uint16_t h,l;e=plane_word(v->memory,S3K_RAM_PLANE_BUFFER_2_ADDRESS,&h);
    if (e==S3K_OK) e=plane_word(v->memory,S3K_RAM_PLANE_BUFFER_2_ADDRESS+2,&l);
    if (e!=S3K_OK) return e;
    uint32_t second=(uint32_t)h*65536u+l;
    if (second) cpu_time(16,8,4); else cpu_time(16,10,16);                   /* TONGARA-EXTRAS: 68000 time: move.l, beq.s, (movea.l or rts) */
    return second?s3k_vint_draw_level_buffer(v,second):S3K_OK;
}
S3kResult s3k_vint_draw_level_competition(S3kVdp *v) {
    if (!v || !v->memory) return S3K_BAD_ARGUMENT;
    uint32_t source=S3K_RAM_PLANE_BUFFER;
    cpu_time(12,8);                                                                 /* TONGARA-EXTRAS: 68000 time: VInt_DrawLevel_Competition: lea, lea */
    for (;;) {
        uint16_t destination,count,step;S3kResult e=plane_word(v->memory,source,&destination);
        if (e==S3K_OK) cpu_time(8,destination?8:10);                                /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if (e==S3K_OK && !destination) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: rts */
        if (e!=S3K_OK || !destination) return e;
        e=s3k_write8(v->memory,source,0);if (e==S3K_OK) e=s3k_write8(v->memory,source+1,0);
        if (e!=S3K_OK) return e;
        source+=2;e=plane_word(v->memory,source,&count);if (e!=S3K_OK) return e;source+=2;
        cpu_time(12,8,4,4,18);                                                      /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, move.w, move.w, bsr.s VInt_VRAMWrite */
        e=s3k_vint_vram_write(v,&source,destination,count);if (e!=S3K_OK) return e;
        e=plane_word(v->memory,S3K_RAM_COMPETITION_PLANE_STEP,&step);if (e!=S3K_OK) return e;
        cpu_time(4,12,4,18);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, bsr.s VInt_VRAMWrite */
        e=s3k_vint_vram_write(v,&source,(uint16_t)(destination+step),count);if (e!=S3K_OK) return e;
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
    }
}

/* Plane_Map_To_VRAM and Plane_Map_To_VRAM_2 preserve the original command
 * addition, not a reconstructed address with different overflow behavior. */
static S3kResult plane(S3kVdp *v, const uint8_t *map, size_t size, uint32_t command,
                       uint16_t columns_minus_one, uint16_t rows_minus_one,
                       uint32_t stride, size_t *consumed) {
    if (!consumed) return S3K_BAD_ARGUMENT;
    *consumed=0;
    if (!v || !map) return S3K_BAD_ARGUMENT;
    uint32_t columns=(uint32_t)columns_minus_one+1, rows=(uint32_t)rows_minus_one+1;
    uint64_t bytes=(uint64_t)columns*rows*2;
    if (bytes>size) return S3K_TRUNCATED;
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: lea, move.l */
    size_t pos=0;
    for (uint32_t row=0;row<rows;row++) {
        cpu_time(16,4);                                                             /* TONGARA-EXTRAS: 68000 time: move.l to the VDP, move.w */
        S3kResult result=s3k_vdp_control_write(v,(uint16_t)(command>>16));
        if (result==S3K_OK) result=s3k_vdp_control_write(v,(uint16_t)command);
        if (result!=S3K_OK) { *consumed=pos; return result; }
        for (uint32_t col=0;col<columns;col++) {
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
            result=s3k_vdp_data_write(v,s3k_be16(map+pos));
            cpu_time(col+1<columns?10:14);                                          /* TONGARA-EXTRAS: 68000 time: dbf */
            if (result!=S3K_OK) { *consumed=pos; return result; }
            pos+=2;
        }
        command+=stride;
        cpu_time(8,row+1<rows?10:14);                                               /* TONGARA-EXTRAS: 68000 time: add.l, dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    *consumed=pos; return S3K_OK;
}
S3kResult s3k_plane_map_to_vram(S3kVdp *v, const uint8_t *map, size_t size,
                               uint32_t command, uint16_t columns, uint16_t rows,
                               size_t *consumed) {
    return plane(v,map,size,command,columns,rows,0x00800000u,consumed);
}
S3kResult s3k_plane_map_to_vram2(S3kVdp *v, const uint8_t *map, size_t size,
                                uint32_t command, uint16_t columns, uint16_t rows,
                                size_t *consumed) {
    return plane(v,map,size,command,columns,rows,0x01000000u,consumed);
}
