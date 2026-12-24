/* Targeted operator/ownership cases supplement random VDP states. */
static void operator_sat(uint8_t *p,unsigned link,unsigned x,unsigned y,unsigned tile,unsigned shape){
    s3k_put16(p,(uint16_t)(y+128u));s3k_put16(p+2,(uint16_t)((shape<<8)|link));
    s3k_put16(p+4,(uint16_t)tile);s3k_put16(p+6,(uint16_t)(x+128u));
}
static int operator_cases(void){
    static S3kVdp v;static S3kRasterSplit split;
    unsigned count=0,pixels=0;
    s3k_pvr_operator_overlay=1;s3k_pvr_column_scroll=1;
    for(unsigned step=0;step<256;step++){
        memset(&v,0,sizeof v);memset(&split,0,sizeof split);
        v.registers[1]=64;v.registers[2]=0x30;v.registers[3]=0x28;v.registers[4]=7;
        v.registers[5]=0x7c;v.registers[12]=9;v.registers[13]=0x3c;v.registers[16]=1;
        v.registers[7]=(uint8_t)((step*7u)&63u);
        if(step&1u)v.registers[18]=128; /* full window replaces A */
        v.registers[11]=(uint8_t)((step&2u)?6u:3u);
        for(unsigned tile=1;tile<=20;tile++)for(unsigned row=0;row<8;row++)for(unsigned b=0;b<4;b++)
            v.vram[tile*32+row*4+b]=(uint8_t)(tile==1?((row&1)?0x21:0x12):tile>=2&&tile<=5?0xee:tile>=6&&tile<=9?0xff:0x34);
        for(unsigned i=0;i<2048;i++){
            s3k_put16(v.vram+0xe000+2*i,(uint16_t)(1u|((step&4u)?0x8000u:0u)|((i&3u)<<13)));
            s3k_put16(v.vram+0xc000+2*i,(uint16_t)((step&8u)?1u|((step&16u)?0x8000u:0u):0u));
            s3k_put16(v.vram+0xa000+2*i,(uint16_t)((step&32u)?1u:0u));
        }
        for(unsigned i=0;i<64;i++){
            s3k_put16(v.cram+2*i,(uint16_t)(((step*13+i*19)&7u)<<1|((step+i*3)&7u)<<5|((i+step*5)&7u)<<9));
            s3k_put16(split.cram+2*i,(uint16_t)(((step+i*5)&7u)<<1|((i+step*3)&7u)<<5|((i*3+step)&7u)<<9));
        }
        for(unsigned i=0;i<40;i++){s3k_put16(v.vsram+2*i,(uint16_t)(step+i*7));s3k_put16(split.vsram+2*i,(uint16_t)(step*3+i));}
        for(unsigned y=0;y<224;y++){
            s3k_put16(v.vram+0xf000+4*y,(uint16_t)(0u-step-y));
            s3k_put16(v.vram+0xf002+4*y,(uint16_t)(step+y*3));
        }
        operator_sat(v.vram+0xf800,1,step&64?22:48,20,(step&128?0x8000:0)|10,5);
        operator_sat(v.vram+0xf808,2,24,24,0x6002|((step&16)?0x8000:0)|((step&1)?0x800:0)|((step&2)?0x1000:0),5);
        operator_sat(v.vram+0xf810,3,32,24,0x6006|((step&32)?0x8000:0),5);
        operator_sat(v.vram+0xf818,0,16,16,0x800a,15);
        if(step%7==0)s3k_put16(v.vram+0xf816,0); /* zero-X masks later entries */
        split.line=(uint16_t)(17+step%30);split.sprite_split=(uint8_t)(step&1u);
        memcpy(split.sprites,v.vram+0xf800,sizeof split.sprites);
        s3k_put16(split.sprites+12,0x6006);
        if(!compare(&v,&split,1))return 1;
        if(frame.refuse!=S3K_PVR_REFUSE_NONE){printf("Target step %u refused cause %u quads %u\n",step,frame.refuse,frame.quad_count);return 1;}
        count++;pixels+=frame.operator_pixels;
    }
    if(!pixels){puts("OPERATOR fixture produced no operators");return 1;}
    /* Deliberately exceed the rectangle budget with a checkerboard. */
    memset(&v,0,sizeof v);v.registers[1]=64;v.registers[2]=0x30;v.registers[4]=7;
    v.registers[5]=0x7c;v.registers[12]=9;v.registers[13]=0x3c;v.registers[16]=1;
    for(unsigned row=0;row<8;row++)memset(v.vram+32+row*4,(row&1)?0x21:0x12,4);
    for(unsigned tile=2;tile<18;tile++)memset(v.vram+tile*32,0xee,32);
    for(unsigned i=0;i<2048;i++)s3k_put16(v.vram+0xe000+2*i,1);
    for(unsigned i=0;i<56;i++)operator_sat(v.vram+0xf800+i*8,i==55?0:i+1,(i%8)*32,(i/8)*32,0x6002,15);
    if(!refuse(&v,NULL)||frame.refuse!=S3K_PVR_REFUSE_OPERATOR)return 1;
    memset(v.vram+0xf800,0,8);v.registers[12]=1;
    if(!compare(&v,NULL,0)||frame.operator_count)return 1;
    printf("Operators: %u targeted scenes, %u owned pixels; overlaps, priorities, split SAT/palettes/VSRAM, window, masking, bounded fallback and recovery OK\n",count,pixels);
    return failures?1:0;
}


