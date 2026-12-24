/* Original Sky Sanctuary arrival: teleporter, player lift and Knuckles arrival. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_knux_zb.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void put(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
static uint32_t pointer(S3kMemory *m,uint32_t a){return (uint32_t)(int32_t)s3k_signed16(w(m,a));}
static uint16_t lift(S3kMemory *m,uint32_t a){
    cpu_time(12,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.l, jsr Gradual_SwingOffset */
    uint16_t offset=s3k_knux_zb_gradual_swing_offset(m,a,0x20000u,0x800u);
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: add.w, move.w */
    return (uint16_t)(offset+w(m,a+62u));}
S3kResult s3k_ssz_intro_call(S3kMemory *m,uint32_t code,uint32_t a,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x57c1eu||code==0x57cd2u||code==0x57d64u||code==0x57da2u||code==0x57dccu||code==0x57e34u;
    if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint32_t child;uint16_t counter;int found;
    if(code==0x57c1eu){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        TRY(s3k_allocate_object_after(m,a,&child,&counter,&found));
        cpu_time(found?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: beq.s */
        if(!found)cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
        if(!found)return S3K_OK;
        cpu_time(20,16,16,12,20,16,16,16,16,16,24,20,20,16,20,20,16,12,12,*R(0xfffffe11u)?10:8);/* TONGARA-EXTRAS: 68000 time: move.l to bne.s */
        if(!*R(0xfffffe11u))cpu_time(20);                                           /* TONGARA-EXTRAS: 68000 time: jsr CreateNewSprite4 */
        s3k_put32(R(a),0x57cd2u);put(m,a+20u,0x1000);put(m,a+56u,0xff00);put(m,a+60u,(uint16_t)child);
        s3k_put32(R(child),0x459b4u);*R(child+4u)=0x44;*R(child+6u)=0x80;*R(child+7u)=0x18;put(m,child+8u,0x80);put(m,child+10u,0xe35c);s3k_put32(R(child+12u),0x46b3cu);put(m,child+16u,w(m,a+16u));put(m,child+20u,w(m,a+20u));put(m,child+22u,2);put(m,child+68u,(uint16_t)(w(m,a+20u)-0x88u));*R(child+70u)=0x18;put(m,child+72u,(uint16_t)a);
        if(!*R(0xfffffe11u)){TRY(s3k_create_new_sprite4(m,&child,&counter,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found)cpu_time(20,16);                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
            if(found){s3k_put32(R(child),0x57e34u);put(m,child+44u,0x60);}}
        cpu_time(16,8,12,8,12,16,4,12,12,16);                                       /* TONGARA-EXTRAS: 68000 time: st to rts */
        *R(0xffffeed6u)=255;uint32_t player=S3K_RAM_PLAYER_1;put(m,player+20u,(uint16_t)(w(m,S3K_RAM_CAMERA_Y)+0x65u));*R(player+46u)=3;*R(player+32u)=0;*R(player+34u)=0;return S3K_OK;
    }
    if(code==0x57cd2u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_45866 */
        int palette_wait=*R(a+57u)!=0;TRY(s3k_teleporter_palette_flash(m,a));uint32_t player=S3K_RAM_PLAYER_1;counter=palette_wait?(uint16_t)code:w(m,a+58u);put(m,player+16u,w(m,a+16u));
        cpu_time(8,20,12,*R(a+45u)?10:12);                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, tst.b, bne.w */
        if(*R(a+45u))cpu_time(20,16,*R(a+45u)==1u?10:8);                            /* TONGARA-EXTRAS: 68000 time: subi.w, subq.b, beq.s */
        if(*R(a+45u)>1u)cpu_time(20);                                               /* TONGARA-EXTRAS: 68000 time: subi.w */
        if(*R(a+45u))cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if(*R(a+45u)){put(m,player+20u,(uint16_t)(w(m,player+20u)-8u));--*R(a+45u);if(*R(a+45u))put(m,S3K_RAM_CAMERA_Y,(uint16_t)(w(m,S3K_RAM_CAMERA_Y)-8u));return S3K_OK;}
        cpu_time(16,16,20,16,12,12,12,*R(0xfffffe11u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.b to beq.s */
        if(*R(0xfffffe11u))cpu_time(20,10);                                         /* TONGARA-EXTRAS: 68000 time: bset, bra.s */
        else cpu_time(12,w(m,S3K_RAM_PLAYER_MODE)?10:8);                            /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if(!*R(0xfffffe11u)&&!w(m,S3K_RAM_PLAYER_MODE))cpu_time(20);                /* TONGARA-EXTRAS: 68000 time: jsr CreateNewSprite4 */
        *R(player+46u)=1;*R(player+32u)=2;*R(player+42u)|=4;put(m,player+26u,0xffff);uint16_t y=w(m,player+20u);put(m,a+62u,y);
        if(*R(0xfffffe11u))*R(player+10u)|=128;
        else if(!w(m,S3K_RAM_PLAYER_MODE)){child=player;TRY(s3k_create_new_sprite4(m,&child,&counter,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found)cpu_time(20,20,12,16);                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w */
            if(found){s3k_put32(R(child),0x57dccu);put(m,child+16u,w(m,a+16u));put(m,child+62u,y);put(m,child+44u,12);}}
        cpu_time(16,12,16,20,16);                                                   /* TONGARA-EXTRAS: 68000 time: clr.b, movea.w, st, move.l, rts */
        *R(S3K_RAM_SCROLL_LOCK)=0;child=pointer(m,a+60u);*R(child+5u)=255;s3k_put32(R(a),0x57d64u);return S3K_OK;
    }
    if(code==0x57d64u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_45866 */
        TRY(s3k_teleporter_palette_flash(m,a));
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: lea */
        put(m,S3K_RAM_PLAYER_1+20u,lift(m,a));
        cpu_time(16,s3k_be32(R(a+46u))&0x80000000u?10:8);                           /* TONGARA-EXTRAS: 68000 time: tst.l, bmi.s */
        if(!(s3k_be32(R(a+46u))&0x80000000u))cpu_time(16,16,16,20);                 /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, clr.b, move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(s3k_be32(R(a+46u))&0x80000000u)return S3K_OK;
        *R(S3K_RAM_PLAYER_1+46u)=0;*R(S3K_RAM_PLAYER_1+32u)=0;*R(0xffffeed6u)=0;s3k_put32(R(a),0x57da2u);return S3K_OK;
    }
    if(code==0x57da2u){uint16_t y=w(m,S3K_RAM_CAMERA_Y);
        int at_max=y==w(m,S3K_RAM_CAMERA_MAX_Y);                                    /* TONGARA-EXTRAS: 68000 time */
        int gone=at_max&&!(w(m,a+58u)|*R(a+56u));(void)gone;                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,at_max?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bne.s */
        if(at_max) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,y==w(m,S3K_RAM_CAMERA_MIN_Y)?10:8);                         /* TONGARA-EXTRAS: 68000 time: cmp.w, beq.s */
            if(y!=w(m,S3K_RAM_CAMERA_MIN_Y)) cpu_time(12);                          /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(12,12,gone?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.w, or.b, bne.s */
        } /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite or sub_45866 */
        if(y==w(m,S3K_RAM_CAMERA_MAX_Y)){if(y!=w(m,S3K_RAM_CAMERA_MIN_Y))put(m,S3K_RAM_CAMERA_MIN_Y,y);if(!(w(m,a+58u)|*R(a+56u)))return s3k_delete_sprite(m,a);}return s3k_teleporter_palette_flash(m,a);}
    if(code==0x57dccu){
        uint32_t player=S3K_RAM_PLAYER_2;
        cpu_time(8,12,w(m,a+44u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: lea, tst.w, beq.s */
        if(w(m,a+44u))cpu_time(16,w(m,a+44u)!=1u?10:8);                             /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
        if(w(m,a+44u)>1u)cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
        if(w(m,a+44u)==1u)cpu_time(20,16,16,20,16);                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, bset, move.w */
        if(w(m,a+44u)){put(m,a+44u,(uint16_t)(w(m,a+44u)-1u));if(w(m,a+44u))return S3K_OK;put(m,player+16u,w(m,a+16u));*R(player+46u)=1;*R(player+32u)=2;*R(player+42u)|=4;put(m,player+26u,0xffff);}
        put(m,player+20u,lift(m,a));
        cpu_time(16,s3k_be32(R(a+46u))&0x80000000u?10:8);                           /* TONGARA-EXTRAS: 68000 time: tst.l, bmi.s */
        if(s3k_be32(R(a+46u))&0x80000000u)cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,16,16,16,12);                                              /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, clr.w, move.w, jmp Delete_Current_Sprite */
        if(s3k_be32(R(a+46u))&0x80000000u)return S3K_OK;
        *R(player+46u)=0;*R(player+32u)=0;put(m,0xfffff704u,0);put(m,0xfffff708u,6);return s3k_delete_sprite(m,a);
    }
    cpu_time(12,w(m,a+44u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(w(m,a+44u))cpu_time(16,w(m,a+44u)!=1u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
    if(w(m,a+44u)>1u)cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if(w(m,a+44u)==1u)cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
    if(w(m,a+44u)){put(m,a+44u,(uint16_t)(w(m,a+44u)-1u));if(w(m,a+44u))return S3K_OK;TRY(s3k_allocate_object_after(m,a,&child,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(!found)cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(20,16,16,12,16);                                              /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, move.w, move.w */
        if(!found)return S3K_OK;
        s3k_put32(R(child),0x61d4cu);put(m,child+16u,0x100);*R(child+44u)=0x2c;put(m,a+32u,(uint16_t)child);put(m,a+62u,0xc4e);}
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: movea.w */
    child=pointer(m,a+32u);put(m,child+20u,lift(m,a));
    cpu_time(16,s3k_be32(R(a+46u))&0x80000000u?10:8);                               /* TONGARA-EXTRAS: 68000 time: tst.l, bmi.s */
    if(s3k_be32(R(a+46u))&0x80000000u)cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(20,12);                                                           /* TONGARA-EXTRAS: 68000 time: bset, jmp Delete_Current_Sprite */
    if(s3k_be32(R(a+46u))&0x80000000u)return S3K_OK;
    *R(0xfffffab8u)|=1;return s3k_delete_sprite(m,a);
}

