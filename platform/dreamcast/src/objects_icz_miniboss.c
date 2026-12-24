/* IceCap miniboss: arena, attack cycle, linked orbs and original ending. */
#include "s3k_icz.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_scenery.h"
#include "s3k_endsign.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
typedef struct{S3kZ80Bus bus;void *user;uint32_t object;} Host;
static uint16_t w(const uint8_t *o,unsigned a){return s3k_be16(o+a);}
static void put(uint8_t *o,unsigned a,uint16_t v){s3k_put16(o+a,v);}
static uint8_t *parent(S3kMemory *m,uint8_t *o){return RAM(m,(uint32_t)s3k_signed16(w(o,70)));}
static S3kResult read_word(S3kMemory *m,uint32_t a,uint16_t *v){const uint8_t *p;TRY(s3k_rom_slice(&m->rom,a,2,&p));*v=s3k_be16(p);return S3K_OK;}
static S3kResult setup(S3kMemory *m,uint32_t object,uint32_t table,unsigned kind){return s3k_set_up_obj_attributes(m,object,&table,kind);}
static S3kResult child(S3kMemory *m,uint32_t object,uint32_t table,int simple){unsigned made;return simple?s3k_create_child6_simple(m,object,&table,&made):s3k_create_child1_normal(m,object,&table,&made);}
static uint32_t random_value(S3kMemory *m){uint32_t seed=s3k_be32(RAM(m,S3K_RAM_RNG_SEED)),r=s3k_random_number(&seed);s3k_put32(RAM(m,S3K_RAM_RNG_SEED),seed);return r;}
static void move(S3kMemory *m,uint32_t object){s3k_move_sprite2((S3kObject *)(void *)RAM(m,object));}
static S3kResult pal_start(S3kMemory *m,uint32_t table){const uint8_t *p;TRY(s3k_rom_slice(&m->rom,table,8,&p));
    cpu_time(8,20,20,12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_71272: lea, move.l, move.l, clr.w */
    for(unsigned i=0;i<8;i++)RAM(m,0xfffffadeu)[i]=p[i];
    s3k_put16(RAM(m,0xfffffae6u),0);return S3K_OK;}
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter);
static S3kResult pal_callback(void *user,S3kMemory *m,uint32_t code,uint32_t entry){(void)entry;Host *h=user;uint32_t object=h->object;uint16_t counter=0;return callback(user,m,code,&object,&counter);}
static S3kResult rotation(S3kMemory *m,Host *h){return s3k_run_pal_rotation_script(m,pal_callback,h);}
static S3kResult wait(S3kMemory *m,uint32_t object,Host *h){uint16_t counter=0;
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
    return s3k_object_wait(m,&object,&counter,callback,h);}
