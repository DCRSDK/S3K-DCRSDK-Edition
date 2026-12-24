#include "s3k.h"
#include "s3k_metal.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
static S3kResult pair(S3kMemory *m,uint32_t player,uint32_t target,uint8_t **p,uint8_t **o) {
    if (!m) return S3K_BAD_ARGUMENT;
    player&=0xffffffu;target&=0xffffffu;
    if (player<0xff0000u || target<0xff0000u || (player&65535u)>65536u-74u || (target&65535u)>65536u-74u) return S3K_UNMAPPED;
    *p=RAM(m,player);*o=RAM(m,target);return S3K_OK;
}
S3kResult s3k_hud_add_to_score(S3kMemory *m,uint32_t points,S3kZ80Bus bus,void *user) {
    if (!m || !bus) return S3K_BAD_ARGUMENT;
    *RAM(m,S3K_RAM_HUD_SCORE_UPDATE)=1;
    uint32_t score=s3k_be32(RAM(m,S3K_RAM_SCORE))+points;
    cpu_time(16,8,20,12,14,score<999999u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: HUD_AddToScore: move.b, lea, add.l, move.l, cmp.l, bhi.s */
    if (score>=999999u) cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: move.l */
    if (score>=999999u) score=999999u;
    s3k_put32(RAM(m,S3K_RAM_SCORE),score);
    uint32_t next=s3k_be32(RAM(m,S3K_RAM_NEXT_LIFE_SCORE));
    cpu_time(12,18,score<next?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.l, cmp.l, blo.s */
    if (score<next) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (score<next) return S3K_OK;
    cpu_time(32,16,16,8,12);                                                        /* TONGARA-EXTRAS: 68000 time: addi.l, addq.b, addq.b, move.w, jmp Play_Music */
    s3k_put32(RAM(m,S3K_RAM_NEXT_LIFE_SCORE),next+5000u);
    (*RAM(m,S3K_RAM_LIFE_COUNT))++;(*RAM(m,S3K_RAM_HUD_LIFE_UPDATE))++;
    return s3k_play_music(m,S3K_MUSIC_EXTRA_LIFE,bus,user);
}
S3kResult s3k_touch_monitor(S3kMemory *m,uint32_t player,uint32_t target) {
    uint8_t *p,*o;S3kResult e=pair(m,player,target,&p,&o);if (e!=S3K_OK) return e;
    uint16_t vy=s3k_be16(p+26);if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) vy=(uint16_t)(0u-vy);
    int upside=(o[4]&2u)!=0,fall=upside?s3k_signed16(vy)>0:s3k_signed16(vy)<0;
    cpu_time(12,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);                           /* TONGARA-EXTRAS: 68000 time: Touch_Monitor: move.w, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(4);                               /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16,upside?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (upside) {                                                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,vy?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (vy) cpu_time((vy&0x8000u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: bmi.s */
        if (fall) cpu_time(10);                                                     /* TONGARA-EXTRAS: 68000 time: bra.s */
    } else cpu_time(4,(vy&0x8000u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (fall) cpu_time(16,(o[42]&2u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: .checkfall: btst, beq.s */
    if (fall && (o[42]&2u)) {
        uint16_t edge=(uint16_t)(s3k_be16(p+20)+(upside?16u:(uint32_t)-16));
        if (upside) cpu_time(16,10,12,8,12);                                        /* TONGARA-EXTRAS: 68000 time: btst, bne.s, move.w, addi.w, cmp.w */
        else cpu_time(16,8,12,8,12);                                                /* TONGARA-EXTRAS: 68000 time: btst, bne.s, move.w, subi.w, cmp.w */
        if (upside) cpu_time(edge>=s3k_be16(o+20)?10:8);                            /* TONGARA-EXTRAS: 68000 time: bhs.s */
        else cpu_time(edge<s3k_be16(o+20)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: blo.s */
        if (upside?edge>=s3k_be16(o+20):edge<s3k_be16(o+20)) cpu_time(16);          /* TONGARA-EXTRAS: 68000 time: rts */
        if (upside?edge>=s3k_be16(o+20):edge<s3k_be16(o+20)) return S3K_OK;
        if (!upside) cpu_time(10);                                                  /* TONGARA-EXTRAS: 68000 time: bra.s */
        cpu_time(16,16,12,o[60]?10:8);                                              /* TONGARA-EXTRAS: 68000 time: .monitorfall: neg.w, move.w, tst.b, bne.s */
        if (!o[60]) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        s3k_put16(p+26,(uint16_t)(0u-s3k_be16(p+26)));s3k_put16(o+26,0xfe80);
        if (!o[60]) o[60]=4;
        return S3K_OK;
    }
    int main_player=(uint16_t)player==(uint16_t)S3K_RAM_PLAYER_1,competition=s3k_be16(RAM(m,S3K_RAM_COMPETITION))!=0; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(10,main_player?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: .checkdestroy: cmpa.w, beq.s */
    if (!main_player) cpu_time(12,competition?8:10);                                /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (!main_player && !competition) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if ((uint16_t)player!=(uint16_t)S3K_RAM_PLAYER_1 && !s3k_be16(RAM(m,S3K_RAM_COMPETITION))) return S3K_OK;
    cpu_time(16,p[32]==2?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: .validcharacter: cmpi.b, beq.s */
    if (p[32]!=2) {                                                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,p[56]!=2?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (p[56]==2) cpu_time(16,p[47]==1?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (p[56]==2 && p[47]!=1) cpu_time(16,p[47]!=3?10:8);                       /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (!(p[56]==2 && (p[47]==1 || p[47]==3))) cpu_time(16);                    /* TONGARA-EXTRAS: 68000 time: rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (p[32]!=2 && !(p[56]==2 && (p[47]==1 || p[47]==3))) return S3K_OK;
    cpu_time(16,16,12,16);                                                          /* TONGARA-EXTRAS: 68000 time: .okaytodestroy: neg.w, move.b, move.w, rts */
    s3k_put16(p+26,(uint16_t)(0u-s3k_be16(p+26)));o[5]=4;s3k_put16(o+66,(uint16_t)player);
    s3k_metal_bounce(m,player);return S3K_OK;                                       /* METAL SONIC */
}
S3kResult s3k_touch_special(S3kMemory *m,uint32_t player,uint32_t target) {
    uint8_t *p,*o;S3kResult e=pair(m,player,target,&p,&o);if (e!=S3K_OK) return e;
    (void)p;unsigned size=o[40]&63u;
    static const uint8_t sizes[]={7,6,10,12,21,22,23,24,33};
    cpu_time(12,8);                                                                 /* TONGARA-EXTRAS: 68000 time: Touch_Special: move.b, andi.b */
    for (unsigned i=0;i<9u;i++) {
        cpu_time(8,size==sizes[i]?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (size==sizes[i]) break;
        if (i==8u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    }
    if (size!=7 && size!=6 && size!=10 && size!=12 && size!=21 && size!=22 && size!=23 && size!=24 && size!=33) return S3K_OK;
    cpu_time(4,8,(uint16_t)player==(uint16_t)S3K_RAM_OBJECTS?10:8);                 /* TONGARA-EXTRAS: 68000 time: loc_103FA: move.w, subi.w, beq.s */
    if ((uint16_t)player!=(uint16_t)S3K_RAM_OBJECTS) cpu_time(16);                  /* TONGARA-EXTRAS: 68000 time: addq.b */
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: addq.b, rts */
    if ((uint16_t)player!=(uint16_t)S3K_RAM_OBJECTS) o[41]=(uint8_t)(o[41]+1u);
    o[41]=(uint8_t)(o[41]+1u);return S3K_OK;
}
static S3kResult destroy_enemy(S3kMemory *m,uint32_t player,uint32_t target,S3kZ80Bus bus,void *user,int hyper) {
    uint8_t *p,*o;S3kResult e=pair(m,player,target,&p,&o);if (e!=S3K_OK) return e;
    if (!bus) return S3K_BAD_ARGUMENT;
    cpu_time(16,(o[42]&4u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: Touch_EnemyNormal: btst, beq.s */
    if (o[42]&4u) cpu_time(12,12,12);                                               /* TONGARA-EXTRAS: 68000 time: move.b, movea.w, bclr */
    if (o[42]&4u) {
        uint32_t a=(uint32_t)s3k_signed16(s3k_be16(o+60));uint8_t value;
        e=s3k_read8(m,a,&value);if (e!=S3K_OK) return e;
        e=s3k_write8(m,a,(uint8_t)(value&~(1u<<(o[59]&7u))));if (e!=S3K_OK) return e;
    }
    o[42]|=128u;uint8_t *chain=RAM(m,S3K_RAM_CHAIN_BONUS);uint16_t old=s3k_be16(chain),count=(uint16_t)(old+2u);
    s3k_put16(chain,count);uint16_t offset=old>=6?6:old;s3k_put16(o+62,offset);
    const uint8_t *table;e=s3k_rom_slice(&m->rom,(hyper?S3K_ROM_HYPER_ENEMY_POINTS:S3K_ROM_ENEMY_POINTS)+offset,2,&table);if (e!=S3K_OK) return e;
    uint32_t points=s3k_be16(table);
    cpu_time(20,4,12,16,8,old<6?10:8);                                              /* TONGARA-EXTRAS: 68000 time: .dontremember: bset, moveq, move.w, addq.w, cmpi.w, blo.s */
    if (old>=6) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,14,16,count<32?10:8);                                               /* TONGARA-EXTRAS: 68000 time: .notreachedlimit: move.w, move.w, cmpi.w, blo.s */
    if (count>=32) cpu_time(8,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: .notreachedlimit2: movea.w, bsr.w HUD_AddToScore */
    if (count>=32) { points=1000;s3k_put16(o+62,10); }
    e=s3k_hud_add_to_score(m,points,bus,user);if (e!=S3K_OK) return e;
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
    if (hyper) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    s3k_put32(o,S3K_ROM_EXPLOSION_INIT);o[5]=0;
    if (hyper) return S3K_OK;
    uint16_t velocity=s3k_be16(p+26);
    cpu_time(12,(velocity&32768u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
    if (velocity&32768u) cpu_time(20,16);                                           /* TONGARA-EXTRAS: 68000 time: .bounceplayerdown: addi.w, rts */
    else cpu_time(12,12,s3k_be16(p+20)>=s3k_be16(o+20)?10:8);                       /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhs.s */
    if (!(velocity&32768u) && s3k_be16(p+20)>=s3k_be16(o+20)) cpu_time(20,16);      /* TONGARA-EXTRAS: 68000 time: .bounceplayerup: subi.w, rts */
    if (!(velocity&32768u) && s3k_be16(p+20)<s3k_be16(o+20)) cpu_time(16,16);       /* TONGARA-EXTRAS: 68000 time: neg.w, rts */

    if (velocity&32768u) velocity=(uint16_t)(velocity+256u);
    else if (s3k_be16(p+20)>=s3k_be16(o+20)) velocity=(uint16_t)(velocity-256u);
    else velocity=(uint16_t)(0u-velocity);
    s3k_put16(p+26,velocity);s3k_metal_bounce(m,player);return S3K_OK;                      /* METAL SONIC: the homing attack's bounce */
}
S3kResult s3k_touch_enemy_normal(S3kMemory *m,uint32_t player,uint32_t target,S3kZ80Bus bus,void *user) {
    return destroy_enemy(m,player,target,bus,user,0);
}
S3kResult s3k_hyper_touch_value(S3kMemory *m,uint32_t player,uint32_t target,S3kZ80Bus bus,void *user) {
    uint8_t *p,*o;S3kResult e=pair(m,player,target,&p,&o);if (e!=S3K_OK) return e;
    (void)p;if (!(o[4]&128u)) return S3K_OK;
    unsigned type=o[40]&192u;
    if (!type) { if (!o[41]) return destroy_enemy(m,player,target,bus,user,1);return S3K_OK; }
    if (type==128u) return o[43]&8u?s3k_touch_bounce_projectile(m,player,target):S3K_OK;
    if (type==192u) {
        o[41]|=3u;uint8_t *sidekick=RAM(m,S3K_RAM_PLAYER_2);
        if (s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u) { s3k_put16(sidekick+16,s3k_be16(o+16));s3k_put16(sidekick+20,s3k_be16(o+20)); }
        sidekick[32]=2;sidekick[42]|=2u;
    }
    return S3K_OK;
}
S3kResult s3k_hyper_attack_touch_response(S3kMemory *m,uint32_t player,S3kZ80Bus bus,void *user) {
    uint8_t *p,*o;S3kResult e=pair(m,player,player,&p,&o);if (e!=S3K_OK) return e;
    uint8_t *list=RAM(m,S3K_RAM_COLLISION_RESPONSE_LIST);unsigned count=s3k_be16(list);
    if (count>126u || (count&1u)) return S3K_BAD_STREAM;
    cpu_movem_l(3,8);                                                               /* TONGARA-EXTRAS: 68000 time: HyperAttackTouchResponse: movem.l */
    cpu_time(8,8,count?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: lea, move.w, beq.s */
    for (unsigned i=2;i<=count;i+=2) {
        uint32_t target=(uint32_t)s3k_signed16(s3k_be16(list+i));
        e=pair(m,player,target,&p,&o);if (e!=S3K_OK) return e;
        unsigned type=o[40]&192u;                                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,12,o[40]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: HyperTouch_Loop: movea.w, move.b, beq.s */
        if (o[40]) {                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(18,12,(o[4]&128u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: bsr.s HyperTouch_ChkValue, tst.b, bpl.s */
            if (o[4]&128u) {                                                        /* TONGARA-EXTRAS: 68000 time */
                cpu_time(8,!type?10:8);                                             /* TONGARA-EXTRAS: 68000 time: andi.b, beq.s */
                if (!type) cpu_time(12,o[41]?8:10);                                 /* TONGARA-EXTRAS: 68000 time: HyperTouch_Enemy: tst.b, beq.s */
                if (!type && o[41]) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: rts */
                if (type) cpu_time(8,type==192u?10:12);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
                if (type==192u) {                                                   /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(20,16,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u?8:10);  /* TONGARA-EXTRAS: 68000 time: HyperTouch_Special: ori.b, cmpi.w, bne.s */
                    if (s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u) cpu_time(20,20);  /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
                    cpu_time(16,20,16);                                             /* TONGARA-EXTRAS: 68000 time: .sonicortails: move.b, bset, rts */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
                if (type==128u || type==64u) cpu_time(4,type==128u?10:8);           /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
                if (type==64u) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: rts */
                if (type==128u) cpu_time(12,8,(o[43]&8u)?10:12);                    /* TONGARA-EXTRAS: 68000 time: HyperTouch_Harmful: move.b, andi.b, bne.w */
                if (type==128u && !(o[43]&8u)) cpu_time(16);                        /* TONGARA-EXTRAS: 68000 time: rts */
            } else cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
        } else cpu_time(4,i<count?10:8);                                              /* TONGARA-EXTRAS: 68000 time: HyperTouch_NextObj: subq.w, bne.s */
        if (!o[40]) continue;
        e=s3k_hyper_touch_value(m,player,target,bus,user);if (e!=S3K_OK) return e;
        cpu_time(4,i<count?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: HyperTouch_NextObj: subq.w, bne.s */
    }
    if (count) cpu_time(4);                                                         /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_movem_l(3,12);                                                              /* TONGARA-EXTRAS: 68000 time: HyperTouch_Exit: movem.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_touch_enemy(S3kMemory *m,uint32_t player,uint32_t target,S3kZ80Bus bus,void *user) {
    uint8_t *p,*o;S3kResult e=pair(m,player,target,&p,&o);if (e!=S3K_OK) return e;
    if (!bus) return S3K_BAD_ARGUMENT;
    int attack=(p[43]&2u)!=0 || p[32]==9 || p[32]==2;
    int invincible=(p[43]&2u)!=0;                                                   /* TONGARA-EXTRAS: 68000 time */
    int early=attack;                                                               /* TONGARA-EXTRAS: 68000 time */
    int tails=!early && p[56]==1 && p[47] && !(p[42]&64u);                          /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,invincible?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: Touch_Enemy: btst, bne.s */
    if (!invincible) cpu_time(16,p[32]==9?10:8);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (!invincible && p[32]!=9) cpu_time(16,p[32]==2?10:8);                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (!early) {                                                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,p[56]!=2?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (p[56]==2) {                                                             /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,p[47]==1?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
            if (p[47]!=1) cpu_time(16,p[47]==3?10:8);                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
            if (p[47]!=1 && p[47]!=3) cpu_time(10);                                 /* TONGARA-EXTRAS: 68000 time: bra.w Touch_ChkHurt */
        } else cpu_time(16,p[56]!=1?10:12);                                           /* TONGARA-EXTRAS: 68000 time: .notknuckles: cmpi.b, bne.w */
        if (p[56]==1) cpu_time(12,p[47]?12:10);                                     /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
        if (p[56]==1 && p[47]) cpu_time(16,(p[42]&64u)?10:12);                      /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (tails) cpu_time(12,12,12,12,20);                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w, sub.w, sub.w, jsr GetArcTan */
    if (!attack && p[56]==2) attack=p[47]==1 || p[47]==3;
    else if (!attack && p[56]==1 && p[47] && !(p[42]&64u)) {
        uint16_t angle;
        e=s3k_arctan(&m->rom,(uint16_t)(s3k_be16(p+16)-s3k_be16(o+16)),
                    (uint16_t)(s3k_be16(p+20)-s3k_be16(o+20)),&angle);
        if (e!=S3K_OK) return e;
        attack=(uint8_t)(angle-0x20u)<0x40u;
        cpu_time(8,8,attack?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: subi.b, cmpi.b, bhs.w */
    }
    if (!attack) return s3k_touch_check_hurt(m,player,target,bus,user);
    cpu_time(12,o[41]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: .checkhurtenemy: tst.b, beq.s */
    if (!o[41]) return s3k_touch_enemy_normal(m,player,target,bus,user);
    int remaining=(uint8_t)(o[41]-1u)!=0;                                           /* TONGARA-EXTRAS: 68000 time */
    int knuckles=p[56]==2;                                                          /* TONGARA-EXTRAS: 68000 time */
    int gliding=knuckles && p[47]==1;                                               /* TONGARA-EXTRAS: 68000 time */
    int left=(0u-s3k_be16(p+24))&32768u;                                            /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,16,16,20,4,12,16,16,remaining?10:8);                                /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w, neg.w, move.b, move.w, move.b, move.b, subq.b, bne.s */
    if (!remaining) cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(16,knuckles?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: .bossnotdefeated: cmpi.b, bne.s */
    if (knuckles) cpu_time(16,gliding?8:10);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (gliding) {                                                                  /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,20,12,left?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bclr, tst.w, bmi.s */
        if (!left) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: .directiondecided: move.b, move.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: .return: rts */
    for (unsigned offset=24;offset<=28;offset+=2) s3k_put16(p+offset,(uint16_t)(0u-s3k_be16(p+offset)));
    o[37]=o[40];o[28]=(uint8_t)player;o[40]=0;
#if S3K_TONGARA_EXTRAS
    if (!--o[41] || dcrsdk_game_genie(m,DCRSDK_GG_ONE_HIT_BOSSES)) {o[41]=0;o[42]|=128u;}   /* TONGARA-EXTRAS: Game Genie codes */
#else
    if (!--o[41]) o[42]|=128u;
#endif
    s3k_metal_bounce(m,player);                                                     /* METAL SONIC */
    if (p[56]==2 && p[47]==1) {
        p[47]=2;p[32]=0x21;p[42]&=254u;
        if (!(s3k_be16(p+24)&32768u)) p[42]|=1u;
        p[30]=p[68];p[31]=p[69];
    }
    return S3K_OK;
}
/* Carry tests use the wrapped near edge, as in Touch_Width/Touch_Height. */
static int overlaps(uint16_t position,uint8_t radius,uint16_t bound,uint16_t extent) {
    uint16_t near=(uint16_t)(position-radius),delta=(uint16_t)(near-bound);
    return near>=bound?delta<=extent:(unsigned)delta+2u*radius>65535u;
}
static S3kResult touch_process(S3kMemory *m,uint32_t player,uint16_t left,uint16_t top,
                              uint16_t width,uint16_t height,S3kZ80Bus bus,void *user,int *upper_zero) {
    uint8_t *list=RAM(m,S3K_RAM_COLLISION_RESPONSE_LIST);unsigned count=s3k_be16(list);
    if (count>126u || (count&1u)) return S3K_BAD_STREAM;
    cpu_time(8,8,count?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: Touch_Process: lea, move.w, beq.s */
    for (unsigned i=2;i<=count;i+=2) {
        uint32_t target=(uint32_t)s3k_signed16(s3k_be16(list+i));uint8_t *p,*o;
        S3kResult e=pair(m,player,target,&p,&o);if (e!=S3K_OK) return e;
        cpu_time(8,12,o[40]?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: movea.w, move.b, bne.s */
        if (!o[40]) cpu_time(4,i<count?10:8);                                       /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
        unsigned flags=o[40];if (!flags) continue;
        const uint8_t *radius;e=s3k_rom_slice(&m->rom,S3K_ROM_TOUCH_SIZES+2u*(flags&63u),2,&radius);
        if (e!=S3K_OK) return e;
        if (upper_zero) *upper_zero=1; /* Touch_Width MOVEQ0 before word geometry. */
        cpu_time(8,4,12,4,8,12,4,4,(uint16_t)(s3k_be16(o+16)-radius[0])>=left?10:8);/* TONGARA-EXTRAS: 68000 time: andi.w, add.w, lea, moveq, move.b, move.w, sub.w, sub.w, bcc.s */
        if ((uint16_t)(s3k_be16(o+16)-radius[0])>=left) cpu_time(4,overlaps(s3k_be16(o+16),radius[0],left,width)?8:10);/* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
        else cpu_time(4,4,overlaps(s3k_be16(o+16),radius[0],left,width)?10:8);      /* TONGARA-EXTRAS: 68000 time: add.w, add.w, bcs.s */
        if ((uint16_t)(s3k_be16(o+16)-radius[0])<left && !overlaps(s3k_be16(o+16),radius[0],left,width)) cpu_time(10);/* TONGARA-EXTRAS: 68000 time: bra.s */
        if (overlaps(s3k_be16(o+16),radius[0],left,width)) {                        /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,8,12,4,4,(uint16_t)(s3k_be16(o+20)-radius[1])>=top?10:8);    /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, sub.w, sub.w, bcc.s */
            if ((uint16_t)(s3k_be16(o+20)-radius[1])>=top) cpu_time(4,overlaps(s3k_be16(o+20),radius[1],top,height)?8:10); /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
            if ((uint16_t)(s3k_be16(o+20)-radius[1])>=top && overlaps(s3k_be16(o+20),radius[1],top,height)) cpu_time(10); /* TONGARA-EXTRAS: 68000 time: bra.w Touch_ChkValue */
            if ((uint16_t)(s3k_be16(o+20)-radius[1])<top) cpu_time(4,4,overlaps(s3k_be16(o+20),radius[1],top,height)?10:12); /* TONGARA-EXTRAS: 68000 time: add.w, add.w, bcs.w */
            if ((uint16_t)(s3k_be16(o+20)-radius[1])<top && !overlaps(s3k_be16(o+20),radius[1],top,height)) cpu_time(10); /* TONGARA-EXTRAS: 68000 time: bra.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (!overlaps(s3k_be16(o+16),radius[0],left,width) || !overlaps(s3k_be16(o+20),radius[1],top,height)) cpu_time(4,i<count?10:8);/* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
        if (!overlaps(s3k_be16(o+16),radius[0],left,width) ||
            !overlaps(s3k_be16(o+20),radius[1],top,height)) continue;
        if (upper_zero) *upper_zero=0; /* Response routines require their own proof. */
        cpu_time(12,8,(flags&192u)?12:10);                                          /* TONGARA-EXTRAS: 68000 time: Touch_ChkValue: move.b, andi.b, beq.w */
        if (flags&192u) cpu_time(8,(flags&192u)==192u?10:12);                       /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
        if ((flags&192u)==128u || (flags&192u)==64u) cpu_time(4,(flags&192u)==128u?10:12);/* TONGARA-EXTRAS: 68000 time: tst.b, bmi.w */
        if ((flags&192u)==64u) {                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,8,8,(flags&63u)==6?10:8);                                   /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, cmpi.b, beq.s */
            if ((flags&63u)!=6) {                                                   /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,12,s3k_be16(RAM(m,S3K_RAM_COMPETITION))?8:10);          /* TONGARA-EXTRAS: 68000 time: move.b, tst.w, beq.s */
                if (s3k_be16(RAM(m,S3K_RAM_COMPETITION))) cpu_time(12);             /* TONGARA-EXTRAS: 68000 time: move.b */
                cpu_time(8,(s3k_be16(RAM(m,S3K_RAM_COMPETITION))?p[52]:RAM(m,S3K_RAM_PLAYER_1)[52])<90?12:10); /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
                if ((s3k_be16(RAM(m,S3K_RAM_COMPETITION))?p[52]:RAM(m,S3K_RAM_PLAYER_1)[52])<90) cpu_time(16); /* TONGARA-EXTRAS: 68000 time: move.b */
                cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        switch (flags&192u) {
        case 0: return s3k_touch_enemy(m,player,target,bus,user);
        case 192: return s3k_touch_special(m,player,target);
        case 128: return s3k_touch_check_hurt(m,player,target,bus,user);
        default:
            if ((flags&63u)==6) return s3k_touch_monitor(m,player,target);
            if ((s3k_be16(RAM(m,S3K_RAM_COMPETITION))?p[52]:RAM(m,S3K_RAM_PLAYER_1)[52])<90) o[5]=4;
            return S3K_OK;
        }
    }
    if (count) cpu_time(4);                                                         /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_touch_response_competition(S3kMemory *m,uint32_t player,S3kZ80Bus bus,void *user) {
    uint8_t *p,*unused;S3kResult e=pair(m,player,player,&p,&unused);if (e!=S3K_OK) return e;
    if (!bus) return S3K_BAD_ARGUMENT;
    cpu_time(4,12,12,8,4,12,4,4,8,4,10);                                            /* TONGARA-EXTRAS: 68000 time: TouchResponse_CompetitionMode: nop, move.w, move.w, subi.w, moveq, move.b, subq.b, sub.w, move.w, add.w, bra.s */
    unsigned radius=(uint8_t)(p[30]-3u);
    return touch_process(m,player,(uint16_t)(s3k_be16(p+16)-4u),(uint16_t)(s3k_be16(p+20)-radius),
                         8,(uint16_t)(radius*2u),bus,user,NULL);
}
S3kResult s3k_touch_response(S3kMemory *m,uint32_t player,S3kZ80Bus bus,void *user) {
    return s3k_touch_response_result(m,player,bus,user,NULL);
}
S3kResult s3k_touch_response_result(S3kMemory *m,uint32_t player,S3kZ80Bus bus,void *user,int *upper_zero) {
    if (upper_zero) *upper_zero=0;
    uint8_t *p,*unused;S3kResult e=pair(m,player,player,&p,&unused);if (e!=S3K_OK) return e;
    if (!bus) return S3K_BAD_ARGUMENT;
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: nop, jsr Test_Ring_Collisions */
    e=s3k_test_ring_collisions(m,player,bus,user);if (e!=S3K_OK) return e;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w ShieldTouchResponse */
    e=s3k_shield_touch_response(m,player);if (e!=S3K_OK) return e;
    cpu_time(12,p[56]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!p[56]) cpu_time(12,8,(p[43]&0x73u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (!p[56] && !(p[43]&0x73u)) cpu_time(16,p[47]==1?8:10);                       /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (!p[56] && !(p[43]&0x73u) && p[47]==1) {
        cpu_time(12,8,20,12,12,8,8,8,8,18);                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.w, bset, move.w, move.w, subi.w, subi.w, move.w, move.w, bsr.s Touch_Process */
        p[43]|=2u;
        e=touch_process(m,player,(uint16_t)(s3k_be16(p+16)-24u),(uint16_t)(s3k_be16(p+20)-24u),48,48,bus,user,upper_zero);
        cpu_time(8,10,8,20,4,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, btst, bne.s, bclr, moveq, rts */
        /* Also release temporary invincibility when the native host reports an error. */
#if S3K_TONGARA_EXTRAS
        if (!dcrsdk_game_genie(m,DCRSDK_GG_INSTA_SHIELD_PROTECTS)) p[43]&=253u;   /* TONGARA-EXTRAS: Game Genie codes */
        return e;                                                                   /* TONGARA-EXTRAS: Game Genie codes */
#else
        p[43]&=253u;return e;
#endif
    }
    unsigned radius=(uint8_t)(p[30]-3u);
    cpu_time(12,12,8,4,12,4,4,8,4);                                                 /* TONGARA-EXTRAS: 68000 time: Touch_NoInstaShield: move.w, move.w, subi.w, moveq, move.b, subq.b, sub.w, move.w, add.w */
    return touch_process(m,player,(uint16_t)(s3k_be16(p+16)-8u),(uint16_t)(s3k_be16(p+20)-radius),
                         16,(uint16_t)(radius*2u),bus,user,upper_zero);
}
