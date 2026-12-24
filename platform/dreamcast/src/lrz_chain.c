/* Original LRZ grouped chained platforms and fractional straight-line paths. */
#include "s3k.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static S3kResult read16(S3kMemory *m,uint32_t a,uint16_t *v){const uint8_t *p;TRY(s3k_rom_slice(&m->rom,a,2,&p));*v=s3k_be16(p);return S3K_OK;}
static S3kResult velocity(uint8_t *o){
    uint16_t x=s3k_be16(o+16),y=s3k_be16(o+20),tx=s3k_be16(o+56),ty=s3k_be16(o+58);uint16_t dx=(uint16_t)(x>=tx?x-tx:tx-x),dy=(uint16_t)(y>=ty?y-ty:ty-y);
    int vertical=dy>=dx;uint16_t diff=(uint16_t)(vertical?x-tx:y-ty),distance=vertical?dy:dx;uint32_t packed=0;
    cpu_time(4,8,12,12,x<tx?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: sub_4A818: moveq, move.w, move.w, sub.w, bcc.s */
    if(x<tx)cpu_time(4,4);                                                          /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
    cpu_time(4,8,12,12,y<ty?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_4A82C: moveq, move.w, move.w, sub.w, bcc.s */
    if(y<ty)cpu_time(4,4);                                                          /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
    cpu_time(4,vertical?8:10,12,12,diff?8:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_4A840: cmp.w, blo.s, move.w, sub.w, beq.s */
    if(diff)cpu_time(4,24);                                                         /* TONGARA-EXTRAS: 68000 time: ext.l, asl.l */
    if(diff)cpu_divs(s3k_signed16(diff)*256,(int16_t)s3k_signed16(distance),0);     /* TONGARA-EXTRAS: 68000 time: divs.w */
    if(diff)cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,12,4,12,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: loc_4A856: move.w, move.w, swap, move.w, clr.w, rts */
    if(diff){int16_t denominator=s3k_signed16(distance);if(!denominator)return S3K_BAD_STREAM;int32_t numerator=s3k_signed16(diff)*256,quotient=numerator/denominator,remainder=numerator%denominator;packed=quotient<-32768||quotient>32767?(uint32_t)numerator:((uint32_t)(uint16_t)remainder<<16)|(uint16_t)quotient;}
    uint16_t minor=(uint16_t)(0u-(uint16_t)packed),major=(vertical?y<ty:x<tx)?0x100u:0xff00u;
    s3k_put16(o+(vertical?24u:26u),minor);s3k_put16(o+(vertical?26u:24u),major);s3k_put16(o+(vertical?18u:22u),(uint16_t)(packed>>16));s3k_put16(o+(vertical?22u:18u),0);return S3K_OK;
}
static uint8_t advance(uint8_t *o){uint8_t next=(uint8_t)(o[60]+o[62]);
    cpu_time(4,12,12,12,next<o[61]?10:8);                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, add.b, cmp.b, blo.s */
    if(next>=o[61])cpu_time(4,4,4,(next&128u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: move.b, moveq, tst.b, bpl.s */
    if(next>=o[61]&&(next&128u))cpu_time(12,4);                                     /* TONGARA-EXTRAS: 68000 time: move.b, subq.b */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_4A7EC: move.b */
    if(next>=o[61])next=(uint8_t)((next&128u)?o[61]-4u:0u);
    o[60]=next;return next;}
static S3kResult target(S3kMemory *m,uint8_t *o,uint8_t index){
    cpu_time(14,12,12,14,12,12,18);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, move.w, add.w, move.w, bsr.w sub_4A818 */
    uint16_t x,y;uint32_t table=s3k_be32(o+64);TRY(read16(m,table+index,&x));TRY(read16(m,table+index+2u,&y));s3k_put16(o+56,(uint16_t)(x+s3k_be16(o+52)));s3k_put16(o+58,(uint16_t)(y+s3k_be16(o+54)));return velocity(o);}
S3kResult s3k_lrz_chain_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x4a644u||code==0x4a74au||code==0x4a7bau||code==0x4a818u;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a);
    if(code==0x4a818u)return velocity(o);
    if(code==0x4a644u)cpu_time(12,(o[44]&128u)?10:12);                              /* TONGARA-EXTRAS: 68000 time: Obj_LRZChainedPlatforms: move.b, bmi.w */
    if(code==0x4a644u){uint8_t subtype=o[44];if(subtype&128u){
            cpu_time(8,4,12,18,8,4,12,12,10);                                       /* TONGARA-EXTRAS: 68000 time: loc_4A6F4: andi.w, add.w, lea, adda.w, move.w, movea.l, move.w, move.w, bra.s */
            uint16_t offset,count;TRY(read16(m,0x4a914u+2u*(subtype&127u),&offset));uint32_t table=0x4a914u+(uint32_t)(int32_t)s3k_signed16(offset);TRY(read16(m,table,&count));table+=2u;uint16_t x=s3k_be16(o+16),y=s3k_be16(o+20);uint32_t child=a;
            for(unsigned i=0;i<=(unsigned)count;i++){int found=1;
                if(i)cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_4A712: jsr AllocateObject */
                if(i){uint16_t n;TRY(s3k_allocate_object(m,&child,&n,&found));}
                if(i)cpu_time(found?8:10);                                          /* TONGARA-EXTRAS: 68000 time: bne.s */
                if(found)cpu_time(20,8,4,12,8,4,12,12,12,8,12,20);                  /* TONGARA-EXTRAS: 68000 time: loc_4A71A: move.l, move.w, add.w, move.w, move.w, add.w, move.w, move.w, move.w, move.w, move.b, move.b */
                cpu_time(i<(unsigned)count?10:14);                                  /* TONGARA-EXTRAS: 68000 time: loc_4A744: dbf */
                if(!found)continue;
                uint16_t dx,dy,kind;TRY(read16(m,table,&dx));TRY(read16(m,table+2u,&dy));TRY(read16(m,table+4u,&kind));table+=6u;uint8_t *q=R(child);s3k_put32(q,0x4a644u);s3k_put16(q+16,(uint16_t)(x+dx));s3k_put16(q+20,(uint16_t)(y+dy));s3k_put16(q+52,x);s3k_put16(q+54,y);q[44]=(uint8_t)kind;q[42]=o[42];}
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            return S3K_OK;
        }
        cpu_time(24,16,20,16,16,16,4,12,4,12,8,8,18,16,16,8,10,12,16,16,(o[42]&1u)?8:10);/* TONGARA-EXTRAS: 68000 time: move.l, move.w, ori.b, move.b, move.b, move.w, moveq, move.b, move.w, lsr.w, andi.w, lea, adda.w, move.w, move.l, andi.w, lsl.w, move.b, move.b, btst, beq.s */
        if(o[42]&1u)cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: neg.b */
        s3k_put32(o+12,0x4a980u);s3k_put16(o+10,0x240d);o[4]|=4;o[7]=o[6]=24;s3k_put16(o+8,0x200);uint16_t offset,limit;TRY(read16(m,0x4a890u+((subtype>>3)&30u),&offset));uint32_t table=0x4a890u+(uint32_t)(int32_t)s3k_signed16(offset);TRY(read16(m,table,&limit));s3k_put16(o+60,limit);s3k_put32(o+64,table+2u);o[60]=(uint8_t)((subtype&15u)*4u);o[62]=4;if(o[42]&1u){o[62]=252;advance(o);}TRY(target(m,o,o[60]));
        cpu_time(20,10);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, bra.w loc_4A74A */
        s3k_put32(o,0x4a74au);code=0x4a74au;
    }
    if(code!=0x4a7bau)cpu_time(16,18);                                              /* TONGARA-EXTRAS: 68000 time: loc_4A74A: move.w, bsr.w sub_4A7BA */
    int moved=s3k_be16(o+16)!=s3k_be16(o+56);                                       /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,moved?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: sub_4A7BA: move.w, cmp.w, bne.s */
    if(!moved)cpu_time(12,12,s3k_be16(o+20)!=s3k_be16(o+58)?10:8);                  /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bne.s */
    uint16_t previous=s3k_be16(o+16);if(s3k_be16(o+16)==s3k_be16(o+56)&&s3k_be16(o+20)==s3k_be16(o+58)){uint8_t index=advance(o);
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: movea.l */
        TRY(target(m,o,index));}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_4A810: jsr MoveSprite2 */
    s3k_move_sprite2((S3kObject *)o);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(code==0x4a7bau)return S3K_OK;
    cpu_time(4,12,8,4,12,4,4,8,20);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull */
    S3kSolidResult result;TRY(s3k_solid_object_full(m,a,(uint16_t)(o[7]+11u),o[6],(uint16_t)(o[6]+1u),previous,0,bus,user,&result));unsigned contact=(result.d6>>16)&12u;
    cpu_time(4,8,contact?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: swap, andi.w, beq.s */
    if(contact)cpu_time(4,8,(contact&4u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
    if(contact&4u)cpu_time(8,20);                                                   /* TONGARA-EXTRAS: 68000 time: lea, jsr sub_24280 */
    if(contact&4u)TRY(s3k_spikes_hurt(m,a,S3K_RAM_PLAYER_1,bus,user));
    if(contact)cpu_time(8,(contact&8u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_4A788: andi.b, beq.s */
    if(contact&8u)cpu_time(8,20);                                                   /* TONGARA-EXTRAS: 68000 time: lea, jsr sub_24280 */
    if(contact&8u)TRY(s3k_spikes_hurt(m,a,S3K_RAM_PLAYER_2,bus,user));
    cpu_time(12,(o[4]&128u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_4A798: tst.b, bpl.s */
    if(o[4]&128u)cpu_time(12,8,(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&15u)?10:8);      /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if((o[4]&128u)&&!(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&15u))cpu_time(4,20);       /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if((o[4]&128u)&&!(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&15u))TRY(s3k_play_sfx(m,0x94,bus,user));
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: loc_4A7B0: move.w, jmp Sprite_OnScreen_Test2 */
    return s3k_sprite_onscreen_test2(m,a,s3k_be16(o+52));
}
