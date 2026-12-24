/* Original IceCap intro controls, retaining distinct Sonic and Tails starts. */
#include "s3k_icz.h"
#include "s3k_amy.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(const uint8_t *p,unsigned off){return s3k_be16(p+off);}
static void put(uint8_t *p,unsigned off,uint16_t value){s3k_put16(p+off,value);}
S3kResult s3k_icz_snowboard_art(S3kMemory *m,uint32_t object,int sonic){
    if(!m)return S3K_BAD_ARGUMENT;
    if(sonic)cpu_time(8,12,12);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.l, lea */
    else cpu_time(8,12,12,10);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.l, lea, bra.s */
    cpu_time(4,12,12,RAM(m,object)[34]==RAM(m,object)[50]?10:8);                    /* TONGARA-EXTRAS: 68000 time: moveq, move.b, cmp.b, beq.s */
    if(RAM(m,object)[34]==RAM(m,object)[50])cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: rts */
    if(sonic&&dcrsdk_amy_snowboard(m,object))return S3K_OK;                         /* PLAY AS AMY: her snowboard frames */
    uint8_t *o=RAM(m,object);unsigned frame=o[34];if(frame==o[50])return S3K_OK;o[50]=(uint8_t)frame;
    uint32_t table=sonic?0x347f8au:0x348128u,art=sonic?0x345010u:0x347850u;
    uint16_t dest=sonic?0xd000u:0x6400u;const uint8_t *p;TRY(s3k_rom_slice(&m->rom,table+frame*2u,2,&p));
    table+=(uint32_t)s3k_signed16(s3k_be16(p));TRY(s3k_rom_slice(&m->rom,table,2,&p));uint16_t count=s3k_be16(p);table+=2;
    cpu_time(12,4,18,8,4,((uint16_t)(count-1u)&0x8000u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: move.b, add.w, adda.w, move.w, subq.w, bmi.s */
    if((uint16_t)(count-1u)&0x8000u)cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if((uint16_t)(count-1u)&0x8000u)return S3K_OK;
    for(unsigned i=0;i<count;i++,table+=2){TRY(s3k_rom_slice(&m->rom,table,2,&p));uint16_t entry=s3k_be16(p),words=(uint16_t)(((entry>>8)&0xf0u)+0x10u);int queued;
        cpu_time(4,8,4,22,8,8,8,18,8,4,4,4,20);                                     /* TONGARA-EXTRAS: 68000 time: moveq to jsr Add_To_DMA_Queue */
        TRY(s3k_dma_queue_add(m,art+((entry&0xfffu)<<5),dest,words,&queued));dest=(uint16_t)(dest+words*2u);
        cpu_time(i+1u<count?10:14);                                                 /* TONGARA-EXTRAS: 68000 time: dbf */
        if(i+1u==count)cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    }return S3K_OK;
}
static S3kResult draw(S3kMemory *m,uint32_t object){
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_3967C */
    TRY(s3k_icz_snowboard_art(m,object,0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,object);}
static void spin(uint8_t *o){o[36]--;
    cpu_time(16,(o[36]&128u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if(o[36]&128u)cpu_time(16,16,16,(uint8_t)(o[34]+1u)>=9u?8:10);                  /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, blo.s */
    if((o[36]&128u) && (uint8_t)(o[34]+1u)>=9u)cpu_time(16);                        /* TONGARA-EXTRAS: 68000 time: move.b */
    if(o[36]&128u){o[36]=1;o[34]++;if(o[34]>=9)o[34]=1;}}
S3kResult s3k_icz_intro_objects_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object),*p=RAM(m,S3K_RAM_PLAYER_1);*handled=1;
    switch(code){
    case 0x396e4u:case 0x39b66u:{int tails=code==0x39b66u;put(p,24,0x800);put(p,26,tails?0x480:0x280);put(p,28,0x800);p[42]|=6u;p[64]=0;p[30]=14;p[31]=7;p[32]=2;p[46]=3;
        *RAM(m,0xfffff7cau)=1;s3k_put16(RAM(m,0xfffff602u),0);s3k_put16(RAM(m,0xfffff604u),0);o[36]=30;
        if(!tails)cpu_time(8,16,16,16,20,16,16,16,16,20,16,16,16,16,16,16,24,16,16,16,16,16,16,16,16,20);/* TONGARA-EXTRAS: 68000 time: Obj_LevelIntroICZ1: lea to move.l */
        if(tails){s3k_put32(o,0x39bc4u);code=0x39bc4u;break;}
        p[34]=0;s3k_put32(o+12,0x348020u);put(o,10,0x320);put(o,8,0x80);o[7]=32;o[6]=32;o[4]=4;o[34]=8;put(o,16,0xc0);put(o,20,0x170);s3k_put32(o,0x39780u);code=0x39780u;break;}
    case 0x39780u:case 0x39796u:case 0x397d2u:case 0x3984eu:case 0x398a6u:case 0x39bc4u:case 0x39beeu:break;
    default:return s3k_icz_snowboard_rider_call(m,code,object,bus,user,handled);
    }
    switch(code){
    case 0x39780u:o[36]--;if(!o[36]){p[46]=0;s3k_put32(o,0x39796u);} /* original fallthrough */
        cpu_time(16,o[36]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
        if(!o[36])cpu_time(8,16,20);                                                /* TONGARA-EXTRAS: 68000 time: lea, move.b, move.l */
        /* fall through */
    case 0x39796u:
        cpu_time(16,16,8,16,w(p,16)<0xc0?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.w, lea, cmpi.w, blo.s */
        if(w(p,16)>=0xc0)cpu_time(16,16,16,20);                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.l */
        *RAM(m,0xfffff7cau)=1;s3k_put16(RAM(m,0xfffff602u),0);if(w(p,16)>=0xc0){put(o,26,0xfa00);put(p,24,0x400);put(p,26,0xf800);s3k_put32(o,0x397d2u);}return draw(m,object);
    case 0x397d2u:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, move.w */
        put(o,16,w(p,16));spin(o);
        cpu_time(16,w(p,16)<0x184?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(w(p,16)>=0x184){p[34]=0;p[46]=2;
            cpu_time(16,16,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.b, jsr AllocateObjectAfterCurrent */
            uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,object,&child,&counter,&found));
            cpu_time(found?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: bne.w */
            if(found)cpu_time(20,20,20,20,20);                                      /* TONGARA-EXTRAS: 68000 time: move.l, four move.w */
            if(found){uint8_t *c=RAM(m,child);s3k_put32(c,0x393eeu);put(c,16,w(p,16));put(c,20,w(p,20));put(c,24,w(p,24));put(c,26,w(p,26));}
            cpu_time(20,16);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, rts */
            s3k_put32(o,0x3984eu);return S3K_OK;}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(20,10);                                                            /* TONGARA-EXTRAS: 68000 time: addi.w, bra.w */
        put(o,26,(uint16_t)(w(o,26)+0x28u));return draw(m,object);
    case 0x3984eu:
        cpu_time(8,20,20,12,8,12,12,p[46]?10:8);                                    /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, move.w, andi.w, move.w, tst.b, bne.s */
        if(p[46])cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,20,20,16,16,16,16,16,10);                                  /* TONGARA-EXTRAS: 68000 time: move.b to bra.w */
        put(o,16,w(p,16));put(o,20,w(p,20));s3k_put16(RAM(m,0xfffff602u),(uint16_t)(s3k_be16(RAM(m,0xfffff604u))&0xf0f0u));if(p[46])return S3K_OK;*RAM(m,0xfffff7cau)=0;s3k_put32(o,0x398a6u);put(o,20,(uint16_t)(w(o,20)+20u));put(o,24,0xfe00);put(o,26,0xfc00);o[4]=0x84;o[34]=1;o[36]=1;return draw(m,object);
    case 0x398a6u:
        cpu_time(12,(o[4]&128u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
        if(!(o[4]&128u))cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        if(!(o[4]&128u))return s3k_delete_sprite(m,object);
        spin(o);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(20,10);                                                            /* TONGARA-EXTRAS: 68000 time: addi.w, bra.w */
        put(o,26,(uint16_t)(w(o,26)+0x28u));return draw(m,object);
    case 0x39bc4u:*RAM(m,0xfffff7cau)=1;s3k_put16(RAM(m,0xfffff602u),0);s3k_put16(RAM(m,0xfffff66au),0);o[36]--;if(o[36])return S3K_OK;p[46]=0;s3k_put32(o,0x39beeu); /* fall through */
    case 0x39beeu:*RAM(m,0xfffff7cau)=1;s3k_put16(RAM(m,0xfffff602u),0);if(w(p,16)<0x38f0)return S3K_OK;p[42]|=2u;put(p,24,0xfe00);put(p,26,0xfc00);p[32]=0x19;p[46]=0;*RAM(m,0xfffff7cau)=0;s3k_put16(RAM(m,S3K_RAM_SCREEN_SHAKE_FLAG),20);s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_Y),0xff00);s3k_put16(RAM(m,0xffffee10u),0xff00);s3k_put16(RAM(m,0xffffee20u),0xff00);TRY(s3k_play_sfx(m,0x5f,bus,user));return s3k_delete_sprite(m,object);
    default:return S3K_UNMAPPED;
    }
}
