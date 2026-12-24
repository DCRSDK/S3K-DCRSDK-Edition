/* Original timed laser generator and separate visible/collidable moving beams. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static S3kResult range(S3kMemory*m,uint32_t a,int draw){uint8_t*o=RAM(m,a);uint16_t distance=(uint16_t)((s3k_be16(o+16)&0xff80u)-s3k_be16(RAM(m,S3K_RAM_CAMERA_COARSE_BACK)));
    cpu_time(12,8,12,8,distance>0x280?10:12);                                       /* TONGARA-EXTRAS: 68000 time: Delete_Sprite_If_Not_In_Range or Sprite_OnScreen_Test: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if(distance<=0x280) cpu_time(draw?10:16);                                       /* TONGARA-EXTRAS: 68000 time: bra.w Draw_Sprite or rts */
    if(distance>0x280) cpu_time(12,s3k_be16(o+72)?8:10);                            /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if(distance>0x280 && s3k_be16(o+72)) cpu_time(4,16);                            /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    if(distance>0x280) cpu_time(10);                                                /* TONGARA-EXTRAS: 68000 time: bra.w Delete_Current_Sprite */
    if(distance<=0x280)return draw?s3k_draw_sprite(m,a):S3K_OK;
    uint16_t respawn=s3k_be16(o+72);if(respawn)*RAM(m,(uint32_t)s3k_signed16(respawn))&=127u;return s3k_delete_sprite(m,a);}
static void beam(S3kMemory*m,uint32_t parent,uint32_t child){uint8_t*o=RAM(m,parent),*c=RAM(m,child);
    cpu_time(20,20,20,20,24,16,16,16,20,16,16,16);                                  /* TONGARA-EXTRAS: 68000 time: sub_293D0: move.l to move.w, rts */
    s3k_put32(c,0x2941c);s3k_put16(c+16,s3k_be16(o+16));s3k_put16(c+20,s3k_be16(o+20));s3k_put16(c+46,s3k_be16(o+46));s3k_put32(c+12,0x228394);s3k_put16(c+10,0x42ea);c[7]=28;c[6]=4;c[4]=o[4];c[34]=1;s3k_put16(c+8,0x180);}
S3kResult s3k_lbz_gate_laser_call(S3kMemory*m,uint32_t code,uint32_t object,S3kZ80Bus bus,void*user,int*handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x29338u || code==0x29386u || code==0x29416u || code==0x2941cu;if(!*handled)return S3K_OK;uint8_t*o=RAM(m,object);
    if(code==0x29338u) cpu_time(24,16,16,16,20,16,4,12,4,8,12,12,12,8,8,4,12,20);   /* TONGARA-EXTRAS: 68000 time: Obj_LBZGateLaser: move.l to move.l */
    if(code==0x29338u){s3k_put32(o+12,0x228394);s3k_put16(o+10,0x42ea);o[7]=28;o[6]=4;o[4]|=4u;s3k_put16(o+8,0x180);s3k_put16(o+46,(uint16_t)(s3k_be16(o+20)+8u*(o[44]&15u)));s3k_put16(o+50,(uint16_t)(((o[44]>>1)&0x78u)+8u));s3k_put32(o,0x29386);code=0x29386;}
    if(code==0x29386u){uint16_t timer=(uint16_t)(s3k_be16(o+48)-1u);s3k_put16(o+48,timer);
        cpu_time(16,(timer&0x8000u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_29386: subq.w, bpl.s */
        if(timer&0x8000u){
            cpu_time(20,20);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, jsr AllocateObjectAfterCurrent */
            s3k_put16(o+48,s3k_be16(o+50));uint32_t child;uint16_t count;int found;TRY(s3k_allocate_object_after(m,object,&child,&count,&found));
            cpu_time(found?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: bne.w */
            if(found){
                cpu_time(18);                                                       /* TONGARA-EXTRAS: 68000 time: bsr.s sub_293D0 */
                beam(m,object,child);
                cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
                TRY(s3k_allocate_object_after(m,object,&child,&count,&found));
                cpu_time(found?12:10);                                              /* TONGARA-EXTRAS: 68000 time: bne.w */
                if(found){
                    cpu_time(18);                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s sub_293D0 */
                    beam(m,object,child);
                    cpu_time(16,16,16,20,4,20);                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, move.l, moveq, jsr Play_SFX */
                    uint8_t*c=RAM(m,child);s3k_put16(c+8,0x80);c[34]=2;c[40]=0x98;s3k_put32(c,0x29416);TRY(s3k_play_sfx(m,0xa8,bus,user));}}}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_293CA: jmp Delete_Sprite_If_Not_In_Range */
        return range(m,object,0);}
    if(code==0x29416u) cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: loc_29416: jsr Add_SpriteToCollisionResponseList */
    if(code==0x29416u){TRY(s3k_add_sprite_to_collision_list(m,object));}
    int odd=*RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER+1u)&1u;                              /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,8,odd?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: loc_2941C: move.b, andi.b, bne.s */
    if(!odd) cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: bchg */
    if(!(*RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER+1u)&1u))o[4]^=2u;
    uint16_t y=s3k_be16(o+20);
    cpu_time(12,16,12,y<s3k_be16(o+46)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_2942C: move.w, addq.w, cmp.w, blo.s */
    if(y>=s3k_be16(o+46)) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_29440: jmp Sprite_OnScreen_Test */
    s3k_put16(o+20,(uint16_t)(y+4u));if(y>=s3k_be16(o+46))s3k_put16(o+16,0x7ff0);return range(m,object,1);
}
