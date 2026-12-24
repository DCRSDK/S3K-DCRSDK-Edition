#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"

/* Draw_Sprite is supplied by the host until the shared sprite queue is
 * translated. Object bytes, including the original next-routine address,
 * retain the source layout. kind: finger=0, wink=1, plane=2. */
S3kResult s3k_title_detail_step(S3kMemory *m,S3kObject *o,unsigned kind,
                               S3kDrawSprite draw,void *user) {
    if (!m || !o || kind>2 || !draw) return S3K_BAD_ARGUMENT;
    uint8_t *b=o->bytes;
    if (kind<2) {
        cpu_time(8,12,12);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, move.w */
        uint16_t scroll=s3k_be16(m->ram+(S3K_RAM_V_SCROLL_VALUE&65535u));
        s3k_put16(b+0x14,(uint16_t)((kind?0xc8:0xdc)-scroll));
    } else {
        uint16_t x=s3k_be16(b+0x10);
        cpu_time(12,b[0x30]?10:8,16,16);                                            /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, addq.w or subq.w, cmpi.w */
        if (!b[0x30]) {
            x=(uint16_t)(x+1);
            cpu_time(x==0x240?8:10);                                                /* TONGARA-EXTRAS: 68000 time: bne.s */
            if (x==0x240) cpu_time(16,20,16);                                       /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.w */
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.s */
            if (x==0x240) { b[0x30]=1;b[0x2a]|=1;s3k_put16(b+0x14,0xd0); }
        } else {
            x=(uint16_t)(x-1);
            cpu_time(x?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
            if (!x) cpu_time(16,20,16);                                             /* TONGARA-EXTRAS: 68000 time: move.b, bclr, move.w */
            if (!x) { b[0x30]=0;b[0x2a]&=254;s3k_put16(b+0x14,0xc0); }
        }
        s3k_put16(b+0x10,x);
    }
    uint32_t table=kind==0?S3K_ROM_TITLE_FINGER_ANIM:kind==1?S3K_ROM_TITLE_WINK_ANIM:S3K_ROM_TITLE_PLANE_ANIM;
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
    S3kResult e=s3k_animate_sprite(&m->rom,o,table,kind==1);
    if (kind==2) cpu_time(12,b[4]&128u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
    if (kind==2 && (b[4]&128u)) cpu_time(18,16);                                    /* TONGARA-EXTRAS: 68000 time: bsr.w S3_Level_Select_Code, its rts */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    /* S3_Level_Select_Code, called for a visible plane, is an immediate RTS
     * in the combined game's source and has no object/RAM effects. */
    return e==S3K_OK?draw(user,o):e;
}
S3kResult s3k_title_detail_init(S3kMemory *m,S3kObject *o,unsigned kind,
                               S3kDrawSprite draw,void *user) {
    if (!m || !o || kind>2 || !draw) return S3K_BAD_ARGUMENT;
    uint8_t *b=o->bytes;
    s3k_put32(b+0xc,kind==2?S3K_ROM_TITLE_PLANE_MAP:S3K_ROM_TITLE_SONIC_MAP);
    s3k_put16(b+0xa,kind==2?0x6400:0xa400);
    s3k_put16(b+0x10,kind==0?0x148:kind==1?0xf8:0);
    s3k_put16(b+0x14,kind==0?0xdc:kind==1?0xc8:0xc0);
    s3k_put16(b+8,kind==2?0x380:0x180);
    b[7]=kind==1?0x10:0x18;b[6]=kind==0?0x1c:kind==1?0x18:8;
    cpu_time(24,16,16,16,16,16,16,20);                                              /* TONGARA-EXTRAS: 68000 time: the object set up */
    s3k_put32(b,kind==0?S3K_ROM_TITLE_FINGER_DISPLAY:kind==1?S3K_ROM_TITLE_WINK_DISPLAY:S3K_ROM_TITLE_PLANE_MAIN);
    return s3k_title_detail_step(m,o,kind,draw,user);
}
/* kind: trademark=0, AND Knuckles=1, copyright=2. */
S3kResult s3k_title_label_step(S3kMemory *m,S3kObject *o,unsigned kind,S3kDrawSprite draw,void *user) {
    if (!m || !o || kind>2 || !draw) return S3K_BAD_ARGUMENT;
    int sonic3=DCRSDK_TITLE_SCREEN(m)==DCRSDK_TITLE_SONIC3;                        /* TONGARA-EXTRAS: TITLE SCREEN: Sonic 3's TM is always drawn */
    if (kind==0 && !sonic3) cpu_time(12,m->ram[S3K_RAM_GRAPHICS_FLAGS&65535u]&128u?8:10);/* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
    if (kind==0 && !sonic3 && !(m->ram[S3K_RAM_GRAPHICS_FLAGS&65535u]&128u)) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: rts */
#if S3K_TONGARA_EXTRAS
    if (kind==0 && !sonic3 && !(m->ram[S3K_RAM_GRAPHICS_FLAGS&65535u]&128u)) return S3K_OK;
#else
    if (kind==0 && !(m->ram[S3K_RAM_GRAPHICS_FLAGS&65535u]&128u)) return S3K_OK;
#endif
    if (kind==1) cpu_time(12,8,12);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, move.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (kind==1) s3k_put16(o->bytes+0x14,(uint16_t)(s3k_be16(m->ram+((S3K_RAM_PLAYER_1+0x14)&65535u))+0x5c));
    return draw(user,o);
}
S3kResult s3k_title_label_init(S3kMemory *m,S3kObject *o,unsigned kind,S3kDrawSprite draw,void *user) {
    if (!m || !o || kind>2 || !draw) return S3K_BAD_ARGUMENT;
    uint8_t *b=o->bytes;
    s3k_put32(b+12,kind==0?S3K_ROM_TITLE_BANNER_MAP:kind==1?S3K_ROM_TITLE_KNUCKLES_MAP:S3K_ROM_TITLE_TEXT_MAP);
    s3k_put16(b+10,kind==0?0xe500:kind==1?0xe4c0:0xe680);
    s3k_put16(b+16,kind==0?0x188:kind==1?0x120:0x158);
#if S3K_TONGARA_EXTRAS
    s3k_put16(b+20,kind==0?(DCRSDK_TITLE_SCREEN(m)==DCRSDK_TITLE_SONIC3?0x108:0xec):kind==1?0x108:0x14c);/* TONGARA-EXTRAS: TITLE SCREEN: Sonic 3's TM */
#else
    s3k_put16(b+20,kind==0?0xec:kind==1?0x108:0x14c);
#endif
    s3k_put16(b+8,0x80);b[7]=kind==1?0x54:0xc;b[6]=kind==1?0xc:4;
    cpu_time(24,16,16,16,16,16,16,20);                                              /* TONGARA-EXTRAS: 68000 time: the object set up */
    if (kind!=1) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b */
    if (kind!=1) b[0x22]=(uint8_t)(kind==0?1:3);
    s3k_put32(b,kind==0?S3K_ROM_TITLE_TM_DISPLAY:kind==1?S3K_ROM_TITLE_AND_DISPLAY:S3K_ROM_TITLE_COPYRIGHT_DISPLAY);
    return s3k_title_label_step(m,o,kind,draw,user);
}
S3kResult s3k_title_selection_step(S3kMemory *m,S3kObject *o,S3kDrawSprite draw,S3kPlaySfx sound,void *user) {
    if (!m || !o || !draw || !sound) return S3K_BAD_ARGUMENT;
#if S3K_TONGARA_EXTRAS
    if (dcrsdk_edition_on(m)) return dcrsdk_title_selection_step(m,o,draw,sound,user);   /* TONGARA-EXTRAS: OPTIONS entry */
#endif
    uint8_t *option=m->ram+(S3K_RAM_TITLE_OPTION&65535u),choice=*option;
    unsigned pressed=m->ram[(S3K_RAM_CTRL_1+1)&65535u]|m->ram[(S3K_RAM_CTRL_2+1)&65535u];
    int extra=m->ram[S3K_RAM_LEVEL_SELECT&65535u]!=0;
    cpu_time(4,12,12,12,10,pressed&1u?8:10);                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.b, or.b, btst, beq.s */
    if (pressed&1u) cpu_time(4,choice?10:8);                                        /* TONGARA-EXTRAS: 68000 time: subq.b, bcc.s */
    if ((pressed&1u) && !choice) cpu_time(8,12,extra?10:8);                         /* TONGARA-EXTRAS: 68000 time: move.b, tst.b, bne.s */
    if ((pressed&1u) && !choice && !extra) cpu_time(8);                             /* TONGARA-EXTRAS: 68000 time: move.b */
    if (pressed&1u) { unsigned old=choice;choice--;if (!old) choice=(uint8_t)(extra?2:1); }
    uint8_t down=(uint8_t)(extra?choice+1u:(choice+1u)&1u);                         /* TONGARA-EXTRAS: 68000 time: the choice after down */
    cpu_time(10,pressed&2u?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (pressed&2u) cpu_time(4,12,extra?10:8);                                      /* TONGARA-EXTRAS: 68000 time: addq.b, tst.b, bne.s */
    if ((pressed&2u) && !extra) cpu_time(8);                                        /* TONGARA-EXTRAS: 68000 time: andi.b */
    if (pressed&2u) cpu_time(8,down<3?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    if ((pressed&2u) && down>=3) cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: moveq */
    if (pressed&2u) { choice++;if (!extra) choice&=1;if (choice>=3) choice=0; }
    cpu_time(12,12,8,pressed&3u?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.b, andi.b, beq.s */
    if (pressed&3u) cpu_time(4,20);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    o->bytes[0x22]=*option=choice;
    if (pressed&3u) { S3kResult e=sound(user,S3K_SOUND_SWITCH);if (e!=S3K_OK) return e; }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(user,o);
}
S3kResult s3k_title_selection_init(S3kMemory *m,S3kObject *o,S3kDrawSprite draw,S3kPlaySfx sound,void *user) {
    if (!m || !o || !draw || !sound) return S3K_BAD_ARGUMENT;
    uint8_t *b=o->bytes;
    s3k_put16(b+16,0xf0);s3k_put16(b+20,0x140);
    s3k_put32(b+12,S3K_ROM_TITLE_TEXT_MAP);s3k_put16(b+10,0xc680);
    m->ram[S3K_RAM_TITLE_OPTION&65535u]&=1;
    b[0x22]=m->ram[S3K_RAM_TITLE_OPTION&65535u];
    cpu_time(16,16,24,16,20,20,20);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.l, move.w, andi.b, move.b, move.l */
    s3k_put32(b,S3K_ROM_TITLE_SELECTION_MAIN);
    return s3k_title_selection_step(m,o,draw,sound,user);
}
S3kResult s3k_title_banner_display(S3kMemory *m,S3kObject *o,S3kDrawSprite draw,void *user) {
    if (!m || !o || !draw) return S3K_BAD_ARGUMENT;
    uint8_t *b=o->bytes;b[0x24]--;
    cpu_time(16,b[0x24]&128u?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if (b[0x24]&128u) cpu_time(16,16,20);                                           /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, andi.b */
    cpu_time(4,12,30,12);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.l, jmp Draw_Sprite */
    if (b[0x24]&128u) { b[0x24]=9;b[0x23]=(uint8_t)((b[0x23]+4)&28u); }
    const uint8_t *p;S3kResult e=s3k_rom_slice(&m->rom,S3K_ROM_TITLE_WATER_ROT+b[0x23],4,&p);
    if (e!=S3K_OK) return e;
    for (unsigned i=0;i<4;i++) m->ram[((S3K_RAM_TARGET_PALETTE+0x5a)&65535u)+i]=p[i];
    return draw(user,o);
}
S3kResult s3k_title_banner_main(S3kMemory *m,S3kObject *o,S3kDrawSprite draw,void *user) {
    if (!m || !o || !draw) return S3K_BAD_ARGUMENT;
    uint8_t *b=o->bytes;unsigned previous=b[0x34];uint16_t velocity=s3k_be16(b+0x1a);
    uint32_t position=s3k_be32(b+0x30)+((uint32_t)s3k_signed16(velocity)<<8);
    s3k_put32(b+0x30,position);int32_t integer=s3k_signed16((uint16_t)(position>>16));b[0x34]=0;
    cpu_time(12,12,4,24,24,12,16,8,8,integer<0?10:8);                               /* TONGARA-EXTRAS: 68000 time: move.b, move.w, ext.l, lsl.l, add.l, move.w, move.b, move.w, cmpi.w, blt.s */
    if (integer>=0) cpu_time(integer?10:8);                                         /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (!integer) cpu_time(16,velocity==0xffa5u?8:10);                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (!integer && velocity==0xffa5u) {
        cpu_time(20,24,10);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.l, bra.s */
        s3k_put32(b,S3K_ROM_TITLE_BANNER_DISPLAY);
        s3k_put32(m->ram+(S3K_RAM_RESERVED_3&65535u),S3K_ROM_TITLE_TM_INIT);
    } else {
        if (integer>=0) b[0x34]=255;
        if (integer>=0) cpu_time(16,8);                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
        cpu_time(16,12,previous!=b[0x34]?8:10);                                     /* TONGARA-EXTRAS: 68000 time: add.w, cmp.b, beq.s */
        if (previous!=b[0x34]) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: asr.w */
        velocity=(uint16_t)(velocity+(integer<0?64:-64));
        if (previous!=b[0x34]) velocity=(uint16_t)((velocity>>1)|(velocity&0x8000u));
        s3k_put16(b+0x1a,velocity);
    }
    if (DCRSDK_TITLE_SCREEN(m)==DCRSDK_TITLE_SONIC3) {                              /* TONGARA-EXTRAS: TITLE SCREEN: Sonic 3's banner (s3.asm loc_3F9E) */
        cpu_time(12,4,8,12);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, neg.w, addi.w, move.w */
        s3k_put16(b+20,(uint16_t)(0xf0-(uint16_t)(position>>16)));                  /* TONGARA-EXTRAS: no room made for & KNUCKLES */
        return s3k_title_banner_display(m,o,draw,user);                             /* TONGARA-EXTRAS */
    }                                                                               /* TONGARA-EXTRAS */
    s3k_put16(b+20,(uint16_t)(0xd4-(uint16_t)(position>>16)));
    uint8_t *scroll=m->ram+(S3K_RAM_V_SCROLL_VALUE&65535u);uint16_t value=s3k_be16(scroll);
    cpu_time(12,4,8,12,16,value!=16?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.w, neg.w, addi.w, move.w, cmpi.w, beq.s */
    if (value!=16) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: addq.w */
    if (value!=16) s3k_put16(scroll,(uint16_t)(value+1));
    return s3k_title_banner_display(m,o,draw,user);
}
S3kResult s3k_title_banner_init(S3kMemory *m,S3kObject *o,S3kDrawSprite draw,void *user) {
    if (!m || !o || !draw) return S3K_BAD_ARGUMENT;
    uint8_t *b=o->bytes;
    s3k_put32(b+12,S3K_ROM_TITLE_BANNER_MAP);s3k_put16(b+10,0xe500);s3k_put16(b+8,0x80);
    b[7]=0x80;b[6]=0x40;s3k_put16(b+16,0x120);s3k_put16(b+20,0xf0);
    cpu_time(24,16,16,16,16,16,16,16,24,20);                                        /* TONGARA-EXTRAS: 68000 time: the object set up */
    s3k_put16(b+0x1a,0x400);s3k_put32(b+0x30,0xffa00000u);s3k_put32(b,S3K_ROM_TITLE_BANNER_MAIN);
    return s3k_title_banner_main(m,o,draw,user);
}
S3kResult s3k_draw_sprite(S3kMemory *m,uint32_t object) {
    if (!m || (object&0xff0000u)!=0xff0000u || (object&65535u)>65526u) return S3K_BAD_ARGUMENT;
    uint16_t priority=s3k_be16(m->ram+(object&65535u)+8);
    /* Valid game priorities select one of eight 128-byte buckets. */
    if (priority>0x380 || (priority&127u)) return S3K_BAD_ARGUMENT;
    unsigned base=S3K_RAM_SPRITE_INPUT&65535u;
    cpu_time(8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, adda.w */
    for (unsigned bucket=priority;bucket<=0x380;bucket+=0x80) {
        uint8_t *p=m->ram+base+bucket;unsigned count=s3k_be16(p);
        cpu_time(12,count>=0x7e?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (count>=0x7e) cpu_time(10,bucket==0x380?10:8);                           /* TONGARA-EXTRAS: 68000 time: cmpa.w, beq.s */
        if (count>=0x7e && bucket!=0x380) cpu_time(12,10);                          /* TONGARA-EXTRAS: 68000 time: adda.w, bra.s */
        if (count>=0x7e) continue;
        cpu_time(12,12,8,16);                                                       /* TONGARA-EXTRAS: 68000 time: addq.w, adda.w, move.w, rts */
        count+=2;s3k_put16(p,(uint16_t)count);s3k_put16(p+count,(uint16_t)object);
        return S3K_OK;
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

/* S3_Level_Select_Code retained body. Combined ROM starts with RTS; this
 * port explicitly enables that body's title-screen access at user request.
 * Uses live controller bytes after V-int, with the source exact-held test. */
S3kResult s3k_title_level_select_code(S3kMemory *m,S3kPlaySfx sound,void *user) {
    if(!m || !sound)return S3K_BAD_ARGUMENT;
    static const uint8_t sequence[]={1,1,2,2,1,1,1,1};
    uint8_t *counter=m->ram+0xffe4;
    unsigned n=s3k_be16(counter);
    uint8_t pressed=m->ram[S3K_RAM_CTRL_1_PRESSED&65535u];
    if(!(pressed&0x7fu))return S3K_OK;
    uint8_t held=m->ram[S3K_RAM_CTRL_1&65535u];
    if(n>=sizeof sequence || held!=sequence[n]){s3k_put16(counter,0);return S3K_OK;}
    if(++n<sizeof sequence){s3k_put16(counter,(uint16_t)n);return S3K_OK;}
    s3k_put16(m->ram+(S3K_RAM_LEVEL_SELECT&65535u),0x101);
    s3k_put16(m->ram+(S3K_START_DEBUG_CHEAT&65535u),0x101);
    s3k_put16(counter,0);
    return sound(user,0x33); /* sfx_RingRight */
}
