/* Original rolling-drum contact, ride phases and player rotation. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(const uint8_t *o,unsigned a){return s3k_be16(o+a);}
static void put(uint8_t *o,unsigned a,uint16_t v){s3k_put16(o+a,v);}
static void detach(uint8_t *o,uint8_t *p,unsigned bit){
    cpu_time(20,16,16,16,20,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_2C48A: bclr, bclr, move.b, move.b, bset, rts */
    p[42]=(uint8_t)((p[42]&247u)|2u);o[42]&=(uint8_t)~(1u<<bit);p[48]=0;p[49]=4;}
static S3kResult player(S3kMemory *m,uint32_t object,uint32_t address,unsigned index,S3kZ80Bus bus,void *user){
    uint8_t *o=RAM(m,object),*p=RAM(m,address),*phase=RAM(m,0xfffff7b0u+index);unsigned bit=3u+index;int32_t x=s3k_signed16((uint16_t)(w(p,16)-w(o,16))),low=s3k_signed16(w(o,48)),high=s3k_signed16(w(o,50));
    cpu_time(12,(o[42]&(1u<<bit))?10:12);                                           /* TONGARA-EXTRAS: 68000 time: sub_2C3E8: btst, bne.w */
    if(!(o[42]&(1u<<bit))){
        cpu_time(12,12,12,x<low?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmp.w, blt.s */
        if(x>=low) cpu_time(12,x>=high?10:8);                                       /* TONGARA-EXTRAS: 68000 time: cmp.w, bge.s */
        if(x<low || x>=high) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_2C46C: rts */
        if(x<low || x>=high)return S3K_OK;
        uint16_t y=(uint16_t)(w(p,20)-w(o,20)+0x53u);
        cpu_time(12,12,8,8,y>=0xa6?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
        if(y>=0xa6) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_2C46C: rts */
        if(y>=0xa6)return S3K_OK;
        int32_t velocity=s3k_signed16(w(p,26));
        cpu_time(8,y>=0x53?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(y<0x53){                                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,velocity<0?10:8);                                           /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
            if(velocity>=0) cpu_time(10);                                           /* TONGARA-EXTRAS: 68000 time: bra.s */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,velocity>0x38?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_2C424: cmpi.w, bgt.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        int fail=y<0x53?velocity<0:velocity>0x38;(void)fail;                        /* TONGARA-EXTRAS: 68000 time */
        if(fail) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: locret_2C46C: rts */
        if(y<0x53){if(velocity<0)return S3K_OK;}else if(velocity>0x38)return S3K_OK;
        cpu_time(16,p[5]>=6?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_2C42C: cmpi.b, bhs.s */
        if(p[5]<6) cpu_time(12,s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))?10:8);      /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if(p[5]>=6 || s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))) cpu_time(16);       /* TONGARA-EXTRAS: 68000 time: locret_2C46C: rts */
        if(p[5]>=6 || s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT)))return S3K_OK;
        cpu_time(8,y>=8?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(y<8) cpu_time(12);                                                       /* TONGARA-EXTRAS: 68000 time: move.b */
        if(y<8)*phase=0x81;
        cpu_time(8,y<0x9e?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_2C444: cmpi.w, blo.s */
        if(y>=0x9e) cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
        if(y>=0x9e)*phase=1;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_2C44E: jsr RideObject_SetRide */
        TRY(s3k_ride_object_set_ride(m,object,address,bit,bus,user));
        cpu_time(16,16,12,w(p,28)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.w, tst.w, bne.s */
        if(!w(p,28)) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_2C46C: rts */
        p[45]=0x80;put(p,32,1);if(!w(p,28))put(p,28,1);return S3K_OK;
    }
    cpu_time(16,(p[42]&2u)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_2C46E: btst, bne.s */
    if(p[42]&2u){
        cpu_time(12,12,((uint16_t)(w(p,20)-w(o,20))&0x8000u)?10:8);                 /* TONGARA-EXTRAS: 68000 time: loc_2C4A8: move.w, sub.w, bmi.s */
        if(!((uint16_t)(w(p,20)-w(o,20))&0x8000u)) cpu_time(16,10);                 /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
        if(!((uint16_t)(w(p,20)-w(o,20))&0x8000u))put(p,26,0x400);
        detach(o,p,bit);return S3K_OK;}
    cpu_time(12,12,12,x<low?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmp.w, blt.s */
    if(x>=low) cpu_time(12,x<high?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmp.w, blt.s */
    if(x<low || x>=high){detach(o,p,bit);return S3K_OK;}
    cpu_time(16,(p[42]&8u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_2C4BA: btst, beq.s */
    if(!(p[42]&8u)) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_2C46C: rts */
    if(!(p[42]&8u))return S3K_OK;
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: move.b, jsr GetSineCosine */
    int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,*phase,&sine,&cosine));(void)sine;uint16_t radius=(uint16_t)(((uint16_t)p[30]<<8)+0x4000u);int32_t product=s3k_signed16(radius)*cosine;
    cpu_time(4,12,22,8);                                                            /* TONGARA-EXTRAS: 68000 time: moveq, move.b, lsl.w, addi.w */
    cpu_muls((int16_t)radius,0);                                                    /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(4,12,12,8,8,12,12,16,12,w(p,28)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: swap to tst.w, bne.s */
    if(!w(p,28)) cpu_time(16,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.b */
    cpu_time(20,4,(uint8_t)(*phase+0x80u)&128u?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_2C506: bset, tst.b, bpl.s */
    if((uint8_t)(*phase+0x80u)&128u) cpu_time(20);                                  /* TONGARA-EXTRAS: 68000 time: bclr */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_2C516: rts */
    put(p,20,(uint16_t)(w(o,20)+(uint16_t)((uint32_t)product>>16)));uint8_t angle=(uint8_t)(*phase+0x80u);p[39]=angle;*phase=(uint8_t)(*phase+2u);p[45]=0x80;if(!w(p,28)){put(p,28,1);p[45]=0x81;}p[10]|=128;if(angle&128)p[10]&=127;return S3K_OK;
}
S3kResult s3k_lbz_rolling_drum_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x2c3ae || code==0x2c3ca;if(!*handled)return S3K_OK;
    uint8_t *o=RAM(m,object);
    if(code==0x2c3ae) cpu_time(4,12,12,4,12,16,20);                                 /* TONGARA-EXTRAS: 68000 time: Obj_LBZRollingDrum: moveq to move.l */
    if(code==0x2c3ae){put(o,50,o[44]);put(o,48,(uint16_t)(0u-o[44]));o[7]=0x80;s3k_put32(o,0x2c3ca);}
    cpu_time(8,8,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_2C3CA: lea, lea, moveq, bsr.s sub_2C3E8 */
    TRY(player(m,object,S3K_RAM_PLAYER_1,0,bus,user));
    cpu_time(8,8,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, lea, addq.b, bsr.s sub_2C3E8 */
    TRY(player(m,object,S3K_RAM_PLAYER_2,1,bus,user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,object);
}
