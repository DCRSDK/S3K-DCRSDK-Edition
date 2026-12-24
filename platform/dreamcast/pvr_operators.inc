/* Resolve only operator-owned pixels against the underlying planes. Normal
   sprite pixels remain in the existing indexed texture and ownership pass. */
static uint16_t op_colors[2][192];
static uint8_t op_row[S3K_PVR_SPRITEW];
static int16_t op_previous[S3K_PVR_SPRITEW];
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_OP_ROW
/* TONGARA-EXTRAS (DCRSDK_PVR_OP_ROW): the claim pass only marks a row's operator pixels (0xC0 + colour 14 or
 * 15; resolved values never reach 0xC0) and they are resolved here, once per row, with the row's scroll values
 * read once instead of for every pixel. The arithmetic is op_plane's and op_resolve's, unchanged. */
#define OP_MARK 0xc0u
static void op_resolve_row(const S3kPvrState *st,const S3kVdp *v,const S3kRasterSplit *split,unsigned y,
                           unsigned left,unsigned right){
    unsigned mode=v->registers[11]&3u,scan=mode==3u?y:mode==2u?(y&~7u):0u;
    unsigned columns=(v->registers[11]&4u)!=0;
    const uint8_t *vs=split&&y<split->line?split->vsram:v->vsram;
    uint32_t hs[2];unsigned vert[2],last[2]={~0u,~0u},entry[2]={0,0};
    for(unsigned plane=0;plane<2u;plane++){
        unsigned address=((unsigned)(v->registers[13]&63u)<<10)+scan*4u+plane*2u;
        uint16_t scroll=(uint16_t)((unsigned)v->vram[address&65535u]<<8|v->vram[(address+1u)&65535u]);
        hs[plane]=(uint32_t)s3k_signed16(scroll);
        vert[plane]=s3k_be16(vs+((plane*2u)%80u))&2047u;
    }
#ifndef DC_OP_TILES
#define DC_OP_TILES 1   /* TONGARA-EXTRAS: each plane's eight pixels looked up once a tile, not for every pixel (0: every pixel) */
#endif
#if DC_OP_TILES
    uint32_t held[2]={0,0};unsigned at[2]={~0u,~0u},pal[2]={0,0},pri[2]={0,0};
    const unsigned wrap_x=st->cells_x*8u-1u,wrap_y=st->cells_y*8u-1u;
    (void)last;(void)entry;
    for(unsigned x=left;x<right;x++){
        unsigned op=op_row[x];
        if(op<OP_MARK||op==255u)continue;
        unsigned color[2],priority[2];
        for(unsigned plane=0;plane<2u;plane++){
            const int window=!plane&&st->window_cells;
            const unsigned sx=window?x:(x-hs[plane])&wrap_x;
            const unsigned key=(sx>>3)|(columns?(x>>4)<<16:0u);
            if(key!=at[plane]){                                     /* another tile (or another column's scroll) */
                at[plane]=key;
                const unsigned vertical=columns&&!window?s3k_be16(vs+((((x>>4)*4u)+plane*2u)%80u))&2047u:vert[plane];
                const unsigned sy=window?y:(y+vertical)&wrap_y,cx=window?st->window_cells:st->cells_x;
                const unsigned address=st->base[plane]+2u*((sy>>3)*cx+(sx>>3));
                const unsigned e=(unsigned)v->vram[address&65535u]<<8|v->vram[(address+1u)&65535u];
                const uint8_t *t=v->vram+(e&2047u)*32u+((e&0x1000u)?7u-(sy&7u):sy&7u)*4u;
                uint32_t q=(uint32_t)t[0]<<24|(uint32_t)t[1]<<16|(uint32_t)t[2]<<8|t[3];   /* the first pixel highest */
                if(e&0x800u){                                       /* turned round: the first pixel lowest */
                    q=(q>>16)|(q<<16);q=((q>>8)&0x00ff00ffu)|((q&0x00ff00ffu)<<8);q=((q>>4)&0x0f0f0f0fu)|((q&0x0f0f0f0fu)<<4);}
                held[plane]=q;pal[plane]=(e>>9)&48u;pri[plane]=e>>15;
            }
            const unsigned pixel=(held[plane]>>(28u-4u*(sx&7u)))&15u;
            priority[plane]=pri[plane];
            color[plane]=pixel?pixel+pal[plane]:0u;
        }
#else
    for(unsigned x=left;x<right;x++){
        unsigned op=op_row[x];
        if(op<OP_MARK||op==255u)continue;
        unsigned color[2],priority[2];
        for(unsigned plane=0;plane<2u;plane++){
            unsigned sx,sy,cx=st->cells_x;
            if(!plane&&st->window_cells){sx=x;sy=y;cx=st->window_cells;}
            else {
                unsigned vertical=columns?s3k_be16(vs+((((x>>4)*4u)+plane*2u)%80u))&2047u:vert[plane];
                sx=(x-hs[plane])&(st->cells_x*8u-1u);
                sy=(y+vertical)&(st->cells_y*8u-1u);
            }
            unsigned address=st->base[plane]+2u*((sy>>3)*cx+(sx>>3));
            if(address!=last[plane]){last[plane]=address;entry[plane]=(unsigned)v->vram[address&65535u]<<8|v->vram[(address+1u)&65535u];}
            unsigned e=entry[plane],tx=sx&7u,ty=sy&7u;
            if(e&0x800u)tx=7u-tx;
            if(e&0x1000u)ty=7u-ty;
            unsigned byte=v->vram[(e&2047u)*32u+ty*4u+(tx>>1)];
            unsigned pixel=(byte>>((tx&1u)?0u:4u))&15u;
            priority[plane]=(e>>15)&1u;
            color[plane]=pixel?pixel+((e>>9)&48u):0u;
        }
#endif
        unsigned a=color[0],ap=priority[0],b=color[1],bp=priority[1];
        unsigned c=v->registers[7]&63u;
        if(b)c=b;
        if(a&&(!b||ap>=bp))c=a;
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_SHADOW_PRIORITY
        if(!(ap||bp))c|=64u;
#else
        if(!((a&&ap)||(b&&bp)))c|=64u;
#endif
        if(op-OP_MARK==14u){if(c&64u)c&=~64u;else c|=128u;}
        else {c|=64u;c&=~128u;}
        op_row[x]=(uint8_t)c;
    }
}
#else
static unsigned op_plane(const S3kPvrState *st,const S3kVdp *v,const S3kRasterSplit *split,
                         unsigned plane,unsigned x,unsigned y,unsigned *priority){
    unsigned sx,sy,cx=st->cells_x,base=st->base[plane];
    if(!plane&&st->window_cells){sx=x;sy=y;cx=st->window_cells;}
    else {
        unsigned mode=v->registers[11]&3u,scan=mode==3u?y:mode==2u?(y&~7u):0u;
        unsigned address=((unsigned)(v->registers[13]&63u)<<10)+scan*4u+plane*2u;
        uint16_t scroll=(uint16_t)((unsigned)v->vram[address&65535u]<<8|v->vram[(address+1u)&65535u]);
        const uint8_t *vs=split&&y<split->line?split->vsram:v->vsram;
        unsigned column=(v->registers[11]&4u)?(x>>4)*4u:0u;
        unsigned vertical=s3k_be16(vs+((column+plane*2u)%80u))&2047u;
        sx=(x-(uint32_t)s3k_signed16(scroll))&(st->cells_x*8u-1u);
        sy=(y+vertical)&(st->cells_y*8u-1u);
    }
    unsigned address=base+2u*((sy>>3)*cx+(sx>>3));
    uint16_t entry=(uint16_t)((unsigned)v->vram[address&65535u]<<8|v->vram[(address+1u)&65535u]);
    unsigned tx=sx&7u,ty=sy&7u;
    if(entry&0x800u)tx=7u-tx;
    if(entry&0x1000u)ty=7u-ty;
    unsigned byte=v->vram[(entry&2047u)*32u+ty*4u+(tx>>1)];
    unsigned pixel=(byte>>((tx&1u)?0u:4u))&15u;
    *priority=entry>>15;
    return pixel?pixel+((entry>>9)&48u):0u;
}
static uint8_t op_resolve(const S3kPvrState *st,const S3kVdp *v,const S3kRasterSplit *split,
                           unsigned x,unsigned y,unsigned op){
    unsigned ap,bp,a=op_plane(st,v,split,0,x,y,&ap),b=op_plane(st,v,split,1,x,y,&bp);
    unsigned color=v->registers[7]&63u;
    if(b)color=b;
    if(a&&(!b||ap>=bp))color=a;
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_SHADOW_PRIORITY
    if(!(ap||bp))color|=64u;               /* TONGARA-EXTRAS shadow priority fix: a priority-1 tile, seen or not */
#else
    if(!((a&&ap)||(b&&bp)))color|=64u;
#endif
    if(op==14u){if(color&64u)color&=~64u;else color|=128u;}
    else {color|=64u;color&=~128u;}
    return (uint8_t)color;
}
#endif
static uint16_t op_argb(const S3kVdp *v,const S3kRasterSplit *split,unsigned y,unsigned index){
    unsigned bank=split&&y<split->line?0u:1u;
    uint16_t *cached=&op_colors[bank][index];
    if(!*cached){
        const uint8_t *cram=bank?v->cram:split->cram;
        unsigned c=s3k_be16(cram+2u*(index&63u));
        unsigned base=(index&128u)?7u:0u,mul=(index&192u)?1u:2u;
        unsigned r=((base+mul*((c>>1)&7u))*255u/14u)>>3;
        unsigned g=((base+mul*((c>>5)&7u))*255u/14u)>>3;
        unsigned b=((base+mul*((c>>9)&7u))*255u/14u)>>3;
        *cached=(uint16_t)(0x8000u|(r<<10)|(g<<5)|b);
    }
    return *cached;
}
static int op_emit_row(S3kPvrFrame *out,const S3kVdp *v,const S3kRasterSplit *split,unsigned y,unsigned left,unsigned right){
    for(unsigned x=left;x<right;){
        if(op_row[x]==255u){x++;continue;}
        unsigned start=x,index=op_row[x];
        do{x++;}while(x<right&&op_row[x]==index);
        unsigned width=x-start;uint16_t color=op_argb(v,split,y,index);
        int previous=op_previous[start];
        S3kPvrOperator *q=previous>=0&&(unsigned)previous<out->operator_count?out->operators+previous:NULL;
        if(q&&q->dx==start&&q->dw==width&&q->dy+q->dh==y&&q->argb==color&&q->index==index)q->dh++;
        else {
            if(out->operator_count==S3K_PVR_MAX_OPERATORS)return 0;
            unsigned slot=out->operator_count++;
            q=out->operators+slot;*q=(S3kPvrOperator){(uint16_t)start,(uint16_t)y,(uint16_t)width,1,color,(uint8_t)index,0};
            op_previous[start]=(int16_t)slot;
        }
    }
    return 1;
}