static S3kResult initial_orb_position(S3kMemory *m,uint32_t object,int top){uint8_t *o=RAM(m,object);
    if(top==1) cpu_time(12,8,12);                                                   /* TONGARA-EXTRAS: 68000 time: loc_716F4: move.w, addi.w, move.w */
    if(top==2) cpu_time(12,8,12,10);                                                /* TONGARA-EXTRAS: 68000 time: loc_718CA: move.w, subi.w, move.w, bra.w */
    cpu_time(4,12,14,20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_71700: moveq, move.b, move.w, jsr Random_Number */
    if(top)put(o,20,(uint16_t)(s3k_be16(RAM(m,0xfffffab0u))+(top==1?0xd8u:0xffc0u)));
    uint16_t offset;TRY(read_word(m,0x71730u+o[44],&offset));uint32_t random=random_value(m);
    cpu_time(8,4,4,20,16,4,8,4,16,16);                                              /* TONGARA-EXTRAS: 68000 time: andi.w to add.w, rts */
    put(o,16,(uint16_t)(s3k_be16(RAM(m,0xfffffab4u))+offset+(random&7u)-3u));put(o,20,(uint16_t)(w(o,20)+((random>>16)&7u)-3u));return S3K_OK;}
static S3kResult flatten_orb(S3kMemory *m,uint32_t object,uint8_t phase){
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_717B8: jsr GetSineCosine */
    uint8_t *o=RAM(m,object),*p=parent(m,o);int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,phase,&sine,&cosine));uint16_t factor=(uint16_t)(cosine<0?-cosine:cosine),y=w(o,20),py=w(p,20),distance=(uint16_t)(y-py);unsigned negative=y<py;
    cpu_time(4,cosine<0?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if(cosine<0) cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,12,4,negative?6:4,negative?8:10);                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.w, sub.w, scs, bcc.s */
    if(negative) cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
    if(negative)distance=(uint16_t)(0u-distance);
    cpu_mulu(factor,0);                                                             /* TONGARA-EXTRAS: 68000 time: mulu.w */
    cpu_time(24,16,o[61]<0x40?10:8);                                                /* TONGARA-EXTRAS: 68000 time: lsr.l, cmpi.b, blo.s */
    if(o[61]>=0x40) cpu_time(16,o[61]>=0xc0?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if(o[61]>=0x40 && o[61]<0xc0) cpu_time(4);                                      /* TONGARA-EXTRAS: 68000 time: not.b */
    uint16_t scaled=(uint16_t)(((uint32_t)distance*factor)>>8);
    if(o[61]>=0x40 && o[61]<0xc0)negative=!negative;
    cpu_time(4,negative?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(negative) cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
    if(negative)scaled=(uint16_t)(0u-scaled);
    put(o,20,(uint16_t)(py+scaled));unsigned front=!(o[61]&128);
    cpu_time(4,12,12,front?6:4,16,o[60]<0x40?10:8);                                 /* TONGARA-EXTRAS: 68000 time: add.w, move.w, move.b, spl, cmpi.b, blo.s */
    if(o[60]>=0x40) cpu_time(16,o[60]>=0xc0?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if(o[60]>=0x40 && o[60]<0xc0) cpu_time(4);                                      /* TONGARA-EXTRAS: 68000 time: not.b */
    uint8_t angle=o[61];                                                            /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,8,angle<0x20?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.b, blo.s */
    if(angle>=0x20) cpu_time(8,angle<0x60?10:8);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    if(angle>=0x60) cpu_time(8,angle<0xa0?10:8);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    if(angle>=0xa0) cpu_time(8,angle>=0xe0?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if(o[60]>=0x40 && o[60]<0xc0)front=!front;
    o[34]=6;
    if((angle>=0x20 && angle<0x60) || (angle>=0xa0 && angle<0xe0)) cpu_time(16,4,front?10:8);/* TONGARA-EXTRAS: 68000 time: loc_7182C: move.b, tst.b, bne.s */
    if(((angle>=0x20 && angle<0x60) || (angle>=0xa0 && angle<0xe0)) && !front) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16,4,front?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: loc_7183C: move.w, tst.b, bne.s */
    if(!front) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if((o[61]>=0x20 && o[61]<0x60) || (o[61]>=0xa0 && o[61]<0xe0))o[34]=front?5:8;
    put(o,8,front?0x180:0x300);return S3K_OK;
}
static S3kResult orbit(S3kMemory *m,uint32_t object,int advance_phase){uint8_t *o=RAM(m,object);o[60]=(uint8_t)(o[60]+4u);
    cpu_time(16,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: addq.b, lea, jsr MoveSprite_AtAngleLookup */
    TRY(s3k_move_sprite_at_angle_lookup(m,object,0x363304u));
    if(advance_phase) cpu_time(12,4,12);                                            /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, move.b */
    else cpu_time(4,o[5]==12?18:10);                                                /* TONGARA-EXTRAS: 68000 time: moveq, bsr.w sub_717B8 (routine 12) or bra.w (routine 14) */
    if(advance_phase)o[61]++;
    return flatten_orb(m,object,advance_phase?o[61]:0);}
static S3kResult orb_launch(S3kMemory *m,uint32_t object){uint8_t *o=RAM(m,object),*p=parent(m,o);
    cpu_time(12,4,12,4,8,12,p[67]?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_7186A: movea.w, moveq, move.b, move.w, lsr.w, tst.b, bne.s */
    if(!p[67]) cpu_time(4);                                                         /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(22,4,30,12,p[67]?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.b, add.w, move.l, tst.b, bne.s */
    if(!p[67]) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    unsigned phase=(o[44]>>1)+(p[67]?0:8);const uint8_t *angle,*speed;TRY(s3k_rom_slice(&m->rom,0x7189au+phase,1,&angle));TRY(s3k_rom_slice(&m->rom,0x718aau+2u*o[44],4,&speed));o[66]=*angle;s3k_put32(o+24,s3k_be32(speed));if(!p[67])put(o,24,(uint16_t)(0u-w(o,24)));return S3K_OK;}
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){
    (void)counter;Host *h=user;uint8_t *o=RAM(m,*object);
    switch(code){
    case 0x711b6:
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_711B6: move.l, rts */
        s3k_put32(o,0x711be);return S3K_OK;
    case 0x71236:
        cpu_time(16,20,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_71236: move.b, bset, move.w, move.l, rts */
        o[5]=4;o[56]|=8;put(o,46,31);s3k_put32(o+52,0x71258);return S3K_OK;
    case 0x71258:
        cpu_time(16,16,24,12);                                                      /* TONGARA-EXTRAS: 68000 time: loc_71258: move.b, move.w, move.l, lea */
        o[5]=6;put(o,46,63);s3k_put32(o+52,0x7128a);TRY(pal_start(m,0x71ae6));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case 0x7128a:
        cpu_time(20,16,24,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_7128A: bset, move.w, move.l, moveq, jsr Play_SFX */
        o[56]|=4;put(o,46,127);s3k_put32(o+52,0x712a8);TRY(s3k_play_sfx(m,0x74,h->bus,h->user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case 0x712a8:
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_712A8: move.b, move.w, move.w, move.l, rts */
        o[5]=8;put(o,26,0x300);put(o,46,7);s3k_put32(o+52,0x712d6);return S3K_OK;
    case 0x712d6:{
        cpu_time(18,12,16,8,22,16);                                                 /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7184E: move.b, addq.b, andi.w, move.b, rts */
        const uint8_t *count;TRY(s3k_rom_slice(&m->rom,0x71862u+(o[58]&7u),1,&count));o[58]++;o[57]=*count;} /* fall through */
    case 0x712da:
        cpu_time(16,16,16,20,16,4,20);                                              /* TONGARA-EXTRAS: 68000 time: loc_712DA: move.b, move.w, neg.w, move.w, move.w, moveq, jsr Play_SFX */
        o[5]=10;put(o,26,0x300);put(o,62,(uint16_t)(0u-w(o,62)));put(o,24,w(o,62));put(o,46,95);TRY(s3k_play_sfx(m,0xbf,h->bus,h->user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case 0x7133a:
        cpu_time(16,(o[57]!=0u && o[57]<=0x80u)?10:8);                              /* TONGARA-EXTRAS: 68000 time: loc_7133A: subq.b, bpl.s */
        if(o[57]==0u || o[57]>0x80u) cpu_time(16,20,12,8,12,16,16);                 /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.w, addi.w, cmp.w, scc, rts */
        o[57]--;if(!(o[57]&128))return callback(user,m,0x712da,object,counter);o[5]=14;o[56]|=2;o[67]=(uint16_t)(s3k_be16(RAM(m,0xfffffab4u))+0xa0u)>=w(o,16)?255:0;return S3K_OK;
    case 0x71390:
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_71390: move.b, move.w, move.w, move.l, rts */
        o[5]=18;s3k_put16(RAM(m,S3K_RAM_NORMAL_PALETTE_LINE_2+20u),0x222);put(o,46,63);s3k_put32(o+52,0x713b2);return S3K_OK;
    case 0x713b2:
        cpu_time(16,16,16,16,24,16);                                                /* TONGARA-EXTRAS: 68000 time: loc_713B2: move.b, move.w, clr.w, move.w, move.l, rts */
        o[5]=20;put(o,26,0xff00);put(o,24,0);put(o,46,23);s3k_put32(o+52,0x713d2);return S3K_OK;
    case 0x713d2:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_713D2: move.b, move.w, move.l, rts */
        o[5]=4;put(o,46,255);s3k_put32(o+52,0x71258);return S3K_OK;
    case 0x714ae:
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_714AE: move.b, rts */
        o[5]=6;return S3K_OK;
    case 0x7153a:{
        cpu_time(16,16,18,4,12,14,12,12,12,16,12,20);                               /* TONGARA-EXTRAS: 68000 time: loc_7153A: move.b, move.w, bsr.w sub_71740: moveq to jsr MoveSprite_AtAngleLookup */
        o[5]=6;put(o,8,0x180);o[60]=(uint8_t)(o[44]<<4);uint16_t x=w(o,16),y=w(o,20);TRY(s3k_move_sprite_at_angle_lookup(m,*object,0x363304));
        cpu_time(4,4,4,4,20,12,12,12,12,4,4,4,4,8,8,14,14,4,4,12,12,16);            /* TONGARA-EXTRAS: 68000 time: moveq to move.w, rts */
        cpu_time(16,24,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.l, rts */
        uint32_t old_x=((uint32_t)x<<16)|((x&0x8000u)?0xffffu:0u),old_y=((uint32_t)y<<16)|((y&0x8000u)?0xffffu:0u);uint32_t dx=((uint32_t)w(o,16)<<16)-old_x,dy=((uint32_t)w(o,20)<<16)-old_y;put(o,16,x);put(o,20,y);put(o,24,(uint16_t)((dx<<3)>>16));put(o,26,(uint16_t)((dy<<3)>>16));put(o,46,31);s3k_put32(o+52,0x71566);return S3K_OK;}
    case 0x71566:
        cpu_time(16,16,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_71566: move.b, move.b, moveq, jsr Play_SFX */
        o[5]=8;o[40]=0x8b;TRY(s3k_play_sfx(m,0xbf,h->bus,h->user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case 0x71636:
        cpu_time(16,16,24,10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_71636: move.b, move.w, move.l, bra.w */
        o[5]=18;put(o,46,127);s3k_put32(o+52,0x71654);return initial_orb_position(m,*object,2);
    case 0x71654:
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_71654: move.b, moveq, jsr Play_SFX */
        o[5]=20;TRY(s3k_play_sfx(m,0x67,h->bus,h->user));
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, move.w, move.l, rts */
        put(o,26,0x400);put(o,24,0);put(o,46,69);s3k_put32(o+52,0x7167c);return S3K_OK;
    case 0x7167c:
        cpu_time(16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_7167C: move.b, clr.b, rts */
        o[5]=2;o[40]=0;return S3K_OK;
    case 0x713e8:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_713E8: jsr Obj_EndSignControl */
        TRY(s3k_end_sign_control(m,*object,h->bus,h->user));uint8_t *snow=RAM(m,(uint32_t)s3k_signed16(s3k_be16(RAM(m,0xfffffaae))));
        cpu_time(12,20,s3k_be32(snow)==0x8b660?8:10);                               /* TONGARA-EXTRAS: 68000 time: movea.w, cmpi.l, bne.s */
        if(s3k_be32(snow)==0x8b660) cpu_time(20);                                   /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(16,RAM(m,S3K_RAM_PLAYER_1)[56]==2?10:8);                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if(RAM(m,S3K_RAM_PLAYER_1)[56]!=2) cpu_time(20);                            /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        if(s3k_be32(snow)==0x8b660)snow[56]|=32;
        if(RAM(m,S3K_RAM_PLAYER_1)[56]!=2){uint32_t palette;uint16_t count;int found;TRY(s3k_allocate_object(m,&palette,&count,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
            if(found)s3k_put32(RAM(m,palette),0x71420);}
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        return child(m,*object,0x719b0,0);}
    case S3K_ROM_GO_DELETE_SPRITE:return s3k_go_delete_sprite(m,*object);
    default:return S3K_UNMAPPED;
    }
}
static S3kResult damage(S3kMemory *m,uint32_t object,Host *h){uint8_t *o=RAM(m,object);
    cpu_time(12,o[40]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: sub_718DA: tst.b, bne.s */
    if(o[40]) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if(o[40])return S3K_OK;
    cpu_time(12,o[41]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(!o[41]) cpu_time(20,24,12,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_71926: move.l, move.l, lea, jsr CreateChild1_Normal */
    if(!o[41]){s3k_put32(o,0x85668);s3k_put32(o+52,0x713e8);TRY(child(m,object,0x83fee,0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp BossDefeated_StopTimer */
        return s3k_boss_defeated(m,object,1,h->bus,h->user);}
    cpu_time(12,o[32]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(!o[32]) cpu_time(16,4,20);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
    if(!o[32]){o[32]=32;TRY(s3k_play_sfx(m,0x6e,h->bus,h->user));}
    cpu_time(20,4,16,(o[32]&1)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: bset, moveq, btst, bne.s */
    if(!(o[32]&1)) cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(18,8,12,12);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w sub_71946: lea, lea, jmp CopyWordData_2 */
    o[42]|=64;TRY(s3k_copy_word_data(m,0x71954,0x71958+((o[32]&1)?0:4),2));
    cpu_time(16,o[32]!=1?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if(o[32]==1) cpu_time(20,20);                                                   /* TONGARA-EXTRAS: 68000 time: bclr, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    o[32]--;if(!o[32]){o[42]&=191;o[40]=o[37];}return S3K_OK;}
static S3kResult body(S3kMemory *m,uint32_t object,Host *h){uint8_t *o=RAM(m,object);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_711BE: moveq, move.b, move.w, jsr */
    switch(o[5]){
    case 0:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_711EC: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,object,0x71960,1));
        cpu_time(16,16,16,16,24,8,20);                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.w, move.l, lea, jsr CreateChild6_Simple */
        o[41]=6;put(o,62,0x200);put(o,26,0x80);put(o,46,191);s3k_put32(o+52,0x71236);TRY(child(m,object,0x719aa,1));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        TRY(child(m,object,0x71984,0));break;
    case 2:case 20:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move(m,object);TRY(wait(m,object,h));break;
    case 4:case 18:TRY(wait(m,object,h));break;
    case 6:case 12:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(rotation(m,h));TRY(wait(m,object,h));break;
    case 8:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move(m,object);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(rotation(m,h));TRY(wait(m,object,h));break;
    case 10:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(rotation(m,h));
        cpu_time(16,w(o,46)==0u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
        if(w(o,46)==0u) cpu_time(16,16,24,16);                                      /* TONGARA-EXTRAS: 68000 time: loc_71318: move.b, move.w, move.l, rts */
        else cpu_time(20,12);                                                       /* TONGARA-EXTRAS: 68000 time: addi.w, jmp MoveSprite2 */
        put(o,46,(uint16_t)(w(o,46)-1u));if(w(o,46)&0x8000u){o[5]=12;put(o,46,63);s3k_put32(o+52,0x7133a);}else{put(o,26,(uint16_t)(w(o,26)-16u));move(m,object);}break;
    case 14:
        cpu_time(16,(o[56]&2)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(o[56]&2) cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: jmp Run_PalRotationScript */
        else cpu_time(16,20,24,12,10);                                              /* TONGARA-EXTRAS: 68000 time: loc_7136C: move.b, bclr, move.l, lea, bra.w */
        if(o[56]&2)TRY(rotation(m,h));else{o[5]=16;o[56]&=251;s3k_put32(RAM(m,0xfffffada),0x71390);TRY(pal_start(m,0x71b52));
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            }break;
    case 16:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Run_PalRotationScript */
        TRY(rotation(m,h));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_718DA */
    TRY(damage(m,object,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,object);
}
S3kResult s3k_icz_miniboss_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=1;Host h={bus,user,object};uint8_t *o=RAM(m,object);
    if(code==0x85668u){
        if(s3k_be32(o+52)!=0x713e8u){*handled=0;return S3K_OK;}
        return s3k_wait_fade_to_level_music(m,&object,callback,&h);
    }
    if(code==0x71162 || code==0x7117e){if(code==0x71162){
        cpu_time(16,s3k_be16(RAM(m,S3K_RAM_APPARENT_ZONE_AND_ACT))==0x501?10:8);    /* TONGARA-EXTRAS: 68000 time: Obj_ICZMiniboss: cmpi.w, beq.s */
        if(s3k_be16(RAM(m,S3K_RAM_APPARENT_ZONE_AND_ACT))==0x501) cpu_time(12);     /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        else{                                                                       /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,12,o[44]?8:10);                                              /* TONGARA-EXTRAS: 68000 time: lea, tst.b, beq.s */
            if(o[44])cpu_time(8);                                                   /* TONGARA-EXTRAS: 68000 time: lea */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Check_CameraInRange */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(s3k_be16(RAM(m,S3K_RAM_APPARENT_ZONE_AND_ACT))==0x501)return s3k_delete_sprite(m,object);
        int alive;TRY(s3k_boss_check_camera_in_range(m,object,o[44]?0x71152:0x71142,0x7117e,&alive));if(!alive)return S3K_OK;}
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, jsr sub_85D6A */
        o[38]=0x2e;TRY(s3k_boss_arena_start(m,object,o[44]?0x7115a:0x7114a,bus,user));
        cpu_time(20,24,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.l, moveq, jsr Load_PLC */
        s3k_put32(o,0x711b0);s3k_put32(o+52,0x711b6);TRY(s3k_load_plc(m,0x5f,0));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp PalLoad_Line1 */
        uint32_t palette=0x719da;return s3k_pal_load_line1(m,&palette);}
    if(code==0x711aa) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_711AA: jmp Delete_Current_Sprite */
    if(code==0x711aa)return s3k_delete_sprite(m,object);
    if(code==0x711b0) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_711B0: jmp loc_85CA4 */
    if(code==0x711b0)return s3k_boss_arena_run(m,object,bus,user,callback,&h);
    if(code==0x711be)return body(m,object,&h);
    if(code==0x71420) cpu_time(20,12);                                              /* TONGARA-EXTRAS: 68000 time: loc_71420: move.l, lea */
    if(code==0x71420){s3k_put32(o,0x71440);TRY(pal_start(m,0x719fa));
        cpu_time(24,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, rts */
        s3k_put32(RAM(m,0xfffffada),S3K_ROM_GO_DELETE_SPRITE);return S3K_OK;}
    if(code==0x71440) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_71440: jmp Run_PalRotationScript */
    if(code==0x71440)return rotation(m,&h);
    if(code==0x7168a) cpu_time(8,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_7168A: lea, jsr SetUp_ObjAttributes3 */
    if(code==0x7168a){TRY(setup(m,object,0x7197e,3));
        cpu_time(20,4,12,8,8,12,4,12);                                              /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, lsr.w, addi.b, move.b, moveq, jmp Set_IndexedVelocity */
        s3k_put32(o,S3K_ROM_OBJ_FLICKERMOVE);o[34]=(uint8_t)((o[44]>>1)+11);return s3k_set_indexed_velocity(m,object,8);}
    if(code==0x71446){
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: loc_71446: moveq, move.b, move.w, jsr */
        switch(o[5]){case 0:{
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_7146A: lea, jsr SetUp_ObjAttributes3 */
            TRY(setup(m,object,0x7196c,3));
            cpu_time(10,4,12,8,22,16);                                              /* TONGARA-EXTRAS: 68000 time: bra.w loc_716B2: moveq, move.b, lsr.w, move.b, rts */
            const uint8_t *frame;TRY(s3k_rom_slice(&m->rom,0x716c2+(o[44]>>1),1,&frame));o[34]=*frame;break;}case 2:
            cpu_time(12,16,(parent(m,o)[56]&8)?10:8);                               /* TONGARA-EXTRAS: 68000 time: loc_71478: movea.w, btst, bne.s */
            if(parent(m,o)[56]&8) cpu_time(16,24,10,4,12,22,22,16);                 /* TONGARA-EXTRAS: 68000 time: move.b, move.l, bra.w loc_716C8: moveq, move.b, move.w, move.w, rts */
            else cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
            if(parent(m,o)[56]&8){o[5]=4;s3k_put32(o+52,0x714ae);uint16_t v;TRY(read_word(m,0x716dc+o[44],&v));put(o,24,v);TRY(read_word(m,0x716e8+o[44],&v));put(o,46,v);}break;case 4:
            cpu_time(12,16,12,16);                                                  /* TONGARA-EXTRAS: 68000 time: loc_71498: move.b, add.b, move.b, add.b */
            o[66]=(uint8_t)(o[66]+o[24]);o[67]=(uint8_t)(o[67]+o[25]);TRY(wait(m,object,&h));break;case 6:
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_714B6: rts */
            break;default:return S3K_UNMAPPED;}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
        TRY(s3k_refresh_child_position(m,object));
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jmp Child_Draw_Sprite2_FlickerMove */
        return s3k_child_draw_sprite2_flicker_move(m,object,0,0);
    }
    if(code==0x714b8){uint8_t *p=parent(m,o);
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: loc_714B8: moveq, move.b, move.w, jsr */
        switch(o[5]){
        case 0:
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_714E6: lea, jsr SetUp_ObjAttributes */
            TRY(setup(m,object,0x71972,1));
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.w loc_716F4 */
            TRY(initial_orb_position(m,object,1));break;
        case 2:
            cpu_time(12,16,(p[56]&4)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_714F4: movea.w, btst, bne.s */
            if(p[56]&4) cpu_time(16,16,16,24,16);                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.l, rts */
            else cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
            if(p[56]&4){o[5]=4;put(o,26,0xffc0);put(o,46,63);s3k_put32(o+52,0x7153a);}break;
        case 4:
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: loc_7151E: moveq */
            vints=*RAM(m,S3K_RAM_VINT_COUNT+3);                                     /* TONGARA-EXTRAS: 68000 time: the btst's read */
            cpu_time(16,(vints&1)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if(vints&1) cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(16,20);                                                        /* TONGARA-EXTRAS: 68000 time: add.w, jsr MoveSprite2 */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
            put(o,16,(uint16_t)(w(o,16)+((vints&1)?0xffffu:1u)));move(m,object);TRY(wait(m,object,&h));break; /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
            put(o,16,(uint16_t)(w(o,16)+((*RAM(m,S3K_RAM_VINT_COUNT+3)&1)?0xffffu:1u)));move(m,object);TRY(wait(m,object,&h));break;
#endif
        case 6:case 16:case 20:
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_7155A: jsr MoveSprite2 */
            move(m,object);TRY(wait(m,object,&h));break;
        case 8:
            cpu_time(12,16,(p[56]&2)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_7157C: movea.w, btst, bne.s */
            if(p[56]&2) cpu_time(16,16);                                            /* TONGARA-EXTRAS: 68000 time: move.b, rts */
            else cpu_time(10);                                                      /* TONGARA-EXTRAS: 68000 time: bra.w loc_7179E */
            if(p[56]&2)o[5]=10;else TRY(orbit(m,object,1));break;
        case 10:
            cpu_time(12,4,12,p[67]?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_71594: movea.w, moveq, tst.b, bne.s */
            if(!p[67]) cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: moveq */
            cpu_time(12,o[61]==(p[67]?0:128)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: cmp.b, beq.s */
            if(o[61]==(p[67]?0:128)) cpu_time(16,16);                               /* TONGARA-EXTRAS: 68000 time: move.b, rts */
            else cpu_time(10);                                                      /* TONGARA-EXTRAS: 68000 time: bra.w loc_7179E */
            if(o[61]==(p[67]?0:128))o[5]=12;else TRY(orbit(m,object,1));break;
        case 12:
            TRY(orbit(m,object,0));
            cpu_time(12,16,(p[56]&2)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
            if(p[56]&2){                                                            /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,o[44]?10:12);                                           /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
                if(o[44])cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
                else{                                                               /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(4,12,p[67]?10:8);                                      /* TONGARA-EXTRAS: 68000 time: moveq, tst.b, bne.s */
                    if(!p[67])cpu_time(4);                                          /* TONGARA-EXTRAS: 68000 time: moveq */
                    cpu_time(12,o[60]!=(p[67]?0:128)?10:12);                        /* TONGARA-EXTRAS: 68000 time: cmp.b, bne.w */
                    if(o[60]!=(p[67]?0:128))cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: rts */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if(!(p[56]&2) || (!o[44] && o[60]==(p[67]?0:128))) cpu_time(16,20,10);  /* TONGARA-EXTRAS: 68000 time: loc_715F0: move.b, bclr, bra.w loc_7186A */
            if(!(p[56]&2) || (!o[44] && o[60]==(p[67]?0:128))){o[5]=14;p[56]&=253;TRY(orb_launch(m,object));}break;
        case 14:
            cpu_time(12,12,o[60]==o[66]?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_71600: move.b, cmp.b, beq.s */
            if(o[60]==o[66]) cpu_time(16,16,24,16);                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, rts */
            if(o[60]==o[66]){o[5]=16;put(o,46,63);s3k_put32(o+52,0x71636);}else TRY(orbit(m,object,0));break;
        case 18:TRY(wait(m,object,&h));break;
        case 22:
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_71688: rts */
            break;
        default:return S3K_UNMAPPED;
        }
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jmp Child_DrawTouch_Sprite2_FlickerMove */
        return s3k_child_draw_sprite2_flicker_move(m,object,0,1);
    }
    switch(code){case 0x711b6:case 0x71236:case 0x71258:case 0x7128a:case 0x712a8:case 0x712d6:case 0x712da:case 0x7133a:case 0x71390:case 0x713b2:case 0x713d2:case 0x713e8:case 0x714ae:case 0x7153a:case 0x71566:case 0x71636:case 0x71654:case 0x7167c:{uint16_t counter=0;return callback(&h,m,code,&object,&counter);}default:*handled=0;return S3K_OK;}
}
