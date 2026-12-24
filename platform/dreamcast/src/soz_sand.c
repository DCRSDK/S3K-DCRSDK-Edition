/* Original four SOZ quicksand forms. No level-specific physics approximation. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r=(e);if(r!=S3K_OK)return r;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t n){s3k_put16(R(a),n);}
static void half(S3kMemory *m,uint32_t a){int n=s3k_signed16(w(m,a));p(m,a,(uint16_t)(n>=0?n/2:-((-n+1)/2)));}
static void roll(S3kMemory *m,uint32_t a){*R(a+30u)=14;*R(a+31u)=7;*R(a+32u)=2;*R(a+42u)=(uint8_t)((*R(a+42u)|4u)&0xefu);*R(a+47u)=0;}
static void detach(S3kMemory *m,uint32_t a,uint32_t player,unsigned bit){*R(player+42u)&=0xf7;*R(a+42u)&=(uint8_t)~bit;}
static S3kResult player_sand(S3kMemory *m,uint32_t a,uint32_t player,unsigned bit,unsigned kind,uint16_t input,S3kZ80Bus bus,void *user){
    unsigned width=w(m,a+48u),span=w(m,a+50u);
    uint16_t dx=(uint16_t)(w(m,player+16u)-w(m,a+16u)),dy=(uint16_t)(w(m,player+20u)-w(m,a+20u));
    int inside=kind==0?((uint16_t)(dx+16u)<32u&&(uint16_t)(dy+width)<span):kind==1?((uint16_t)(dx+width)<span&&(uint16_t)(dy+16u)<32u):kind==2?((uint16_t)(dx+32u)<64u&&(uint16_t)(dy+width)<span):((uint16_t)(dx+width)<span&&(uint16_t)(dy+51u)<64u);
    uint8_t status=*R(player+42u);int attached=(*R(a+42u)&bit)!=0;
    uint32_t cooldown=a+52u+(bit==16u);
    if(kind){
        int in_x=kind==1?(uint16_t)(dx+width)<span:kind==2?(uint16_t)(dx+32u)<64u:(uint16_t)(dx+width)<span;   /* TONGARA-EXTRAS: 68000 time */
        int in_y=kind==1?(uint16_t)(dy+16u)<32u:kind==2?(uint16_t)(dy+width)<span:(uint16_t)(dy+51u)<64u;   /* TONGARA-EXTRAS: 68000 time */
        int in=in_x&&in_y,air=(status&2u)!=0,on=(status&8u)!=0,ctrl=*R(player+46u)!=0,yneg=(w(m,player+26u)&0x8000u)!=0;   /* TONGARA-EXTRAS: 68000 time */
        unsigned routine=*R(player+5u);int press=(input&0x70u)!=0,lift=(*R(a+42u)&2u)!=0,slow=!(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&7u);   /* TONGARA-EXTRAS: 68000 time */
        if(kind==1)cpu_time(8,*R(cooldown)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: sub_3FE70: tst.b, beq.s */
        if(kind==1&&*R(cooldown))cpu_time(12,16);                                   /* TONGARA-EXTRAS: 68000 time: subq.b, rts */
        if(kind==1&&!*R(cooldown)){
            cpu_time(12,attached?10:12);                                            /* TONGARA-EXTRAS: 68000 time: loc_3FE78: btst, bne.w */
            cpu_time(12,12,4,4,in_x?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, cmp.w, bhs.s */
            if(in_x)cpu_time(12,12,8,8,in_y?8:10);                                  /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
            if(!attached&&in)cpu_time(16,air?8:10);                                 /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if(!attached&&in&&air)cpu_time(16,on?10:8);                             /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
            if(!attached&&in&&air&&!on)cpu_time(16,routine>=4u?10:8);               /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
            if(!attached&&in&&air&&!on&&routine<4u)cpu_time(12,ctrl?10:8);          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if(!attached&&in&&air&&!on&&routine<4u&&!ctrl)cpu_time(12,yneg?10:8);   /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
            if(!attached&&in&&air&&!on&&routine<4u&&!ctrl&&!yneg)cpu_time(20,16,16,16,16,20,20,16,16,16,16);/* TONGARA-EXTRAS: 68000 time: bset, bset, move.b, move.b, move.b, bset, bclr, move.b, move.b, asr, asr */
            if(!attached)cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: locret_3FF00: rts */
            if(attached&&in)cpu_time(16,air?10:8);                                  /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
            if(attached&&!(in&&air))cpu_time(16,20,16,16);                          /* TONGARA-EXTRAS: 68000 time: loc_3FF2A: move.w, bclr, bclr, rts */
            if(attached&&in&&air)cpu_time(8,press?8:10);                            /* TONGARA-EXTRAS: 68000 time: loc_3FF3C: andi.w, beq.s */
            if(attached&&in&&air&&press)cpu_time(16,12,20,16,4,20);                 /* TONGARA-EXTRAS: 68000 time: move.w, move.b, bclr, bclr, moveq, jsr Play_SFX */
            if(attached&&in&&air&&!press)cpu_time(16,16,12,16,(*R(a+42u)&1u)?8:10); /* TONGARA-EXTRAS: 68000 time: loc_3FF60: move.w, asr, move.l, btst, beq.s */
            if(attached&&in&&air&&!press&&(*R(a+42u)&1u))cpu_time(6);               /* TONGARA-EXTRAS: 68000 time: neg.l */
            if(attached&&in&&air&&!press)cpu_time(24,16);                           /* TONGARA-EXTRAS: 68000 time: loc_3FF7A: add.l, rts */
        }
        if(kind==2){
            cpu_time(12,attached?10:12);                                            /* TONGARA-EXTRAS: 68000 time: loc_3FF9E: btst, bne.w */
            if(!attached)cpu_time(12,12,8,8,in_x?12:10);                            /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
            if(!attached&&in_x)cpu_time(12,12,4,4,in_y?12:10);                      /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, cmp.w, bhs.w */
            if(!attached&&in)cpu_time(16,on?10:12);                                 /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
            if(!attached&&in&&!on)cpu_time(16,routine>=4u?10:8);                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
            if(!attached&&in&&!on&&routine<4u)cpu_time(12,ctrl?10:8);               /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if(!attached&&in&&!on&&routine<4u&&!ctrl)cpu_time(16,lift?10:8);        /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
            if(!attached&&in&&!on&&routine<4u&&!ctrl&&!lift)cpu_time(16,air?8:10);  /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if(!attached&&in&&!on&&routine<4u&&!ctrl&&(lift||air))cpu_time(20,20,16,20,20,16,16,4,16,12,*R(player+39u)?10:8);/* TONGARA-EXTRAS: 68000 time: loc_3FFF2: bset, bset, bset, bclr, bclr, move.b, move.b, moveq, move.w, tst.b, bne.s */
            if(!attached&&in&&!on&&routine<4u&&!ctrl&&(lift||air)&&!*R(player+39u))cpu_time(16,16,16,16);/* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.b */
            if(!attached)cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: locret_40040: rts */
            if(attached)cpu_time(12,12,8,8,in_x?8:10);                              /* TONGARA-EXTRAS: 68000 time: loc_40042: move.w, sub.w, addi.w, cmpi.w, bhs.s */
            if(attached&&in_x)cpu_time(12,12,4,4,in_y?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, cmp.w, bhs.s */
            if(attached&&in)cpu_time(12,ctrl?10:8);                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if(attached&&in&&!ctrl)cpu_time(16,routine>=4u?10:8);                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
            if(attached&&in&&!ctrl&&routine<4u)cpu_time(16,air?10:8);               /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
            if(attached&&!(in&&!ctrl&&routine<4u&&air))cpu_time(20,16,16);          /* TONGARA-EXTRAS: 68000 time: loc_40078: bclr, bclr, rts */
            if(attached&&in&&!ctrl&&routine<4u&&air)cpu_time(16,12,yneg?8:10);      /* TONGARA-EXTRAS: 68000 time: loc_40084: move.b, tst.w, bpl.s */
            if(attached&&in&&!ctrl&&routine<4u&&air&&yneg)cpu_time(20,12,8,slow?8:10);/* TONGARA-EXTRAS: 68000 time: addi.w, move.b, andi.b, bne.s */
            if(attached&&in&&!ctrl&&routine<4u&&air&&!yneg)cpu_time(16,16,lift?8:10);/* TONGARA-EXTRAS: 68000 time: loc_400A6: move.w, btst, beq.s */
            if(attached&&in&&!ctrl&&routine<4u&&air&&!yneg&&lift)cpu_time(16);      /* TONGARA-EXTRAS: 68000 time: move.w */
            if(attached&&in&&!ctrl&&routine<4u&&air&&!yneg)cpu_time(12,8,slow?8:10);/* TONGARA-EXTRAS: 68000 time: loc_400BA: move.b, andi.b, bne.s */
            if(attached&&in&&!ctrl&&routine<4u&&air&&slow)cpu_time(16);             /* TONGARA-EXTRAS: 68000 time: asr */
            if(attached&&in&&!ctrl&&routine<4u&&air)cpu_time(16);                   /* TONGARA-EXTRAS: 68000 time: rts */
        }
        if(kind==3){
            cpu_time(12,attached?10:12);                                            /* TONGARA-EXTRAS: 68000 time: sub_400F0: btst, bne.w */
            if(!attached)cpu_time(12,12,4,4,in_x?12:10);                            /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, cmp.w, bhs.w */
            if(!attached&&in_x)cpu_time(12,12,8,8,in_y?12:10);                      /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
            if(!attached&&in)cpu_time(16,air?8:10);                                 /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if(!attached&&in&&air)cpu_time(16,on?10:8);                             /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
            if(!attached&&in&&air&&!on)cpu_time(16,routine>=6u?10:8);               /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
            if(!attached&&in&&air&&!on&&routine<6u)cpu_time(12,ctrl?10:8);          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if(!attached&&in&&air&&!on&&routine<6u&&!ctrl)cpu_time(12,yneg?10:8);   /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
            if(!attached&&in&&air&&!on&&routine<6u&&!ctrl&&yneg)cpu_time(20);       /* TONGARA-EXTRAS: 68000 time: loc_401A4: addi.w */
            if(!attached&&in&&air&&!on&&routine<6u&&!ctrl&&!yneg)cpu_time(20,16,20,20,20,20,20,16,16,16,16,20,16,16,routine==2u?10:8);/* TONGARA-EXTRAS: 68000 time: bset, bset, move.b, move.b, bclr, bclr, bclr, move.b, move.b, move.b, asr, move.w, asr, cmpi.b, beq.s */
            if(!attached&&in&&air&&!on&&routine<6u&&!ctrl&&!yneg&&routine!=2u)cpu_time(16,16,16);/* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b */
            if(!attached)cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: locret_401A2: rts */
            if(attached)cpu_time(12,12,4,4,in_x?8:10);                              /* TONGARA-EXTRAS: 68000 time: loc_401AC: move.w, sub.w, add.w, cmp.w, bhs.s */
            if(attached&&in_x)cpu_time(12,12,8,8,in_y?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
            if(attached&&in)cpu_time(12,ctrl?10:8);                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if(attached&&in&&!ctrl)cpu_time(16,air?10:8);                           /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
            if(attached&&!(in&&!ctrl&&air))cpu_time(20,16,16);                      /* TONGARA-EXTRAS: 68000 time: loc_401DA: bclr, bclr, rts */
            if(attached&&in&&!ctrl&&air)cpu_time(8,press?8:10);                     /* TONGARA-EXTRAS: 68000 time: loc_401E6: andi.w, beq.s */
            if(attached&&in&&!ctrl&&air&&press)cpu_time(20,16,16,16,*R(player+56u)==2u?8:10);/* TONGARA-EXTRAS: 68000 time: bclr, bclr, move.w, cmpi.b, bne.s */
            if(attached&&in&&!ctrl&&air&&press&&*R(player+56u)==2u)cpu_time(16);    /* TONGARA-EXTRAS: 68000 time: move.w */
            if(attached&&in&&!ctrl&&air&&press)cpu_time(16,16,16,20,20,16,16,4,20); /* TONGARA-EXTRAS: 68000 time: loc_4020A: move.b, move.b, move.b, bset, bclr, move.b, move.b, moveq, jsr Play_SFX */
            if(attached&&in&&!ctrl&&air&&!press)cpu_time(12,yneg?8:10);             /* TONGARA-EXTRAS: 68000 time: loc_4023E: tst.w, bpl.s */
            if(attached&&in&&!ctrl&&air&&!press&&yneg)cpu_time(16,20,20,16);        /* TONGARA-EXTRAS: 68000 time: asr, move.w, addi.w, rts */
            if(attached&&in&&!ctrl&&air&&!press&&!yneg)cpu_time(16,20,16,16,lift?8:10);/* TONGARA-EXTRAS: 68000 time: loc_40256: asr, move.w, move.w, btst, beq.s */
            if(attached&&in&&!ctrl&&air&&!press&&!yneg&&lift)cpu_time(16);          /* TONGARA-EXTRAS: 68000 time: move.w */
            if(attached&&in&&!ctrl&&air&&!press&&!yneg)cpu_time(16);                /* TONGARA-EXTRAS: 68000 time: locret_40274: rts */
        }
    }
    if(kind==0){
        int in_x=(uint16_t)(dx+16u)<32u,in_y=(uint16_t)(dy+width)<span,in=in_x&&in_y;   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,attached?10:8,12,12,8,8,in_x?8:10);                             /* TONGARA-EXTRAS: 68000 time: sub_3FD4E: btst, bne.s, move.w, sub.w, addi.w, cmpi.w, bhs.s */
        if(in_x)cpu_time(12,12,4,4,in_y?8:10);                                      /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, cmp.w, bhs.s */
        if(!attached){
            int air=(status&2u)!=0,on=(status&8u)!=0,busy=*R(player+5u)>=4u,held=*R(player+46u)!=0;   /* TONGARA-EXTRAS: 68000 time */
            if(in)cpu_time(16,air?8:10);                                            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if(in && air)cpu_time(16,on?10:8);                                      /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
            if(in && air && !on)cpu_time(16,busy?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
            if(in && air && !on && !busy)cpu_time(12,held?10:8);                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if(in && air && !on && !busy && !held)cpu_time(20,16,16,16,16,20,20,16,16,16,16);/* TONGARA-EXTRAS: 68000 time: bset to asr */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
        }else{
            if(in)cpu_time(16,(status&2u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
            if(!in || !(status&2u))cpu_time(20,16,16);                              /* TONGARA-EXTRAS: 68000 time: bclr, bclr, rts */
            else cpu_time(8,(input&0x70u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: andi.w, beq.s */
            if(in && (status&2u) && (input&0x70u))cpu_time(16,4,20);                /* TONGARA-EXTRAS: 68000 time: move.w, moveq, jsr Play_SFX */
        }
    }
    if(kind==1&&*R(cooldown)){(*R(cooldown))--;return S3K_OK;}
    if(!attached){
        if(!inside||(status&8u)||*R(player+5u)>=(kind==3?6:4)||*R(player+46u))return S3K_OK;
        if(!(status&2u)&&!(kind==2&&(*R(a+42u)&2u)))return S3K_OK;
        if(kind==1&&s3k_signed16(w(m,player+26u))<0)return S3K_OK;
        if(kind==3&&s3k_signed16(w(m,player+26u))<0){p(m,player+26u,(uint16_t)(w(m,player+26u)+0x68u));return S3K_OK;}
        *R(player+42u)|=8;*R(a+42u)|=(uint8_t)bit;
#if DCRSDK_FIX_STUCK_SPIN_DASH
        /* TONGARA-EXTRAS: BUG FIXES: SOZ SAND / CNZ BARREL. Only the fourth form (sub_400F0) ends a
         * spin dash being charged; the others leave it charging in the sand. */
        if(dcrsdk_feature(m,DCRSDK_FEATURE_FIX_STUCK_SPIN_DASH))*R(player+61u)=0;
#endif
        if(kind<2){roll(m,player);*R(player+64u)=0;half(m,player+26u);half(m,player+24u);return S3K_OK;}
        *R(player+42u)&=0xeb;*R(player+47u)=0;*R(player+64u)=0;
        if(kind==2){*R(player+42u)|=2;p(m,player+28u,1);if(!*R(player+39u)){*R(player+39u)=1;*R(player+32u)=0;*R(player+48u)=0x7f;*R(player+49u)=8;}return S3K_OK;}
        *R(player+30u)=*R(player+68u);*R(player+31u)=*R(player+69u);*R(player+32u)=0;half(m,player+24u);p(m,player+28u,w(m,player+24u));half(m,player+26u);
        if(*R(player+5u)!=2){*R(player+5u)=2;*R(player+52u)=120;*R(player+61u)=0;}return S3K_OK;
    }
    if(!inside||!(status&2u)||((kind==2||kind==3)&&*R(player+46u))||(kind==2&&*R(player+5u)>=4)){
        if(kind==1)p(m,player+26u,0);
        detach(m,a,player,bit);return S3K_OK;
    }
    if(kind==2){
        *R(player+48u)=0x7f;
        if(s3k_signed16(w(m,player+26u))<0)p(m,player+26u,(uint16_t)(w(m,player+26u)+0x68u));
        else p(m,player+26u,(*R(a+42u)&2u)?0xfcd0:0xa8);
        if(!(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&7u))half(m,player+24u);
        return S3K_OK;
    }
    if(input&0x70u){
        if(kind==1){p(m,player+26u,0x400);*R(cooldown)=30;detach(m,a,player,bit);TRY(s3k_play_sfx(m,0x62,bus,user));
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            return S3K_OK;}
        if(kind==3){detach(m,a,player,bit);p(m,player+26u,*R(player+56u)==2?0xfa00:0xf980);roll(m,player);*R(player+64u)=1;TRY(s3k_play_sfx(m,0x62,bus,user));
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            return S3K_OK;}
        p(m,player+26u,0xf800);TRY(s3k_play_sfx(m,0x62,bus,user));
    }
    if(kind==1){p(m,player+26u,0);half(m,player+24u);uint32_t step=(*R(a+42u)&1u)?(uint32_t)(0u-0xb000u):0xb000u;s3k_put32(R(player+16u),s3k_be32(R(player+16u))+step);return S3K_OK;}
    if(kind==0){
        int rising=s3k_signed16(w(m,player+26u))<0,lifted=(*R(a+42u)&2u)!=0;        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,rising?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if(rising)cpu_time(16,20,16);                                               /* TONGARA-EXTRAS: 68000 time: asr, addi.w, rts */
        else cpu_time(16,16,16,lifted?8:10);                                        /* TONGARA-EXTRAS: 68000 time: asr, move.w, btst, beq.s */
        if(!rising && lifted)cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.w */
        if(!rising)cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    }
    half(m,player+24u);if(kind==3)p(m,player+28u,w(m,player+24u));
    if(s3k_signed16(w(m,player+26u))<0)p(m,player+26u,(uint16_t)(w(m,player+26u)+0x68u));
    else p(m,player+26u,(*R(a+42u)&2u)?0xfe68:0xa8);
    return S3K_OK;
}
S3kResult s3k_soz_sand_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=1;unsigned kind;
    if(code==0x3fcd4u){unsigned form=*R(a+44u)>>6;                                  /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,12,8,12,12,4,12,12,8,8,form==1u?8:10);                           /* TONGARA-EXTRAS: 68000 time: moveq to bne.s */
        if(form!=1u)cpu_time(8,form==2u?8:10);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if(form!=1u && form!=2u)cpu_time(8,form==3u?8:10);                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if(form)cpu_time(20,10);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, bra.w */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(code==0x3fcd4u){unsigned subtype=*R(a+44u);p(m,a+48u,(uint16_t)((subtype&63u)*8u));p(m,a+50u,(uint16_t)((subtype&63u)*16u));kind=subtype>>6;const uint32_t entries[]={0x3fd28,0x3fe44,0x3ff80,0x400ca};code=entries[kind];s3k_put32(R(a),code);}
    if(code==0x3fd28u)kind=0;else if(code==0x3fe44u)kind=1;else if(code==0x3ff80u)kind=2;else if(code==0x400cau)kind=3;else {*handled=0;return S3K_OK;}
    if(kind==0)cpu_time(12,12,8,4,12,18);                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, lea, moveq, move.w, bsr.s sub_3FD4E */
    if(kind==1)cpu_time(12,12,8,8,4,12,18);                                         /* TONGARA-EXTRAS: 68000 time: loc_3FE44: move.w, move.w, lea, lea, moveq, move.w, bsr.s sub_3FE70 */
    if(kind==2)cpu_time(12,12,8,4,18);                                              /* TONGARA-EXTRAS: 68000 time: loc_3FF80: move.w, move.w, lea, moveq, bsr.s loc_3FF9E */
    if(kind==3)cpu_time(12,12,8,4,12,18);                                           /* TONGARA-EXTRAS: 68000 time: loc_400CA: move.w, move.w, lea, moveq, move.w, bsr.s sub_400F0 */
    TRY(player_sand(m,a,S3K_RAM_PLAYER_1,8,kind,w(m,0xfffff602u),bus,user));
    if(kind==0)cpu_time(8,4,12,18);                                                 /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.w, bsr.s sub_3FD4E */
    if(kind==1)cpu_time(8,8,4,12,18);                                               /* TONGARA-EXTRAS: 68000 time: addq.w, lea, moveq, move.w, bsr.s sub_3FE70 */
    if(kind==2)cpu_time(8,4,18);                                                    /* TONGARA-EXTRAS: 68000 time: lea, moveq, bsr.s loc_3FF9E */
    if(kind==3)cpu_time(8,4,12,18);                                                 /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.w, bsr.s sub_400F0 */
    TRY(player_sand(m,a,S3K_RAM_PLAYER_2,16,kind,w(m,0xfffff66au),bus,user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,a);
}
