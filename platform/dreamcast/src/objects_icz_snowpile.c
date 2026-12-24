/* Original avalanche snow surface and player jump/control-release gate. */
#include "s3k_icz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
S3kResult s3k_icz_snowpile_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=1;uint8_t *o=RAM(m,object),*p=RAM(m,S3K_RAM_PLAYER_1);
    if(code==0x53a34u) cpu_time(20,16,16,20);                                       /* TONGARA-EXTRAS: 68000 time: Obj_ICZ1BigSnowPile: move.l, move.b, move.w, bset */
    if(code==0x53a34u){s3k_put32(o,0x53a4cu);o[6]=128;s3k_put16(o+16,0x3880);o[42]|=128u;}
    else if(code!=0x53a4cu){*handled=0;return S3K_OK;}
    cpu_time(16,s3k_be16(RAM(m,0xffffeec2u))>=8u?8:10);                             /* TONGARA-EXTRAS: 68000 time: loc_53A4C: cmpi.w, blo.s */
    if(s3k_be16(RAM(m,0xffffeec2u))>=8u) cpu_time(12);                              /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if(s3k_be16(RAM(m,0xffffeec2u))>=8u)return s3k_delete_sprite(m,object);
    cpu_time(8,12,12,8,8,12,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_53A5A: move.w, sub.w, move.w, move.w, lea, move.w, jsr SolidObjectTopSloped2 */
    uint16_t y=(uint16_t)(0x5e0u-s3k_be16(RAM(m,0xffffeed2u)));s3k_put16(o+20,y);
    TRY(s3k_solid_object_top_sloped2(m,object,0x94u,0x53c1au,s3k_be16(o+16),bus,user));
    int locked=y==0x70eu && *RAM(m,0xfffff7cau),grounded=locked && !(p[42]&2u),jump=grounded && (*RAM(m,0xfffff605u)&0x70u); /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,y!=0x70eu?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if(y==0x70eu) cpu_time(12,*RAM(m,0xfffff7cau)?8:10);                            /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(locked) cpu_time(8,16,(p[42]&2u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: lea, btst, bne.s */
    if(grounded) cpu_time(12,8,jump?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, beq.s */
    if(!jump) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: locret_53AD2: rts */
    (void)grounded;(void)jump;                                                      /* TONGARA-EXTRAS: 68000 time */
    if(y!=0x70eu || !*RAM(m,0xfffff7cau) || (p[42]&2u) || !(*RAM(m,0xfffff605u)&0x70u))return S3K_OK;
    cpu_time(16,16,20,16,16,16,16,20,4,20);                                         /* TONGARA-EXTRAS: 68000 time: clr.b, move.w, bset, move.b, move.b, move.b, move.b, bset, moveq, jsr Play_SFX */
    *RAM(m,0xfffff7cau)=0;s3k_put16(p+26,0xfa00);p[42]|=6u;p[64]=1;p[30]=14;p[31]=7;p[32]=2;
    S3kResult result=s3k_play_sfx(m,0x62,bus,user);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return result;
}
