/* Carnival Night stage logic, original lock-on source behaviour. */
#include "s3k_cnz.h"
#include "dcrsdk_extras.h"
#include "s3k_cnz_miniboss.h"
#include "s3k_cnz_endboss.h"
#include "s3k_endsign.h"
#include "s3k_badniks.h"
#define SYM(name) S3K_CNZE_##name
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do {S3kResult r=(e);if(r!=S3K_OK)return r;} while(0)
static uint32_t asr32(uint32_t v,unsigned n) {return (v>>n)|((v&0x80000000u)?(~0u<<(32u-n)):0u);}
static uint16_t word(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static void put(S3kMemory *m,uint32_t a,uint16_t v) {s3k_put16(RAM(m,a),v);}
/* sub_321E2 and all13 original motion selections. Rider control is separate. */
S3kResult s3k_cnz_cylinder_move(S3kMemory *m,uint32_t object) {
    if(!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);uint16_t selector=s3k_be16(o+58);
    if((selector&1u) || selector>24u)return S3K_UNMAPPED;
    unsigned mode=selector/2u;
    cpu_time(12,14,14);                                                             /* TONGARA-EXTRAS: 68000 time: sub_321E2: move.w, move.w, jmp */
    if(!mode) {
        uint16_t standing=o[42]&24u,old=s3k_be16(o+60),vy=s3k_be16(o+26),limit=s3k_be16(o+62);
        cpu_time(12,12,8,4,standing==old?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_32208: move.w, move.b, andi.b, cmp.w, beq.s */
        if(standing!=old) {
            cpu_time(12,4,standing<old?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, bcs.s */
            s3k_put16(o+60,standing);
            uint16_t speed=s3k_signed16(vy)<0?(uint16_t)(0u-vy):vy;
            uint16_t rise=(uint16_t)(s3k_be16(o+20)-s3k_be16(o+48)+64u);(void)rise; /* TONGARA-EXTRAS: 68000 time */
            if(standing>=old) { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,s3k_signed16(vy)<0?8:10);                               /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
                if(s3k_signed16(vy)<0) cpu_time(4);                                 /* TONGARA-EXTRAS: 68000 time: neg.w */
                cpu_time(8,speed>=0x200u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
                if(speed<0x200u) cpu_time(12,12,8,8,rise>=128u?10:8);               /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
            } /* TONGARA-EXTRAS: 68000 time */
            if(standing>=old && speed<0x200u && (uint16_t)(s3k_be16(o+20)-s3k_be16(o+48)+64u)<128u) {
                vy=(uint16_t)(vy+0x400u);
                cpu_time(20,12,12,s3k_signed16(limit)>s3k_signed16(vy)?10:8);       /* TONGARA-EXTRAS: 68000 time: addi.w, move.w, cmp.w, bgt.s */
                if(s3k_signed16(limit)<=s3k_signed16(vy)) cpu_time(12);             /* TONGARA-EXTRAS: 68000 time: move.w */
                if(s3k_signed16(limit)<=s3k_signed16(vy))vy=limit;
                s3k_put16(o+26,vy);
            }
        }
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_32254: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);unsigned held=0;
        cpu_time(4,16,(o[42]&8u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: moveq, btst, beq.s */
        if(o[42]&8u) cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16,(o[42]&16u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(o[42]&16u) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: or.b */
        if(o[42]&8u)held=*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL);
        if(o[42]&16u)held|=*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL);
        uint16_t delta=(uint16_t)(s3k_be16(o+20)-s3k_be16(o+48));vy=s3k_be16(o+26);
        cpu_time(12,12,!delta?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, beq.s */
        if(!delta) {
            uint16_t speed=s3k_signed16(vy)<0?(uint16_t)(0u-vy):vy;
            cpu_time(12,s3k_signed16(vy)<0?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_322DA: move.w, bpl.s */
            if(s3k_signed16(vy)<0) cpu_time(4);                                     /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(8,speed>=0x80u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if(speed<0x80u) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            if(speed<0x80u)s3k_put16(o+26,0);
        } else if(s3k_be16(o+20)<s3k_be16(o+48)) {
            cpu_time(8,12,12,s3k_signed16(limit)<=s3k_signed16(vy)?10:8);           /* TONGARA-EXTRAS: 68000 time: bcc.s, move.w, cmp.w, ble.s */
            if(s3k_signed16(limit)<=s3k_signed16(vy)) cpu_time(16);                 /* TONGARA-EXTRAS: 68000 time: rts */
            if(s3k_signed16(limit)<=s3k_signed16(vy))return S3K_OK;
            vy=(uint16_t)(vy+0x20u);
            cpu_time(20,12,s3k_signed16(vy)<0?10:8);                                /* TONGARA-EXTRAS: 68000 time: addi.w, tst.w, bmi.s */
            if(s3k_signed16(vy)<0) cpu_time(20,10,16);                              /* TONGARA-EXTRAS: 68000 time: addi.w, bra.s, rts */
            else { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(10,(held&2u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
                if(held&2u) cpu_time(20,10);                                        /* TONGARA-EXTRAS: 68000 time: addi.w, bra.s */
                cpu_time(10,16);                                                    /* TONGARA-EXTRAS: 68000 time: bra.s, rts */
            } /* TONGARA-EXTRAS: 68000 time */
            if(s3k_signed16(vy)<0)vy=(uint16_t)(vy+0x10u);
            else if(held&2u)vy=(uint16_t)(vy+0x20u);
            s3k_put16(o+26,vy);
        } else {
            uint16_t negative=(uint16_t)(0u-limit);
            cpu_time(10,12,4,12,s3k_signed16(negative)>=s3k_signed16(vy)?10:8);     /* TONGARA-EXTRAS: 68000 time: bcc.s, move.w, neg.w, cmp.w, bge.s */
            if(s3k_signed16(negative)>=s3k_signed16(vy)) cpu_time(16);              /* TONGARA-EXTRAS: 68000 time: rts */
            if(s3k_signed16(negative)>=s3k_signed16(vy))return S3K_OK;
            vy=(uint16_t)(vy-0x20u);
            cpu_time(20,12,s3k_signed16(vy)>=0?10:8);                               /* TONGARA-EXTRAS: 68000 time: subi.w, tst.w, bpl.s */
            if(s3k_signed16(vy)>=0) cpu_time(20,10,16);                             /* TONGARA-EXTRAS: 68000 time: subi.w, bra.s, rts */
            else { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(10,(held&1u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
                if(held&1u) cpu_time(20,10);                                        /* TONGARA-EXTRAS: 68000 time: subi.w, bra.s */
                cpu_time(10,16);                                                    /* TONGARA-EXTRAS: 68000 time: bra.s, rts */
            } /* TONGARA-EXTRAS: 68000 time */
            if(s3k_signed16(vy)>=0)vy=(uint16_t)(vy-0x10u);
            else if(held&1u)vy=(uint16_t)(vy-0x20u);
            s3k_put16(o+26,vy);
        }
        return S3K_OK;
    }
    uint16_t angle=s3k_be16(o+38),step=s3k_be16(o+70);int32_t sine,cosine;
    if(mode<=8u) {
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, jsr GetSineCosine */
        TRY(s3k_sine_cosine(&m->rom,o[38],&sine,&cosine));
        unsigned amplitude=(mode-1u)%4u,shift=amplitude==0?3u:amplitude==3?1u:2u;
        if(amplitude==0u) cpu_time(12);                                             /* TONGARA-EXTRAS: 68000 time: asr.w */
        if(amplitude==1u) cpu_time(10);                                             /* TONGARA-EXTRAS: 68000 time: asr.w */
        if(amplitude==2u) cpu_time(10,4,8,4);                                       /* TONGARA-EXTRAS: 68000 time: asr.w, move.w, asr.w, add.w */
        if(amplitude==3u) cpu_time(8);                                              /* TONGARA-EXTRAS: 68000 time: asr.w */
        cpu_time(12,12,12,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: add.w, move.w, move.w, add.w, rts */
        uint16_t offset=(uint16_t)asr32((uint32_t)sine,shift);
        if(amplitude==2u)offset=(uint16_t)(offset+(uint16_t)asr32((uint32_t)(int32_t)s3k_signed16(offset),1));
        unsigned axis=mode<=4u?16u:20u,base=mode<=4u?46u:48u;
        s3k_put16(o+axis,(uint16_t)(s3k_be16(o+base)+offset));s3k_put16(o+38,(uint16_t)(angle+step));
        return S3K_OK;
    }
    angle=(uint16_t)(angle+step);s3k_put16(o+38,angle);
    cpu_time(12,s3k_signed16(step)<0?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_323EC: move.w, bpl.s */
    cpu_time(16,12,8,o[38]>=128u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: add.w, move.b, cmpi.b, bhs.s */
    if(o[38]<128u) cpu_time(8,8,12,16,20);                                          /* TONGARA-EXTRAS: 68000 time: andi.b, addi.b, move.b, subq.b or addq.b, andi.b */
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    if(s3k_signed16(step)<0) cpu_time(12,8,10);                                     /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.b, bhs.s */
    if(o[38]<128u) {
        o[38]=(uint8_t)((o[38]&127u)+128u);
        o[68]=(uint8_t)((o[68]+(s3k_signed16(step)<0?255u:1u))&3u);
    }
    if(s3k_signed16(step)<0 && o[38]<128u)o[38]=128;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_32456: jsr GetSineCosine */
    TRY(s3k_sine_cosine(&m->rom,o[38],&sine,&cosine));
    uint16_t offset=(uint16_t)asr32((uint32_t)cosine,3),x=s3k_be16(o+46),y=s3k_be16(o+48);
    cpu_time(12,12,8,(o[68]&3u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: asr.w, move.b, andi.b, bne.s */
    if(!(o[68]&3u)) cpu_time(12,12,4,12,12,16);                                     /* TONGARA-EXTRAS: 68000 time: add.w, move.w, neg.w, add.w, move.w, rts */
    if(o[68]&3u) cpu_time(4,(o[68]&3u)!=1u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if((o[68]&3u)==1u) cpu_time(12,12,12,12,16);                                    /* TONGARA-EXTRAS: 68000 time: add.w, move.w, add.w, move.w, rts */
    if((o[68]&3u)>=2u) cpu_time(4,(o[68]&3u)==3u?10:8);                             /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if((o[68]&3u)==2u) cpu_time(4,12,12,12,12,16);                                  /* TONGARA-EXTRAS: 68000 time: neg.w, add.w, move.w, add.w, move.w, rts */
    if((o[68]&3u)==3u) cpu_time(4,12,12,4,12,12,16);                                /* TONGARA-EXTRAS: 68000 time: neg.w, add.w, move.w, neg.w, add.w, move.w, rts */
    switch(o[68]&3u) {
    case 0:x=(uint16_t)(x+offset);y=(uint16_t)(y-32u);break;
    case 1:y=(uint16_t)(y+offset);x=(uint16_t)(x+32u);break;
    case 2:x=(uint16_t)(x-offset);y=(uint16_t)(y+32u);break;
    default:y=(uint16_t)(y-offset);x=(uint16_t)(x-32u);break;
    }
    s3k_put16(o+16,x);s3k_put16(o+20,y);return S3K_OK;
}
/* CNZ1_BossLevelScroll / CNZ1_BossLevelScroll2. */
S3kResult s3k_cnz1_boss_scroll(S3kMemory *m,int advance) {
    if(!m)return S3K_BAD_ARGUMENT;
    if(advance) cpu_time(16,word(m,S3K_RAM_CAMERA_BG_Y_COPY)>=0x1e0u?8:10);         /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if(advance && word(m,S3K_RAM_CAMERA_BG_Y_COPY)>=0x1e0u) cpu_time(16);           /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(12,8,12,12,12,8,12,16);                                                /* TONGARA-EXTRAS: 68000 time: CNZ1_BossLevelScroll2: move.w to rts */
    if(advance && word(m,S3K_RAM_CAMERA_BG_Y_COPY)>=0x1e0u)
        put(m,0xffffeec2u,(uint16_t)(word(m,0xffffeec2u)+4u));
    put(m,S3K_RAM_CAMERA_BG_Y_COPY,(uint16_t)(word(m,S3K_RAM_CAMERA_Y_COPY)-0x100u+word(m,0xffffeedau)));
    put(m,S3K_RAM_CAMERA_BG_X_COPY,(uint16_t)(word(m,S3K_RAM_CAMERA_COPY)-0x2f80u));
    return S3K_OK;
}
/* CNZ1_ScrollToYStart uses unsigned word comparisons and only raises minY. */
S3kResult s3k_cnz1_scroll_to_y(S3kMemory *m,uint16_t target) {
    if(!m)return S3K_BAD_ARGUMENT;
    uint16_t y=word(m,S3K_RAM_CAMERA_Y);if(y>=target)y=target;
    cpu_time(12,4,word(m,S3K_RAM_CAMERA_Y)<target?10:8);                            /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.s */
    if(word(m,S3K_RAM_CAMERA_Y)>=target) cpu_time(6);                               /* TONGARA-EXTRAS: 68000 time: exg */
    cpu_time(12,y<=word(m,S3K_RAM_CAMERA_MIN_Y)?10:8);                              /* TONGARA-EXTRAS: 68000 time: cmp.w, bls.s */
    if(y>word(m,S3K_RAM_CAMERA_MIN_Y)) cpu_time(12);                                /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(y>word(m,S3K_RAM_CAMERA_MIN_Y))put(m,S3K_RAM_CAMERA_MIN_Y,y);
    return S3K_OK;
}
static S3kResult read_word(S3kMemory *m,uint32_t a,uint16_t *value);
/* CNZ1 full background family, including the original Act2 load/offset sequence. */
static S3kResult cnz1_background(S3kMemory *m,S3kTileDraw *draw,S3kVdp *v) {
    if(!m || !draw)return S3K_BAD_ARGUMENT;
    uint16_t phase=word(m,0xffffeec2u);
    if((phase&3u) || phase>24u)return S3K_UNMAPPED;
    if(phase==24u && word(m,0xffffeec6u) && word(m,S3K_RAM_PLAYER_MODE)!=3u && !v)return S3K_UNMAPPED;
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    if(!phase) cpu_time(16,word(m,S3K_RAM_CAMERA_X)<0x3000u?10:8);                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if(!phase && word(m,S3K_RAM_CAMERA_X)<0x3000u){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr CNZ1_Deform */
        TRY(s3k_cnz1_deform(m));
        cpu_time(8,8,4,4,18);                                                       /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jsr Draw_TileRow */
        TRY(s3k_draw_tile_row(m,draw,S3K_RAM_CAMERA_BG_Y_COPY,S3K_RAM_CAMERA_BG_Y_ROUNDED,0,32));
        cpu_time(8,8,10);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp ApplyDeformation */
        S3kDeformation state={0x520feu,S3K_RAM_HSCROLL_TABLE,0,0,0,0};return s3k_apply_deformation(m,&state);
    }
    if(phase==12u) cpu_time(8,18);                                                  /* TONGARA-EXTRAS: 68000 time: CNZ1BGE_AfterBoss: move.w, jsr CNZ1_ScrollToYStart */
    if(phase==12u && word(m,0xffffeec6u)){
        TRY(s3k_cnz1_scroll_to_y(m,0x1c0));
        cpu_time(12,10,16,16,16,16);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s, clr.w, move.w, move.w, addq.w */
        put(m,0xffffeec6u,0);put(m,S3K_RAM_DRAW_DELAYED_POSITION,0x2f0);put(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT,15);put(m,0xffffeec2u,16);phase=16;
    }
    if(phase==16u){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: CNZ1BGE_FGRefresh: move.w, jsr CNZ1_ScrollToYStart */
        TRY(s3k_cnz1_scroll_to_y(m,0x1c0));draw->plane=0xc000;uint16_t remaining;
        cpu_time(8,4,8,18);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, moveq, move.w, jsr Draw_PlaneVertSingleBottomUp */
        TRY(s3k_draw_plane_vert_single_bottom_up(m,draw,0,0x200,&remaining));
        cpu_time((remaining&0x8000u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: bmi.s */
        if(!(remaining&0x8000u)) cpu_time(8,18);                                    /* TONGARA-EXTRAS: 68000 time: move.w, jsr CNZ1_BossLevelScroll2 */
        if(!(remaining&0x8000u)){draw->plane=0xe000;TRY(s3k_cnz1_boss_scroll(m,0));
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr DrawBGAsYouMove */
            TRY(s3k_draw_bg_as_you_move(m,draw));
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr PlainDeformation */
            TRY(s3k_plain_deformation(m));
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Get_BGActualEffectiveDiff */
            return s3k_bg_actual_effective_diff(m);}
        cpu_time(12,8,12,4,12,8,12,4,4);                                            /* TONGARA-EXTRAS: 68000 time: movea.w to moveq */
        uint16_t source,destination,bg_width,fg_width;
        TRY(read_word(m,draw->layout+12u,&source));TRY(read_word(m,draw->layout+18u,&destination));TRY(read_word(m,draw->layout-8u,&bg_width));TRY(read_word(m,draw->layout-10u,&fg_width));
        uint32_t src=(uint32_t)(s3k_signed16(source)+4),dst=(uint32_t)(s3k_signed16(destination)+0x63);
        for(unsigned row=0;row<6u;row++){
            cpu_time(12,12,12,12,12,8,8,row<5u?10:14);                              /* TONGARA-EXTRAS: 68000 time: five move.b, adda.w, adda.w, dbf */
            for(unsigned col=0;col<5u;col++){uint8_t chunk;TRY(s3k_read8(m,src++,&chunk));TRY(s3k_write8(m,dst++,chunk));}
            src+=(uint32_t)s3k_signed16((uint16_t)(bg_width-5u));dst+=(uint32_t)s3k_signed16((uint16_t)(fg_width-5u));
        }
        cpu_time(16,16,8,16,16,16,16,18);                                           /* TONGARA-EXTRAS: 68000 time: clr.b, clr.w, move.w, four add.w, jsr Reset_TileOffsetPositionActual */
        RAM(m,S3K_RAM_BACKGROUND_COLLISION)[0]=0;put(m,0xffffeedau,0);
        const uint32_t positions[]={S3K_RAM_PLAYER_1+20u,S3K_RAM_PLAYER_2+20u,S3K_RAM_CAMERA_Y,S3K_RAM_CAMERA_Y_COPY};
        for(unsigned i=0;i<4u;i++)put(m,positions[i],(uint16_t)(word(m,positions[i])+0x1c0u));
        uint16_t x,y;TRY(s3k_reset_tile_position_actual(m,&x,&y));
        cpu_time(8,12,12,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: addi.w, and.w, move.w, move.w, addq.w */
        put(m,S3K_RAM_DRAW_DELAYED_POSITION,(uint16_t)((y+0xe0u)&word(m,S3K_RAM_CAMERA_Y_MASK)));put(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT,15);put(m,0xffffeec2u,20);phase=20;
    }
    if(phase==20u){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: CNZ1BGE_FGRefresh2: move.w, jsr CNZ1_ScrollToYStart */
        TRY(s3k_cnz1_scroll_to_y(m,0x380));draw->layout=S3K_RAM_LAYOUT_HEADER+8u;draw->plane=0xc000;uint16_t remaining;
        cpu_time(8,8,12,12,18);                                                     /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, move.w, jsr Draw_PlaneVertSingleBottomUp */
        TRY(s3k_draw_plane_vert_single_bottom_up(m,draw,word(m,S3K_RAM_CAMERA_COPY),word(m,S3K_RAM_CAMERA_Y_COPY),&remaining));draw->layout+=2u;draw->plane=0xe000;
        cpu_time((remaining&0x8000u)?10:8,8,8);                                     /* TONGARA-EXTRAS: 68000 time: bmi.s, addq.w, move.w */
        if(!(remaining&0x8000u)) cpu_time(18);                                      /* TONGARA-EXTRAS: 68000 time: jsr CNZ1_BossLevelScroll2 */
        if(!(remaining&0x8000u)){TRY(s3k_cnz1_boss_scroll(m,0));
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr DrawBGAsYouMove */
            TRY(s3k_draw_bg_as_you_move(m,draw));
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
            return s3k_plain_deformation(m);}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        uint32_t sign;uint16_t counter;int found;TRY(s3k_allocate_object(m,&sign,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found) cpu_time(20,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: addq.w */
        if(found){s3k_put32(RAM(m,sign),0x837b2);put(m,sign+16u,0x32c0);}put(m,0xffffeec2u,24);phase=24;
    }
    if(phase==24u){
        cpu_time(12,word(m,0xffffeec6u)?12:10);                                     /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
        if(word(m,0xffffeec6u)){
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: clr.w */
            cpu_movem_l(4,8);                                                       /* TONGARA-EXTRAS: 68000 time: movem.l */
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
            put(m,0xffffeec6u,0);TRY(s3k_load_plc(m,0x18,0));
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
            TRY(s3k_load_plc(m,0x19,0));put(m,S3K_RAM_ZONE_ACT,0x301);
            RAM(m,S3K_RAM_DYNAMIC_RESIZE_ROUTINE)[0]=0;RAM(m,S3K_RAM_OBJECT_LOAD_ROUTINE)[0]=0;RAM(m,S3K_RAM_RING_ROUTINE)[0]=0;RAM(m,S3K_RAM_BOSS_FLAG)[0]=0;m->ram[0xff97]=0;
            cpu_time(16,16,16,16,16,16,18);                                         /* TONGARA-EXTRAS: 68000 time: move.w, five clr.b, jsr Clear_Switches */
            TRY(s3k_clear_switches(m));
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Load_Level */
            TRY(s3k_load_level_data(m));
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr LoadSolids */
            TRY(s3k_load_solids(m));
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr CheckLevelForWater */
            TRY(s3k_check_level_for_water(m));
            cpu_time(16,word(m,S3K_RAM_PLAYER_MODE)==3u?10:8);                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
            if(word(m,S3K_RAM_PLAYER_MODE)!=3u) cpu_time(20);                       /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
            if(word(m,S3K_RAM_PLAYER_MODE)!=3u)TRY(s3k_vdp_control_write(v,0x8014));
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr LoadPalette_Immediate */
            TRY(s3k_load_palette(m,0x11,1));
            cpu_movem_l(4,12);                                                      /* TONGARA-EXTRAS: 68000 time: movem.l */
            cpu_time(20,8,8,16,16,16,16,18);                                        /* TONGARA-EXTRAS: 68000 time: bclr, move.w, move.w, four sub.w, jsr Offset_ObjectsDuringTransition */
            RAM(m,S3K_SETUP_DISABLE_WALL_GRAB)[0]&=127u;
            const uint32_t xs[]={S3K_RAM_PLAYER_1+16u,S3K_RAM_PLAYER_2+16u,S3K_RAM_CAMERA_X,S3K_RAM_CAMERA_COPY,S3K_RAM_CAMERA_MIN_X,S3K_RAM_CAMERA_MAX_X};
            const uint32_t ys[]={S3K_RAM_PLAYER_1+20u,S3K_RAM_PLAYER_2+20u,S3K_RAM_CAMERA_Y,S3K_RAM_CAMERA_Y_COPY,S3K_RAM_CAMERA_MIN_Y,S3K_RAM_CAMERA_MAX_Y};
            for(unsigned i=0;i<2u;i++){put(m,xs[i],(uint16_t)(word(m,xs[i])-0x3000u));put(m,ys[i],(uint16_t)(word(m,ys[i])+0x200u));}
            TRY(s3k_offset_objects_during_transition(m,0x3000,0xfe00));
            cpu_time(16,16,16,16,16,16,16,16,20,18);                                /* TONGARA-EXTRAS: 68000 time: eight sub.w, move.w, jsr Reset_TileOffsetPositionActual */
            for(unsigned i=2;i<6u;i++){put(m,xs[i],(uint16_t)(word(m,xs[i])-0x3000u));put(m,ys[i],(uint16_t)(word(m,ys[i])+0x200u));}
            put(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS,word(m,S3K_RAM_CAMERA_MAX_Y));uint16_t x,y;TRY(s3k_reset_tile_position_actual(m,&x,&y));
            cpu_time(16,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, clr.w */
            put(m,S3K_RAM_DRAW_DELAYED_POSITION,0x2f0);put(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT,15);put(m,0xffffeec2u,0);
        }
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr CNZ1_BossLevelScroll2 */
        TRY(s3k_cnz1_boss_scroll(m,0));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr DrawBGAsYouMove */
        TRY(s3k_draw_bg_as_you_move(m,draw));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
        return s3k_plain_deformation(m);
    }
    if(!phase){
        cpu_time(16,word(m,S3K_RAM_CAMERA_Y)<0x54cu?10:8);                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(word(m,S3K_RAM_CAMERA_Y)>=0x54cu){
            cpu_time(8,16,16,16,16,18);                                             /* TONGARA-EXTRAS: 68000 time: move.w, four sub.w, jsr Reset_TileOffsetPositionActual */
            const uint32_t positions[]={S3K_RAM_PLAYER_1+20u,S3K_RAM_PLAYER_2+20u,S3K_RAM_CAMERA_Y,S3K_RAM_CAMERA_Y_COPY};
            for(unsigned i=0;i<4u;i++)put(m,positions[i],(uint16_t)(word(m,positions[i])-0x700u));
            uint16_t x,y;TRY(s3k_reset_tile_position_actual(m,&x,&y));
        }
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr CNZ1_BossLevelScroll */
        TRY(s3k_cnz1_boss_scroll(m,1));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
        uint16_t x,y;TRY(s3k_reset_tile_position_eff(m,&x,&y));uint32_t palette=0x6e370;
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr PalLoad_Line1 */
        TRY(s3k_pal_load_line1(m,&palette));
        cpu_time(8,12,20,16,10);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bset, addq.w, bra.s */
        put(m,S3K_RAM_CAMERA_MIN_Y,0x1c0);RAM(m,S3K_SETUP_DISABLE_WALL_GRAB)[0]|=128u;
        put(m,0xffffeec2u,(uint16_t)(word(m,0xffffeec2u)+4u));
    } else {
        if(phase!=12u) cpu_time(8,18);                                              /* TONGARA-EXTRAS: 68000 time: move.w, jsr CNZ1_ScrollToYStart */
        TRY(s3k_cnz1_scroll_to_y(m,0x1c0));
        if(phase==12u) cpu_time(12,8);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr CNZ1_BossLevelScroll or CNZ1_BossLevelScroll2 */
        TRY(s3k_cnz1_boss_scroll(m,phase==4u));
    }
    if(phase==8u){
        cpu_time(8,8,8,4,18);                                                       /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, moveq, jsr Draw_TileColumn */
        TRY(s3k_draw_tile_column(m,draw,S3K_RAM_CAMERA_BG_X_COPY,S3K_RAM_CAMERA_BG_X_ROUNDED,0x200,16));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
        return s3k_plain_deformation(m);
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr DrawBGAsYouMove */
    TRY(s3k_draw_bg_as_you_move(m,draw));
    cpu_time(phase==12u?18:10);                                                     /* TONGARA-EXTRAS: 68000 time: jsr or jmp PlainDeformation */
    TRY(s3k_plain_deformation(m));
    if(phase==12u) cpu_time(10);                                                    /* TONGARA-EXTRAS: 68000 time: jmp Get_BGActualEffectiveDiff */
    return phase==12u?s3k_bg_actual_effective_diff(m):S3K_OK;
}
S3kResult s3k_cnz1_background_event(S3kMemory *m,S3kTileDraw *draw) {return cnz1_background(m,draw,NULL);}
S3kResult s3k_cnz1_background_event_vdp(S3kVdp *v,S3kTileDraw *draw) {if(!v)return S3K_BAD_ARGUMENT;return cnz1_background(v->memory,draw,v);}
static S3kResult read_word(S3kMemory *m,uint32_t a,uint16_t *value) {
    uint8_t hi,lo;TRY(s3k_read8(m,a,&hi));TRY(s3k_read8(m,a+1u,&lo));*value=(uint16_t)((uint16_t)hi<<8|lo);return S3K_OK;
}
/* Refresh_PlaneScreenDirect's15 immediate rows, preserving the draw cursor. */
static S3kResult refresh_screen(S3kVdp *v,const S3kTileDraw *draw) {
    uint16_t x=word(v->memory,S3K_RAM_CAMERA_COPY),y=word(v->memory,S3K_RAM_CAMERA_Y_COPY);
    cpu_time(4,12,12,16);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.w, move.w, move #$2700,sr */
    cpu_mask(1);                                                                    /* TONGARA-EXTRAS: interrupts masked (the V-int waits, taken at the next Wait_VSync) */
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
    for(unsigned row=0;row<15u;row++) {
        cpu_movem_l(5,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Setup_TileRowDraw */
        S3kTileDraw current=*draw;TRY(s3k_setup_tile_row_draw(v->memory,&current,x,y,21));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr VInt_DrawLevel */
        TRY(s3k_vint_draw_level(v));y=(uint16_t)(y+16u);
        cpu_movem_l(5,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(8,row<14u?10:14);                                                  /* TONGARA-EXTRAS: 68000 time: addi.w, dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move #$2300,sr */
    cpu_mask(0);                                                                    /* TONGARA-EXTRAS: interrupts unmasked */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* CNZ1_ScreenEvent: deferred arena removal, VRAM packets and remaining rows. */
S3kResult s3k_cnz1_screen_event(S3kVdp *v,S3kTileDraw *draw) {
    if(!v || !v->memory || !draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    cpu_time(12,word(m,0xffffeed8u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(word(m,0xffffeed8u)) cpu_time(16,10);                                        /* TONGARA-EXTRAS: 68000 time: clr.w, jmp Refresh_PlaneScreenDirect */
    if(word(m,0xffffeed8u)) {put(m,0xffffeed8u,0);return refresh_screen(v,draw);}
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr DrawTilesAsYouMove */
    TRY(s3k_draw_tiles_as_you_move(m,draw));
    cpu_time(8,12,s3k_be32(RAM(m,0xffffeed2u))?12:10);                              /* TONGARA-EXTRAS: 68000 time: lea, tst.l, beq.w */
    if(!s3k_be32(RAM(m,0xffffeed2u))) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if(!s3k_be32(RAM(m,0xffffeed2u)))return S3K_OK;
    cpu_time(8,8,24,4,4,12,4,14,4,16,12,14,4,4,14,20,8,8,4,4,4,20,24);              /* TONGARA-EXTRAS: 68000 time: move.w to clr.l */
    cpu_time(10,8,14,8,4,4,4,8,12,12,12,12,12,8,8,12,12,12,12,12,12);               /* TONGARA-EXTRAS: 68000 time: asr.w to clr.w */
    cpu_time(12,8,4,16,4);                                                          /* TONGARA-EXTRAS: 68000 time: movea.w, lea, moveq, clr.w, moveq */
    uint16_t x=word(m,0xffffeed2u),y=word(m,0xffffeed4u);s3k_put32(RAM(m,0xffffeed2u),0);
    uint16_t row=(uint16_t)asr32((uint32_t)s3k_signed16(y),5)&word(m,S3K_RAM_LAYOUT_ROW_MASK),pointer;
    TRY(read_word(m,draw->layout+row,&pointer));
    int32_t column=s3k_signed16((uint16_t)asr32((uint32_t)s3k_signed16(x),7));
    uint8_t chunk;TRY(s3k_read8(m,(uint32_t)(s3k_signed16(pointer)+column),&chunk));
    uint16_t offset=(uint16_t)((uint16_t)chunk<<7);
    offset=(uint16_t)(offset+((uint16_t)asr32((uint32_t)s3k_signed16(x),3)&12u)+(y&96u));
    s3k_put32(RAM(m,offset),0);s3k_put32(RAM(m,(uint16_t)(offset+16u)),0);
    uint16_t command=(uint16_t)(((uint16_t)asr32((uint32_t)s3k_signed16(x),2)&120u)|((y<<4)&0xe00u));
    command=(uint16_t)(command+draw->plane);
    for(unsigned line=0;line<2u;line++) {
        put(m,draw->buffer,command);put(m,draw->buffer+2u,1);
        for(unsigned i=0;i<4u;i++)s3k_put32(RAM(m,draw->buffer+4u+4u*i),0);
        draw->buffer+=20u;command=(uint16_t)(command+0x100u);
    }
    put(m,draw->buffer,0);TRY(read_word(m,draw->layout+24u,&pointer));
    uint32_t arena=(uint32_t)(s3k_signed16(pointer)+100);put(m,0xffffeed6u,0);
    for(unsigned line=0;line<4u;line++) {
        cpu_time(4,4);                                                              /* TONGARA-EXTRAS: 68000 time: lea, moveq */
        for(unsigned cell=0;cell<3u;cell++) {
            TRY(s3k_read8(m,arena+cell,&chunk));uint32_t at=((uint32_t)chunk<<7)+32u*line;
            unsigned hit=4;for(unsigned part=0;part<4u && hit==4u;part++)if(s3k_be32(RAM(m,at+4u*part)))hit=part;
            cpu_time(4,4,8,20,4,4);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, clr.w, move.b, lsl.w, add.w, movea.l */
            for(unsigned part=0;part<4u && part<=hit;part++) cpu_time(12,part==hit?10:8);/* TONGARA-EXTRAS: 68000 time: tst.l, bne.s */
            cpu_time(hit<4u?16:cell<2u?10:14);                                      /* TONGARA-EXTRAS: 68000 time: rts or dbf */
            for(unsigned part=0;part<4u;part++)if(s3k_be32(RAM(m,at+4u*part)))return S3K_OK;
        }
        cpu_time(8,20,line<3u?10:14);                                               /* TONGARA-EXTRAS: 68000 time: addi.w, addi.w, dbf */
        put(m,0xffffeed6u,(uint16_t)(word(m,0xffffeed6u)+32u));
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* CNZ2_ScreenEvent: Sonic/Tails normal route and transition refresh.
 * The distinct Knuckles teleporter route remains an explicit untranslated gate. */
S3kResult s3k_cnz2_screen_event(S3kVdp *v,S3kTileDraw *draw) {
    if(!v || !v->memory || !draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t phase=word(m,0xffffeec0u);
    if(word(m,S3K_RAM_PLAYER_MODE)==3u || (phase!=0 && phase!=8))return S3K_UNMAPPED;
    put(m,S3K_RAM_CAMERA_Y_COPY,(uint16_t)(word(m,S3K_RAM_CAMERA_Y_COPY)+word(m,S3K_SETUP_SCREEN_SHAKE_OFFSET)));
    uint16_t x=word(m,S3K_RAM_PLAYER_1+16u);
    int same_min=word(m,S3K_RAM_CAMERA_MIN_Y)==(x<0x940u?0x580u:0u);                /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,16,16,x>=0x4600u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.w, add.w, cmpi.w, bhs.s */
    if(x<0x4600u) cpu_time(4,16,x>=0x940u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, bhs.s */
    if(x<0x940u) cpu_time(8);                                                       /* TONGARA-EXTRAS: 68000 time: move.w */
    if(x<0x4600u) cpu_time(12,same_min?10:8);                                       /* TONGARA-EXTRAS: 68000 time: cmp.w, beq.s */
    if(x<0x4600u && !same_min) cpu_time(12);                                        /* TONGARA-EXTRAS: 68000 time: move.w */
    if(x<0x4600u)put(m,S3K_RAM_CAMERA_MIN_Y,x<0x940u?0x580u:0);
    cpu_time(12,word(m,0xffffeed8u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(word(m,0xffffeed8u)) cpu_time(16,10);                                        /* TONGARA-EXTRAS: 68000 time: clr.w, jmp Refresh_PlaneScreenDirect */
    if(word(m,0xffffeed8u)){put(m,0xffffeed8u,0);return refresh_screen(v,draw);}
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    if(!phase) cpu_time(16,8,16,10);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s, move.w, bra.w */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: CNZ2SE_Normal: jmp DrawTilesAsYouMove */
    if(!phase)put(m,0xffffeec0u,8);
    return s3k_draw_tiles_as_you_move(m,draw);
}
/* AnimateTiles_CNZ: rotating patterned art, then the original AniPLC list. */
S3kResult s3k_cnz_animate_tiles(S3kMemory *m,uint32_t scripts) {
    if(!m)return S3K_BAD_ARGUMENT;
    uint16_t shift=(uint16_t)(word(m,0xffffeee2u)-word(m,S3K_RAM_CAMERA_BG_X_COPY))&63u;
    uint8_t *cached=RAM(m,S3K_RAM_ANIM_COUNTERS+1u);
    cpu_time(8,4,12,12,8,12,*cached!=(uint8_t)shift?8:10);                          /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.w, sub.w, andi.w, cmp.b, beq.s */
    if(*cached!=(uint8_t)shift) {
        *cached=(uint8_t)shift;
        uint32_t fraction=(uint32_t)(shift&7u)<<10;
        uint16_t offset=(uint16_t)((shift&56u)<<4),destination=0x6100;
        const uint8_t *lengths;TRY(s3k_rom_slice(&m->rom,0x27c9cu+((shift&56u)>>1),4,&lengths));
        uint16_t first=s3k_be16(lengths),second=s3k_be16(lengths+2);int queued;
        cpu_time(12,4,8,18,4,8,4,14,4,8,12,12,8,8,4,8,4,4,20);                      /* TONGARA-EXTRAS: 68000 time: move.b to jsr Add_To_DMA_Queue */
        TRY(s3k_dma_queue_add(m,0x2b5b80u+fraction+offset,destination,first,&queued));
        cpu_time(4,8,4,8,second?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.l, add.l, move.w, move.w, beq.s */
        if(second) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: jsr Add_To_DMA_Queue */
        destination=(uint16_t)(destination+2u*first);
        if(second)TRY(s3k_dma_queue_add(m,0x2b5b80u+fraction,destination,second,&queued));
    }
    cpu_time(8,10);                                                                 /* TONGARA-EXTRAS: 68000 time: addq.w, bra.w */
    return s3k_animate_tiles_scripts(m,scripts,S3K_RAM_ANIM_COUNTERS+2u);
}
/* CNZ1_Deform: keep the staged signed shifts and original word wrap. */
S3kResult s3k_cnz1_deform(S3kMemory *m) {
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(12,12,4,4,4,16,4,10,8,12,8,4,4,12);                                    /* TONGARA-EXTRAS: 68000 time: move.w to move.w */
    cpu_time(12,4,4,10,4,14,8,4,8,4,8,4,12,8,4,8,8,4,12);                           /* TONGARA-EXTRAS: 68000 time: move.w to move.w */
    cpu_time(4,8,4,8,4,8,8,4,8,4,8,10,8,4,8,16);                                    /* TONGARA-EXTRAS: 68000 time: swap to rts */
    uint16_t shake=word(m,0xffffeeceu);
    uint32_t position=asr32((uint32_t)(uint16_t)(word(m,S3K_RAM_CAMERA_Y_COPY)-shake)<<16,4);
    uint32_t step=asr32(position,1);position+=step;step=asr32(step,2);position+=step;
    put(m,S3K_RAM_CAMERA_BG_Y_COPY,(uint16_t)((position>>16)+shake));
    position=asr32((uint32_t)word(m,S3K_RAM_CAMERA_COPY)<<16,1);step=asr32(position,3);
    put(m,S3K_RAM_HSCROLL_TABLE+8u,(uint16_t)(position>>16));
    position-=step;put(m,S3K_RAM_CAMERA_BG_X_COPY,(uint16_t)(position>>16));
    put(m,S3K_RAM_HSCROLL_TABLE+6u,(uint16_t)(position>>16));
    position-=step;position-=step;put(m,0xffffeee2u,(uint16_t)(position>>16));
    position-=step;put(m,S3K_RAM_HSCROLL_TABLE+4u,(uint16_t)(position>>16));
    position-=step;position-=step;put(m,S3K_RAM_HSCROLL_TABLE+2u,(uint16_t)(position>>16));
    position-=step;step=asr32(step,1);position-=step;
    put(m,S3K_RAM_HSCROLL_TABLE,(uint16_t)(position>>16));return S3K_OK;
}
/* CNZ1_ScreenInit / CNZ2_ScreenInit. */
S3kResult s3k_cnz_screen_init(S3kVdp *v,const S3kTileDraw *draw) {
    if(!v || !v->memory || !draw)return S3K_BAD_ARGUMENT;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionActual */
    uint16_t x,y;TRY(s3k_reset_tile_position_actual(v->memory,&x,&y));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);
}
/* CNZ1_BackgroundInit / CNZ2_BackgroundInit. */
S3kResult s3k_cnz_background_init(S3kVdp *v,const S3kTileDraw *draw,int act2) {
    if(!v || !v->memory || !draw)return S3K_BAD_ARGUMENT;
    if(act2) cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr CNZ1_Deform */
    S3kMemory *m=v->memory;if(act2)put(m,0xffffeec2u,8);
    TRY(s3k_cnz1_deform(m));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    uint16_t x,y;TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Refresh_PlaneFull */
    TRY(s3k_refresh_plane_full(v,draw,0,y)); /* MOVEQ0,d1 clears horizontal draw offset. */
    cpu_time(8,8,10);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp ApplyDeformation */
    S3kDeformation state={0x520feu,S3K_RAM_HSCROLL_TABLE,0,0,0,0};
    return s3k_apply_deformation(m,&state);
}
/* CNZ2_BackgroundEvent: complete the Act1 carry-over redraw, then deform normally. */
S3kResult s3k_cnz2_background_event(S3kMemory *m,S3kTileDraw *draw) {
    if(!m || !draw)return S3K_BAD_ARGUMENT;
    uint16_t phase=word(m,0xffffeec2u),remaining;
    if(phase!=0 && phase!=4 && phase!=8)return S3K_UNMAPPED;
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    if(phase) cpu_time(18);                                                         /* TONGARA-EXTRAS: 68000 time: jsr CNZ1_Deform */
    if(!phase) {
        cpu_time(4,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.w, jsr Draw_PlaneVertSingleBottomUp */
        TRY(s3k_draw_plane_vert_single_bottom_up(m,draw,0,0x200,&remaining));
        cpu_time((remaining&0x8000u)?12:10);                                        /* TONGARA-EXTRAS: 68000 time: bpl.w PlainDeformation */
        if(!(remaining&0x8000u))return s3k_plain_deformation(m);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr CNZ1_Deform */
        TRY(s3k_cnz1_deform(m));uint16_t x,y;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
        TRY(s3k_reset_tile_position_eff(m,&x,&y));
        cpu_time(8,12,12,16,16,10);                                                 /* TONGARA-EXTRAS: 68000 time: addi.w, and.w, move.w, move.w, addq.w, bra.s */
        put(m,S3K_RAM_DRAW_DELAYED_POSITION,(uint16_t)((y+0xe0u)&word(m,S3K_RAM_CAMERA_Y_MASK)));
        put(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT,15);put(m,0xffffeec2u,4);
    } else TRY(s3k_cnz1_deform(m));
    if(phase!=8) {
        cpu_time(4,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: moveq, move.w, jsr Draw_PlaneVertSingleBottomUp */
        TRY(s3k_draw_plane_vert_single_bottom_up(m,draw,0,word(m,S3K_RAM_CAMERA_BG_Y_COPY),&remaining));
        cpu_time((remaining&0x8000u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if(remaining&0x8000u) cpu_time(16,10);                                      /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
        if(remaining&0x8000u)put(m,0xffffeec2u,8);
    }
    cpu_time(8,8,4,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jsr Draw_TileRow */
    TRY(s3k_draw_tile_row(m,draw,S3K_RAM_CAMERA_BG_Y_COPY,S3K_RAM_CAMERA_BG_Y_ROUNDED,0,32));
    cpu_time(8,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr ApplyDeformation */
    S3kDeformation state={0x520feu,S3K_RAM_HSCROLL_TABLE,0,0,0,0};
    TRY(s3k_apply_deformation(m,&state));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp ShakeScreen_Setup */
    return s3k_shake_screen_setup(m);
}
static uint32_t random_number(S3kMemory *m) {
    uint32_t seed=s3k_be32(RAM(m,S3K_RAM_RNG_SEED)),value=s3k_random_number(&seed);
    s3k_put32(RAM(m,S3K_RAM_RNG_SEED),seed);return value;
}
/* sub_3181E: failed allocations preserve the subtype cursor. */
static S3kResult balloon_bubble(S3kMemory *m,uint32_t object,uint32_t *target,uint32_t *cursor) {
    cpu_time(18,20);                                                                /* TONGARA-EXTRAS: 68000 time: bsr.s sub_3181E, jsr AllocateObject */
    uint16_t counter;int found;TRY(s3k_allocate_object(m,target,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(!found) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if(!found)return S3K_OK;
    cpu_time(20,20,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, jsr Random_Number */
    s3k_put32(RAM(m,*target),0x2f938u);
    uint16_t offset=(uint16_t)((random_number(m)&15u)-8u);
    cpu_time(4,8,4,16,20,8,4,16,16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.w to move.b, rts */
    put(m,*target+16u,(uint16_t)(word(m,object+16u)+offset));
    put(m,*target+20u,(uint16_t)(word(m,object+20u)+offset));
    const uint8_t *data;TRY(s3k_rom_slice(&m->rom,*cursor,1,&data));
    *RAM(m,*target+44u)=*data;(*cursor)++;return S3K_OK;
}
/* sub_317AE. Underwater spawning overwrites a1; the following positioning
 * belongs to the last allocator result, as in the original FixBugs=0 code. */
static S3kResult balloon_pop(S3kMemory *m,uint32_t object,uint32_t player,S3kZ80Bus bus,void *user) {
    uint8_t *o=RAM(m,object),*p=RAM(m,player);
    cpu_time(16,20,20,20,16,16,20,12,(o[44]&128u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: move.w to tst.b, bpl.s */
    put(m,player+26u,0xf900);p[42]=(uint8_t)((p[42]|2u)&~(0x20u|0x10u));p[64]=0;p[46]=0;o[32]|=1u;
    if(o[44]&128u) {
        cpu_time(16,12,*RAM(m,S3K_RAM_WATER_FLAG)?8:10);                            /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, beq.s */
        if(*RAM(m,S3K_RAM_WATER_FLAG)) cpu_time(12,o[52]?10:8);                     /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(*RAM(m,S3K_RAM_WATER_FLAG) && !o[52]) cpu_time(12);                      /* TONGARA-EXTRAS: 68000 time: lea */
        put(m,player+26u,0xfc80);
        if(*RAM(m,S3K_RAM_WATER_FLAG) && !o[52]) {
            uint32_t target=player,cursor=0x3185au;
            for(unsigned i=0;i<4u;i++)TRY(balloon_bubble(m,object,&target,&cursor));
            cpu_time(20,20);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
            put(m,target+16u,word(m,object+16u));put(m,target+20u,word(m,object+20u));
        }
    }
    int played=o[52]!=0;                                                            /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,played?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(!played) cpu_time(4,20);                                                     /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if(!o[52]) {TRY(s3k_play_sfx(m,0x77,bus,user));o[52]=1;}
    if(!played) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static S3kResult balloon(S3kMemory *m,uint32_t object,int initialize,S3kZ80Bus bus,void *user) {
    if(!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    if(initialize) {
        cpu_time(24,16,20,16,16,16,16,20,12,4,8,12,20);                             /* TONGARA-EXTRAS: 68000 time: move.l to jsr Random_Number */
        s3k_put32(o+12,0x230502u);s3k_put16(o+10,0x351);o[4]|=4;s3k_put16(o+8,0x280);
        o[7]=16;o[6]=32;o[40]=0xd7;s3k_put16(o+50,s3k_be16(o+20));
        o[32]=(uint8_t)((o[44]*2u)&14u);o[38]=(uint8_t)random_number(m);s3k_put32(o,0x31754u);
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.l */
    }
    cpu_time(12,o[41]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(o[41]) {
        cpu_time(8,20,(o[41]&1u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: lea, bclr, beq.s */
        if(o[41]&1u) cpu_time(18);                                                  /* TONGARA-EXTRAS: 68000 time: bsr.s sub_317AE */
        unsigned first=o[41]&1u;o[41]&=254u;if(first)TRY(balloon_pop(m,object,S3K_RAM_PLAYER_1,bus,user));
        cpu_time(8,20,(o[41]&2u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: lea, bclr, beq.s */
        if(o[41]&2u) cpu_time(18);                                                  /* TONGARA-EXTRAS: 68000 time: bsr.s sub_317AE */
        unsigned second=o[41]&2u;o[41]&=253u;if(second)TRY(balloon_pop(m,object,S3K_RAM_PLAYER_2,bus,user));
    }
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
    TRY(s3k_animate_sprite(&m->rom,(S3kObject *)(void *)o,0x3185eu,0));
    const uint8_t *bug;TRY(s3k_rom_slice(&m->rom,5,1,&bug)); /* TST.B routine, not routine(a0). */
    cpu_time(12,*bug?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: tst.b abs.w, beq.s */
    if(*bug) cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(4,12,16,20);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addq.b, jsr GetSineCosine */
    if(*bug)s3k_put16(o+16,0x7f00);
    unsigned angle=o[38];o[38]++;int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,(uint16_t)angle,&sine,&cosine));
    cpu_time(16,12,12,12);                                                          /* TONGARA-EXTRAS: 68000 time: asr.w, add.w, move.w, jmp Sprite_CheckDeleteTouch3 */
    int32_t offset=sine>=0?sine/32:-(((-sine)+31)/32);
    s3k_put16(o+20,(uint16_t)(s3k_be16(o+50)+(uint16_t)offset));
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    return s3k_sprite_check_delete_touch3(m,object);                                /* TONGARA-EXTRAS: 68000 time: the same work, costed in the original's order */
#else
    uint16_t relative=(uint16_t)((s3k_be16(o+16)&0xff80u)-word(m,S3K_RAM_CAMERA_X_COARSE_BACK));
    if(relative<=0x280u)TRY(s3k_add_sprite_to_collision_list(m,object));
    return s3k_sprite_onscreen_test(m,object);
#endif
}
/* sub_324C0, including the packed distance/depth word used by MULS. */
static S3kResult cylinder_rider(S3kMemory *m,uint32_t object,uint32_t player,unsigned index,uint16_t controls) {
    uint8_t *o=RAM(m,object),*p=RAM(m,player),*state=o+50u+4u*index;unsigned bit=8u<<index;
    cpu_time(8,state[0]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: sub_324C0: move.b, bne.s */
    if(!state[0]) {
        cpu_time(12,(o[42]&bit)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(!(o[42]&bit)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(o[42]&bit))return S3K_OK;
        uint16_t delta=(uint16_t)(s3k_be16(p+16)-s3k_be16(o+16));state[1]=0;
        cpu_time(16,12,12,(delta&0x8000u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.w, sub.w, bpl.s */
        if(delta&0x8000u) cpu_time(4,16);                                           /* TONGARA-EXTRAS: 68000 time: neg.w, move.b */
        if(delta&0x8000u){delta=(uint16_t)(0u-delta);state[1]=128;}
        state[2]=(uint8_t)delta;
        for(unsigned i=24;i<=28;i+=2)s3k_put16(p+i,0);
        cpu_time(12,16,16,16,16,20,20,20,20,20,20,16,16,12,10);                     /* TONGARA-EXTRAS: 68000 time: move.b to bra.w loc_3260A */
        p[46]=3;p[30]=p[68];p[31]=p[69];p[42]&=(uint8_t)~(4u|2u|16u|32u);p[64]=0;p[32]=0;state[0]=1;
#if DCRSDK_FIX_STUCK_SPIN_DASH
        /* TONGARA-EXTRAS: BUG FIXES: SOZ SAND / CNZ BARREL. The barrel leaves a spin dash being
         * charged going, so its dust stays and the player dashes off once let go. */
        if(dcrsdk_feature(m,DCRSDK_FEATURE_FIX_STUCK_SPIN_DASH))p[61]=0;
#endif
    } else {
        cpu_time(12,!(p[4]&128u)?10:12);                                            /* TONGARA-EXTRAS: 68000 time: loc_32538: tst.b, bpl.w */
        if(p[4]&128u) cpu_time(16,p[5]>=4u?10:12);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
        if(!(p[4]&128u) || p[5]>=4u) cpu_time(20,16,16,12,16);                      /* TONGARA-EXTRAS: 68000 time: loc_325F2: bset, move.w, move.b, move.b, rts */
        if(!(p[4]&128u) || p[5]>=4u) {
            p[42]|=2u;s3k_put16(p+8,0x100);p[46]=0;state[0]=0;return S3K_OK;
        }
        cpu_time(12,(o[42]&bit)?12:10);                                             /* TONGARA-EXTRAS: 68000 time: btst, beq.w */
        if(!(o[42]&bit)) cpu_time(12,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_32604: move.b, rts */
        if(!(o[42]&bit)){state[0]=0;return S3K_OK;}
        cpu_time(4,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: moveq, move.b, jsr GetSineCosine */
        int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,state[1],&sine,&cosine));
        state[3]=(uint8_t)((sine+256)/4);
        cpu_time(8,10,12,4,12);                                                     /* TONGARA-EXTRAS: 68000 time: addi.w, asr.w, move.b, moveq, move.w */
        cpu_muls((int16_t)s3k_be16(state+2),0);                                     /* TONGARA-EXTRAS: 68000 time: muls.w */
        cpu_time(4,12,12,16,16,12,12,o[53]<=state[3]?10:8);                         /* TONGARA-EXTRAS: 68000 time: swap, add.w, move.w, addq.b, move.w, move.b, cmp.b, bls.s */
        if(o[53]>state[3]) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: move.w */
        int32_t product=cosine*s3k_signed16(s3k_be16(state+2));
        s3k_put16(p+16,(uint16_t)(s3k_be16(o+16)+(uint16_t)((uint32_t)product>>16)));
        state[1]=(uint8_t)(state[1]+2u);s3k_put16(p+8,o[53]>state[3]?0x80:0x100);s3k_put16(p+28,0);
        uint16_t velocity=s3k_be16(o+26);uint16_t speed=s3k_signed16(velocity)<0?(uint16_t)(0u-velocity):velocity;
        cpu_time(16,12,s3k_signed16(velocity)<0?8:10);                              /* TONGARA-EXTRAS: 68000 time: loc_32594: move.w, move.w, bpl.s */
        if(s3k_signed16(velocity)<0) cpu_time(4);                                   /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16,(p[42]&2u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if(!(p[42]&2u)) cpu_time(8,speed<0x480u?10:8);                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(!(p[42]&2u) && speed>=0x480u) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(8,(controls&0x70u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_325B6: andi.b, beq.s */
        if(!(p[42]&2u) && speed>=0x480u)s3k_put16(p+28,0x800);
        if(controls&0x70u) {
            cpu_time(16,16,16,16,20,20,20,16,16,20,16,16,12,16);                    /* TONGARA-EXTRAS: 68000 time: move.b to rts */
            p[64]=1;p[30]=14;p[31]=7;p[32]=2;p[42]|=4u;s3k_put16(p+26,(uint16_t)(velocity-0x680u));
            s3k_put16(p+24,0);s3k_put16(p+28,0);p[42]|=2u;s3k_put16(p+8,0x100);p[46]=0;state[0]=0;return S3K_OK;
        }
    }
    unsigned frame_index=(uint8_t)(state[1]+11u)/22u;const uint8_t *frames,*flips;
    cpu_time(4,12,8);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3260A: moveq, move.b, addi.b */
    cpu_divu((uint8_t)(state[1]+11u),22,4);                                         /* TONGARA-EXTRAS: 68000 time: divu.w */
    cpu_time(22,20,14,16,4,12,12,20);                                               /* TONGARA-EXTRAS: 68000 time: move.b to jsr Perform_Player_DPLC */
    TRY(s3k_rom_slice(&m->rom,0x3263eu+frame_index,1,&frames));TRY(s3k_rom_slice(&m->rom,0x3264au+frame_index,1,&flips));
    p[34]=*frames;p[4]=(uint8_t)((p[4]&252u)|*flips);
    TRY(s3k_perform_player_dplc(m,player,p[34]));
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    return S3K_OK;
}
static S3kResult cylinder(S3kMemory *m,uint32_t object,int initialize,S3kZ80Bus bus,void *user) {
    if(!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    if(initialize) {
        cpu_time(16,s3k_be16(o+16)==0x17e0u?8:10);                                  /* TONGARA-EXTRAS: 68000 time: Obj_CNZCylinder: cmpi.w, bne.s */
        if(s3k_be16(o+16)==0x17e0u) cpu_time(16,word(m,S3K_RAM_PLAYER_MODE)==3u?8:10);/* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if(s3k_be16(o+16)==0x17e0u && word(m,S3K_RAM_PLAYER_MODE)==3u) cpu_time(12);/* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        if(s3k_be16(o+16)==0x17e0u && word(m,S3K_RAM_PLAYER_MODE)==3u)return s3k_delete_sprite(m,object);
        cpu_time(12,4,12,8,14,12,4,8,12);                                           /* TONGARA-EXTRAS: 68000 time: loc_32108: move.b to move.w */
        cpu_time(24,16,16,16,16,16,20,20);                                          /* TONGARA-EXTRAS: 68000 time: move.l to move.w */
        cpu_time(12,4,8,8,8,12,8,10,16,(o[42]&1u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: move.b to btst, beq.s */
        if(o[42]&1u) cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.l */
        const uint8_t *amplitude;TRY(s3k_rom_slice(&m->rom,0x320e2u+((o[44]>>3)&14u),2,&amplitude));
        s3k_put16(o+62,s3k_be16(amplitude));s3k_put16(o+58,(uint16_t)((o[44]*2u)&30u));
        s3k_put32(o+12,0x2317b0);s3k_put16(o+10,0x438e);o[4]=4;s3k_put16(o+8,0x280);o[7]=32;o[6]=32;
        s3k_put16(o+46,s3k_be16(o+16));s3k_put16(o+48,s3k_be16(o+20));o[68]=(uint8_t)((o[44]-10u)&3u);
        uint16_t speed=(uint16_t)((o[44]&240u)<<2);if(o[42]&1u)speed=(uint16_t)(0u-speed);
        s3k_put16(o+70,speed);s3k_put32(o,0x32188u);
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_32188: bsr.s sub_321E2 */
    TRY(s3k_cnz_cylinder_move(m,object));
    cpu_time(8,8,4,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, move.w, bsr.w sub_324C0 */
    TRY(cylinder_rider(m,object,S3K_RAM_PLAYER_1,0,word(m,S3K_RAM_CTRL_HELD_LOGICAL)));
    cpu_time(8,8,4,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: addq.w, lea, moveq, move.w, bsr.w sub_324C0 */
    TRY(cylinder_rider(m,object,S3K_RAM_PLAYER_2,1,word(m,S3K_RAM_CTRL_2_HELD_LOGICAL)));
    cpu_time(8,8,8,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, jsr SolidObjectFull */
    S3kSolidResult solid;TRY(s3k_solid_object_full(m,object,0x2b,0x20,0x21,s3k_be16(o+16),0,bus,user,&solid));
    cpu_time(16,((uint8_t)(o[36]-1u)&128u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if((uint8_t)(o[36]-1u)&128u) cpu_time(16,16,20);                                /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, andi.b */
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: loc_321D8: move.w, jmp Sprite_OnScreen_Test2 */
    o[36]--;if(o[36]&128u){o[36]=1;o[34]=(uint8_t)((o[34]+1u)&3u);}
    return s3k_sprite_onscreen_test2(m,object,s3k_be16(o+46));
}
/* Obj_Bumper: standard orbit, pachinko and competition retain distinct bodies. */
static S3kResult bumper_hit(S3kMemory *m,uint32_t object,uint32_t player,int competition,S3kZ80Bus bus,void *user) {
    uint8_t *o=RAM(m,object),*p=RAM(m,player);uint16_t angle;
    cpu_time(12,12,12,12,20);                                                       /* TONGARA-EXTRAS: 68000 time: sub_32F56 or sub_3301C: move.w, move.w, sub.w, sub.w, jsr GetArcTan */
    TRY(s3k_arctan(&m->rom,(uint16_t)(s3k_be16(o+16)-s3k_be16(p+16)),(uint16_t)(s3k_be16(o+20)-s3k_be16(p+20)),&angle));
    cpu_time(12,8,4,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, add.w, jsr GetSineCosine */
    angle=(uint16_t)(angle+(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[0]&3u));
    int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,angle,&sine,&cosine));
    cpu_muls(-0x700,4);                                                             /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12);                                                                /* TONGARA-EXTRAS: 68000 time: asr.l, move.w */
    cpu_muls(-0x700,4);                                                             /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12,20,20,20,16,16,4,20);                                            /* TONGARA-EXTRAS: 68000 time: asr.l, move.w, bset, bclr, bclr, clr.b, move.b, moveq, jsr Play_SFX */
    s3k_put16(p+24,(uint16_t)asr32((uint32_t)(cosine*-0x700),8));
    s3k_put16(p+26,(uint16_t)asr32((uint32_t)(sine*-0x700),8));
    p[42]=(uint8_t)((p[42]|2u)&~(16u|32u));p[64]=0;o[32]=1;
    TRY(s3k_play_sfx(m,competition?0x7b:0xaa,bus,user));
    if(competition)cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if(competition)return S3K_OK;
    uint16_t respawn=s3k_be16(o+72);
    int full=respawn && m->ram[respawn]>=0x8au;(void)full;                          /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,respawn?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if(respawn)cpu_time(4,12,full?10:8);                                            /* TONGARA-EXTRAS: 68000 time: movea.w, cmpi.b, bhs.s */
    if(full)cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
    if(respawn && !full)cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: addq.b */
    if(!full)cpu_time(4,4,20);                                                      /* TONGARA-EXTRAS: 68000 time: moveq, movea.w, jsr HUD_AddToScore */
    if(respawn){if(m->ram[respawn]>=0x8au)return S3K_OK;m->ram[respawn]++;}
    TRY(s3k_hud_add_to_score(m,1,bus,user));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object(m,&child,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found)cpu_time(20,20,20,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(found){uint8_t *q=RAM(m,child);s3k_put32(q,183520u);s3k_put16(q+16,s3k_be16(o+16));s3k_put16(q+20,s3k_be16(o+20));q[34]=4;}
    return S3K_OK;
}
static S3kResult bumper(S3kMemory *m,uint32_t object,uint32_t code,S3kZ80Bus bus,void *user) {
    if(!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    if(code==0x32df2u){
        int pachinko=RAM(m,S3K_RAM_CURRENT_ZONE)[0]==0x14,versus=!pachinko && word(m,S3K_RAM_COMPETITION);(void)versus; /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,16,16,16,20,20,16,pachinko?8:10);                            /* TONGARA-EXTRAS: 68000 time: Obj_Bumper: move.b to cmpi.b, bne.s */
        if(pachinko)cpu_time(24,16,20,10);                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.l, bra.w */
        if(!pachinko)cpu_time(12,versus?8:10);                                      /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if(versus)cpu_time(24,16,20,10);                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.l, bra.w */
        if(!pachinko && !versus)cpu_time(24,16,20,12,o[44]?8:10);                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.l, move.b, beq.s */
        if(!pachinko && !versus && o[44])cpu_time(12,20);                           /* TONGARA-EXTRAS: 68000 time: move.b, move.l */
        o[4]=4;o[7]=16;o[6]=16;s3k_put16(o+8,0x80);o[40]=0xd7;
        s3k_put16(o+48,s3k_be16(o+16));s3k_put16(o+50,s3k_be16(o+20));
        if(RAM(m,S3K_RAM_CURRENT_ZONE)[0]==0x14){s3k_put32(o+12,209058u);s3k_put16(o+10,0x6000u+717u);code=0x32ef0u;}
        else if(word(m,S3K_RAM_COMPETITION)){s3k_put32(o+12,2302702u);s3k_put16(o+10,0x2000u+768u);code=0x32ff0u;}
        else {s3k_put32(o+12,2302670u);s3k_put16(o+10,0x4000u+849u+19u);code=0x32eaau;if(o[44]){o[38]=o[44];code=0x32e7eu;}}
        s3k_put32(o,code);
    }
    if(code==0x32e7eu){
        cpu_time(12,16,(o[42]&1u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_32E7E: move.b, btst, beq.s */
        if(o[42]&1u)cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.b */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: add.b, jsr GetSineCosine */
        uint8_t phase=RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1];if(o[42]&1u)phase=(uint8_t)(0u-phase);phase=(uint8_t)(phase+o[38]);
        int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,phase,&sine,&cosine));
        cpu_time(10,10,12,12,12,12);                                                /* TONGARA-EXTRAS: 68000 time: asr.w, asr.w, add.w, add.w, move.w, move.w */
        s3k_put16(o+16,(uint16_t)(s3k_be16(o+48)+(uint16_t)asr32((uint32_t)cosine,2)));
        s3k_put16(o+20,(uint16_t)(s3k_be16(o+50)+(uint16_t)asr32((uint32_t)sine,2)));
    }
    int versus=code==0x32ff0u;(void)versus;                                         /* TONGARA-EXTRAS: 68000 time */
    uint8_t pending=o[41];(void)pending;                                            /* TONGARA-EXTRAS: 68000 time */
    if(code!=0x3307cu)cpu_time(12,versus?(pending?12:10):(pending?8:10));           /* TONGARA-EXTRAS: 68000 time: tst.b, beq */
    if(code!=0x3307cu && !versus && pending)cpu_time(18);                           /* TONGARA-EXTRAS: 68000 time: bsr sub_32F34 */
    if(code!=0x3307cu){
        if(pending)cpu_time(8,20,(o[41]&1u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: lea, bclr, beq.s */
        if(o[41]&1u)cpu_time(18);                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s */
        if(o[41]&1u){o[41]&=254u;TRY(bumper_hit(m,object,S3K_RAM_PLAYER_1,code==0x32ff0u,bus,user));}
        if(pending)cpu_time(8,20,(o[41]&2u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: lea, bclr, beq.s */
        if(o[41]&2u)cpu_time(18);                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s */
        if(o[41]&2u){o[41]&=253u;TRY(bumper_hit(m,object,S3K_RAM_PLAYER_2,code==0x32ff0u,bus,user));}
        if(pending)cpu_time(16,versus?10:16);                                       /* TONGARA-EXTRAS: 68000 time: clr.b, bra.w or rts */
        o[41]=0;
    }
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
    TRY(s3k_animate_sprite(&m->rom,(S3kObject *)(void *)o,209044u,0));
    if(code!=0x32ff0u && code!=0x3307cu){
        uint16_t relative=code==0x32ef0u?(uint16_t)((s3k_be16(o+20)&0xff80u)-word(m,S3K_RAM_CAMERA_Y_COARSE_BACK)):(uint16_t)((s3k_be16(o+48)&0xff80u)-word(m,S3K_RAM_CAMERA_X_COARSE_BACK));
        int gone=relative>(code==0x32ef0u?0x200u:0x280u);(void)gone;                /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,8,12,8,gone?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w, bhi.s */
        if(gone) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,s3k_be16(o+72)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
            if(s3k_be16(o+72))cpu_time(4,16);                                       /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        } /* TONGARA-EXTRAS: 68000 time */
        if(relative>(code==0x32ef0u?0x200u:0x280u)){uint16_t respawn=s3k_be16(o+72);if(respawn)m->ram[respawn]&=127u;return s3k_delete_sprite(m,object);}
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,object);
}
/* sub_31E96: both word subtraction borrows affect the lift profile. */
static int hover_fan_player(S3kMemory *m,uint8_t *o,uint32_t player) {
    uint8_t *p=RAM(m,player);uint16_t x=(uint16_t)(s3k_be16(p+16)-s3k_be16(o+16)+s3k_be16(o+50));
    cpu_time(12,12,12,12,x>=s3k_be16(o+52)?10:12);                                  /* TONGARA-EXTRAS: 68000 time: sub_31E96: move.w, sub.w, add.w, cmp.w, bhs.w */
    if(x>=s3k_be16(o+52)) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
    if(x>=s3k_be16(o+52))return 0;
    uint16_t y=(uint16_t)(RAM(m,S3K_RAM_OSCILLATING_TABLE)[22]+s3k_be16(p+20)+s3k_be16(o+54));
    cpu_time(4,12,12,12,12,y<s3k_be16(o+20)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: moveq, move.b, add.w, add.w, sub.w, bcs.s */
    if(y<s3k_be16(o+20)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
    uint16_t origin=s3k_be16(o+20);if(y<origin)return 0;y=(uint16_t)(y-origin);
    int outside=y>=s3k_be16(o+56);                                                  /* TONGARA-EXTRAS: 68000 time */
    int dead=!outside && p[5]>=4u;(void)dead;                                       /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,outside?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
    if(!outside) cpu_time(16,p[5]>=4u?10:12);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    if(!outside && !dead) cpu_time(12,p[46]?10:8);                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(outside || dead || p[46]) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if(y>=s3k_be16(o+56) || p[5]>=4u || p[46])return 0;
    uint16_t height=s3k_be16(o+54);int borrow=y<height;y=(uint16_t)(y-height);
    cpu_time(12,borrow?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: sub.w, bcs.s */
    if(!borrow) cpu_time(4,4);                                                      /* TONGARA-EXTRAS: 68000 time: not.w, add.w */
    if(!borrow)y=(uint16_t)((uint16_t)~y*2u);
    y=(uint16_t)(0u-(uint16_t)(y+height));
    uint16_t lift=(uint16_t)((y>>4)|((y&0x8000u)?0xf000u:0u));s3k_put16(p+20,(uint16_t)(s3k_be16(p+20)+lift));
    cpu_time(12,4,14,16,20,20,16,16,16,4,16,12,p[39]?10:8);                         /* TONGARA-EXTRAS: 68000 time: loc_31EDE: add.w to tst.b, bne.s */
    if(!p[39]) cpu_time(16,16,16,16);                                               /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    p[42]=(uint8_t)((p[42]|2u)&~16u);s3k_put16(p+26,0);p[47]=0;p[64]=0;s3k_put16(p+28,1);
    if(!p[39]){p[39]=1;p[32]=0;p[48]=127;p[49]=8;}
    return 1;
}
static S3kResult hover_fan(S3kMemory *m,uint32_t object,uint32_t code,S3kZ80Bus bus,void *user) {
    if(!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    if(code==0x31d90u){
        cpu_time(24,16,20,16,16,16,20);                                             /* TONGARA-EXTRAS: 68000 time: Obj_CNZHoverFan: move.l to move.w */
        cpu_time(12,4,8,4,14,12,8,12,8,8,12,4,12);                                  /* TONGARA-EXTRAS: 68000 time: move.b to move.w */
        cpu_time(12,(o[44]&128u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.b, bmi.s */
        if(!(o[44]&128u)) cpu_time(20,10);                                          /* TONGARA-EXTRAS: 68000 time: move.l, bra.w */
        if(o[44]&128u) cpu_time(8,4,14,12,8,12,16,(o[42]&1u)?10:8);                 /* TONGARA-EXTRAS: 68000 time: loc_31DF8: andi.w to btst, bne.s */
        if((o[44]&128u) && !(o[42]&1u)) cpu_time(20,10);                            /* TONGARA-EXTRAS: 68000 time: move.l, bra.w */
        if((o[44]&128u) && (o[42]&1u)) cpu_time(20);                                /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o+12,0x231010);s3k_put16(o+10,0x43e8);o[4]|=4;s3k_put16(o+8,0x280);o[7]=16;o[6]=16;s3k_put16(o+48,s3k_be16(o+16));
        uint16_t height=(uint16_t)(((o[44]&15u)+4u)<<4);s3k_put16(o+54,height);s3k_put16(o+56,(uint16_t)(height+48u));
        uint16_t half=(uint16_t)((o[44]&112u)+24u);s3k_put16(o+50,half);s3k_put16(o+52,(uint16_t)(half*2u));
        code=0x31e68u;
        if(o[44]&128u){o[34]=(uint8_t)((o[44]&112u)>>4);o[7]=(uint8_t)((o[44]&112u)+16u);code=(o[42]&1u)?0x31e24u:0x31e36u;}
        s3k_put32(o,code);
    }
    if(code==0x31e24u) cpu_time(4,12,8,12,12);                                      /* TONGARA-EXTRAS: 68000 time: loc_31E24: moveq, move.b, subi.w, add.w, move.w */
    if(code==0x31e24u)s3k_put16(o+16,(uint16_t)(RAM(m,S3K_RAM_OSCILLATING_TABLE)[14]-48u+s3k_be16(o+48)));
    cpu_time(4,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: moveq, lea, bsr.w sub_31E96 */
    int affected=hover_fan_player(m,o,S3K_RAM_PLAYER_1);
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_31E96 */
    affected|=hover_fan_player(m,o,S3K_RAM_PLAYER_2);
    int quiet=RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&31u;(void)quiet;                /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,affected?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(affected) cpu_time(12,8,quiet?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if(affected && !quiet) cpu_time(4,20);                                          /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if(affected && !(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&31u))TRY(s3k_play_sfx(m,0x72,bus,user));
    if(code==0x31e68u) cpu_time(12);                                                /* TONGARA-EXTRAS: 68000 time: loc_31E90: jmp Delete_Sprite_If_Not_In_Range */
    if(code!=0x31e68u) cpu_time(12,12);                                             /* TONGARA-EXTRAS: 68000 time: loc_31E5E: move.w, jmp Sprite_OnScreen_Test2 */
    return code==0x31e68u?s3k_delete_sprite_if_not_in_range(m,object):s3k_sprite_onscreen_test2(m,object,s3k_be16(o+48));
}
/* sub_337D8 differs from generic RideObject_SetRide on grounded transfers. */
static S3kResult barber_attach(S3kMemory *m,uint32_t object,uint32_t player,unsigned bit,S3kZ80Bus bus,void *user) {
    uint8_t *o=RAM(m,object),*p=RAM(m,player);
    cpu_time(16,(p[42]&8u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: sub_337D8: btst, beq.s */
    if(p[42]&8u) cpu_time(12,16);                                                   /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    if(p[42]&8u){uint32_t previous=(uint32_t)s3k_signed16(s3k_be16(p+66));uint8_t status;TRY(s3k_read8(m,previous+42u,&status));TRY(s3k_write8(m,previous+42u,(uint8_t)(status&~(1u<<bit))));}
    cpu_time(12,16,(p[42]&2u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_337E8: move.w, btst, beq.s */
    s3k_put16(p+66,(uint16_t)object);
    if(p[42]&2u){s3k_put16(p+26,0);s3k_put16(p+28,s3k_be16(p+24));
        int sonic=(player&65535u)==(S3K_RAM_PLAYER_1&65535u);                       /* TONGARA-EXTRAS: 68000 time */
        int touch=sonic && word(m,S3K_RAM_PLAYER_MODE)!=2u;(void)touch;             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,20,12,4,4,8,sonic?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.l, movea.l, move.w, subi.w, bne.s */
        if(sonic) cpu_time(16,touch?8:10);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Player_TouchFloor or Tails_TouchFloor */
        if((player&65535u)==(S3K_RAM_PLAYER_1&65535u) && word(m,S3K_RAM_PLAYER_MODE)!=2u)TRY(s3k_player_touch_floor(m,player,bus,user));
        else TRY(s3k_tails_touch_floor(m,player));
        if(touch) cpu_time(10);                                                     /* TONGARA-EXTRAS: 68000 time: bra.s */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_33822: movea.l */
    }
    cpu_time(20,20,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: loc_33824: bset, bclr, bset, rts */
    p[42]=(uint8_t)((p[42]|8u)&~2u);o[42]|=(uint8_t)(1u<<bit);return S3K_OK;
}
/* sub_33392 and sub_335C4 retain their opposite slope/radius/priority rules. */
static S3kResult barber_player(S3kMemory *m,uint32_t object,uint32_t player,unsigned index,int reverse,S3kZ80Bus bus,void *user) {
    uint8_t *o=RAM(m,object),*p=RAM(m,player),*state=o+48u+6u*index;unsigned bit=3u+index;
    cpu_time(12,(o[42]&(1u<<bit))?10:12);                                           /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if(!(o[42]&(1u<<bit))){
        int transferring=(p[42]&8u)!=0;uint16_t base=(uint16_t)(reverse?(transferring?0x50:0x60):(transferring?0x30:0x40));
        uint16_t x=(uint16_t)(s3k_be16(p+16)-s3k_be16(o+16)+base+(reverse?p[31]:(uint16_t)(0u-p[31])));
        cpu_time(16,transferring?10:12);                                            /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, move.b */
        if(!reverse) cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,12,8,8,x>=(transferring?0x80u:0xa0u)?10:8);                     /* TONGARA-EXTRAS: 68000 time: add.w, sub.w, addi.w, cmpi.w, bhs.s */
        if(x>=(transferring?0x80u:0xa0u)) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: rts */
        if(x>=(transferring?0x80u:0xa0u))return S3K_OK;
        x=(uint16_t)(x-(reverse?(transferring?0x2e:0x3e):(transferring?0x51:0x61)));
        uint16_t y=(uint16_t)(s3k_be16(p+20)+p[30]-s3k_be16(o+20)+(reverse?x:(uint16_t)(0u-x)));
        int falling=(p[42]&2u) && !(s3k_be16(p+26)&0x8000u);(void)falling;          /* TONGARA-EXTRAS: 68000 time */
        int debug=!transferring && word(m,S3K_RAM_DEBUG_PLACEMENT);                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,4,12,12,12,4,8,y>=16u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: subi.w, moveq, move.b, add.w, sub.w, add.w or sub.w, cmpi.w, bhs.s */
        if(y<16u) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,p[46]?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if(!p[46]) { /* TONGARA-EXTRAS: 68000 time */
                if(!transferring) cpu_time(12,debug?10:8);                          /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
                if(!debug) { /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(16,(p[42]&2u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
                    if(p[42]&2u) cpu_time(12,falling?8:10);                         /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
                } /* TONGARA-EXTRAS: 68000 time */
            } /* TONGARA-EXTRAS: 68000 time */
        } /* TONGARA-EXTRAS: 68000 time */
        if(y>=16u || p[46] || debug || ((p[42]&2u) && !falling)) cpu_time(16);      /* TONGARA-EXTRAS: 68000 time: rts */
        if(y>=16u || p[46] || (!transferring && word(m,S3K_RAM_DEBUG_PLACEMENT)))return S3K_OK;
        if((p[42]&2u) && (s3k_be16(p+26)&0x8000u))return S3K_OK;
        if(transferring){uint32_t previous=(uint32_t)s3k_signed16(s3k_be16(p+66)),code;code=0;for(unsigned i=0;i<4u;i++){uint8_t byte;TRY(s3k_read8(m,previous+i,&byte));code=(code<<8)|byte;}
            cpu_time(12,20,code!=(reverse?0x335a8u:0x33376u)?10:8);                 /* TONGARA-EXTRAS: 68000 time: movea.w, cmpi.l, bne.s */
            if(code!=(reverse?0x335a8u:0x33376u)) cpu_time(16);                     /* TONGARA-EXTRAS: 68000 time: rts */
            if(code!=(reverse?0x335a8u:0x33376u))return S3K_OK;}
        s3k_put32(state,s3k_be32(p+16));x=(uint16_t)(s3k_be16(state)-s3k_be16(o+16)+(reverse?0x60u:0x40u));s3k_put16(state,x);
        int inside=(uint16_t)(x-(transferring?0x20u:0x18u))<(transferring?0x60u:0x70u);(void)inside; /* TONGARA-EXTRAS: 68000 time */
        cpu_time(24,8,12,8,8,16,8,8,inside?8:10);                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w, sub.w, addi.w, move.w, move.w, subi.w, cmpi.w, bhs.s */
        if(inside) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_337D8 */
        s3k_put16(state+4,(uint16_t)((uint16_t)(x-(transferring?0x20u:0x18u))<(transferring?0x60u:0x70u)));
        TRY(barber_attach(m,object,player,bit,bus,user));
        cpu_time(16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.b, rts */
        p[38]=(uint8_t)(reverse?0xe0:0x20);p[45]=(uint8_t)(reverse?3:2);return S3K_OK;
    }
    int release=0;
    cpu_time(12,s3k_be16(state+4)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_334B6: tst.w, bne.s */
    if(!s3k_be16(state+4)){uint16_t speed=s3k_be16(p+28);if(speed&0x8000u)speed=(uint16_t)(0u-speed);
        cpu_time(12,(s3k_be16(p+28)&0x8000u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
        if(s3k_be16(p+28)&0x8000u) cpu_time(4);                                     /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(8,speed>=0x118u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(speed<0x118u) cpu_time(20,10);                                           /* TONGARA-EXTRAS: 68000 time: bset, bra.s */
        if(speed<0x118u){p[42]|=2u;release=1;}}
    uint16_t x=0;
    if(!release) cpu_time(16,(p[42]&2u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_334D2: btst, bne.s */
    if(!release){
        if(p[42]&2u)release=1;
        else {s3k_put32(state,s3k_be32(state)+(uint32_t)(s3k_signed16(s3k_be16(p+24))*192));
            x=(uint16_t)(s3k_be16(state)+(reverse?p[31]:(uint16_t)(0u-p[31])));if(x>=0xa0u)release=1;
            cpu_time(12,4,20,4,8,8,20,4,12);                                        /* TONGARA-EXTRAS: 68000 time: move.w, ext.l, lsl.l, move.l, add.l, add.l, add.l, moveq, move.b */
            if(!reverse) cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(8,8,x>=0xa0u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: add.w, cmpi.w, blo.s */
        }
    }
    if(release) cpu_time(20,16,16,16,20,16);                                        /* TONGARA-EXTRAS: 68000 time: bclr, bclr, move.b, move.b, andi.w, rts */
    if(release){p[42]&=247u;o[42]&=(uint8_t)~(1u<<bit);p[48]=0;p[49]=4;s3k_put16(p+10,(uint16_t)(s3k_be16(p+10)&0x7fffu));return S3K_OK;}
    cpu_time(16,(p[42]&8u)?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: btst, beq.w */
    if(!(p[42]&8u)) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(!(p[42]&8u))return S3K_OK;
    uint16_t distance=x;uint8_t phase=(uint8_t)x;
    cpu_time(4,8,phase<16u?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, subi.b, bcc.s */
    if(phase<16u) cpu_time(16,4);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, moveq */
    if(phase<16u){s3k_put16(state+4,0);phase=0;}else phase=(uint8_t)(phase-16u);
    cpu_time(8,phase>=128u?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    if(phase>=128u) cpu_time(16,8);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    if(phase>=128u){s3k_put16(state+4,0);phase=128;}
    int high=reverse?phase>=0x4cu:phase<0x34u;(void)high;                           /* TONGARA-EXTRAS: 68000 time */
    cpu_time(20,8,high?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: andi.w, cmpi.b, bhs.s or blo.s */
    if(high) cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: ori.w */
    uint16_t art=(uint16_t)(s3k_be16(p+10)&0x7fffu);if(reverse?phase>=0x4cu:phase<0x34u)art|=0x8000u;s3k_put16(p+10,art);
    cpu_time(12,s3k_be16(state+4)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(s3k_be16(state+4)) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: moveq */
    if(reverse) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: neg.b */
    cpu_time(4,12,20);                                                              /* TONGARA-EXTRAS: 68000 time: add.w, move.b, jsr GetSineCosine */
    if(s3k_be16(state+4))phase=0;
    if(reverse)phase=(uint8_t)(0u-phase);
    phase=(uint8_t)(phase*2u);p[39]=phase;
    int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,phase,&sine,&cosine));(void)sine;
    cpu_time(4,14,4);                                                               /* TONGARA-EXTRAS: 68000 time: move.w, asr.w, move.w */
    if(reverse) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(4,12,8,4,12);                                                          /* TONGARA-EXTRAS: 68000 time: add.w, add.w, subi.w, moveq, move.b */
    cpu_muls((int16_t)cosine,0);                                                    /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(22,4,12,4,8,12,4,4,4,12);                                              /* TONGARA-EXTRAS: 68000 time: asr.w, add.w or sub.w, move.w, move.w, subi.w, move.w, sub.w, add.w or sub.w, moveq, move.b */
    cpu_muls((int16_t)cosine,0);                                                    /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(22,4,12,16);                                                           /* TONGARA-EXTRAS: 68000 time: asr.w, sub.w, move.w, rts */
    uint16_t offset=(uint16_t)asr32((uint32_t)cosine,4);uint16_t xr=(uint16_t)asr32((uint32_t)s3k_signed16((uint16_t)(p[31]*cosine)),8),yr=(uint16_t)asr32((uint32_t)s3k_signed16((uint16_t)(p[30]*cosine)),8);
    s3k_put16(p+16,(uint16_t)(s3k_be16(o+16)+distance-0x50u+(reverse?(uint16_t)(0u-offset):offset)+(reverse?(uint16_t)(0u-xr):xr)));
    uint16_t slope=(uint16_t)(distance-(reverse?0x4eu:0x51u));s3k_put16(p+20,(uint16_t)(s3k_be16(o+20)-offset+(reverse?(uint16_t)(0u-slope):slope)-yr));return S3K_OK;
}
static S3kResult barber_pole(S3kMemory *m,uint32_t object,uint32_t code,S3kZ80Bus bus,void *user) {
    if(!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u)return S3K_BAD_ARGUMENT;
    if(code==0x33360u) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,RAM(m,object)[44]?8:10);                                        /* TONGARA-EXTRAS: 68000 time: Obj_CNZBarberPoleSprite: tst.b, beq.s */
        if(RAM(m,object)[44]) cpu_time(20,10);                                      /* TONGARA-EXTRAS: 68000 time: move.l, bra.w */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l */
    } /* TONGARA-EXTRAS: 68000 time */
    uint8_t *o=RAM(m,object);if(code==0x33360u){code=o[44]?0x335a8u:0x33376u;s3k_put32(o,code);}
    cpu_time(8,8,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, bsr.s */
    TRY(barber_player(m,object,S3K_RAM_PLAYER_1,0,code==0x335a8u,bus,user));
    cpu_time(8,8,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: addq.w, lea, addq.b, bsr.s */
    TRY(barber_player(m,object,S3K_RAM_PLAYER_2,1,code==0x335a8u,bus,user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,object);
}
/* Obj_CNZGiantWheel/sub_328E8: level collision supplies the wheel surface. */
static S3kResult giant_wheel(S3kMemory *m,uint32_t object,int initialize) {
    if(!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    if(initialize) cpu_time(16,20);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_CNZGiantWheel: move.b, move.l */
    if(initialize){o[50]=96;s3k_put32(o,0x328d0);}
    uint16_t radius=o[50],diameter=(uint16_t)(radius*2u);
    for(unsigned index=0;index<2u;index++){
        uint8_t *p=RAM(m,index?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1),*state=o+54u+index;
        uint16_t x=(uint16_t)(s3k_be16(p+16)-s3k_be16(o+16)+radius),y=(uint16_t)(s3k_be16(p+20)-s3k_be16(o+20)+radius);
        cpu_time(8,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea or addq.w, lea, bsr.s sub_328E8 */
        cpu_time(4,12,4,4,12,12,4,4,x>=diameter?10:8);                              /* TONGARA-EXTRAS: 68000 time: sub_328E8: moveq, move.b, move.w, add.w, move.w, sub.w, add.w, cmp.w, bhs.s */
        if(x<diameter) cpu_time(12,12,4,4,y>=diameter?10:8);                        /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, cmp.w, bhs.s */
        if(x>=diameter || y>=diameter) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,*state?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_3291A: tst.b, beq.s */
            if(*state) cpu_time(16,12);                                             /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
        } /* TONGARA-EXTRAS: 68000 time */
        if(x>=diameter || y>=diameter){if(*state){p[60]=0;*state=0;}continue;}
        cpu_time(16,(p[42]&2u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(p[42]&2u) cpu_time(12,16);                                               /* TONGARA-EXTRAS: 68000 time: clr.b, rts */
#if DCRSDK_FIX_CNZ_WHEEL_GRAVITY
        /* TONGARA-EXTRAS: BUG FIXES: CNZ WHEEL GRAVITY. In the air inside the area, the original
         * forgets the wheel but keeps stick_to_convex, which only a jump clears. */
        if((p[42]&2u) && *state && dcrsdk_feature(m,DCRSDK_FEATURE_FIX_CNZ_WHEEL_GRAVITY))p[60]=0;
#endif
        if(p[42]&2u){*state=0;continue;}
        cpu_time(8,*state?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_32926: tst.b, bne.s */
        if(!*state) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,16,(p[42]&4u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.b, btst, bne.s */
            if(!(p[42]&4u)) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: clr.b */
            cpu_time(20,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: loc_3293A: bclr, move.b, move.b */
        } /* TONGARA-EXTRAS: 68000 time */
        if(!*state){*state=1;if(!(p[42]&4u))p[32]=0;p[42]&=223u;p[33]=1;p[60]=1;}
        int32_t speed=s3k_signed16(s3k_be16(p+28));
        cpu_time(12,16,(o[42]&1u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_3294C: move.w, btst, beq.s */
        if(o[42]&1u) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,speed<=-0x400?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, ble.s */
            if(speed>-0x400) cpu_time(16,16);                                       /* TONGARA-EXTRAS: 68000 time: move.w, rts */
            else { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(8,speed>=-0xf00?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_32966: cmpi.w, bge.s */
                if(speed<-0xf00) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: move.w */
                cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
            } /* TONGARA-EXTRAS: 68000 time */
        } else { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,speed>=0x400?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_32974: cmpi.w, bge.s */
            if(speed<0x400) cpu_time(16,16);                                        /* TONGARA-EXTRAS: 68000 time: move.w, rts */
            else { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(8,speed<=0xf00?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_32982: cmpi.w, ble.s */
                if(speed>0xf00) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: move.w */
                cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
            } /* TONGARA-EXTRAS: 68000 time */
        } /* TONGARA-EXTRAS: 68000 time */
        if(o[42]&1u){if(speed>-0x400)speed=-0x400;else if(speed<-0xf00)speed=-0xf00;}
        else {if(speed<0x400)speed=0x400;else if(speed>0xf00)speed=0xf00;}
        s3k_put16(p+28,(uint16_t)speed);
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,object);
}
/* sub_33C34: preserve the cage's x-velocity-only landing reset. */
static S3kResult cage_attach(S3kMemory *m,uint32_t object,uint32_t player,unsigned bit,S3kZ80Bus bus,void *user) {
    uint8_t *o=RAM(m,object),*p=RAM(m,player);
    cpu_time(16,(p[42]&8u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: sub_33C34: btst, beq.s */
    if(p[42]&8u) cpu_time(12,16);                                                   /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    if(p[42]&8u){uint32_t old=(uint32_t)s3k_signed16(s3k_be16(p+66));uint8_t status;TRY(s3k_read8(m,old+42u,&status));TRY(s3k_write8(m,old+42u,(uint8_t)(status&~(1u<<bit))));}
    cpu_time(12,16,(p[42]&2u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_33C44: move.w, btst, beq.s */
    if(p[42]&2u) cpu_time(16,12,4,20);                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.l, movea.l, jsr Player_TouchFloor */
    s3k_put16(p+66,(uint16_t)object);if(p[42]&2u){s3k_put16(p+24,0);TRY(s3k_player_touch_floor(m,player,bus,user));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: movea.l */
    }
    cpu_time(20,20,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: loc_33C62: bset, bclr, bset, rts */
    p[42]=(uint8_t)((p[42]|8u)&~2u);o[42]|=(uint8_t)(1u<<bit);return S3K_OK;
}
static void cage_eject(uint8_t *o,uint8_t *p,uint16_t speed,uint16_t vy) {
    int left=s3k_be16(p+16)<s3k_be16(o+16);s3k_put16(p+24,left?(uint16_t)(0u-speed):speed);s3k_put16(p+26,vy);
    cpu_time(16,16,20,12,12,left?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bset, move.w, sub.w, bcs.s */
    if(!left) cpu_time(16,20,10);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w, bclr, bra.s */
    p[42]=(uint8_t)((p[42]&254u)|(left?1u:0u));
}
static void cage_release(uint8_t *o,uint8_t *p,uint8_t *state,unsigned bit,int orbit) {
    cpu_time(16,20,16,16,16,20,16,20,20);                                           /* TONGARA-EXTRAS: 68000 time: loc_33A0E or loc_33B62: move.b to bclr */
    if(orbit) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: bclr */
    cpu_time(20,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: andi.w, move.b, rts */
    p[38]=0;p[42]&=(uint8_t)~(4u|8u);p[30]=19;p[31]=9;s3k_put16(p+32,1);o[42]&=(uint8_t)~(1u<<bit);
    p[46]&=(uint8_t)~(orbit?0x43u:0x42u);s3k_put16(p+10,(uint16_t)(s3k_be16(p+10)&0x7fffu));state[1]=16;
}
static S3kResult cage_pose(S3kMemory *m,uint8_t *o,uint32_t player,uint8_t *state,int orbit,uint32_t *selector) {
    cpu_time(4,8,12,20);                                                            /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addq.b, jsr GetSineCosine */
    uint8_t *p=RAM(m,player);int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,state[0],&sine,&cosine));(void)sine;state[0]=(uint8_t)(state[0]+4u);
    cpu_time(4,10,12,4,12);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, asr.w, add.w, moveq, move.b */
    cpu_muls((int16_t)cosine,0);                                                    /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(22,4,12,4,8,20,8,state[0]>=128u?8:10);                                 /* TONGARA-EXTRAS: 68000 time: asr.w, add.w, move.w, moveq, move.b, andi.w, cmpi.b, blo.s */
    if(state[0]>=128u) cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: ori.w */
    cpu_time(8,4,8);                                                                /* TONGARA-EXTRAS: 68000 time: addi.b, neg.b, andi.w */
    cpu_divu((uint8_t)(0u-(uint8_t)(state[0]+64u)),11,4);                           /* TONGARA-EXTRAS: 68000 time: divu.w */
    cpu_time(22);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
    if(orbit) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(4,12,12);                                                              /* TONGARA-EXTRAS: 68000 time: moveq, move.b, jmp Perform_Player_DPLC */
    uint16_t radius=(uint16_t)asr32((uint32_t)s3k_signed16((uint16_t)(p[30]*cosine)),8);
    s3k_put16(p+16,(uint16_t)(s3k_be16(o+16)+(uint16_t)asr32((uint32_t)cosine,2)+radius));
    s3k_put16(p+10,(uint16_t)((s3k_be16(p+10)&0x7fffu)|(state[0]>=128u?0x8000u:0u)));
    uint8_t angle=(uint8_t)(0u-(uint8_t)(state[0]+64u));const uint8_t *frame;TRY(s3k_rom_slice(&m->rom,(orbit?0x33c1cu:0x33ac6u)+angle/11u,1,&frame));p[34]=*frame;if(orbit)p[32]=0;
    return s3k_perform_player_dplc_legacy_selector(m,player,p[34],selector);
}
static S3kResult cage_player(S3kMemory *m,uint32_t object,uint32_t player,unsigned offset,uint16_t controls,uint32_t *selector,S3kZ80Bus bus,void *user) {
    uint8_t *o=RAM(m,object),*p=RAM(m,player),*state=o+offset;unsigned bit=*selector&7u;uint16_t half=s3k_be16(o+56),span=s3k_be16(o+58);
    cpu_time(12,(o[42]&(1u<<bit))?10:12);                                           /* TONGARA-EXTRAS: 68000 time: sub_338C4: btst, bne.w */
    if(!(o[42]&(1u<<bit))){
        cpu_time(12,state[1]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if(state[1]) cpu_time(16,16);                                               /* TONGARA-EXTRAS: 68000 time: subq.b, rts */
        if(state[1]){state[1]--;return S3K_OK;}
        uint16_t radius=(uint16_t)(p[30]+0x44u),x=(uint16_t)(s3k_be16(p+16)-s3k_be16(o+16)+radius);
        cpu_time(4,12,8,12,12,4,4,4,x>=(uint16_t)(radius*2u)?10:12);                /* TONGARA-EXTRAS: 68000 time: loc_338D8: moveq, move.b, addi.w, move.w, sub.w, add.w, add.w, cmp.w, bhs.w */
        if(x>=(uint16_t)(radius*2u)) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if(x>=(uint16_t)(radius*2u))return S3K_OK;
        uint16_t y=(uint16_t)(s3k_be16(p+20)-s3k_be16(o+20)+half);
        int debug=y<span && !p[46] && word(m,S3K_RAM_DEBUG_PLACEMENT);(void)debug;  /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,12,12,y>=span?10:12);                                        /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, cmp.w, bhs.w */
        if(y<span) cpu_time(12,p[46]?10:12);                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
        if(y<span && !p[46]) cpu_time(12,debug?10:12);                              /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
        if(y>=span || p[46] || debug) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: rts */
        if(y>=span || p[46] || word(m,S3K_RAM_DEBUG_PLACEMENT))return S3K_OK;
        cpu_time(8,y>=16u?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: subi.w, bcc.s */
        if(y<16u) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: sub.w */
        if(y<16u)s3k_put16(p+20,(uint16_t)(s3k_be16(p+20)+16u-y));
        uint16_t roll=s3k_be16(p+28);if(roll&0x8000u)roll=(uint16_t)(0u-roll);(void)roll;
        cpu_time(16,(p[42]&2u)?12:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_33922: btst, beq.w */
        if(p[42]&2u) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,p[38]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
            if(p[38]) { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(20,12,(s3k_be16(p+28)&0x8000u)?8:10);                      /* TONGARA-EXTRAS: 68000 time: bclr, move.w, bpl.s */
                if(s3k_be16(p+28)&0x8000u) cpu_time(4);                             /* TONGARA-EXTRAS: 68000 time: neg.w */
                cpu_time(8,roll>=0x400u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
                if(roll<0x400u) cpu_time(20);                                       /* TONGARA-EXTRAS: 68000 time: bset */
            } /* TONGARA-EXTRAS: 68000 time */
        } /* TONGARA-EXTRAS: 68000 time */
        if((p[42]&2u) && p[38]){p[42]&=253u;uint16_t speed=s3k_be16(p+28);if(speed&0x8000u)speed=(uint16_t)(0u-speed);if(speed<0x400u)p[42]|=2u;}
        if(p[42]&2u) cpu_time(16,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_3394C: move.b, bset */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_33958: bsr.w sub_33C34 */
        if(p[42]&2u){state[1]=1;p[46]|=1u;}
        TRY(cage_attach(m,object,player,bit,bus,user));int left=s3k_be16(p+16)<s3k_be16(o+16);state[0]=(uint8_t)(left?128:0);p[38]=(uint8_t)(left?0xc0:0x40);
        cpu_time(12,16,12,12,left?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, sub.w, bcs.s */
        if(!left) cpu_time(16,12);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
        cpu_time(20,20,20,20,20,16,16);                                             /* TONGARA-EXTRAS: 68000 time: loc_3397A: bclr to move.b, rts */
        p[42]&=254u;p[4]&=252u;p[46]|=0x42u;p[32]=0;return S3K_OK;
    }
    int orbit=state[1]!=0;
    cpu_time(12,orbit?10:12);                                                       /* TONGARA-EXTRAS: 68000 time: loc_339A0: tst.b, bne.w */
    if(!orbit){
        cpu_time(12,word(m,S3K_RAM_DEBUG_PLACEMENT)?10:8);                          /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if(word(m,S3K_RAM_DEBUG_PLACEMENT)){cage_release(o,p,state,bit,0);return S3K_OK;}
        uint16_t speed=s3k_be16(p+28);if(speed&0x8000u)speed=(uint16_t)(0u-speed);
        cpu_time(12,(s3k_be16(p+28)&0x8000u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
        if(s3k_be16(p+28)&0x8000u) cpu_time(4);                                     /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(8,speed>=0x300u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(speed<0x300u) cpu_time(16,20,10);                                        /* TONGARA-EXTRAS: 68000 time: move.b, bset, bra.w */
        if(speed>=0x300u) cpu_time(16,(p[42]&2u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: loc_339CC: btst, beq.s */
        if(speed<0x300u){state[1]=1;p[46]|=1u;orbit=1;}
        else if(p[42]&2u){cage_eject(o,p,0x800,0xfe00);cage_release(o,p,state,bit,0);return S3K_OK;}
        else {
            uint16_t y=(uint16_t)(s3k_be16(p+20)-s3k_be16(o+20)+half);
            cpu_time(12,12,12,12,y<span?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_339FC: move.w, sub.w, add.w, cmp.w, blo.s */
            if(y>=span){cage_release(o,p,state,bit,0);return S3K_OK;}
            uint16_t step=s3k_be16(o+26);if(!(step&0x8000u) || y>16u)s3k_put16(p+20,(uint16_t)(s3k_be16(p+20)+step));
            cpu_time(12,(step&0x8000u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_33A50: move.w, bpl.s */
            if(step&0x8000u) cpu_time(8,y<=16u?10:8);                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, bls.s */
            if(!(step&0x8000u) || y>16u) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: add.w */
            cpu_time(8,y>=16u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_33A60: subi.w, bcc.s */
            if(y<16u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: sub.w */
            if(y<16u)s3k_put16(p+20,(uint16_t)(s3k_be16(p+20)+16u-y));
            return cage_pose(m,o,player,state,0,selector);
        }
    }
    cpu_time(12,word(m,S3K_RAM_DEBUG_PLACEMENT)?10:8);                              /* TONGARA-EXTRAS: 68000 time: loc_33ADE: tst.w, bne.s */
    if(word(m,S3K_RAM_DEBUG_PLACEMENT)){cage_release(o,p,state,bit,1);return S3K_OK;}
    cpu_time(8,(controls&0x70u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: andi.w, beq.s */
    if(controls&0x70u) cpu_time(20,16);                                             /* TONGARA-EXTRAS: 68000 time: bset, move.b */
    if(controls&0x70u){p[42]|=2u;p[64]=0;cage_eject(o,p,0x800,0xfe00);cage_release(o,p,state,bit,1);return S3K_OK;}
    cpu_time(16,(p[42]&2u)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_33B1E: btst, bne.s */
    if(p[42]&2u){cage_release(o,p,state,bit,1);return S3K_OK;}
    uint16_t y=(uint16_t)(s3k_be16(p+20)-s3k_be16(o+20)+half);
    cpu_time(12,12,12,12,y<span?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, cmp.w, blo.s */
    if(y>=span) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(y!=span?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(y==span) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,8,(state[0]&127u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
            if(!(state[0]&127u)) { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,16,8,(state[0]&128u)?10:8);                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, tst.b, bmi.s */
                if(!(state[0]&128u)) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
                cpu_time(20,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_33B56: move.w, bset */
            } /* TONGARA-EXTRAS: 68000 time */
        } /* TONGARA-EXTRAS: 68000 time */
    } else { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,(s3k_be16(o+26)&0x8000u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: loc_33BAA: move.w, bpl.s */
        if(s3k_be16(o+26)&0x8000u) cpu_time(8,y<=16u?10:8);                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bls.s */
        if(!(s3k_be16(o+26)&0x8000u) || y>16u) cpu_time(16);                        /* TONGARA-EXTRAS: 68000 time: add.w */
    } /* TONGARA-EXTRAS: 68000 time */
    if(y>=span){
        if(y!=span){cage_release(o,p,state,bit,1);return S3K_OK;}
        if(!(state[0]&127u)){uint16_t vx=(state[0]&128u)?0xff00u:0x100u;s3k_put16(p+24,vx);s3k_put16(p+26,0);s3k_put16(p+28,vx);p[42]|=2u;cage_release(o,p,state,bit,1);return S3K_OK;}
    } else {uint16_t step=s3k_be16(o+26);if(!(step&0x8000u) || y>16u)s3k_put16(p+20,(uint16_t)(s3k_be16(p+20)+step));}
    return cage_pose(m,o,player,state,1,selector);
}
static S3kResult wire_cage(S3kMemory *m,uint32_t object,int initialize,S3kZ80Bus bus,void *user) {
    if(!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    if(initialize) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,12,12,12,4,12,4,16,(o[42]&1u)?10:8);                             /* TONGARA-EXTRAS: 68000 time: Obj_CNZWireCage: moveq to btst, bne.s */
        if(!(o[42]&1u)) cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.l */
    } /* TONGARA-EXTRAS: 68000 time */
    if(initialize){uint16_t height=(uint16_t)(o[44]<<3);s3k_put16(o+56,height);s3k_put16(o+58,(uint16_t)(height*2u));s3k_put16(o+26,(o[42]&1u)?1u:0xffffu);s3k_put32(o,0x3385e);}
    cpu_time(8,8,4,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: loc_3385E: lea, lea, moveq, move.w, bsr.s sub_338C4 */
    uint32_t selector=3;TRY(cage_player(m,object,S3K_RAM_PLAYER_1,48,word(m,S3K_RAM_CTRL_HELD_LOGICAL),&selector,bus,user));
    cpu_time(8,8,4,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, addq.b, move.w, bsr.s sub_338C4 */
    selector=(selector&0xffffff00u)|((selector+1u)&255u);
#if S3K_TONGARA_EXTRAS
    /* TONGARA-EXTRAS: AIZ 1 TREE / CNZ CAGES set to DCRSDK gives Player_2 its own standing bit. The cartridge adds 1
       to the d6 Player_1's pass left, which is the art address when Sonic's frame loaded new art, so Tails is then
       tested with another bit; the Original Edition, and HARDWARE, keep that, as the cartridge does. */
    if (dcrsdk_feature(m,DCRSDK_FEATURE_FIX_TAILS_RIDES)) selector=4;
#endif
    TRY(cage_player(m,object,S3K_RAM_PLAYER_2,52,word(m,S3K_RAM_CTRL_2_HELD_LOGICAL),&selector,bus,user));
    cpu_time(12,8,(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&63u)?10:8);                /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if(!(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&63u)){
        uint16_t x=(uint16_t)(s3k_be16(o+16)-word(m,S3K_RAM_CAMERA_X)+64u),y=(uint16_t)(word(m,S3K_RAM_PLAYER_2+20u)-s3k_be16(o+20)+s3k_be16(o+56)+64u);
        cpu_time(12,12,8,8,x>=0x1c0u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
        if(x<0x1c0u) cpu_time(12,12,12,8,12,8,4,y>=(uint16_t)(s3k_be16(o+58)+128u)?10:8);/* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, addi.w, move.w, addi.w, cmp.w, bhs.s */
        if(x<0x1c0u && y<(uint16_t)(s3k_be16(o+58)+128u)) cpu_time(4,20);           /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if(x<0x1c0u && y<(uint16_t)(s3k_be16(o+58)+128u))TRY(s3k_play_sfx(m,0xc6,bus,user));
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_338BE: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,object);
}
/* Rising platform: loaded riders drive descent; dismount reverses it. */
static S3kResult rising_platform(S3kMemory *m,uint32_t object,uint32_t code,S3kZ80Bus bus,void *user) {
    if(!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    if(code==0x31b9eu) cpu_time(24,16,20,16,16,16,16,20);                           /* TONGARA-EXTRAS: 68000 time: Obj_CNZRisingPlatform: move.l to move.l */
    if(code==0x31b9eu){s3k_put32(o+12,0x230cdc);s3k_put16(o+10,0x43be);o[4]|=4;s3k_put16(o+8,0x280);o[7]=48;o[6]=16;o[30]=6;s3k_put32(o,0x31bd0);code=0x31bd0;}
    if(code==0x31bd0){
        cpu_time(18,12,o[48]?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_31BD0: bsr.s sub_31C0A, move.b, bne.s */
        cpu_time(12,8,(o[42]&24u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
        if(!o[48]){
            if(o[42]&24u) cpu_time(16,16);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
            cpu_time(12,s3k_be16(o+26)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_31C26: tst.w, beq.s */
            if(s3k_be16(o+26)) cpu_time(20);                                        /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
            if(o[42]&24u){o[48]=1;s3k_put16(o+32,0x100);}
            if(s3k_be16(o+26)){s3k_move_sprite2((S3kObject *)(void *)o);uint16_t vy=(uint16_t)(s3k_be16(o+26)+8u);s3k_put16(o+26,vy);if(!(vy&0x8000u)){s3k_put16(o+26,0);s3k_put16(o+32,0x200);}
                cpu_time(20,12,(vy&0x8000u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: addi.w, tst.w, bmi.s */
                if(!(vy&0x8000u)) cpu_time(16,16);                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
            }
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
        } else if(o[42]&24u){
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
            s3k_move_sprite2((S3kObject *)(void *)o);uint16_t vy=s3k_be16(o+26);if(s3k_signed16(vy)<0x200)s3k_put16(o+26,(uint16_t)(vy+24u));
            cpu_time(16,s3k_signed16(vy)>=0x200?10:8);                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
            if(s3k_signed16(vy)<0x200) cpu_time(20);                                /* TONGARA-EXTRAS: 68000 time: addi.w */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_31C6A: jsr ObjCheckFloorDist */
            int16_t distance;uint8_t angle;TRY(s3k_object_floor_distance(m,object,0,0,&distance,&angle));
            cpu_time(4,distance>=0?10:8);                                           /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
            if(distance<0) cpu_time(16,20,16);                                      /* TONGARA-EXTRAS: 68000 time: add.w, move.l, move.w */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            if(distance<0){s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+(uint16_t)distance));s3k_put32(o,0x31bd2);s3k_put16(o+32,0x200);}
        } else {
            cpu_time(16,20,16,4,12);                                                /* TONGARA-EXTRAS: 68000 time: loc_31C86: neg.w, subi.w, move.b, moveq, jmp Play_SFX */
            s3k_put16(o+26,(uint16_t)(0u-s3k_be16(o+26)-0x80u));o[48]=0;TRY(s3k_play_sfx(m,0x75,bus,user));}
    }
    cpu_time(8,8,12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_31BD2: move.w, move.w, move.w, jsr SolidObjectTop */
    TRY(s3k_solid_object_top(m,object,48,17,s3k_be16(o+16),bus,user));
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
    TRY(s3k_animate_sprite(&m->rom,(S3kObject *)(void *)o,0x31bf6,0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,object);
}
static S3kResult trapdoor(S3kMemory *m,uint32_t object,int initialize,S3kZ80Bus bus,void *user) {
    if(!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    if(initialize) cpu_time(24,16,20,16,16,16,20);                                  /* TONGARA-EXTRAS: 68000 time: Obj_CNZTrapDoor: move.l to move.l */
    if(initialize){s3k_put32(o+12,0x230dcc);s3k_put16(o+10,0x43f0);o[4]|=4;s3k_put16(o+8,0x80);o[7]=32;o[6]=8;s3k_put32(o,0x31cca);}
    for(unsigned index=0;index<2u;index++){
        uint8_t *p=RAM(m,index?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);
        uint16_t x=(uint16_t)(s3k_be16(o+16)-s3k_be16(p+16)+32u),y=(uint16_t)(s3k_be16(o+20)-s3k_be16(p+20)+32u);
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bsr.s sub_31CFA */
        cpu_time(12,12,8,8,x>=64u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: sub_31CFA: move.w, sub.w, addi.w, cmpi.w, bhs.s */
        if(x<64u) cpu_time(12,12,8,8,y>=32u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
        if(x<64u && y<32u) cpu_time(16,4,20);                                       /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
        if(x<64u && y<32u){o[32]=1;TRY(s3k_play_sfx(m,0x76,bus,user));}
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
    }
    cpu_time(8,8,12,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, jsr SolidObjectTop */
    TRY(s3k_solid_object_top(m,object,32,9,s3k_be16(o+16),bus,user));
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
    TRY(s3k_animate_sprite(&m->rom,(S3kObject *)(void *)o,0x31d2e,0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,object);
}
/* CNZ water-level floor wraps the existing source-faithful Obj_CorkFloor. */
/* Original water button and its six-step flash actor. */
static S3kResult water_button(S3kMemory *m,uint32_t object,uint32_t code,S3kZ80Bus bus,void *user) {
    uint8_t *o=RAM(m,object);
    if(code==0x65d6eu) cpu_time(8,20);                                              /* TONGARA-EXTRAS: 68000 time: Obj_CNZWaterLevelButton: lea, jsr SetUp_ObjAttributes */
    if(code==0x65d6eu){uint32_t table=0x66402u;TRY(s3k_set_up_obj_attributes(m,object,&table,1));s3k_put32(o,0x65d8cu);s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+4u));
        cpu_time(20,16,8,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, addq.w, lea, jmp Load_PLC_Raw */
        return s3k_load_plc_raw(m,0x65bfcu);}
    cpu_time(18,8,8,8,12,12);                                                       /* TONGARA-EXTRAS: 68000 time: loc_65D8C: bsr.w sub_65DEC, move.w, move.w, move.w, move.w, jmp SolidObjectFull */
    S3kSolidResult solid;TRY(s3k_solid_object_full(m,object,27,4,5,s3k_be16(o+16),0,bus,user,&solid));o[34]=0;
    int flood=(o[42]&24u) && RAM(m,0xfffffaa3u)[0];(void)flood;                     /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,12,8,(o[42]&24u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, andi.b, beq.s */
    if(o[42]&24u) cpu_time(16,12,flood?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, tst.b, beq.s */
    if(flood) cpu_time(16,16,4,20);                                                 /* TONGARA-EXTRAS: 68000 time: clr.b, move.w, moveq, jsr Play_SFX */
    if(o[42]&24u){o[34]=1;if(RAM(m,0xfffffaa3u)[0]){RAM(m,0xfffffaa3u)[0]=0;put(m,S3K_RAM_TARGET_WATER_LEVEL,0xa58);TRY(s3k_play_sfx(m,0x57,bus,user));uint32_t child;uint16_t counter;int found;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        TRY(s3k_allocate_object(m,&child,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found) cpu_time(20,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, st */
        if(found){s3k_put32(RAM(m,child),0x62480);RAM(m,child)[44]=255;}}}
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_65DD0: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,object);
}
static S3kResult cnz_palette_flash(S3kMemory *m,uint32_t object) {
    uint8_t *o=RAM(m,object);
    cpu_time(16,((uint16_t)(s3k_be16(o+46)-1u)&0x8000u)?8:10);                      /* TONGARA-EXTRAS: 68000 time: loc_62480: subq.w, bpl.s */
    if(!((uint16_t)(s3k_be16(o+46)-1u)&0x8000u)) cpu_time(16);                      /* TONGARA-EXTRAS: 68000 time: rts */
    uint16_t timer=(uint16_t)(s3k_be16(o+46)-1u);s3k_put16(o+46,timer);if(!(timer&0x8000u))return S3K_OK;
    unsigned step=o[57];uint32_t palette;
    cpu_time(4,12,8,step>=6u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b, cmpi.b, bhs.s */
    if(step<6u) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,4,22,4,10,(step&1u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: addq.b, add.w, move.w, moveq, btst, beq.s */
        if(step&1u) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(8,8);                                                              /* TONGARA-EXTRAS: 68000 time: loc_624A8: lea, adda.w */
    } else { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,o[44]?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_624BC: tst.b, beq.s */
        if(o[44]) cpu_time(12,18);                                                  /* TONGARA-EXTRAS: 68000 time: lea, bsr.s sub_624AE */
    } /* TONGARA-EXTRAS: 68000 time */
    if(step<6u || o[44]) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,4);                                                              /* TONGARA-EXTRAS: 68000 time: sub_624AE: lea, moveq */
        for(unsigned i=0;i<16u;i++) cpu_time(20,i<15u?10:14);                       /* TONGARA-EXTRAS: 68000 time: loc_624B4: move.l, dbf */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
    } /* TONGARA-EXTRAS: 68000 time */
    if(step>=6u) cpu_time(12);                                                      /* TONGARA-EXTRAS: 68000 time: loc_624CA: jmp Delete_Current_Sprite */
    if(step<6u){o[57]++;const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x624d0u+2u*step,2,&data));s3k_put16(o+46,s3k_be16(data));palette=0x66932u+((step&1u)?64u:0u);}
    else {if(!o[44])return s3k_delete_sprite(m,object);palette=0xa8fbcu+32u;}
    const uint8_t *data;TRY(s3k_rom_slice(&m->rom,palette,64,&data));for(unsigned i=0;i<64;i++)RAM(m,0xfffffc40u)[i]=data[i];
    return step<6u?S3K_OK:s3k_delete_sprite(m,object);
}
static S3kResult water_cork_floor(S3kMemory *m,uint32_t object,uint32_t code) {
    if(!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u)return S3K_BAD_ARGUMENT;
    if(code==0x65d16u) cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: Obj_CNZWaterLevelCorkFloor: jsr Obj_WaitOffscreen */
    if(code==0x65d16u)return s3k_obj_wait_offscreen(m,object,0x65d1cu);
    uint8_t *o=RAM(m,object);
    if(code==0x65d1cu) cpu_time(20,20);                                             /* TONGARA-EXTRAS: 68000 time: move.l, jsr AllocateObjectAfterCurrent */
    if(code==0x65d1cu){s3k_put32(o,0x65d46);uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,object,&child,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found) cpu_time(20,20,20,16,12);                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b, move.w */
        if(found){uint8_t *q=RAM(m,child);s3k_put32(q,0x2a3d0);s3k_put16(q+16,s3k_be16(o+16));s3k_put16(q+20,s3k_be16(o+20));q[44]=1;s3k_put16(o+68,(uint16_t)child);}
    }
    uint32_t target=(uint32_t)s3k_signed16(s3k_be16(o+68)),child_code=0;
    for(unsigned i=0;i<4u;i++){uint8_t byte;TRY(s3k_read8(m,target+i,&byte));child_code=(child_code<<8)|byte;}
    cpu_time(12,20,child_code==0x2a5f8u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_65D46: movea.w, cmpi.l, beq.s */
    if(child_code==0x2a5f8u) cpu_time(12,m->ram[0xfaa2]?10:8);                      /* TONGARA-EXTRAS: 68000 time: loc_65D58: tst.b, bne.s */
    if(child_code==0x2a5f8u && !m->ram[0xfaa2]) cpu_time(16,16);                    /* TONGARA-EXTRAS: 68000 time: st, move.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite or Delete_Sprite_If_Not_In_Range */
    if(child_code==0x2a5f8u){if(!m->ram[0xfaa2]){m->ram[0xfaa2]=255;put(m,S3K_RAM_TARGET_WATER_LEVEL,0x958);}return s3k_delete_sprite(m,object);}
    return s3k_delete_sprite_if_not_in_range(m,object);
}
/* sub_31B18: barrel art cache and original word-count DMA descriptors. */
static S3kResult cannon_dplc(S3kMemory *m,uint8_t *o) {
    cpu_time(12,(o[4]&128u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: sub_31B18: tst.b, bpl.s */
    if(o[4]&128u) cpu_time(4,12,12,o[46]==o[29]?10:8);                              /* TONGARA-EXTRAS: 68000 time: moveq, move.b, cmp.b, beq.s */
    if(!(o[4]&128u) || o[46]==o[29]) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
    uint8_t frame=o[29];if(!(o[4]&128u) || o[46]==frame)return S3K_OK;o[46]=frame;
    const uint8_t *bytes;TRY(s3k_rom_slice(&m->rom,0x31b72u+2u*frame,2,&bytes));uint32_t table=0x31b72u+(uint32_t)s3k_signed16(s3k_be16(bytes));
    TRY(s3k_rom_slice(&m->rom,table,2,&bytes));uint16_t count=s3k_be16(bytes);table+=2u;
    cpu_time(12,12,4,18,8,4,s3k_signed16((uint16_t)(count-1u))<0?10:8);             /* TONGARA-EXTRAS: 68000 time: move.b, lea, add.w, adda.w, move.w, subq.w, bmi.s */
    if(s3k_signed16((uint16_t)(count-1u))<0) cpu_time(16);                          /* TONGARA-EXTRAS: 68000 time: rts */
    if(s3k_signed16((uint16_t)(count-1u))<0)return S3K_OK;
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    uint16_t destination=0x448u*32u;
    for(unsigned i=0;i<count;i++,table+=2u){TRY(s3k_rom_slice(&m->rom,table,2,&bytes));uint16_t descriptor=s3k_be16(bytes),length=(uint16_t)(((descriptor>>8)&240u)+16u);int queued;
        cpu_time(4,8,4,22,8,8,8,18,16,4,4,4,20);                                    /* TONGARA-EXTRAS: 68000 time: loc_31B44: moveq to jsr Add_To_DMA_Queue */
        TRY(s3k_dma_queue_add(m,0x28ce74u+32u*(descriptor&4095u),destination,length,&queued));destination=(uint16_t)(destination+2u*length);
        cpu_time(i+1u<count?10:14);                                                 /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static S3kResult cannon_body(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o=RAM(m,object);uint16_t mode=s3k_be16(o+52);
    cpu_time(12,mode?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: sub_3192C: move.w, bne.s */
    if(!mode) cpu_time(8,8,12,12);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, jmp SolidObjectTop */
    if(mode) cpu_time(4,mode!=1u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
    if(mode>=2u) cpu_time(4,mode!=2u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_31974: subq.w, bne.s */
    if(!mode)return s3k_solid_object_top(m,object,16,41,s3k_be16(o+16),bus,user);
    if(mode==2u){
        cpu_time(16,((uint16_t)(s3k_be16(o+54)-1u)&0x8000u)?8:10);                  /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if((uint16_t)(s3k_be16(o+54)-1u)&0x8000u) cpu_time(16);                     /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,8,(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&3u)?10:8);             /* TONGARA-EXTRAS: 68000 time: loc_31984: move.b, andi.b, bne.s */
        uint16_t timer=(uint16_t)(s3k_be16(o+54)-1u);s3k_put16(o+54,timer);if(timer&0x8000u)s3k_put16(o+52,3);
        if(!(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&3u)){
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
            uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,object,&child,&counter,&found));
            cpu_time(found?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: bne.w */
            if(found) cpu_time(20,20,20,20,12,14,8,20);                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, subi.w, move.b, lsl.b, addi.b, jsr GetSineCosine */
            if(found){uint8_t *q=RAM(m,child);s3k_put32(q,0x1e68e);s3k_put16(q+16,s3k_be16(o+16));s3k_put16(q+20,(uint16_t)(s3k_be16(o+20)-24u));
                int32_t sine,cosine;uint8_t angle=(uint8_t)(o[29]*16u+128u);TRY(s3k_sine_cosine(&m->rom,angle,&sine,&cosine));s3k_put16(q+24,(uint16_t)(cosine*8));s3k_put16(q+26,(uint16_t)(sine*8));
                cpu_time(12,12,12,12);                                              /* TONGARA-EXTRAS: 68000 time: asl.w, asl.w, move.w, move.w */
            }
        }
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    }
    cpu_time(12,16,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_31944 or loc_319CE: move.b, addq.b, jsr GetSineCosine */
    int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,o[38],&sine,&cosine));(void)cosine;o[38]=(uint8_t)(o[38]+2u);o[29]=(uint8_t)((uint16_t)(sine+0x120)>>6);
    cpu_time(8,18,12);                                                              /* TONGARA-EXTRAS: 68000 time: addi.w, lsr.w, move.b */
    if(mode==1u) cpu_time(12,8,(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&31u)?10:8);   /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if(mode==1u && !(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&31u)) cpu_time(4,20);    /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if(mode!=1u) cpu_time(8,o[29]!=4u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if(mode!=1u && o[29]==4u) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: move.w */
    if(mode==1u){if(!(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&31u))TRY(s3k_play_sfx(m,0xc7,bus,user));}
    else if(o[29]==4u)s3k_put16(o+52,0);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static S3kResult cannon_player(S3kMemory *m,uint32_t object,uint32_t player,unsigned index,uint16_t controls) {
    uint8_t *o=RAM(m,object),*p=RAM(m,player),*state=o+48u+index;unsigned mask=8u<<index;
    cpu_time(8,state[0]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: sub_319F4: move.b, bne.s */
    if(!state[0]){
        cpu_time(16,(o[42]&mask)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
        if(o[42]&mask) cpu_time(20,20,16,16,16,16,16,20,20,16,16,16,12);            /* TONGARA-EXTRAS: 68000 time: bclr to move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        unsigned riding=o[42]&mask;o[42]&=(uint8_t)~mask;if(!riding)return S3K_OK;
        p[42]&=247u;s3k_put16(p+16,s3k_be16(o+16));s3k_put16(p+8,0x380);for(unsigned off=24;off<=28;off+=2)s3k_put16(p+off,0);
        p[46]=0x81;p[42]|=6u;p[30]=14;p[31]=7;p[32]=2;state[0]=1;return S3K_OK;
    }
    cpu_time(4,state[0]!=1u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_31A4C: subq.b, bne.s */
    if(state[0]==1u){
        uint16_t velocity=s3k_be16(p+26);s3k_put16(p+26,(uint16_t)(velocity+0x38u));s3k_put32(p+20,s3k_be32(p+20)+(uint32_t)(s3k_signed16(velocity)*256));
        cpu_time(12,20,4,24,24,12,12,s3k_be16(p+20)>s3k_be16(o+20)?8:10);           /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, ext.l, lsl.l, add.l, move.w, cmp.w, bhs.s */
        if(s3k_be16(p+20)>s3k_be16(o+20)) cpu_time(12,16,12);                       /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(s3k_be16(p+20)>s3k_be16(o+20)){s3k_put16(p+20,s3k_be16(o+20));p[32]=0x1c;state[0]=2;}return S3K_OK;
    }
    cpu_time(4,state[0]!=2u?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_31A7C: subq.b, bne.w */
    if(state[0]==2u){
        uint16_t seated=s3k_be16(o+48);(void)seated;                                /* TONGARA-EXTRAS: 68000 time */
        uint16_t aimed=s3k_be16(o+52)==2u;                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,aimed?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if(!aimed) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,seated==0x200u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
            if(seated!=0x200u) cpu_time(16,seated!=0x202u?10:8);                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
            if(seated==0x200u || seated==0x202u) cpu_time(16);                      /* TONGARA-EXTRAS: 68000 time: loc_31A9A: move.w */
            cpu_time(8,(controls&0x70u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_31AA0: andi.w, beq.s */
            if(!(controls&0x70u)) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: rts */
        } /* TONGARA-EXTRAS: 68000 time */
        if(s3k_be16(o+52)!=2u){uint16_t riders=s3k_be16(o+48);if(riders==0x200u || riders==0x202u)s3k_put16(o+52,1);if(!(controls&0x70u))return S3K_OK;}
        cpu_time(12,14,8,20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_31AA6: move.b, lsl.b, addi.b, jsr GetSineCosine */
        int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,(uint8_t)(o[29]*16u+128u),&sine,&cosine));uint16_t vx=(uint16_t)(cosine*16),vy=(uint16_t)(sine*16);
        cpu_time(14,14,12,12,12,20,20,20,16,20,16,16,16,16,12,16,16);               /* TONGARA-EXTRAS: 68000 time: asl.w to move.b, rts */
        s3k_put16(p+24,vx);s3k_put16(p+26,vy);s3k_put16(p+28,vx);s3k_put16(p+16,s3k_be16(o+16));s3k_put16(p+20,(uint16_t)(s3k_be16(o+20)-24u));
        p[46]=0;p[42]|=2u;p[64]=0;p[32]=2;s3k_put16(o+52,2);s3k_put16(o+54,15);state[0]=3;state[2]=8;return S3K_OK;
    }
    cpu_time(16,state[2]!=1u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_31B06: subq.b, bne.s */
    if(state[2]==1u) cpu_time(16,12);                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    state[2]--;if(!state[2]){s3k_put16(p+8,0x100);state[0]=0;}return S3K_OK;
}
static S3kResult circus_cannon(S3kMemory *m,uint32_t object,int initialize,S3kZ80Bus bus,void *user) {
    if(!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    if(initialize) cpu_time(24,16,16,16,16,16,16,20,16,8,16,16,12,20);              /* TONGARA-EXTRAS: 68000 time: Obj_CNZCannon: move.l to move.l */
    if(initialize){s3k_put32(o+12,0x230a32);s3k_put16(o+10,0x4374);o[4]=0x44;s3k_put16(o+8,0x280);o[7]=48;o[6]=48;o[34]=9;s3k_put16(o+22,1);s3k_put16(o+24,s3k_be16(o+16));s3k_put16(o+26,s3k_be16(o+20));s3k_put16(o+28,4);s3k_put32(o,0x318f2);}
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_318F2: bsr.s sub_3192C */
    TRY(cannon_body(m,object,bus,user));
    cpu_time(8,8,4,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, move.w, bsr.w sub_319F4 */
    TRY(cannon_player(m,object,S3K_RAM_PLAYER_1,0,word(m,S3K_RAM_CTRL_HELD_LOGICAL)));
    cpu_time(8,8,4,12,16,word(m,S3K_RAM_TAILS_CPU_ROUTINE)==2u?8:10);               /* TONGARA-EXTRAS: 68000 time: addq.w, lea, moveq, move.w, cmpi.w, bne.s */
    if(word(m,S3K_RAM_TAILS_CPU_ROUTINE)==2u) cpu_time(12);                         /* TONGARA-EXTRAS: 68000 time: move.b */
    if(word(m,S3K_RAM_TAILS_CPU_ROUTINE)==2u)o[49]=0;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3191E: bsr.w sub_319F4 */
    TRY(cannon_player(m,object,S3K_RAM_PLAYER_2,1,word(m,S3K_RAM_CTRL_2_HELD_LOGICAL)));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_31B18 */
    TRY(cannon_dplc(m,o));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,object);
}
/* CNZ vacuum tubes preserve the horizontal low-byte NEG and Tails lift rate. */
static S3kResult vacuum_tube(S3kMemory *m,uint32_t object,uint32_t code,S3kZ80Bus bus,void *user) {
    if(!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    if(code==0x31f30u) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,o[44]?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: Obj_CNZVacuumTube: move.b, beq.s */
        if(o[44]) cpu_time(4,12,20,10);                                             /* TONGARA-EXTRAS: 68000 time: add.b, move.b, move.l, bra.w */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l */
    } /* TONGARA-EXTRAS: 68000 time */
    if(code==0x31f30u){code=o[44]?0x31ff4u:0x31f4cu;if(o[44])o[52]=(uint8_t)(o[44]*2u);s3k_put32(o,code);}
    for(unsigned index=0;index<2u;index++){
        uint8_t *p=RAM(m,index?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);
        if(code==0x31f4cu) cpu_time(8,18);                                          /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_31F62 */
        if(code!=0x31f4cu) cpu_time(8,8,18);                                        /* TONGARA-EXTRAS: 68000 time: lea or addq.w, lea, bsr.w sub_32010 */
        if(code==0x31f4cu){
            uint16_t x=(uint16_t)(s3k_be16(p+16)-s3k_be16(o+16));if(!(o[42]&1u))x=(uint16_t)(0u-x);x=(uint16_t)(x+0x50u);
            cpu_time(12,12,16,(o[42]&1u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: sub_31F62: move.w, sub.w, btst, bne.s */
            if(!(o[42]&1u)) cpu_time(4);                                            /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(8,8,x>=0xa0u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_31F74: addi.w, cmpi.w, bhs.s */
            if(x>=0xa0u) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
            if(x>=0xa0u)continue;
            uint16_t y=(uint16_t)(s3k_be16(p+20)+32u),origin=s3k_be16(o+20);
            cpu_time(12,8,12,y<origin?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, sub.w, bcs.s */
            if(y<origin) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
            if(y<origin)continue;
            y=(uint16_t)(y-origin);
            cpu_time(8,y>=64u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if(y<64u) cpu_time(16,p[5]>=4u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
            if(y<64u && p[5]<4u) cpu_time(12,p[46]?10:8);                           /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if(y>=64u || p[5]>=4u || p[46]) cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: rts */
            if(y>=64u || p[5]>=4u || p[46])continue;
            cpu_time(8,x>=0x50u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: subi.w, bcc.s */
            if(x<0x50u) { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(4,16,16,(o[42]&1u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: not.w, move.w, btst, bne.s */
                if(!(o[42]&1u)) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
                cpu_time(20,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_31FBA: move.w, rts */
            } /* TONGARA-EXTRAS: 68000 time */
            if(x<0x50u){uint16_t speed=(o[42]&1u)?0x1000u:0xf000u;s3k_put16(p+28,speed);s3k_put16(p+24,speed);continue;}
            cpu_time(4,8,16,(o[42]&1u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_31FC2: add.w, addi.w, btst, bne.s */
            if(!(o[42]&1u)) cpu_time(4);                                            /* TONGARA-EXTRAS: 68000 time: neg.w */
            uint16_t shift=(uint16_t)((x-0x50u)*2u+0x60u);if(!(o[42]&1u))shift=(uint16_t)(0u-shift);shift=(uint16_t)((shift&0xff00u)|((0u-shift)&255u));
            shift=(uint16_t)((shift>>4)|((shift&0x8000u)?0xf000u:0u));s3k_put16(p+16,(uint16_t)(s3k_be16(p+16)+shift));
            cpu_time(4,14,16,12,s3k_be16(o+54)?10:8);                               /* TONGARA-EXTRAS: 68000 time: loc_31FD2: neg.b, asr.w, add.w, move.w, bne.s */
            if(!s3k_be16(o+54)) cpu_time(4,20);                                     /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
            uint16_t timer=s3k_be16(o+54);if(!timer)TRY(s3k_play_sfx(m,0x74,bus,user));s3k_put16(o+54,(uint16_t)((timer+1u)&31u));
            cpu_time(16,20,16);                                                     /* TONGARA-EXTRAS: 68000 time: loc_31FE8: addq.w, andi.w, rts */
        } else {
            uint8_t *state=o+48u+index;
            cpu_time(8,state[0]?10:12);                                             /* TONGARA-EXTRAS: 68000 time: sub_32010: move.b, bne.w */
            if(!state[0]){
                uint16_t x=(uint16_t)(s3k_be16(p+16)-s3k_be16(o+16)+24u),y=(uint16_t)(s3k_be16(p+20)-s3k_be16(o+20)+48u);
                cpu_time(12,12,8,8,x>=48u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
                if(x<48u) cpu_time(12,12,8,8,y>=80u?10:8);                          /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
                if(x<48u && y<80u) cpu_time(16,p[5]>=4u?10:8);                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
                if(x<48u && y<80u && p[5]<4u) cpu_time(12,p[46]?10:8);              /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
                if(x>=48u || y>=80u || p[5]>=4u || p[46]) cpu_time(16);             /* TONGARA-EXTRAS: 68000 time: rts */
                if(x>=48u || y>=80u || p[5]>=4u || p[46])continue;
                cpu_time(8,4,8,(uint16_t)(80u-y)<64u?10:8);                         /* TONGARA-EXTRAS: 68000 time: subi.w, neg.w, cmpi.w, blo.s */
                if((uint16_t)(80u-y)>=64u) cpu_time(12,20,8,4,20);                  /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, moveq, jsr Play_SFX */
                uint16_t distance=(uint16_t)(80u-y);if(distance>=64u){state[0]=1;state[2]=o[52];TRY(s3k_play_sfx(m,0x73,bus,user));
                    cpu_time(8);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
                }
                cpu_time(10,16,p[56]==1u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_3206A: asr.w, cmpi.b, beq.s */
                if(p[56]!=1u) cpu_time(8);                                          /* TONGARA-EXTRAS: 68000 time: asr.w */
                cpu_time(16,4,8,x==24u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_32076: sub.w, moveq, cmpi.w, beq.s */
                if(x!=24u) cpu_time(x<24u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: bcs.s */
                if(x>24u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
                if(x!=24u) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: loc_32086: add.w */
                cpu_time(20,16,16,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_3208A: bset, move.b, clr.b, rts */
                distance>>=2;if(p[56]!=1u)distance>>=1;s3k_put16(p+20,(uint16_t)(s3k_be16(p+20)-distance));
                if(x!=24u)s3k_put16(p+16,(uint16_t)(s3k_be16(p+16)+(x<24u?1u:0xffffu)));
                p[42]|=2u;p[32]=15;p[64]=0;
            } else if(state[0]==1u){
                cpu_time(4,8,16,state[2]==1u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: loc_3209C: subq.b, bne.s, subq.b, beq.s */
                if(state[2]==1u) cpu_time(16,12,16);                                /* TONGARA-EXTRAS: 68000 time: loc_320D4: move.w, move.b, rts */
                state[2]--;if(!state[2]){s3k_put16(p+26,0xf800);state[0]=0;continue;}
                cpu_time(20,4,12,12,s3k_be16(p+16)==s3k_be16(o+16)?10:8);           /* TONGARA-EXTRAS: 68000 time: subi.w, moveq, move.w, sub.w, beq.s */
                if(s3k_be16(p+16)!=s3k_be16(o+16)) cpu_time(s3k_be16(p+16)<s3k_be16(o+16)?10:8);/* TONGARA-EXTRAS: 68000 time: bcs.s */
                if(s3k_be16(p+16)>s3k_be16(o+16)) cpu_time(4);                      /* TONGARA-EXTRAS: 68000 time: neg.w */
                if(s3k_be16(p+16)!=s3k_be16(o+16)) cpu_time(16);                    /* TONGARA-EXTRAS: 68000 time: loc_320BC: add.w */
                cpu_time(16,16,16,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_320C0: move.w, move.w, move.w, rts */
                s3k_put16(p+20,(uint16_t)(s3k_be16(p+20)-8u));uint16_t x=s3k_be16(p+16),origin=s3k_be16(o+16);if(x!=origin)s3k_put16(p+16,(uint16_t)(x+(x<origin?1u:0xffffu)));
                for(unsigned off=24;off<=28;off+=2)s3k_put16(p+off,0);
            }
            else cpu_time(4,10,16);                                               /* TONGARA-EXTRAS: 68000 time: loc_3209C: subq.b, bne.s, rts */
        }
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,object);
}
/* CNZ triangular bumpers: original facing/flip and fifteen-frame move lock. */
static S3kResult triangle_bumpers(S3kMemory *m,uint32_t object,int initialize,S3kZ80Bus bus,void *user) {
    if(!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    if(initialize) cpu_time(4,12,12,4,12,20);                                       /* TONGARA-EXTRAS: 68000 time: Obj_CNZTriangleBumpers: moveq to move.l */
    if(initialize){s3k_put16(o+52,o[44]);s3k_put16(o+50,(uint16_t)(o[44]*2u));s3k_put32(o,0x329a6);}
    for(unsigned index=0;index<2u;index++){
        uint8_t *p=RAM(m,index?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);uint16_t x=(uint16_t)(s3k_be16(p+16)-s3k_be16(o+16)+s3k_be16(o+52)),y=(uint16_t)(s3k_be16(p+20)-s3k_be16(o+20)+20u);
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bsr.s sub_329B8 */
        cpu_time(12,12,12,12,x>=s3k_be16(o+50)?10:8);                               /* TONGARA-EXTRAS: 68000 time: sub_329B8: move.w, sub.w, add.w, cmp.w, bhs.s */
        if(x<s3k_be16(o+50)) cpu_time(12,12,8,8,y>=40u?10:8);                       /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
        if(x<s3k_be16(o+50) && y<40u) cpu_time(16,p[5]<4u?10:8);                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
        if(x>=s3k_be16(o+50) || y>=40u || p[5]>=4u) cpu_time(16);                   /* TONGARA-EXTRAS: 68000 time: rts */
        if(x>=s3k_be16(o+50) || y>=40u || p[5]>=4u)continue;
        uint16_t vx=(o[42]&1u)?0xf800u:0x800u,vy=(o[42]&2u)?0x800u:0xf800u;s3k_put16(p+24,vx);s3k_put16(p+26,vy);p[42]=(uint8_t)((p[42]&254u)|(o[42]&1u));s3k_put16(p+50,15);s3k_put16(p+28,vx);
        cpu_time(16,16,20,16,(o[42]&1u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_329E6: move.w, move.w, bset, btst, bne.s */
        if(!(o[42]&1u)) cpu_time(20,16);                                            /* TONGARA-EXTRAS: 68000 time: bclr, neg.w */
        cpu_time(16,(o[42]&2u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_32A0A: btst, beq.s */
        if(o[42]&2u) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16,20,16,(p[42]&4u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_32A16: move.w, move.w, btst, bne.s */
        if(!(p[42]&4u)) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(12,p[39]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_32A30: tst.b, bne.s */
        if(!p[39]) cpu_time(16,16,16,16,16,(p[42]&1u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.b, btst, beq.s */
        if(!p[39] && (p[42]&1u)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: neg.b */
        cpu_time(16,20,20,20,4,12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_32A5A: clr.b, bset, bclr, bclr, moveq, jmp Play_SFX */
        if(!(p[42]&4u))p[32]=0;
        if(!p[39]){p[39]=(uint8_t)((p[42]&1u)?255:1);p[32]=0;p[48]=3;p[49]=8;}
        p[64]=0;p[42]=(uint8_t)((p[42]|2u)&~(16u|32u));TRY(s3k_play_sfx(m,0x7b,bus,user));
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,object);
}
static S3kResult cnz_light_bulb(S3kMemory *m,uint32_t object,uint32_t code) {
    if(!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    if(code==0x31d3au) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(24,16,20,16,16,16,12,RAM(m,S3K_RAM_WATER_FLAG)[0]?10:8);           /* TONGARA-EXTRAS: 68000 time: Obj_CNZLightBulb: move.l to tst.b, bne.s */
        if(!RAM(m,S3K_RAM_WATER_FLAG)[0]) cpu_time(20,10);                          /* TONGARA-EXTRAS: 68000 time: move.l, bra.s */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_31D6E: move.l */
    } /* TONGARA-EXTRAS: 68000 time */
    if(code==0x31d3au){s3k_put32(o+12,0x230e52);s3k_put16(o+10,0x4404);o[4]|=4;s3k_put16(o+8,0x280);o[7]=16;o[6]=16;code=RAM(m,S3K_RAM_WATER_FLAG)[0]?0x31d74u:0x31d8au;s3k_put32(o,code);}
    if(code==0x31d74u) cpu_time(12,12,word(m,S3K_RAM_WATER_LEVEL)>=s3k_be16(o+20)?10:8);/* TONGARA-EXTRAS: 68000 time: loc_31D74: move.w, cmp.w, bhs.s */
    if(code==0x31d74u && word(m,S3K_RAM_WATER_LEVEL)<s3k_be16(o+20)) cpu_time(16,20);/* TONGARA-EXTRAS: 68000 time: move.b, move.l */
    if(code==0x31d74u && word(m,S3K_RAM_WATER_LEVEL)<s3k_be16(o+20)){o[34]=1;s3k_put32(o,0x31d8a);}
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_31D8A: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,object);
}
/* Spiral paths store 8.8 segment time but decrement only its high byte. */
static S3kResult spiral_segment(uint8_t *p,uint8_t *state,uint16_t target_x,uint16_t target_y) {
    int32_t dx=s3k_signed16((uint16_t)(target_x-s3k_be16(p+16))),dy=s3k_signed16((uint16_t)(target_y-s3k_be16(p+20)));
    uint16_t ax=(uint16_t)(dx<0?-dx:dx),ay=(uint16_t)(dy<0?-dy:dy);int32_t speed,time,minor;
    cpu_time(4,4,4,12,dx<0?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_332A2: moveq, move.w, move.w, sub.w, bge.s */
    if(dx<0) cpu_time(4,4);                                                         /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
    cpu_time(4,4,12,dy<0?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_332B2: moveq, move.w, sub.w, bge.s */
    if(dy<0) cpu_time(4,4);                                                         /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
    cpu_time(4,ay<ax?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: loc_332C0: cmp.w, blo.s */
    cpu_time(4,4,12,4);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, swap */
    if(ay>=ax){speed=dy<0?-0xc00:0xc00;time=(dy*65536)/speed;
        cpu_divs(dy*65536,(int16_t)speed,0);                                        /* TONGARA-EXTRAS: 68000 time: divs.w */
        cpu_time(4,4,12,dx?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, beq.s */
        if(dx) cpu_time(4);                                                         /* TONGARA-EXTRAS: 68000 time: swap */
        if(dx) cpu_divs(dx*65536,(int16_t)time,0);                                  /* TONGARA-EXTRAS: 68000 time: divs.w */
        if(!time || time>32767)return S3K_BAD_STREAM;
        minor=dx?(dx*65536)/time:0;s3k_put16(p+24,(uint16_t)minor);s3k_put16(p+26,(uint16_t)speed);}
    else {speed=dx<0?-0xc00:0xc00;time=(dx*65536)/speed;
        cpu_divs(dx*65536,(int16_t)speed,0);                                        /* TONGARA-EXTRAS: 68000 time: divs.w */
        cpu_time(4,4,12,dy?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, beq.s */
        if(dy) cpu_time(4);                                                         /* TONGARA-EXTRAS: 68000 time: swap */
        if(dy) cpu_divs(dy*65536,(int16_t)time,0);                                  /* TONGARA-EXTRAS: 68000 time: divs.w */
        if(!time || time>32767)return S3K_BAD_STREAM;
        minor=dy?(dy*65536)/time:0;s3k_put16(p+26,(uint16_t)minor);s3k_put16(p+24,(uint16_t)speed);}
    cpu_time(12,12,4,(int16_t)time<0?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, tst.w, bpl.s */
    if((int16_t)time<0) cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    s3k_put16(state+2,(uint16_t)time);return S3K_OK;
}
static S3kResult spiral_point(S3kMemory *m,uint32_t table,uint16_t *x,uint16_t *y) {
    const uint8_t *bytes;TRY(s3k_rom_slice(&m->rom,table,4,&bytes));*x=s3k_be16(bytes);*y=s3k_be16(bytes+2);return S3K_OK;
}
static void spiral_move(uint8_t *p) {
    cpu_time(16,16,12,4,24,8,12,4,24,8,16,16,16);                                   /* TONGARA-EXTRAS: 68000 time: loc_3323A: move.l to rts */
    s3k_put32(p+16,s3k_be32(p+16)+(uint32_t)(s3k_signed16(s3k_be16(p+24))*256));
    s3k_put32(p+20,s3k_be32(p+20)+(uint32_t)(s3k_signed16(s3k_be16(p+26))*256));
}
static S3kResult spiral_player(S3kMemory *m,uint8_t *o,uint32_t player,unsigned offset,S3kZ80Bus bus,void *user) {
    uint8_t *p=RAM(m,player),*state=o+offset;
    cpu_time(4,8,14,14);                                                            /* TONGARA-EXTRAS: 68000 time: sub_330EE: moveq, move.b, move.w, jmp */
    switch(state[0]){
    case 0:{
        cpu_time(12,word(m,S3K_RAM_DEBUG_PLACEMENT)?10:12);                         /* TONGARA-EXTRAS: 68000 time: loc_33102: tst.w, bne.w */
        if(word(m,S3K_RAM_DEBUG_PLACEMENT)) cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: rts */
        if(word(m,S3K_RAM_DEBUG_PLACEMENT))return S3K_OK;
        uint16_t x=(uint16_t)(s3k_be16(p+16)-s3k_be16(o+16)+64u),y=(uint16_t)(s3k_be16(p+20)-s3k_be16(o+20)+16u);
        cpu_time(12,12,8,8,x>=128u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
        if(x<128u) cpu_time(12,12,8,8,y>=32u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
        if(x<128u && y<32u) cpu_time(12,p[46]?10:8);                                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(x>=128u || y>=32u || p[46]) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: rts */
        if(x>=128u || y>=32u || p[46])return S3K_OK;
        cpu_time(12,16,16,16,16,16,20,20,16,4,8,x>=64u?10:8);                       /* TONGARA-EXTRAS: 68000 time: addq.b to cmpi.w, bhs.s */
        if(x<64u) cpu_time(4,16);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w, move.b */
        cpu_time(12,12,20,8,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_33174: add.w, move.w, move.w, move.w, jsr Play_SFX */
        state[0]=2;p[46]=0x81;p[32]=2;s3k_put16(p+28,0x800);s3k_put16(p+24,0);s3k_put16(p+26,0);p[42]=(uint8_t)((p[42]&~32u)|2u);
        state[1]=(uint8_t)(x<64u?128:0);s3k_put16(p+16,(uint16_t)(s3k_be16(o+16)+(x<64u?0xffd0u:0x30u)));s3k_put16(p+20,s3k_be16(o+20));TRY(s3k_play_sfx(m,0x3c,bus,user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    }
    case 2:case 4:{
        if(state[0]==2u) cpu_time(12,16,20);                                        /* TONGARA-EXTRAS: 68000 time: loc_3318E: move.b, addq.b, jsr GetSineCosine */
        if(state[0]!=2u) cpu_time(12,20,20);                                        /* TONGARA-EXTRAS: 68000 time: loc_331CA: move.b, addi.b, jsr GetSineCosine */
        int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,state[1],&sine,&cosine));(void)sine;state[1]=(uint8_t)(state[1]+(state[0]==2u?8u:12u));
        uint16_t first=(uint16_t)asr32((uint32_t)cosine,3),second=(uint16_t)((first>>1)|((first&0x8000u)?0x8000u:0u));s3k_put16(p+16,(uint16_t)(s3k_be16(o+16)+first+second));
        cpu_time(12,4,8,4,12,12);                                                   /* TONGARA-EXTRAS: 68000 time: asr.w, move.w, asr.w, add.w, add.w, move.w */
        if(state[0]==2u) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,16,(RAM(m,S3K_RAM_RING_COUNT)[1]&1u)?8:10);                  /* TONGARA-EXTRAS: 68000 time: moveq, btst, beq.s */
            if(RAM(m,S3K_RAM_RING_COUNT)[1]&1u) cpu_time(8);                        /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(12,state[1]!=((RAM(m,S3K_RAM_RING_COUNT)[1]&1u)?128u:0u)?10:8); /* TONGARA-EXTRAS: 68000 time: loc_331BA: cmp.b, bne.s */
            if(state[1]==((RAM(m,S3K_RAM_RING_COUNT)[1]&1u)?128u:0u)) cpu_time(12,16); /* TONGARA-EXTRAS: 68000 time: addq.b, move.w */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
        } /* TONGARA-EXTRAS: 68000 time */
        if(state[0]==2u){if(state[1]==((RAM(m,S3K_RAM_RING_COUNT)[1]&1u)?128u:0u)){state[0]=4;s3k_put16(state+2,0xc0);}return S3K_OK;}
        cpu_time(16,16,s3k_be16(state+2)!=1u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: addq.w, subq.w, bne.s */
        if(s3k_be16(state+2)!=1u) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: rts */
        s3k_put16(p+20,(uint16_t)(s3k_be16(p+20)+2u));uint16_t timer=(uint16_t)(s3k_be16(state+2)-1u);s3k_put16(state+2,timer);if(timer)return S3K_OK;
        cpu_time(4,12,12,s3k_be16(o+16)>=s3k_be16(p+16)?10:8);                      /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, bcc.s */
        if(s3k_be16(o+16)<s3k_be16(p+16)) cpu_time(4);                              /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(12,18);                                                            /* TONGARA-EXTRAS: 68000 time: loc_33202: add.b, bsr.w sub_33272 */
        cpu_time(8,4,12,18,16,16,8,12,8,12,16,8,8,8);                               /* TONGARA-EXTRAS: 68000 time: sub_33272: andi.w to move.w */
        unsigned side=s3k_be16(p+16)>s3k_be16(o+16);unsigned selector=(o[44]+side)&15u;const uint8_t *bytes;TRY(s3k_rom_slice(&m->rom,0x33320u+2u*selector,2,&bytes));uint32_t table=0x33320u+(uint32_t)s3k_signed16(s3k_be16(bytes));
        TRY(s3k_rom_slice(&m->rom,table,2,&bytes));s3k_put16(state+4,(uint16_t)(s3k_be16(bytes)-4u));table+=2u;uint16_t x,y;TRY(spiral_point(m,table,&x,&y));s3k_put16(p+16,x);s3k_put16(p+20,y);table+=4u;s3k_put32(state+6,table);TRY(spiral_point(m,table,&x,&y));TRY(spiral_segment(p,state,x,y));
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: addq.b, rts */
        state[0]=6;return S3K_OK;
    }
    case 6:{
        cpu_time(16,((uint8_t)(state[2]-1u)&128u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: loc_3320E: subq.b, bpl.s */
        state[2]--;if(state[2]&128u){uint32_t table=s3k_be32(state+6);uint16_t x,y;TRY(spiral_point(m,table,&x,&y));s3k_put16(p+16,x);s3k_put16(p+20,y);table+=4u;s3k_put32(state+6,table);
            uint16_t remaining=(uint16_t)(s3k_be16(state+4)-4u);s3k_put16(state+4,remaining);
            cpu_time(16,8,12,8,12,16,16,!remaining?10:8);                           /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, move.w, move.w, move.w, move.l, subq.w, beq.s */
            if(!remaining) cpu_time(20,12,16,16,10);                                /* TONGARA-EXTRAS: 68000 time: loc_33260: andi.w, clr.b, clr.b, clr.b, bra.s */
            if(remaining) cpu_time(8,8,8,10);                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, bra.w loc_332A2 */
            if(!remaining){s3k_put16(p+20,(uint16_t)(s3k_be16(p+20)&0xfffu));state[0]=0;p[46]=0;p[64]=0;spiral_move(p);return S3K_OK;}
            TRY(spiral_point(m,table,&x,&y));return spiral_segment(p,state,x,y);
        }
        spiral_move(p);return S3K_OK;
    }
    default:return S3K_UNMAPPED;
    }
}
static S3kResult spiral_tube(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    if(!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    cpu_time(8,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: Obj_CNZSpiralTube: lea, lea, bsr.s sub_330EE */
    TRY(spiral_player(m,o,S3K_RAM_PLAYER_1,48,bus,user));
    cpu_time(8,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, bsr.s sub_330EE */
    TRY(spiral_player(m,o,S3K_RAM_PLAYER_2,58,bus,user));
    cpu_time(12,12,(uint8_t)(o[48]+o[58])?8:10);                                    /* TONGARA-EXTRAS: 68000 time: move.b, add.b, beq.s */
    if((uint8_t)(o[48]+o[58])) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(12);                                                              /* TONGARA-EXTRAS: 68000 time: loc_330E8: jmp Delete_Sprite_If_Not_In_Range */
    return (uint8_t)(o[48]+o[58])?S3K_OK:s3k_delete_sprite_if_not_in_range(m,object);
}
/* CNZ end-boss magnetic pull preserves the original distance buckets and 16.16 addition. */
S3kResult s3k_cnz_endboss_attract(S3kMemory *m,uint32_t object) {
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(16,(RAM(m,object)[56]&4u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if(!(RAM(m,object)[56]&4u))cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if(!(RAM(m,object)[56]&4u))return S3K_OK;
    for(unsigned i=0;i<2u;i++){
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: lea */
        if(!i)cpu_time(18);                                                         /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6EC50 */
        uint32_t player=i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1;
        uint16_t distance=(uint16_t)(word(m,object+16u)-word(m,player+16u));int positive=!(distance&0x8000u);
        cpu_time(12,12,positive?6:4,positive?10:8);                                 /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, spl, bpl.s */
        if(!positive)cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(!positive)distance=(uint16_t)(0u-distance);
        cpu_time(8,8,(distance&0xffc0u)<0x1c0u?10:8);                               /* TONGARA-EXTRAS: 68000 time: andi.w, cmpi.w, blo.s */
        if((distance&0xffc0u)>=0x1c0u)cpu_time(8);                                  /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(14,18,4,positive?10:8);                                            /* TONGARA-EXTRAS: 68000 time: lsr.w, move.l, tst.b, bne.s */
        if(!positive)cpu_time(6);                                                   /* TONGARA-EXTRAS: 68000 time: neg.l */
        cpu_time(24,16);                                                            /* TONGARA-EXTRAS: 68000 time: add.l, rts */
        distance&=0xffc0u;if(distance>=0x1c0u)distance=0x1c0u;
        const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x6ec7eu+(distance>>4),4,&data));uint32_t delta=s3k_be32(data);
        if(!positive)delta=0u-delta;
        s3k_put32(RAM(m,player+16u),s3k_be32(RAM(m,player+16u))+delta);
    }
    return S3K_OK;
}
static S3kResult endboss_magnet_depth(S3kMemory *m,uint32_t object) {
    uint8_t *o=RAM(m,object);
    cpu_time(12,16,8,((uint8_t)(o[60]+64u)&128u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: move.b, move.w, addi.b, bpl.s */
    if((uint8_t)(o[60]+64u)&128u)cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    s3k_put16(o+8,((uint8_t)(o[60]+64u)&128u)?0x280u:0x200u);
    return S3K_OK;
}
static S3kResult endboss_magnet_frame(S3kMemory *m,uint32_t object) {
    uint8_t *o=RAM(m,object);
    cpu_time(16,o[34]==3u?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if(o[34]==3u)cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if(o[34]==3u)return S3K_OK;
    const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x6ec14u,10,&data));
    cpu_time(12,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: move.b, lea, moveq */
    {unsigned i=0;while(i<5u && o[60]>=data[2u*i]){cpu_time(8,8,8,i<4u?10:14);i++;}if(i<5u)cpu_time(8,10,16,16);else cpu_time(16);}/* TONGARA-EXTRAS: 68000 time: cmp.b, blo.s, addq.w, dbf, then move.b, rts */
    for(unsigned i=0;i<5u;i++)if(o[60]<data[2u*i]){o[34]=data[2u*i+1u];break;}
    return S3K_OK;
}
static S3kResult endboss_debris(S3kMemory *m,uint32_t object,uint32_t code) {
    uint8_t *o=RAM(m,object);uint32_t table=code==0x6e936u?0x6eda8u:0x6edaeu;
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
    TRY(s3k_set_up_obj_attributes(m,object,&table,3));s3k_put32(o,0x85102u);
    if(code==0x6e936u) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20,12,o[44]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, tst.b, beq.s */
        if(o[44]) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jmp Set_IndexedVelocity */
    } /* TONGARA-EXTRAS: 68000 time */
    if(code==0x6e936u){if(o[44])o[4]|=1u;return s3k_set_indexed_velocity(m,object,8);}
    cpu_time(20,12,8,8,12,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.b, lsr.b, addi.b, move.b, moveq, jsr Set_IndexedVelocity */
    o[34]=(uint8_t)((o[44]>>1)+11u);TRY(s3k_set_indexed_velocity(m,object,0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,object);
}

typedef struct {S3kZ80Bus bus;void *user;} CnzEndHost;
static S3kResult endboss_child(S3kMemory *m,uint32_t object,uint32_t table,uint32_t *first,unsigned *made) {
    uint32_t address;uint16_t counter;int found;
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: the port finds the child slot first */
    S3kResult e=s3k_allocate_object_after(m,object,&address,&counter,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: counted again */
    TRY(e);
    unsigned count;TRY(s3k_create_child1_normal(m,object,&table,&count));if(first)*first=address;if(made)*made=count;return S3K_OK;
}
static S3kResult endboss_parent_callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter) {
    (void)user;(void)counter;uint8_t *o=RAM(m,*object);
    switch(code){
    case SYM(loc_6E55A):
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_Setup1 */
        TRY(s3k_swing_setup1(m,*object)); /* fall through */
    case SYM(loc_6E55E):
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, rts */
        o[5]=4;s3k_put16(o+46,180);s3k_put32(o+52,SYM(loc_6E5A4));return S3K_OK;
    case SYM(loc_6E5A4):
        cpu_time(16,20,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, bset, clr.w, rts */
        o[5]=6;o[56]|=2u;s3k_put16(o+24,0);return S3K_OK;
    case SYM(loc_6E632):
        cpu_time(20,16,24,8,12);                                                    /* TONGARA-EXTRAS: 68000 time: bset, move.w, move.l, lea, jmp CreateChild1_Normal */
        o[56]|=4u;s3k_put16(o+46,255);s3k_put32(o+52,SYM(loc_6E650));return endboss_child(m,*object,SYM(ChildObjDat_6EDE4),NULL,NULL);
    case SYM(loc_6E650):
        cpu_time(20,20,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: bclr, bset, move.w, move.l, rts */
        o[56]=(uint8_t)((o[56]&251u)|128u);s3k_put16(o+46,255);s3k_put32(o+52,SYM(loc_6E66C));return S3K_OK;
    case SYM(loc_6E66C):
        cpu_time(16,20,20,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, bclr, bclr, rts */
        o[5]=12;o[56]&=119u;return S3K_OK;
    default:return S3K_UNMAPPED;
    }
}
static S3kResult endboss_parent_wait(S3kMemory *m,uint32_t object,CnzEndHost *h){uint16_t count=0;return s3k_object_wait(m,&object,&count,endboss_parent_callback,h);}
static S3kResult endboss_damage(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o=RAM(m,object);
    cpu_time(12,s3k_be32(o)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.l, beq.s */
    if(s3k_be32(o))cpu_time(12,o[40]?10:8);                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(!s3k_be32(o) || o[40])cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if(!s3k_be32(o) || o[40])return S3K_OK;
    cpu_time(12,o[41]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(!o[41])cpu_time(20,24,12);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.l, jmp BossDefeated_StopTimer */
    if(!o[41]){s3k_put32(o,SYM(Wait_FadeToLevelMusic));s3k_put32(o+52,SYM(loc_6E6C6));return s3k_boss_defeated(m,object,1,bus,user);}
    cpu_time(12,o[32]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(!o[32])cpu_time(16,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
    if(!o[32]){o[32]=32;TRY(s3k_play_sfx(m,(uint8_t)SYM(sfx_BossHit),bus,user));}
    cpu_time(20,4,16,(o[32]&1u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: bset, moveq, btst, bne.s */
    if(!(o[32]&1u))cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(8,12,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr CopyWordData_4 */
    o[42]|=64u;TRY(s3k_copy_word_data(m,SYM(word_6ED0A),SYM(word_6ED12)+((o[32]&1u)?0u:8u),4));o[32]--;
    cpu_time(16,o[32]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if(!o[32])cpu_time(20,20);                                                      /* TONGARA-EXTRAS: 68000 time: bclr, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(!o[32]){o[42]&=191u;o[40]=o[37];}return S3K_OK;
}
static S3kResult endboss_parent(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o=RAM(m,object);CnzEndHost h={bus,user};
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr off_6E4E2 */
    switch(o[5]){
    case 0:{
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        uint32_t table=SYM(ObjDat_CNZEndBoss);TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(16,20,16,24,16,18);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.l, move.w, jsr Swing_Setup1 */
        o[41]=8;s3k_put16(o+58,s3k_be16(o+20));s3k_put16(o+46,127);s3k_put32(o+52,SYM(loc_6E55E));s3k_put16(o+24,0xff00);TRY(s3k_swing_setup1(m,object));
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        uint32_t child;unsigned made;TRY(endboss_child(m,object,SYM(Child1_MakeRoboShip4),&child,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(made)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: move.b */
        if(made)RAM(m,child)[44]=9;
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        TRY(endboss_child(m,object,SYM(ChildObjDat_6EDCC),NULL,NULL));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild3_NormalRepeated */
        int failed;TRY(s3k_create_child3_normal_repeated(m,object,SYM(ChildObjDat_6EDD4),&child,&failed));break;}
    case 2:case 4:{if(o[5]==4){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Find_SonicTails */
        uint16_t direction,vertical,dx,dy;uint32_t player;s3k_find_sonic_tails(m,object,&direction,&vertical,&dx,&dy,&player);
        cpu_time(8,8,(uint16_t)(dx+16u)<32u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: addi.w, cmpi.w, blo.s */
        if((uint16_t)(dx+16u)>=32u) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,20,4,direction?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, bset, tst.w, bne.s */
            if(!direction) cpu_time(4,20);                                          /* TONGARA-EXTRAS: 68000 time: neg.w, bclr */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.w */
        } /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,18);                                                            /* TONGARA-EXTRAS: 68000 time: jmp Swing_MoveWaitNoFall, jsr Swing_UpAndDown */
        if((uint16_t)(dx+16u)>=32u){o[4]|=1u;uint16_t speed=0x100;if(!direction){speed=0xff00;o[4]&=254u;}s3k_put16(o+24,speed);}}
        if(o[5]==2)cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        int turned;TRY(s3k_swing(m,object,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(o[5]==4?10:12);                                                    /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(endboss_parent_wait(m,object,&h));break;}
    case 6:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        int turned;TRY(s3k_swing(m,object,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(16,(o[56]&2u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(!(o[56]&2u))cpu_time(16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.b, clr.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(o[56]&2u)){o[5]=8;s3k_put16(o+24,0);}break;}
    case 8:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        int turned;TRY(s3k_swing(m,object,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);uint16_t x=s3k_be16(o+16),target=word(m,(uint32_t)s3k_signed16(s3k_be16(o+68))+16u);
        cpu_time(12,12,12,x==target?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.w, movea.w, cmp.w, beq.s */
        if(x!=target)cpu_time(x>target?10:8);                                       /* TONGARA-EXTRAS: 68000 time: bhi.s */
        if(x<target)cpu_time(4,12,20,16);                                           /* TONGARA-EXTRAS: 68000 time: addq.w, move.w, bset, rts */
        if(x>target)cpu_time(4,20,12,16);                                           /* TONGARA-EXTRAS: 68000 time: subq.w, bclr, move.w, rts */
        if(x==target)cpu_time(16,20,16,24,16);                                      /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.w, move.l, rts */
        if(x<target){s3k_put16(o+16,(uint16_t)(x+1u));o[4]|=1u;}else if(x>target){s3k_put16(o+16,(uint16_t)(x-1u));o[4]&=254u;}else{o[5]=10;o[56]|=8u;s3k_put16(o+46,191);s3k_put32(o+52,SYM(loc_6E632));}break;}
    case 10:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(endboss_parent_wait(m,object,&h));break;
    case 12:{uint16_t y=(uint16_t)(s3k_be16(o+20)+1u),target=(uint16_t)(word(m,(uint32_t)s3k_signed16(s3k_be16(o+68))+20u)-20u);
        cpu_time(12,4,12,12,8,4,y>=target?10:8);                                    /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, movea.w, move.w, subi.w, cmp.w, bhs.s */
        if(y>=target)cpu_time(16,20,16);                                            /* TONGARA-EXTRAS: 68000 time: move.b, bset, rts */
        if(y<target)cpu_time(12,16);                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        if(y>=target){o[5]=14;o[56]|=8u;}else s3k_put16(o+20,y);break;}
    case 14:{uint16_t y=(uint16_t)(s3k_be16(o+20)-1u);
        cpu_time(12,4,12,y<=s3k_be16(o+58)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, cmp.w, bls.s */
        if(y<=s3k_be16(o+58))cpu_time(20,10);                                       /* TONGARA-EXTRAS: 68000 time: move.w, bra.w */
        if(y>s3k_be16(o+58))cpu_time(12,16);                                        /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        if(y<=s3k_be16(o+58)){s3k_put16(o+20,s3k_be16(o+58));uint16_t count=0;TRY(endboss_parent_callback(&h,m,SYM(loc_6E55A),&object,&count));}else s3k_put16(o+20,y);break;}
    default:return S3K_UNMAPPED;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6EC3A */
    TRY(s3k_cnz_endboss_attract(m,object));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6EC9E */
    TRY(endboss_damage(m,object,bus,user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,object);
}

static S3kResult endboss_ball_callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter) {
    (void)counter;CnzEndHost *h=user;uint8_t *o=RAM(m,*object);if(code!=SYM(loc_6E8B6))return S3K_UNMAPPED;
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    TRY(s3k_play_sfx(m,(uint8_t)SYM(sfx_FloorThump),h->bus,h->user));uint16_t velocity=s3k_be16(o+26);
    cpu_time(12,8,velocity<0x80u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blo.s */
    if(velocity>=0x80u)cpu_time(8,4,12,16);                                         /* TONGARA-EXTRAS: 68000 time: asr.w, neg.w, move.w, rts */
    if(velocity>=0x80u){uint16_t half=(uint16_t)((velocity>>1)|(velocity&0x8000u));s3k_put16(o+26,(uint16_t)(0u-half));return S3K_OK;}
    cpu_time(16,12,12,20,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, movea.w, move.w, bclr, rts */
    o[5]=6;uint8_t *parent=RAM(m,(uint32_t)s3k_signed16(s3k_be16(o+70)));s3k_put16(parent+68,(uint16_t)*object);parent[56]&=253u;return S3K_OK;
}
static S3kResult endboss_ball_cleanup(S3kMemory *m,uint32_t object) {
    uint8_t *o=RAM(m,object),*p=RAM(m,(uint32_t)s3k_signed16(s3k_be16(o+70)));
    cpu_time(12,16,(p[42]&128u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
    if(p[42]&128u)cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: clr.b */
    cpu_time(16,(p[56]&16u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if(p[56]&16u)cpu_time(20,8,12);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, lea, jmp CreateChild1_Normal */
    else cpu_time(16);                                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if(p[42]&128u)o[40]=0;
    if(p[56]&16u){s3k_put32(o,SYM(Delete_Current_Sprite));TRY(endboss_child(m,object,SYM(ChildObjDat_6EDF2),NULL,NULL));}return S3K_OK;
}
static S3kResult endboss_ball(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o=RAM(m,object),*p=RAM(m,(uint32_t)s3k_signed16(s3k_be16(o+70)));CnzEndHost h={bus,user};
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr off_6E844 */
    switch(o[5]){
    case 0:{
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        uint32_t table=SYM(ObjDat3_6ED9C);TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(16,24,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.l, rts */
        o[30]=16;s3k_put32(o+48,SYM(byte_6EE1D));break;}
    case 2:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,object));
        cpu_time(12,16,(p[56]&2u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if(!(p[56]&2u))cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
        if(p[56]&2u){
            cpu_time(16,24,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.l, jsr Find_SonicTails */
            o[5]=4;s3k_put32(o+52,SYM(loc_6E8B6));uint16_t direction,v,dx,dy;uint32_t player;s3k_find_sonic_tails(m,object,&direction,&v,&dx,&dy,&player);
            cpu_time(8,4,direction?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, bne.s */
            if(!direction)cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(12,16);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, rts */
            s3k_put16(o+24,direction?0x100:0xff00);}break;
    case 4:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)(void *)o);
        cpu_time(12,(s3k_be16(o+26)&0x8000u)?10:12);                                /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w */
        if(s3k_be16(o+26)&0x8000u)cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(s3k_be16(o+26)&0x8000u)){
            cpu_time(12,12,8,20);                                                   /* TONGARA-EXTRAS: 68000 time: jmp ObjHitFloor_DoRoutine: tst.w, bmi.s, jsr ObjCheckFloorDist */
            int16_t distance;uint8_t angle;TRY(s3k_object_floor_distance(m,object,0,0,&distance,&angle));
            cpu_time(4,distance<0?10:8);                                            /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
            if(distance>=0)cpu_time(distance==0?10:8);                              /* TONGARA-EXTRAS: 68000 time: beq.s */
            if(distance>0)cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
            if(distance<=0)cpu_time(16,16,8);                                       /* TONGARA-EXTRAS: 68000 time: add.w, movea.l, jmp */
            if(distance<=0){s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+(uint16_t)distance));uint16_t counter=0;TRY(endboss_ball_callback(&h,m,s3k_be32(o+52),&object,&counter));}}break;}
    case 6:
        cpu_time(12,16,(p[56]&8u)?10:8,16);                                         /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s, move.b or rts */
        if(p[56]&8u)cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
        if(p[56]&8u)o[5]=8;
        break;
    case 8:
        cpu_time(12,16,(p[56]&8u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
        if(p[56]&8u)cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawMultiDelay */
        if(!(p[56]&8u))cpu_time(16,16,10,16,16,16);                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bra.w, clr.b, clr.b, rts */
        if(p[56]&8u){uint16_t counter=0;int changed;TRY(s3k_animate_raw_multi_delay(m,&object,0,1,&counter,endboss_ball_callback,&h,&changed));}else{o[5]=10;o[34]=4;o[36]=0;o[35]=0;}break;
    case 10:{
        cpu_time(12,20,(p[56]&8u)?10:8,16);                                         /* TONGARA-EXTRAS: 68000 time: movea.w, bclr, bne.s, move.b or rts */
        if(p[56]&8u)cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
        unsigned old=p[56]&8u;p[56]&=247u;if(old)o[5]=2;break;}
    default:return S3K_UNMAPPED;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6ED22 */
    TRY(endboss_ball_cleanup(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,object);
}

static S3kResult endboss_magnet_callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter) {
    (void)user;(void)counter;uint8_t *o=RAM(m,*object);
    if(code==SYM(loc_6EA1A))cpu_time(16,16,16);                                     /* TONGARA-EXTRAS: 68000 time: addq.b, move.w, rts */
    if(code==SYM(loc_6EA1A)){o[64]++;s3k_put16(o+46,64);return S3K_OK;}
    if(code==SYM(loc_6EA70)) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,o[64]==1?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if(o[64]==1) cpu_time(16,20,16);                                            /* TONGARA-EXTRAS: 68000 time: move.b, bclr, rts */
        else cpu_time(16,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: subq.b, move.w, rts */
    } /* TONGARA-EXTRAS: 68000 time */
    if(code==SYM(loc_6EA70)){if(o[64]==1){o[5]=10;o[56]&=127u;}else{o[64]--;s3k_put16(o+46,64);}return S3K_OK;}
    return S3K_UNMAPPED;
}
static S3kResult endboss_magnet_animate(S3kMemory *m,uint32_t object){uint16_t count=0;int changed;return s3k_animate_raw_multi_delay(m,&object,0,1,&count,endboss_magnet_callback,NULL,&changed);}
static S3kResult endboss_magnet_position(S3kMemory *m,uint32_t object) {
    uint8_t *o=RAM(m,object),*p=RAM(m,(uint32_t)s3k_signed16(s3k_be16(o+70)));unsigned angle=o[60],quarter=angle>>6,index=quarter==0?angle:quarter==1?127u-angle:quarter==2?(angle&63u):255u-angle;
    cpu_time(12,20,4,12,4,12,8,14,14);                                              /* TONGARA-EXTRAS: 68000 time: lea, jsr MoveSprite_AngleXLookupOffset: moveq, move.b, move.b, rol.b, andi.w, move.w, jmp */
    if(quarter==0)cpu_time(14,10);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, bra.w */
    if(quarter==1)cpu_time(4,4,14,10);                                              /* TONGARA-EXTRAS: 68000 time: moveq, sub.w, move.b, bra.w */
    if(quarter==2)cpu_time(4,8,14,4,10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, move.b, neg.w, bra.w */
    if(quarter==3)cpu_time(8,4,14,4,10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, move.b, neg.w, bra.w */
    cpu_time(12,12,12,4,4,16,(p[4]&1u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, move.b, ext.w, add.w, btst, beq.s */
    if(p[4]&1u)cpu_time(4);                                                         /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(4,12,12,12,4,4,12,16);                                                 /* TONGARA-EXTRAS: 68000 time: add.w, move.w, move.w, move.b, ext.w, add.w, move.w, rts */
    const uint8_t *data;TRY(s3k_rom_slice(&m->rom,SYM(CNZEndBossMagnet_AngleX)+index,1,&data));uint16_t offset=quarter>=2?(uint16_t)(0u-*data):*data;
    if(p[4]&1u)offset=(uint16_t)(0u-offset);
    s3k_put16(o+16,(uint16_t)(s3k_be16(p+16)+(uint16_t)(int16_t)(int8_t)o[SYM(child_dx)]+offset));
    s3k_put16(o+20,(uint16_t)(s3k_be16(p+20)+(uint16_t)(int16_t)(int8_t)o[SYM(child_dy)]));return S3K_OK;
}
static S3kResult endboss_magnet_cleanup(S3kMemory *m,uint32_t object) {
    uint8_t *o=RAM(m,object),*p=RAM(m,(uint32_t)s3k_signed16(s3k_be16(o+70)));
    cpu_time(12,16,(p[42]&128u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
    if(p[42]&128u)cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: clr.b */
    cpu_time(16,(p[56]&16u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if(p[56]&16u)cpu_time(20,16,16,20,4,12);                                        /* TONGARA-EXTRAS: 68000 time: bset, move.b, clr.b, move.l, moveq, jmp Set_IndexedVelocity */
    else cpu_time(16);                                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if(p[42]&128u)o[40]=0;
    if(p[56]&16u){o[42]|=128u;o[34]=1;o[40]=0;s3k_put32(o,SYM(Obj_FlickerMove));TRY(s3k_set_indexed_velocity(m,object,0));}return S3K_OK;
}
static S3kResult endboss_magnet(S3kMemory *m,uint32_t object) {
    uint8_t *o=RAM(m,object),*p=RAM(m,(uint32_t)s3k_signed16(s3k_be16(o+70)));
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr off_6E986 */
    switch(o[5]){
    case 0:{
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        uint32_t table=SYM(ObjDat3_6EDB4);TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(12,16,12,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, lsl.b, move.b, move.l, rts */
        o[60]=(uint8_t)(o[44]<<5);s3k_put32(o+48,SYM(byte_6EE0E));break;}
    case 2:
        cpu_time(12,16,(p[56]&8u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if(p[56]&8u)cpu_time(16,16,16,24,20);                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.l, move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(p[56]&8u){o[5]=4;o[64]=1;s3k_put16(o+46,64);s3k_put32(o+52,SYM(loc_6EA1A));o[58]=o[60];}break;
    case 4:
        cpu_time(12,16,(p[56]&4u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if(p[56]&4u)cpu_time(16,8,20);                                              /* TONGARA-EXTRAS: 68000 time: move.b, lea, jsr CreateChild1_Normal */
        if(!(p[56]&4u))cpu_time(12,16,20);                                          /* TONGARA-EXTRAS: 68000 time: move.b, add.b, jsr Animate_RawMultiDelay */
        if(p[56]&4u){o[5]=6;uint32_t child;TRY(endboss_child(m,object,SYM(ChildObjDat_6EDDC),&child,NULL));
            cpu_time(20,16);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, rts */
            RAM(m,child)[44]=o[44];}else{o[60]=(uint8_t)(o[60]+o[64]);TRY(endboss_magnet_animate(m,object));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
            uint16_t count=0;TRY(s3k_object_wait(m,&object,&count,endboss_magnet_callback,NULL));}break;
    case 6:
        cpu_time(12,16,(p[56]&4u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
        if(p[56]&4u)cpu_time(12,16,12);                                             /* TONGARA-EXTRAS: 68000 time: move.b, add.b, jmp Animate_RawMultiDelay */
        if(!(p[56]&4u))cpu_time(16,20,16,24,16);                                    /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.w, move.l, rts */
        if(p[56]&4u){o[60]=(uint8_t)(o[60]+o[64]);TRY(endboss_magnet_animate(m,object));}else{o[5]=8;o[56]|=128u;s3k_put16(o+46,64);s3k_put32(o+52,SYM(loc_6EA70));}break;
    case 8:{
        cpu_time(12,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, add.b, jsr Animate_RawMultiDelay */
        o[60]=(uint8_t)(o[60]+o[64]);TRY(endboss_magnet_animate(m,object));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        uint16_t count=0;TRY(s3k_object_wait(m,&object,&count,endboss_magnet_callback,NULL));break;}
    case 10:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(endboss_magnet_animate(m,object));
        cpu_time(12,4,12,12,(uint8_t)(o[60]+1u)==o[58]?10:8,16);                    /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, move.b, cmp.b, beq.s, rts or move.b */
        if((uint8_t)(o[60]+1u)==o[58])cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: rts */
        o[60]++;if(o[60]==o[58])o[5]=12;break;
    case 12:
        cpu_time(12,16,(p[56]&8u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
        if(p[56]&8u)cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawMultiDelay */
        if(!(p[56]&8u))cpu_time(16,16,16,16,16);                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.b, clr.b, clr.b, rts */
        if(p[56]&8u)TRY(endboss_magnet_animate(m,object));else{o[5]=2;o[34]=1;o[36]=0;o[35]=0;}break;
    default:return S3K_UNMAPPED;
    }
    TRY(endboss_magnet_position(m,object));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6EBD8 */
    TRY(endboss_magnet_depth(m,object));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6EBF0 */
    TRY(endboss_magnet_frame(m,object));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6ED4C */
    TRY(endboss_magnet_cleanup(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,object);
}

static S3kResult endboss_attack_cleanup(S3kMemory *m,uint32_t object){uint8_t *p=RAM(m,(uint32_t)s3k_signed16(word(m,object+70u)));
    cpu_time(12,16,(p[56]&128u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
    if(!(p[56]&128u))cpu_time(16,(p[42]&128u)?10:8);                                /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    cpu_time((p[56]&128u)||(p[42]&128u)?12:16);                                     /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite or rts */
    return (p[56]&128u)||(p[42]&128u)?s3k_go_delete_sprite(m,object):S3K_OK;}
static S3kResult endboss_attack_callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){(void)user;(void)counter;if(code!=SYM(loc_6EB34))return S3K_UNMAPPED;uint8_t *o=RAM(m,*object);
    cpu_time(16,12,4,12,8,20,16,16);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.b, addq.b, move.b, andi.b, andi.b, or.b, rts */
    o[34]=9;o[57]++;o[4]=(uint8_t)((o[4]&252u)|(o[57]&3u));return S3K_OK;}
static S3kResult endboss_attack(S3kMemory *m,uint32_t object,uint32_t code,S3kZ80Bus bus,void *user){
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o=RAM(m,object);
    if(code==SYM(loc_6EADA))cpu_time(8,20);                                         /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    if(code==SYM(loc_6EADA)){uint32_t table=SYM(ObjDat3_6EDC0);TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(20,24,24,16,(o[44]&2u)?8:10,20,10);                                /* TONGARA-EXTRAS: 68000 time: bset, move.l, move.l, btst, beq.s, move.l, bra.w */
        o[43]|=32u;s3k_put32(o+48,SYM(byte_6EE2C));s3k_put32(o+52,SYM(loc_6EB34));s3k_put32(o,(o[44]&2u)?SYM(loc_6EB0C):SYM(loc_6EB16));return endboss_attack_cleanup(m,object);}
    if(code==SYM(loc_6EB0C))cpu_time(20,10);                                        /* TONGARA-EXTRAS: 68000 time: move.l, bra.w */
    if(code==SYM(loc_6EB0C)){s3k_put32(o,SYM(loc_6EB16));return endboss_attack_cleanup(m,object);}
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX_Continuous */
    vints=RAM(m,SYM(V_int_run_count)+3u)[0];                                        /* TONGARA-EXTRAS: 68000 time: the move.b's read */
    cpu_time(12,8,(vints&15u)?10:12);                                               /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.w */
    cpu_time((vints&15u)?16:12);                                                    /* TONGARA-EXTRAS: 68000 time: rts or jmp Play_SFX */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if(!(vints&15u))TRY(s3k_play_sfx(m,(uint8_t)SYM(sfx_GravityMachine),bus,user)); /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if(!(RAM(m,SYM(V_int_run_count)+3u)[0]&15u))TRY(s3k_play_sfx(m,(uint8_t)SYM(sfx_GravityMachine),bus,user));
#endif
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,object));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
    uint16_t count=0;TRY(s3k_animate_raw(m,&object,&count,endboss_attack_callback,NULL));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6EC1E */
    TRY(endboss_attack_cleanup(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,object);
}

static S3kResult endboss_ending(S3kMemory *m,uint32_t object,uint32_t code,S3kZ80Bus bus,void *user);
static S3kResult endboss_ending_callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){(void)counter;CnzEndHost *h=user;return endboss_ending(m,*object,code,h->bus,h->user);}
static S3kResult endboss_simple_child(S3kMemory *m,uint32_t object,uint32_t table){unsigned made;return s3k_create_child6_simple(m,object,&table,&made);}
static S3kResult endboss_ending(S3kMemory *m,uint32_t object,uint32_t code,S3kZ80Bus bus,void *user){
    uint8_t *o=RAM(m,object);
    switch(code){
    case SYM(loc_6E6C6):
        cpu_time(20,20,24,8,12);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, bset, move.l, lea, jmp CreateChild1_Normal */
        s3k_put32(o,SYM(Obj_Wait));o[56]|=16u;s3k_put32(o+52,SYM(loc_6E6E4));return endboss_child(m,object,SYM(ChildObjDat_6EE00),NULL,NULL);
    case SYM(loc_6E6E4):{
        cpu_time(20,16,16,12,8,12,20);                                              /* TONGARA-EXTRAS: 68000 time: move.l, st, clr.b, move.w, addi.w, move.w, jsr AllocateObject */
        s3k_put32(o,SYM(loc_6E724));RAM(m,SYM(_unkFAA8))[0]=255;RAM(m,S3K_RAM_BOSS_FLAG)[0]=0;put(m,SYM(Camera_stored_max_X_pos),(uint16_t)(word(m,SYM(_unkFAB4))+0x190u));uint32_t child;uint16_t count;int found;TRY(s3k_allocate_object(m,&child,&count,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20,16,16);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild6_Simple */
        if(found){s3k_put32(RAM(m,child),SYM(Obj_EggCapsule));put(m,child+16u,0x4990);put(m,child+20u,0x2e0);}return endboss_simple_child(m,object,SYM(Child6_IncLevX));}
    case SYM(loc_6E724):
        cpu_time(20,12,RAM(m,SYM(_unkFAA8))[0]?10:12);                              /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, bne.w */
        if(RAM(m,SYM(_unkFAA8))[0])cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: rts */
        put(m,S3K_RAM_CAMERA_MIN_X,word(m,S3K_RAM_CAMERA_X));if(RAM(m,SYM(_unkFAA8))[0])return S3K_OK;
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, jsr Restore_PlayerControl */
        s3k_put32(o,SYM(loc_6E778));s3k_restore_player_control(m,S3K_RAM_PLAYER_1);
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Restore_PlayerControl2 */
        s3k_restore_player_control(m,S3K_RAM_PLAYER_2);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Restore_LevelMusic */
        TRY(s3k_restore_level_music(m,bus,user));
        cpu_time(16,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, lea, jsr CreateChild6_Simple */
        put(m,SYM(Camera_stored_min_Y_pos),0x200);TRY(endboss_simple_child(m,object,SYM(Child6_DecLevY)));
        cpu_time(12,8,12,12,12);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, move.w, lea, jmp CreateChild6_Simple */
        put(m,SYM(Camera_stored_max_X_pos),(uint16_t)(word(m,SYM(_unkFAB4))+0x310u));return endboss_simple_child(m,object,SYM(Child6_IncLevX));
    case SYM(loc_6E778):{
        cpu_time(16,word(m,S3K_RAM_PLAYER_1+16u)<0x4a30u?10:8);                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(word(m,S3K_RAM_PLAYER_1+16u)<0x4a30u)cpu_time(16);                       /* TONGARA-EXTRAS: 68000 time: rts */
        if(word(m,S3K_RAM_PLAYER_1+16u)<0x4a30u)return S3K_OK;
        cpu_time(20,12,8,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, lea, move.w, jsr Queue_Kos_Module */
        s3k_put32(o,SYM(loc_6E7B6));TRY(s3k_queue_kos_module(m,SYM(ArtKosM_BadnikExplosion),(uint16_t)(SYM(ArtTile_Explosion)*32u)));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        uint32_t child;uint16_t count;int found;TRY(s3k_allocate_object(m,&child,&count,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(12,20,16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.w, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(found){s3k_put16(o+68,(uint16_t)child);s3k_put32(RAM(m,child),SYM(Obj_CNZCannon));put(m,child+16u,0x4b20);put(m,child+20u,0x2a8);}return S3K_OK;}
    case SYM(loc_6E7B6):
        cpu_time(20,12,16,RAM(m,(uint32_t)s3k_signed16(s3k_be16(o+68)))[48]!=1?10:12);/* TONGARA-EXTRAS: 68000 time: move.w, movea.w, cmpi.b, bne.w */
        if(RAM(m,(uint32_t)s3k_signed16(s3k_be16(o+68)))[48]!=1)cpu_time(16);       /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(20,8,12,16,16,16);                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, st, rts */
        put(m,S3K_RAM_CAMERA_MIN_X,word(m,S3K_RAM_CAMERA_X));if(RAM(m,(uint32_t)s3k_signed16(s3k_be16(o+68)))[48]!=1)return S3K_OK;s3k_put32(o,SYM(loc_6E7E4));put(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS,0x200);s3k_put16(o+46,191);RAM(m,S3K_RAM_CTRL_1_LOCKED)[0]=255;return S3K_OK;
    case SYM(loc_6E7E4):{uint16_t timer=(uint16_t)(s3k_be16(o+46)-1u);s3k_put16(o+46,timer);
        int ready=RAM(m,(uint32_t)s3k_signed16(s3k_be16(o+68)))[38]==0x12u;         /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,(timer&0x8000u)?12:10);                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
        if(timer&0x8000u)cpu_time(12,16,ready?12:10);                               /* TONGARA-EXTRAS: 68000 time: movea.w, cmpi.b, bne.w */
        if((timer&0x8000u) && ready)cpu_time(20,16,16);                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, st */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(timer&0x8000u) || RAM(m,(uint32_t)s3k_signed16(s3k_be16(o+68)))[38]!=0x12u)return S3K_OK;
        s3k_put32(o,SYM(loc_6E80C));put(m,SYM(Ctrl_1_logical),0x7070);RAM(m,S3K_RAM_CTRL_1_LOCKED)[0]=255;return S3K_OK;}
    case SYM(loc_6E80C):
        cpu_time(12,8,12,(uint16_t)(word(m,S3K_RAM_CAMERA_Y)+32u)<word(m,S3K_RAM_PLAYER_1+20u)?10:12);/* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blo.w */
        if((uint16_t)(word(m,S3K_RAM_CAMERA_Y)+32u)<word(m,S3K_RAM_PLAYER_1+20u))cpu_time(16);/* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(8,20,12,12,16,16,16,16,12);                                   /* TONGARA-EXTRAS: 68000 time: move.w, jsr StartNewLevel: move.w to rts, jmp Go_Delete_Sprite_2 */
        if((uint16_t)(word(m,S3K_RAM_CAMERA_Y)+32u)<word(m,S3K_RAM_PLAYER_1+20u))return S3K_OK;
        put(m,S3K_RAM_CURRENT_ZONE,0x500);put(m,S3K_RAM_APPARENT_ZONE_AND_ACT,0x500);put(m,S3K_RAM_RESTART_LEVEL,1);RAM(m,S3K_RAM_LAST_STAR_POST)[0]=0;RAM(m,S3K_RAM_SPECIAL_BONUS_ENTRY)[0]=0;return s3k_go_delete_sprite2(m,object);
    default:return S3K_UNMAPPED;
    }
}

static void cnz_scene_jump(uint8_t *o){
    cpu_time(16,16,24,16,16,16,16,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_62080: move.w, move.w, move.l, clr.b, clr.b, move.b, move.b, rts */
    s3k_put16(o+24,0xff00);s3k_put16(o+26,0xfc00);s3k_put32(o+48,SYM(byte_666AF));o[36]=0;o[35]=0;o[34]=8;o[30]=19;}
static void cnz_scene_laugh(uint8_t *o){
    cpu_time(24,16,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_62056: move.l, clr.b, clr.b, move.b, rts */
    s3k_put32(o+48,SYM(byte_666B9));o[36]=0;o[35]=0;o[34]=28;}
static S3kResult cnz_scene_b_callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){(void)user;(void)counter;uint8_t *o=RAM(m,*object);switch(code){case SYM(loc_625A6):
    cpu_time(16,16,24,10);                                                          /* TONGARA-EXTRAS: 68000 time: loc_625A6: move.b, move.w, move.l, bra.w loc_62080 */
    o[5]=8;s3k_put16(o+46,127);s3k_put32(o+52,SYM(loc_625CA));cnz_scene_jump(o);return S3K_OK;case SYM(loc_625CA):
    cpu_time(16,16,16,24,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_625CA: move.b, clr.b, clr.b, move.l, rts */
    o[5]=12;o[35]=0;o[36]=0;s3k_put32(o+48,SYM(byte_6669F));return S3K_OK;default:return S3K_UNMAPPED;}}
static S3kResult cnz_scene_b_raw(S3kMemory *m,uint32_t object){uint16_t count=0;return s3k_animate_raw(m,&object,&count,cnz_scene_b_callback,NULL);}
static S3kResult cnz_scene_b(S3kMemory *m,uint32_t object,uint32_t code,S3kZ80Bus bus,void *user){
    (void)bus;(void)user;uint8_t *o=RAM(m,object),*p=RAM(m,S3K_RAM_PLAYER_1);
    if(code==SYM(CutsceneKnux_CNZ2B)) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,p[SYM(character_id)]==2u?10:12);                                /* TONGARA-EXTRAS: 68000 time: CutsceneKnux_CNZ2B: cmpi.b, beq.w */
        if(p[SYM(character_id)]==2u) cpu_time(12);                                  /* TONGARA-EXTRAS: 68000 time: CutsceneKnux_Delete: jmp Delete_Current_Sprite */
        else cpu_time(8,20);                                                        /* TONGARA-EXTRAS: 68000 time: lea, jsr Check_CameraInRange */
    } /* TONGARA-EXTRAS: 68000 time */
    if(code==SYM(CutsceneKnux_CNZ2B)){if(p[SYM(character_id)]==2u)return s3k_delete_sprite(m,object);int alive;TRY(s3k_boss_check_camera_in_range(m,object,SYM(word_62520),SYM(CutsceneKnux_CNZ2B)+20u,&alive));if(!alive)return S3K_OK;}
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    switch(o[5]){
    case 0:{uint32_t table=SYM(ObjSlot_CutsceneKnux);int allocated;
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_62528: lea, jsr SetUp_ObjAttributesSlotted */
        TRY(s3k_set_up_obj_attributes_slotted(m,object,&table,&allocated));if(!allocated)return S3K_OK;put(m,SYM(Ctrl_1_logical),0);RAM(m,S3K_RAM_CTRL_1_LOCKED)[0]=255;p[46]=128;uint32_t child;uint16_t count;int found;
        cpu_time(16,16,16,18,20);                                                   /* TONGARA-EXTRAS: 68000 time: clr.w, st, move.b, bsr.w sub_65DD6, jsr AllocateObject */
        TRY(s3k_allocate_object(m,&child,&count,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found) cpu_time(20,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
        cpu_time(16,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: locret_65DEA: rts, lea, jmp PalLoad_Line1 */
        if(found){s3k_put32(RAM(m,child),SYM(Obj_Song_Fade_Transition));RAM(m,child)[44]=(uint8_t)SYM(mus_Knuckles);}uint32_t palette=SYM(Pal_CutsceneKnux);TRY(s3k_pal_load_line1(m,&palette));break;}
    case 2:
        cpu_time(8,16,s3k_be16(p+16)<0x4728u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: loc_6254E: lea, cmpi.w, blo.s */
        if(s3k_be16(p+16)>=0x4728u) cpu_time(16,(p[42]&2u)?10:8);                   /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if(s3k_be16(p+16)>=0x4728u && (p[42]&2u)) cpu_time(16);                     /* TONGARA-EXTRAS: 68000 time: loc_62564: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(s3k_be16(p+16)>=0x4728u && (p[42]&2u))o[5]=4;
        break;
    case 4:
        cpu_time(16,16,s3k_be16(p+16)>=0x4760u?10:8);                               /* TONGARA-EXTRAS: 68000 time: loc_6256C: move.w, cmpi.w, bhs.s */
        if(s3k_be16(p+16)>=0x4760u) cpu_time(16,16,8,16,16,16,16,24);               /* TONGARA-EXTRAS: 68000 time: loc_6257C: move.b, clr.w, lea, clr.w, clr.w, clr.w, move.w, move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        put(m,SYM(Ctrl_1_logical),0x0808);if(s3k_be16(p+16)>=0x4760u){o[5]=6;put(m,SYM(Ctrl_1_logical),0);s3k_put16(p+24,0);s3k_put16(p+26,0);s3k_put16(p+28,0);s3k_put16(o+46,31);s3k_put32(o+52,SYM(loc_625A6));}break;
    case 6:{uint16_t count=0;
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_62014: jmp Obj_Wait */
        TRY(s3k_object_wait(m,&object,&count,cnz_scene_b_callback,NULL));break;}
    case 8:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_620AA: jsr Animate_Raw */
        TRY(cnz_scene_b_raw(m,object));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)(void *)o);
        cpu_time(12,(s3k_be16(o+26)&0x8000u)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(s3k_be16(o+26)&0x8000u) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(s3k_be16(o+26)&0x8000u)){int16_t distance;uint8_t angle;
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
            TRY(s3k_object_floor_distance(m,object,0,0,&distance,&angle));
            cpu_time(4,distance>=0?10:8);                                           /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
            if(distance>=0) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
            else { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(20,(o[56]&4u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: bset, bne.s */
                if(o[56]&4u) cpu_time(16,16,10);                                    /* TONGARA-EXTRAS: 68000 time: loc_620D8: addq.b, add.w, bra.w loc_62056 */
                else cpu_time(16,16,16);                                            /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w, rts */
            } /* TONGARA-EXTRAS: 68000 time */
            if(distance<0){unsigned old=o[56]&4u;o[56]|=4u;if(old){o[5]=(uint8_t)(o[5]+2u);s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+(uint16_t)distance));cnz_scene_laugh(o);}else{s3k_put16(o+24,(uint16_t)(0u-s3k_be16(o+24)));s3k_put16(o+26,(uint16_t)(0u-s3k_be16(o+26)));}}}break;
    case 10:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_625BE: jsr Animate_Raw */
        TRY(cnz_scene_b_raw(m,object));uint16_t count=0;
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(s3k_object_wait(m,&object,&count,cnz_scene_b_callback,NULL));break;}
    case 12:
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_625E2: addq.w, jsr Animate_Raw */
        s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)+4u));TRY(cnz_scene_b_raw(m,object));
        cpu_time(12,(o[4]&128u)?10:12);                                             /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.w */
        if(o[4]&128u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: locret_6206C: rts */
        if(!(o[4]&128u)) cpu_time(16,16,12,20);                                     /* TONGARA-EXTRAS: 68000 time: move.b, clr.b, lea, jsr PalLoad_Line1 */
        if(!(o[4]&128u)){o[5]=14;p[46]=0;uint32_t palette=SYM(Pal_CNZ);TRY(s3k_pal_load_line1(m,&palette));uint32_t child;uint16_t count;int found;
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
            TRY(s3k_allocate_object(m,&child,&count,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_62618: rts */
            if(found)s3k_put32(RAM(m,child),SYM(Obj_Song_Fade_ToLevelMusic));}break;
    case 14:
        cpu_time(16,12,8,12,(uint16_t)(word(m,S3K_RAM_CAMERA_Y)+0x160u)<s3k_be16(o+20)?10:8);/* TONGARA-EXTRAS: 68000 time: loc_6261A: move.w, move.w, addi.w, cmp.w, blo.s */
        if((uint16_t)(word(m,S3K_RAM_CAMERA_Y)+0x160u)>=s3k_be16(o+20)) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_62630: clr.b, jsr Remove_From_TrackingSlot */
        put(m,SYM(Ctrl_1_logical),0x0404);if((uint16_t)(word(m,S3K_RAM_CAMERA_Y)+0x160u)<s3k_be16(o+20)){RAM(m,S3K_RAM_CTRL_1_LOCKED)[0]=0;TRY(s3k_remove_from_tracking_slot(m,object));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
            TRY(s3k_go_delete_sprite(m,object));}break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
    uint32_t dplc=SYM(DPLCPtr_CutsceneKnux);TRY(s3k_perform_dplc(m,object,&dplc));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouchSlotted */
    return s3k_sprite_check_delete_touch_slotted(m,object);
}

static void cnz_scene_a_jump(uint8_t *o){
    cpu_time(24,16,16,16,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_6208C: move.l, clr.b, clr.b, move.b, move.b, rts */
    s3k_put32(o+48,SYM(byte_666AF));o[36]=0;o[35]=0;o[34]=8;o[30]=19;}
static S3kResult cnz_scene_a_callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){(void)user;(void)counter;uint8_t *o=RAM(m,*object);switch(code){
case SYM(loc_6233E):
    cpu_time(16,16,24,16);                                                          /* TONGARA-EXTRAS: 68000 time: loc_6233E: move.b, move.w, move.l, rts */
    o[5]=4;s3k_put16(o+46,63);s3k_put32(o+52,SYM(loc_62360));return S3K_OK;
case SYM(loc_62360):
    cpu_time(16,20,16,16,10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_62360: move.b, bset, move.w, move.w, bra.w loc_6208C */
    o[5]=6;o[4]|=1u;s3k_put16(o+26,0xfa00);s3k_put16(o+24,0x140);cnz_scene_a_jump(o);return S3K_OK;
case SYM(loc_623E2):
    cpu_time(16,20,16,16,10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_623E2: move.b, bset, move.w, move.w, bra.w loc_6208C */
    o[5]=10;o[4]|=1u;s3k_put16(o+26,0xfa00);s3k_put16(o+24,0x400);cnz_scene_a_jump(o);return S3K_OK;
default:return S3K_UNMAPPED;}}
static S3kResult cnz_scene_a_raw(S3kMemory *m,uint32_t object){uint16_t count=0;return s3k_animate_raw(m,&object,&count,cnz_scene_a_callback,NULL);}
static S3kResult cnz_scene_a(S3kMemory *m,uint32_t object,uint32_t code,S3kZ80Bus bus,void *user){
uint8_t *o=RAM(m,object);
if(code==SYM(CutsceneKnux_CNZ2A)) { /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,RAM(m,S3K_RAM_PLAYER_1)[SYM(character_id)]==2u?10:12);              /* TONGARA-EXTRAS: 68000 time: CutsceneKnux_CNZ2A: cmpi.b, beq.w */
    if(RAM(m,S3K_RAM_PLAYER_1)[SYM(character_id)]==2u) cpu_time(12);                /* TONGARA-EXTRAS: 68000 time: CutsceneKnux_Delete: jmp Delete_Current_Sprite */
    else cpu_time(8,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr Check_CameraInRange */
} /* TONGARA-EXTRAS: 68000 time */
if(code==SYM(CutsceneKnux_CNZ2A)){if(RAM(m,S3K_RAM_PLAYER_1)[SYM(character_id)]==2u)return s3k_delete_sprite(m,object);int alive;TRY(s3k_boss_check_camera_in_range(m,object,SYM(word_6228E),SYM(CutsceneKnux_CNZ2A)+20u,&alive));if(!alive)return S3K_OK;}
cpu_time(4,12,14,22);                                                               /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
switch(o[5]){
case 0:{uint32_t table=SYM(ObjSlot_CutsceneKnux);int allocated;
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_622E4: lea, jsr SetUp_ObjAttributesSlotted */
    TRY(s3k_set_up_obj_attributes_slotted(m,object,&table,&allocated));if(!allocated)return S3K_OK;s3k_put32(o+48,SYM(byte_666BF));s3k_put32(o+52,SYM(loc_6233E));o[38]=(uint8_t)SYM(mus_Knuckles);
    cpu_time(24,24,8,16,20);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.l, lea, move.b, jsr loc_85D70 */
    TRY(s3k_boss_scene_arena_start(m,object,SYM(word_62296),bus,user));
    cpu_time(8,8,4);                                                                /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    for(unsigned i=0;i<8u;i++) cpu_time(20,i<7u?10:14);                             /* TONGARA-EXTRAS: 68000 time: loc_62318: move.l, dbf */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr PalLoad_Line1 */
    for(unsigned i=0;i<32u;i++)RAM(m,SYM(Target_palette_line_2))[i]=RAM(m,SYM(Normal_palette_line_2))[i];
    uint32_t palette=SYM(Pal_CutsceneKnux);TRY(s3k_pal_load_line1(m,&palette));
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
    TRY(endboss_child(m,object,SYM(ChildObjDat_66560),NULL,NULL));break;}
case 2:{
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_62332: jsr Animate_Raw */
    TRY(cnz_scene_a_raw(m,object));CnzEndHost h={bus,user};
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp loc_85CA4 */
    TRY(s3k_boss_arena_run(m,object,bus,user,cnz_scene_a_callback,&h));break;}
case 4:case 8:{
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_62354: jsr Animate_Raw */
    TRY(cnz_scene_a_raw(m,object));uint16_t count=0;
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
    TRY(s3k_object_wait(m,&object,&count,cnz_scene_a_callback,NULL));break;}
case 6:
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6237C: jsr Animate_Raw */
    TRY(cnz_scene_a_raw(m,object));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
    s3k_move_sprite((S3kObject *)(void *)o);
    cpu_time(12,(s3k_be16(o+26)&0x8000u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
    if(s3k_be16(o+26)&0x8000u) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: locret_623B6: rts */
    if(!(s3k_be16(o+26)&0x8000u)){int16_t distance;uint8_t angle;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        TRY(s3k_object_floor_distance(m,object,0,0,&distance,&angle));
        cpu_time(4,distance>=0?10:8);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if(distance>=0) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_623B6: rts */
        else { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,12,8,o[57]>=8u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.b, cmpi.b, bhs.s */
            if(o[57]<8u) cpu_time(30,4,12,20,16);                                   /* TONGARA-EXTRAS: 68000 time: move.l, addq.b, move.b, bchg, rts */
            else cpu_time(16,20,16,16,24,10);                                       /* TONGARA-EXTRAS: 68000 time: loc_623B8: move.b, bclr, add.w, move.w, move.l, bra.w loc_62056 */
        } /* TONGARA-EXTRAS: 68000 time */
        if(distance<0){unsigned n=o[57];if(n<8u){const uint8_t *data;TRY(s3k_rom_slice(&m->rom,SYM(word_623DA)+n,4,&data));s3k_put32(o+24,s3k_be32(data));o[57]=(uint8_t)(n+4u);o[4]^=1u;}else{o[5]=8;o[4]&=254u;s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+(uint16_t)distance));s3k_put16(o+46,63);s3k_put32(o+52,SYM(loc_623E2));cnz_scene_laugh(o);}}}break;
case 10:
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_623FE: jsr Animate_Raw */
    TRY(cnz_scene_a_raw(m,object));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
    s3k_move_sprite((S3kObject *)(void *)o);
    cpu_time(12,(o[4]&128u)?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.w */
    if(o[4]&128u) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: locret_6206C: rts */
    if(!(o[4]&128u)) cpu_time(8,20);                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
    if(!(o[4]&128u)){TRY(endboss_child(m,object,SYM(ChildObjDat_66568),NULL,NULL));
        cpu_time(20,8,8,4);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, lea, lea, moveq */
        for(unsigned i=0;i<8u;i++) cpu_time(20,i<7u?10:14);                         /* TONGARA-EXTRAS: 68000 time: loc_6242C: move.l, dbf */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr Load_PLC_Raw */
        put(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS,word(m,SYM(Camera_stored_max_Y_pos)));for(unsigned i=0;i<32u;i++)RAM(m,SYM(Normal_palette_line_2))[i]=RAM(m,SYM(Target_palette_line_2))[i];TRY(s3k_load_plc_raw(m,SYM(PLC_Monitors)));uint32_t child;uint16_t count;int found;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        TRY(s3k_allocate_object(m,&child,&count,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6244C: jsr Remove_From_TrackingSlot */
        if(found)s3k_put32(RAM(m,child),SYM(Obj_Song_Fade_ToLevelMusic));
        TRY(s3k_remove_from_tracking_slot(m,object));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
        TRY(s3k_go_delete_sprite(m,object));}break;
default:return S3K_UNMAPPED;
}
cpu_time(8,20);                                                                     /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
uint32_t dplc=SYM(DPLCPtr_CutsceneKnux);TRY(s3k_perform_dplc(m,object,&dplc));
cpu_time(12);                                                                       /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
return s3k_draw_sprite(m,object);
}
static S3kResult cnz_scene_barrier(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user){uint8_t *o=RAM(m,object),*p=RAM(m,(uint32_t)s3k_signed16(s3k_be16(o+70)));
    cpu_time(12,16,(p[42]&128u)?10:12);                                             /* TONGARA-EXTRAS: 68000 time: loc_62458: movea.w, btst, bne.w */
    if(p[42]&128u) cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: CutsceneKnux_Delete: jmp Delete_Current_Sprite */
    else cpu_time(16,4,8,8,12,12);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.w, move.w, move.w, jmp SolidObjectFull2 */
    if(p[42]&128u)return s3k_delete_sprite(m,object);
    o[7]=8;S3kSolidResult solid;return s3k_solid_object_full(m,object,19,0x100,0x200,s3k_be16(o+16),1,bus,user,&solid);}
static S3kResult cnz_scene_select_callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){(void)counter;CnzEndHost *h=user;return code==SYM(CutsceneKnux_CNZ2A)?cnz_scene_a(m,*object,code,h->bus,h->user):cnz_scene_b(m,*object,code,h->bus,h->user);}
static S3kResult endboss_intro_callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter) {
    (void)user;(void)counter;if(code!=0x6e4beu)return S3K_UNMAPPED;
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_6E4BE: move.l, rts */
    s3k_put32(RAM(m,*object),0x6e4c6u);return S3K_OK;
}
static S3kResult endboss_entry(S3kMemory *m,uint32_t object,uint32_t code,S3kZ80Bus bus,void *user) {
    if(code==0x6e4beu){uint16_t counter=0;return endboss_intro_callback(NULL,m,code,&object,&counter);}
    if(code==0x6e4b8u)cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: jmp loc_85CA4 */
    if(code==0x6e4b8u)return s3k_boss_arena_run(m,object,bus,user,endboss_intro_callback,NULL);
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Check_CameraInRange */
    int alive;TRY(s3k_boss_check_camera_in_range(m,object,0x6e46eu,0x6e488u,&alive));if(!alive)return S3K_OK;
    cpu_time(20,24,8,16,20);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.l, lea, move.b, jsr sub_85D6A */
    uint8_t *o=RAM(m,object);s3k_put32(o,0x6e4b8u);s3k_put32(o+52,0x6e4beu);o[38]=0x19;
    TRY(s3k_boss_arena_start(m,object,0x6e476u,bus,user));
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
    TRY(s3k_load_plc(m,0x6e,0));
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp PalLoad_Line1 */
    uint32_t palette=0x6ee48u;return s3k_pal_load_line1(m,&palette);
}
S3kResult s3k_cnz_objects_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
    if(!handled)return S3K_BAD_ARGUMENT;
    *handled=1;
    switch(code) {
    case SYM(Obj_CutsceneKnuckles):if(RAM(m,object)[44]==12u || RAM(m,object)[44]==16u){CnzEndHost h={bus,user};uint16_t count=0;return s3k_cutscene_knuckles_select(m,&object,&count,cnz_scene_select_callback,&h);}break;
    case SYM(CutsceneKnux_CNZ2A):case SYM(CutsceneKnux_CNZ2A)+20u:return cnz_scene_a(m,object,code,bus,user);
    case SYM(loc_6233E):case SYM(loc_62360):case SYM(loc_623E2):{uint16_t count=0;return cnz_scene_a_callback(NULL,m,code,&object,&count);}
    case 0x62458u:return cnz_scene_barrier(m,object,bus,user);
    case SYM(CutsceneKnux_CNZ2B):case SYM(CutsceneKnux_CNZ2B)+20u:return cnz_scene_b(m,object,code,bus,user);
    case SYM(loc_625A6):case SYM(loc_625CA):{uint16_t count=0;return cnz_scene_b_callback(NULL,m,code,&object,&count);}
    case SYM(loc_6E6C6):case SYM(loc_6E6E4):case SYM(loc_6E724):case SYM(loc_6E778):case SYM(loc_6E7B6):case SYM(loc_6E7E4):case SYM(loc_6E80C):return endboss_ending(m,object,code,bus,user);
    case SYM(Wait_FadeToLevelMusic):if(s3k_be32(RAM(m,object)+52)==SYM(loc_6E6C6)){CnzEndHost h={bus,user};return s3k_wait_fade_to_level_music(m,&object,endboss_ending_callback,&h);}break;
    case SYM(Obj_Wait):if(s3k_be32(RAM(m,object)+52)==SYM(loc_6E6E4)){CnzEndHost h={bus,user};uint16_t count=0;return s3k_object_wait(m,&object,&count,endboss_ending_callback,&h);}break;
    case SYM(loc_6EADA):case SYM(loc_6EB0C):case SYM(loc_6EB16):return endboss_attack(m,object,code,bus,user);
    case SYM(loc_6EB34):{uint16_t count=0;return endboss_attack_callback(NULL,m,code,&object,&count);}
    case 0x6ec1eu:return endboss_attack_cleanup(m,object);
    case 0x6e95au:return endboss_magnet(m,object);
    case 0x6ed4cu:return endboss_magnet_cleanup(m,object);
    case SYM(loc_6EA1A):case SYM(loc_6EA70):{uint16_t count=0;return endboss_magnet_callback(NULL,m,code,&object,&count);}
    case 0x6e82cu:return endboss_ball(m,object,bus,user);
    case 0x6ed22u:return endboss_ball_cleanup(m,object);
    case 0x6e8b6u:{CnzEndHost h={bus,user};uint16_t counter=0;return endboss_ball_callback(&h,m,code,&object,&counter);}
    case 0x6e4c6u:return endboss_parent(m,object,bus,user);
    case SYM(loc_6E55A):case SYM(loc_6E55E):case SYM(loc_6E5A4):case SYM(loc_6E632):case SYM(loc_6E650):case SYM(loc_6E66C):{uint16_t count=0;return endboss_parent_callback(NULL,m,code,&object,&count);}
    case 0x6ec9eu:return endboss_damage(m,object,bus,user);
    case 0x6e47eu:case 0x6e4b8u:case 0x6e4beu:return endboss_entry(m,object,code,bus,user);
    case 0x6e936u:case 0x6ebacu:return endboss_debris(m,object,code);
    case 0x6ec3au:return s3k_cnz_endboss_attract(m,object);
    case 0x6ebd8u:return endboss_magnet_depth(m,object);
    case 0x6ebf0u:return endboss_magnet_frame(m,object);
    case 0x330c8u:return spiral_tube(m,object,bus,user);
    case 0x31d3au:case 0x31d74u:case 0x31d8au:return cnz_light_bulb(m,object,code);
    case 0x32990u:return triangle_bumpers(m,object,1,bus,user);case 0x329a6u:return triangle_bumpers(m,object,0,bus,user);
    case 0x31f30u:case 0x31f4cu:case 0x31ff4u:return vacuum_tube(m,object,code,bus,user);
    case 0x318a4u:return circus_cannon(m,object,1,bus,user);case 0x318f2u:return circus_cannon(m,object,0,bus,user);
    case 0x31b9eu:case 0x31bd0u:case 0x31bd2u:return rising_platform(m,object,code,bus,user);
    case 0x31c9eu:return trapdoor(m,object,1,bus,user);case 0x31ccau:return trapdoor(m,object,0,bus,user);
    case 0x65d6eu:case 0x65d8cu:return water_button(m,object,code,bus,user);
    case 0x62480u:return cnz_palette_flash(m,object);
    case 0x65d16u:case 0x65d1cu:case 0x65d46u:return water_cork_floor(m,object,code);
    case 0x33836u:return wire_cage(m,object,1,bus,user);case 0x3385eu:return wire_cage(m,object,0,bus,user);
    case 0x328c4u:return giant_wheel(m,object,1);case 0x328d0u:return giant_wheel(m,object,0);
    case 0x33360u:case 0x33376u:case 0x335a8u:return barber_pole(m,object,code,bus,user);
    case 0x31d90u:case 0x31e24u:case 0x31e36u:case 0x31e68u:return hover_fan(m,object,code,bus,user);
    case 0x32df2u:case 0x32e7eu:case 0x32eaau:case 0x32ef0u:case 0x32ff0u:case 0x3307cu:return bumper(m,object,code,bus,user);
    case 0x31704u:return balloon(m,object,1,bus,user);case 0x31754u:return balloon(m,object,0,bus,user);
    case 0x320f2u:return cylinder(m,object,1,bus,user);case 0x32188u:return cylinder(m,object,0,bus,user);
    }
    return s3k_cnz_miniboss_objects_call(m,code,object,bus,user,handled);
}
