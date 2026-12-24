/* Original defeated Eggman, animal capsule and character-specific SOZ exit. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#include "s3k_endsign.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r=(e);if(r!=S3K_OK)return r;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
static S3kResult spawn(S3kMemory *m,uint32_t code,uint32_t *child,int *found){uint16_t counter;TRY(s3k_allocate_object(m,child,&counter,found));if(*found)s3k_put32(R(*child),code);return S3K_OK;}
S3kResult s3k_soz_endboss_escape(S3kMemory *m,uint32_t a,uint32_t code,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    if(code==0x7780au)cpu_time(20,20,20,16,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_7780A: move.l, bset, bset, clr.w, rts */
    if(code==0x7780au){s3k_put32(R(a),0x77822);*R(a+56u)|=16u;*R(a+10u)|=128u;p(m,a+24u,0);return S3K_OK;}
    if(code==0x77822u){
        cpu_time(20,4);                                                             /* TONGARA-EXTRAS: 68000 time: loc_77822: jsr MoveSprite_LightGravity: moveq */
        s3k_move_sprite2((S3kObject*)(void*)R(a));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: MoveSprite_CustomGravity: add.w */
        p(m,a+26u,(uint16_t)(w(m,a+26u)+32u));
        cpu_time(16,s3k_signed16(w(m,a+26u))<512?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
        if(s3k_signed16(w(m,a+26u))>=512)cpu_time(20,20,20);                        /* TONGARA-EXTRAS: 68000 time: move.l, bclr, bset */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        if(s3k_signed16(w(m,a+26u))>=512){s3k_put32(R(a),0x77848);*R(a+42u)&=127u;*R(a+4u)|=1u;}return s3k_draw_sprite(m,a);
    }
    if(code==0x77848u){
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_77848: addi.w, jsr MoveSprite2 */
        p(m,a+26u,(uint16_t)(w(m,a+26u)-64u));s3k_move_sprite2((S3kObject*)(void*)R(a));
        cpu_time(16,s3k_signed16(w(m,a+26u))>-256?10:8);                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.s */
        if(s3k_signed16(w(m,a+26u))<=-256){
            cpu_time(20,20);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, jsr Swing_Setup1 */
            s3k_put32(R(a),0x7789a);TRY(s3k_swing_setup1(m,a));
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
            uint32_t child;int found;TRY(spawn(m,0x86540,&child,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found)cpu_time(20,16,16);                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
            if(found){p(m,child+16u,0x5360);p(m,child+20u,0x720);}
            cpu_time(20,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: bclr, lea, jsr CreateChild1_Normal */
            *R(a+56u)&=239u;uint32_t table=0x681b4;unsigned created;TRY(s3k_create_child1_normal(m,a,&table,&created));
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);
    }
    if(code==0x7789au){
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_7789A: move.w, jsr Swing_UpAndDown */
        p(m,0xffffee14u,w(m,0xffffee78u));int turned;TRY(s3k_swing(m,a,0,&turned));p(m,a+20u,(uint16_t)(w(m,a+20u)-1u));
        uint16_t speed=(uint16_t)(w(m,a+24u)+32u);
        cpu_time(16,12,8,8,speed>1024u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: subq.w, move.w, addi.w, cmpi.w, bls.s */
        if(speed>1024u)cpu_time(8);                                                 /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jsr MoveSprite2 */
        if(speed>1024u)speed=1024;
        p(m,a+24u,speed);s3k_move_sprite2((S3kObject*)(void*)R(a));
        int far=(uint16_t)(w(m,0xffffee78u)+416u)<w(m,a+16u);(void)far;             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,8,12,far?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blo.s */
        if(!far)cpu_time(12);                                                       /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        if((uint16_t)(w(m,0xffffee78u)+416u)>=w(m,a+16u))return s3k_draw_sprite(m,a);
        cpu_time(20,16,20,20,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_778DA: move.l, st, ori.b, bclr, rts */
        s3k_put32(R(a),0x778f2);*R(0xfffffaa8u)=255;*R(a+56u)|=48u;*R(a+4u)&=127u;return S3K_OK;
    }
    if(code==0x778f2u){
        cpu_time(20,12,*R(0xfffffaa8u)?10:12);                                      /* TONGARA-EXTRAS: 68000 time: loc_778F2: move.w, tst.b, bne.w */
        if(*R(0xfffffaa8u))cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
        p(m,0xffffee14u,w(m,0xffffee78u));if(*R(0xfffffaa8u))return S3K_OK;
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, jsr Restore_PlayerControl */
        s3k_put32(R(a),0x77966);s3k_restore_player_control(m,0xffffb000u);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Restore_LevelMusic */
        TRY(s3k_restore_level_music(m,bus,user));
        cpu_time(16,16,16,8,20);                                                    /* TONGARA-EXTRAS: 68000 time: clr.w, st, clr.w, lea, jsr Restore_PlayerControl2 */
        p(m,0xfffff602u,0);*R(0xfffff7cau)=255;p(m,a+46u,0);s3k_restore_player_control(m,0xffffb04au);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        uint32_t child;int found;TRY(spawn(m,0x77a6e,&child,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        TRY(spawn(m,0x863c0,&child,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16,16,16,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, jsr AllocateObject */
        p(m,0xffffee18u,0xff00);p(m,0xffffee12u,0x800);p(m,0xfffffa92u,0x5440);TRY(spawn(m,0x84a48,&child,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    }
    if(code==0x77966u){
        cpu_time(16,w(m,0xffffee12u)<0x700u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: loc_77966: cmpi.w, blo.s */
        if(w(m,0xffffee12u)>=0x700u)cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(8,16,w(m,0xffffb010u)>=0x5468u?10:8);                              /* TONGARA-EXTRAS: 68000 time: lea, cmpi.w, bhs.s */
        if(w(m,0xffffb010u)<0x5468u)cpu_time(12);                                   /* TONGARA-EXTRAS: 68000 time: jmp loc_86334 */
        if(w(m,0xffffee12u)>=0x700u)p(m,0xffffee1au,0x800);
        if(w(m,0xffffb010u)<0x5468u){s3k_scripted_run_right(m,a);return S3K_OK;}
        cpu_time(20,20,20,16,16,*R(0xffffb038u)==2u?10:8);                          /* TONGARA-EXTRAS: 68000 time: loc_77986: move.w, move.w, move.w, clr.w, cmpi.b, beq.s */
        if(*R(0xffffb038u)==2u)cpu_time(20,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_779B8: move.l, rts */
        if(*R(0xffffb038u)!=2u)cpu_time(20,16,16,16);                               /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b, rts */
        p(m,a+16u,w(m,0xffffb010u));p(m,a+20u,w(m,0xffffb014u));p(m,a+24u,w(m,0xffffb018u));p(m,a+26u,0);
        if(*R(0xffffb038u)==2u)s3k_put32(R(a),0x77a3e);
        else{s3k_put32(R(a),0x779c0);*R(0xffffb02eu)=129;*R(0xffffb020u)=26;}return S3K_OK;
    }
    if(code==0x779c0u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_779C0: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject*)(void*)R(a));p(m,0xffffb014u,w(m,a+20u));uint16_t x=w(m,a+16u);
        cpu_time(8,20,12,8,4,x<0x54c0u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, move.w, cmp.w, blo.s */
        if(x>=0x54c0u)cpu_time(20,20,16,16,4,16,16);                                /* TONGARA-EXTRAS: 68000 time: move.l, bset, clr.w, clr.w, move.w, st, move.w */
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_779FC: move.w, rts */
        if(x>=0x54c0u){s3k_put32(R(a),0x77a02);*R(0xfffffab8u)|=1;p(m,a+24u,0);p(m,a+26u,0);x=0x54c0;*R(0xffffee39u)=255;p(m,a+46u,127);}p(m,0xffffb010u,x);return S3K_OK;
    }
    if(code==0x77a02u){
        cpu_time(16,w(m,a+26u)<0x1000u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_77A02: cmpi.w, blo.s */
        if(w(m,a+26u)>=0x1000u)cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        if(w(m,a+26u)>=0x1000u)p(m,a+26u,0x1000);
        s3k_move_sprite((S3kObject*)(void*)R(a));p(m,0xffffb010u,w(m,a+16u));p(m,0xffffb014u,w(m,a+20u));
        uint16_t timer=(uint16_t)(w(m,a+46u)-1u);p(m,a+46u,timer);
        cpu_time(8,20,20,16,(timer&32768u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, subq.w, bmi.s */
        if(!(timer&32768u))cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
        if(timer&32768u)cpu_time(8,20);                                             /* TONGARA-EXTRAS: 68000 time: move.w, jsr StartNewLevel */
        if(timer&32768u){TRY(s3k_start_new_level(m,0x900));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
            return s3k_delete_sprite(m,a);}return S3K_OK;
    }
    if(code==0x77a3eu){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_77A3E: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject*)(void*)R(a));p(m,0xffffb014u,w(m,a+20u));p(m,0xffffb010u,w(m,a+16u));
        cpu_time(8,20,12,12,8,w(m,a+16u)>=0x5560u?10:8);                            /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, move.w, cmpi.w, bhs.s */
        if(w(m,a+16u)<0x5560u)cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
        if(w(m,a+16u)>=0x5560u)cpu_time(8,20);                                      /* TONGARA-EXTRAS: 68000 time: move.w, jsr StartNewLevel */
        if(w(m,a+16u)>=0x5560u){TRY(s3k_start_new_level(m,0x900));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
            return s3k_delete_sprite(m,a);}return S3K_OK;
    }
    if(code==0x77a6eu){
        cpu_time(16,(*R(0xfffffab8u)&1u)?12:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_77A6E: btst, beq.w */
        if(!(*R(0xfffffab8u)&1u))cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if(*R(0xfffffab8u)&1u)cpu_time(20,8,20,16,16,16);                           /* TONGARA-EXTRAS: 68000 time: move.l, lea, bclr, move.b, move.b, clr.b */
        if(!(*R(0xfffffab8u)&1u))return S3K_OK;
        s3k_put32(R(a),0x77a98);*R(0xffffb054u)&=127u;*R(0xffffb078u)=129;*R(0xffffb06au)=26;*R(0xfffff7cbu)=0;code=0x77a98;}
    if(code==0x77a98u)cpu_time(8,8,20,12,8,12,16);                                  /* TONGARA-EXTRAS: 68000 time: loc_77A98: lea, lea, move.w, move.w, subi.w, move.w, rts */
    if(code==0x77a98u){p(m,0xffffb05au,w(m,0xffffb010u));p(m,0xffffb05eu,(uint16_t)(w(m,0xffffb014u)-32u));return S3K_OK;}
    return S3K_UNMAPPED;
}
typedef struct{S3kZ80Bus bus;void *user;} EscapeHost;
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *counter){(void)counter;EscapeHost *host=user;return s3k_soz_endboss_escape(m,*a,code,host->bus,host->user);}
S3kResult s3k_soz_endboss_escape_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x7780au||code==0x77822u||code==0x77848u||code==0x7789au||code==0x778f2u||code==0x77966u||code==0x779c0u||code==0x77a02u||code==0x77a3eu||code==0x77a6eu||code==0x77a98u;
    if(code==0x85668u&&s3k_be32(R(a+52u))==0x7780au){*handled=1;EscapeHost host={bus,user};return s3k_wait_fade_to_level_music(m,&a,callback,&host);}
    return *handled?s3k_soz_endboss_escape(m,a,code,bus,user):S3K_OK;
}
