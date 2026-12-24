/* Source's eight invisible solid strips accompanying boss-room deformation. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r=(e);if(r!=S3K_OK)return r;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
S3kResult s3k_soz2_boss_solids_create(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_56A12: jsr AllocateObject */
    uint32_t a;uint16_t counter;int found;TRY(s3k_allocate_object(m,&a,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(!found)cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if(!found)return S3K_OK;
    cpu_time(12,4);                                                                 /* TONGARA-EXTRAS: 68000 time: move.l, moveq */
    for(int index=7;index>=0;index--){
        cpu_time(12,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, jsr CreateNewSprite4 */
        s3k_put32(R(a),0x56a34);p(m,a+44u,(uint16_t)index);
        TRY(s3k_create_new_sprite4(m,&a,&counter,&found));
        cpu_time(!found?12:(index>0?10:14));                                        /* TONGARA-EXTRAS: 68000 time: dbne */
        if(!found)break;
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_soz2_boss_solid(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(16,20,12,14,8,12,12,12,12,4,8,14,4,8,14,12,16,w(m,0xffffeedau)==16u?10:8);/* TONGARA-EXTRAS: 68000 time: loc_56A34: move.b to cmpi.w, beq.s */
    if(w(m,0xffffeedau)!=16u)cpu_time(8);                                           /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,4,4,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_56A7E: move.w, moveq, moveq, moveq, jsr SolidObjectFull2 */
    *R(a+7u)=64;*R(a+42u)|=128;
    uint16_t index=w(m,a+44u),offset=(uint16_t)(index*16u+0x458u-w(m,0xffffee90u)+w(m,0xffffee84u));p(m,a+20u,offset);
    const uint8_t *table;TRY(s3k_rom_slice(&m->rom,0x56af4u+(uint16_t)(index*2u),2,&table));
    uint16_t x=(uint16_t)(s3k_be16(table)-w(m,0xffffa808u+(uint16_t)(index*4u))+w(m,0xffffee80u));
    if(w(m,0xffffeedau)!=16u)x=0x7fff;
    p(m,a+16u,x);S3kSolidResult solid;TRY(s3k_solid_object_full(m,a,75,8,8,x,1,bus,user,&solid));
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    for(unsigned i=0;i<2;i++){unsigned hit=solid.d6&(1u<<(16u+i));cpu_time(8,10,hit?8:10);if(hit)cpu_time(12,12);}/* TONGARA-EXTRAS: 68000 time: lea, btst, beq.s, move.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    for(unsigned i=0;i<2;i++)if(solid.d6&(1u<<(16u+i))){uint32_t player=i?0xffffb04au:0xffffb000u;p(m,player+24u,0xfd00);p(m,player+26u,0xfd00);}
    return S3K_OK;
}
S3kResult s3k_soz2_boss_solids_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x56a34u;return *handled?s3k_soz2_boss_solid(m,a,bus,user):S3K_OK;
}
