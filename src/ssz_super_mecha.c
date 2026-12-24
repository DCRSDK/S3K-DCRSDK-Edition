/* Sky Sanctuary Super Mecha Sonic; source entry and first dash cycle. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_scenery.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void put(S3kMemory *m,uint32_t a,uint16_t n){s3k_put16(R(a),n);}
typedef struct{S3kZ80Bus bus;void *user;uint32_t actor;} Host;
static void anim(uint8_t *o,uint32_t table){s3k_put32(o+48,table);o[35]=o[36]=0;}
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *count){(void)count;Host *h=user;return s3k_ssz_super_mecha_step(m,code,*a,h->bus,h->user);}
static S3kResult raw(S3kMemory *m,uint32_t a,Host *h){uint16_t count=0;int changed;return s3k_animate_raw_multi_delay(m,&a,0,1,&count,callback,h,&changed);}
static S3kResult palette_callback(void *user,S3kMemory *m,uint32_t code,uint32_t entry){(void)entry;Host *h=user;return s3k_ssz_super_mecha_step(m,code,h->actor,h->bus,h->user);}
static S3kResult run_palette(S3kMemory *m,Host *h){return s3k_run_pal_rotation_script(m,palette_callback,h);}
static void light(S3kMemory *m,uint32_t a,uint16_t gravity){s3k_move_sprite_custom_gravity((S3kObject *)(void *)R(a),gravity);}
static uint16_t direction(S3kMemory *m,uint32_t a){uint16_t d,v,x,y;uint32_t player;s3k_find_sonic_tails(m,a,&d,&v,&x,&y,&player);return d;}
static S3kResult palette(S3kMemory *m,uint32_t table){const uint8_t *p;TRY(s3k_rom_slice(&m->rom,table,8,&p));for(unsigned i=0;i<8;++i)*R(0xfffffadeu+i)=p[i];put(m,0xfffffae6u,0);return S3K_OK;}
static S3kResult child(S3kMemory *m,uint32_t a,uint32_t table){unsigned made;return s3k_create_child1_normal(m,a,&table,&made);}
static S3kResult flip(S3kMemory *m,uint32_t a,Host *h){int changed;return s3k_animate_raw_multi_delay_flip(m,a,0,callback,h,&changed);}
static S3kResult floor_callback(S3kMemory *m,uint32_t a,Host *h){
    cpu_time(12,(w(m,a+26u)&0x8000u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: ObjHitFloor_DoRoutine: tst.w, bmi.s */
    if(w(m,a+26u)&0x8000u)cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(20);                                                              /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
    if(w(m,a+26u)&0x8000u)return S3K_OK;
    int16_t distance;uint8_t angle;TRY(s3k_object_floor_distance(m,a,0,0,&distance,&angle));
    cpu_time(4,distance<0?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
    if(distance>=0)cpu_time(distance==0?10:8);                                      /* TONGARA-EXTRAS: 68000 time: beq.s */
    if(distance>0)cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
    if(distance<=0)cpu_time(16,16,8);                                               /* TONGARA-EXTRAS: 68000 time: add.w, movea.l, jmp */
    if(distance>0)return S3K_OK;
    put(m,a+20u,(uint16_t)(w(m,a+20u)+distance));return s3k_ssz_super_mecha_step(m,s3k_be32(R(a+52u)),a,h->bus,h->user);
}
static unsigned player_bucket(S3kMemory *m,int *right){
    uint16_t x=(uint16_t)(w(m,0xffffb010u)-w(m,0xffffee14u));*right=x>=0xf0u;
    cpu_time(12,12,4,8,x>=0xf0u?6:4,x>=0xf0u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: sub_7D1EA: move.w, sub.w, move.w, subi.w, scc, bcc.s */
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
    if(x<0xf0u)cpu_time(10);                                                        /* TONGARA-EXTRAS: 68000 time: bra.w */
    cpu_time(8,x<0x50u?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: loc_7D204: cmpi.w, blo.s */
    if(x>=0x50u)cpu_time(4,8,x<0xa0u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: addq.w, cmpi.w, blo.s */
    if(x>=0xa0u)cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    unsigned bucket=*right?4u:1u;if(x>=0x50u)++bucket;if(x>=0xa0u)++bucket;return bucket;
}
S3kResult s3k_ssz_mecha_aim(S3kMemory *m,uint32_t a,uint16_t x,uint16_t y,unsigned shift){
    if(!m||shift>8)return S3K_BAD_ARGUMENT;
    uint16_t dx=(uint16_t)(x-w(m,a+16u)),dy=(uint16_t)(y-w(m,a+20u));
    int nx=!!(dx&0x8000u),ny=!!(dy&0x8000u);
    cpu_time(12,nx?6:4,nx?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: sub_861D0: sub.w, smi, bpl.s */
    if(nx)cpu_time(4);                                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,ny?6:4,ny?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: sub.w, smi, bpl.s */
    if(ny)cpu_time(4);                                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
    if(nx)dx=(uint16_t)(0u-dx);
    if(ny)dy=(uint16_t)(0u-dy);
    cpu_time(4,dx<dy?6:4,dx==dy?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmp.w, scs, beq.s */
    if(dx!=dy)cpu_time(dx>dy?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: bcc.s */
    if(dx<dy)cpu_time(6);                                                           /* TONGARA-EXTRAS: 68000 time: exg */
    if(dx!=dy){                                                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: swap */
        cpu_divu((uint32_t)(dx<dy?dx:dy)<<16,dx<dy?dy:dx,0);                        /* TONGARA-EXTRAS: 68000 time: divu.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(dx==dy)cpu_time(4,dx?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_8621A: tst.w, beq.s */
    if(dx!=dy||!dx){                                                                /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: loc_861F2: move.w */
        cpu_shift(shift,6);                                                         /* TONGARA-EXTRAS: 68000 time: lsl.w */
        cpu_time(4,4);                                                              /* TONGARA-EXTRAS: 68000 time: moveq, sub.w */
        cpu_shift(8u-shift,6);                                                      /* TONGARA-EXTRAS: 68000 time: lsr.w */
    }else{                                                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_shift(shift,6);                                                         /* TONGARA-EXTRAS: 68000 time: lsl.w */
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_shift(shift,6);                                                         /* TONGARA-EXTRAS: 68000 time: lsl.w */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,dx<dy?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_861FE: tst.b, beq.s */
    if(dx<dy)cpu_time(6);                                                           /* TONGARA-EXTRAS: 68000 time: exg */
    cpu_time(4,nx?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(nx)cpu_time(4);                                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(4,ny?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(ny)cpu_time(4);                                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,12,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, rts */
    uint16_t speed=(uint16_t)(0x100u<<shift),vx=speed,vy=0;
    if(dx==dy){if(dx)vy=speed;}
    else if(dx>dy)vy=(uint16_t)((((uint32_t)dy<<16)/dx)>>(8u-shift));
    else{vx=(uint16_t)((((uint32_t)dx<<16)/dy)>>(8u-shift));vy=speed;}
    put(m,a+24u,nx?(uint16_t)(0u-vx):vx);put(m,a+26u,ny?(uint16_t)(0u-vy):vy);return S3K_OK;
}
static void aim_player(S3kMemory *m,uint32_t a){
    cpu_time(8,4,12,4,12,8,4,20);                                                   /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.w, moveq, move.w, addi.w, moveq, jsr sub_861D0 */
    (void)s3k_ssz_mecha_aim(m,a,w(m,0xffffb010u),(uint16_t)(w(m,0xffffee7cu)+0xb0u),3);
}
static int owns_callback(uint32_t code){
    static const uint32_t codes[]={0x7bdd8,0x7bdf6,0x7be4e,0x7bea8,0x7beb0,0x7bed2,0x7bfd4,0x7c06e,0x7c12e,0x7c15c,0x7c17a,0x7c1e4,0x7c232,0x7c274,0x7c2be,0x7c2e8,0x7c39e,0x7c3ca,0x7c410,0x7c436,0x7c46a,0x7c522,0x7c578,0x7c646,0x7c654,0x7c718,0x7d09c,0x7d0a8,0x7d0e0};
    for(unsigned i=0;i<sizeof(codes)/sizeof(codes[0]);++i)if(codes[i]==code)return 1;
    return 0;
}
S3kResult s3k_ssz_super_mecha_step(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=R(a);Host h={bus,user,a};
    if(code==0x7d09cu)cpu_time(16,20);                                              /* TONGARA-EXTRAS: 68000 time: loc_7D09C: move.b, move.l */
    if(code==0x7d09cu){o[57]=2;s3k_put32(o,0x7d0a8);code=0x7d0a8;}
    if(code==0x7d0a8u){
        put(m,a+46u,(uint16_t)(w(m,a+46u)-1u));
        cpu_time(16,(w(m,a+46u)&0x8000u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_7D0A8: subq.w, bpl.s */
        if(!(w(m,a+46u)&0x8000u))cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(w(m,a+46u)&0x8000u))return S3K_OK;
        cpu_time(16,8,4);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, lea, moveq */
        put(m,a+46u,5);for(unsigned i=0;i<64;++i){
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr sub_85EB4 */
            s3k_palette_step_to_white(m,0xfffffc00u+2u*i);
            cpu_time(i<63u?10:14);                                                  /* TONGARA-EXTRAS: 68000 time: dbf */
        }--o[57];
        cpu_time(16,(o[57]&0x80u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: subq.b, bmi.s */
        if(o[57]&0x80u)cpu_time(20,16,16);                                          /* TONGARA-EXTRAS: 68000 time: loc_7D0CC: move.l, move.b, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(o[57]&0x80u){s3k_put32(o,0x7d0e0);o[57]=2;put(m,a+46u,29);}return S3K_OK;}
    if(code==0x7d0e0u){
        put(m,a+46u,(uint16_t)(w(m,a+46u)-1u));
        cpu_time(16,(w(m,a+46u)&0x8000u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_7D0E0: subq.w, bpl.s */
        if(!(w(m,a+46u)&0x8000u))cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(w(m,a+46u)&0x8000u))return S3K_OK;
        cpu_time(16,8,8,4);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, lea, lea, moveq */
        put(m,a+46u,3);for(unsigned i=0;i<64;++i){
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr sub_85F2A */
            s3k_palette_step_from_white(m,0xfffffc00u+2u*i,0xfffffc80u+2u*i);
            cpu_time(i<63u?10:14);                                                  /* TONGARA-EXTRAS: 68000 time: dbf */
        }--o[57];
        cpu_time(16,(o[57]&0x80u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
        if(!(o[57]&0x80u))cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(o[57]&0x80u))return S3K_OK;
        cpu_time(8,8,4);                                                            /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
        for(unsigned i=0;i<32u;i++)cpu_time(20,i<31u?10:14);                        /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
        for(unsigned i=0;i<128;++i)*R(0xfffffc00u+i)=*R(0xfffffc80u+i);
        return s3k_go_delete_sprite(m,a);}
    if(code==0x7bdd8u)cpu_time(16,20,24,8,12,16,16,16,16);                          /* TONGARA-EXTRAS: 68000 time: loc_7BDD8: move.b, bset, move.l, lea, jmp Set_Raw_Animation; Set_Raw_Animation: move.l, clr.b, clr.b, rts */
    if(code==0x7bdd8u){o[5]=2;o[56]|=64;s3k_put32(o+52,0x7bdf6);anim(o,0x7d5ff);return S3K_OK;}
    if(code==0x7bdf6u)cpu_time(16,16,16,20,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_7BDF6: move.b, clr.w, move.w, bclr, rts */
    if(code==0x7bdf6u){o[5]=4;put(m,a+24u,0);put(m,a+26u,0xfb80);*R(0xfffffab8u)&=191;return S3K_OK;}
    if(code==0x7be4eu){
        cpu_time(16,16,20,8,18);                                                    /* TONGARA-EXTRAS: 68000 time: loc_7BE4E: move.b, clr.b, bclr, lea, bsr.w sub_7C678 */
        cpu_time(8,20,20,12,16);                                                    /* TONGARA-EXTRAS: 68000 time: sub_7C678: lea, move.l, move.l, clr.w, rts */
        cpu_time(16,24,8,8,4);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.l, lea, lea, moveq */
        for(unsigned i=0;i<32u;i++)cpu_time(20,i<31u?10:14);                        /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        o[5]=8;o[57]=0;o[56]&=253;TRY(palette(m,0x7da60));put(m,a+46u,63);s3k_put32(o+52,0x7bea8);for(unsigned i=0;i<128;++i)*R(0xfffffc80u+i)=*R(0xfffffc00u+i);uint32_t made;uint16_t count;int found;TRY(s3k_allocate_object(m,&made,&count,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7BE92: moveq, jsr Play_SFX */
        if(found)s3k_put32(R(made),0x7d09c);
        TRY(s3k_play_sfx(m,0x9f,bus,user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;}
    if(code==0x7bea8u)cpu_time(16,o[41]<=2?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_7BEA8: cmpi.b, bls.s */
    if(code==0x7bea8u&&o[41]<=2)cpu_time(16,16,16,16,10,8,12,12,16,20,16,16,24,16); /* TONGARA-EXTRAS: 68000 time: loc_7BF0C: move.b, move.b, move.w, move.b, bra.w, loc_7C34C: move.w to rts */
    if(code==0x7bea8u){if(o[41]<=2){o[5]=60;o[34]=8;put(m,a+46u,128);o[57]=5;put(m,a+62u,0x100);put(m,a+26u,0x100);put(m,a+64u,0x10);o[56]&=254;o[57]=3;put(m,a+46u,31);s3k_put32(o+52,0x7c39e);return S3K_OK;}code=0x7beb0;}
    if(code==0x7beb0u)cpu_time(12,12,20,12,w(m,a+16u)<w(m,0xfffffa88u)?8:10);       /* TONGARA-EXTRAS: 68000 time: loc_7BEB0: move.w, move.w, bclr, cmp.w, bhs.s */
    if(code==0x7beb0u&&w(m,a+16u)<w(m,0xfffffa88u))cpu_time(12,20);                 /* TONGARA-EXTRAS: 68000 time: move.w, bset */
    if(code==0x7beb0u)cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_7BECE: move.w */
    if(code==0x7beb0u){uint16_t target=w(m,0xfffffa82u);o[4]&=254;if(w(m,a+16u)<w(m,0xfffffa88u)){target=w(m,0xfffffa8eu);o[4]|=1;}put(m,a+60u,target);code=0x7bed2;}
    if(code==0x7bed2u){
        cpu_time(16,16,16,8,16,(o[4]&1u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_7BED2: move.b, clr.w, clr.w, move.w, btst, bne.s */
        if(!(o[4]&1u))cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_7BEEE: move.w, lea, jsr Set_Raw_Animation */
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: Set_Raw_Animation: move.l, clr.b, clr.b, rts */
        cpu_time(20,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: bset, lea, jmp CreateChild1_Normal */
        o[5]=10;put(m,a+24u,0);put(m,a+26u,0);put(m,a+64u,(o[4]&1u)?0x80:0xff80);anim(o,0x7d652);o[56]|=64;return child(m,a,0x7d49a);}
    if(code==0x7bfd4u){
        cpu_time(16,20,16,(o[56]&2u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_7BFD4: move.b, bclr, btst, bne.s */
        if(o[56]&2u)cpu_time(16,24,16);                                             /* TONGARA-EXTRAS: 68000 time: loc_7C008: move.w, move.l, rts */
        else cpu_time(16,12,4,12,8,(uint8_t)(o[57]+1u)>=2u?10:8);                   /* TONGARA-EXTRAS: 68000 time: move.w, move.b, addq.b, move.b, cmpi.b, bhs.s */
        if(!(o[56]&2u)&&(uint8_t)(o[57]+1u)<2u)cpu_time(24,16);                     /* TONGARA-EXTRAS: 68000 time: loc_7BFFE: move.l, rts */
        if(!(o[56]&2u)&&(uint8_t)(o[57]+1u)>=2u)cpu_time(18);                       /* TONGARA-EXTRAS: 68000 time: loc_7C018: bsr.w sub_7D1EA */
        o[5]=16;o[56]&=191;
        if(o[56]&2u){put(m,a+46u,31);s3k_put32(o+52,0x7c06e);return S3K_OK;}
        put(m,a+46u,7);++o[57];s3k_put32(o+52,0x7beb0);
        if(o[57]<2)return S3K_OK;
        int right;unsigned bucket=player_bucket(m,&right);o[67]=(uint8_t)bucket;
        cpu_time(12,12,12,w(m,a+16u)>=w(m,0xfffffa88u)?8:10);                       /* TONGARA-EXTRAS: 68000 time: move.b, move.w, cmp.w, blo.s */
        if(w(m,a+16u)>=w(m,0xfffffa88u))cpu_time(4);                                /* TONGARA-EXTRAS: 68000 time: not.b */
        if(w(m,a+16u)>=w(m,0xfffffa88u))right=!right;
        cpu_time(4,right?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_7C02C: tst.b, bne.s */
        if(right)cpu_time(24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_7BFFE: move.l, rts */
        else cpu_time(20,24,22,4,14,16,16);                                         /* TONGARA-EXTRAS: 68000 time: bset, move.l, move.b, add.w, movea.w, move.w, rts */
        if(right)return S3K_OK;
        const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x7c050u+bucket-1u,1,&data));o[66]=data[0];
        TRY(s3k_rom_slice(&m->rom,0x7c056u+2u*(bucket-1u),2,&data));uint32_t target=(uint32_t)(int32_t)s3k_signed16(s3k_be16(data));
        o[56]|=2;s3k_put32(o+52,0x7bed2);put(m,a+60u,w(m,target));return S3K_OK;
    }
    if(code==0x7c06eu){
        cpu_time(18,18);                                                            /* TONGARA-EXTRAS: 68000 time: loc_7C06E: bsr.w sub_7D1B6, bsr.w sub_7D1EA */
        int right;unsigned bucket=player_bucket(m,&right);(void)right;
        cpu_time(4,12,10,12);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, lsl.w, lea */
        uint32_t table=0x7d1d2u+4u*(unsigned)o[66]-4u;int match=0;
        for(;;){const uint8_t *data;TRY(s3k_rom_slice(&m->rom,table++,1,&data));
            cpu_time(8,data[0]?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_7D1C6: move.b, beq.s */
            if(data[0])cpu_time(4,data[0]==bucket?8:10);                            /* TONGARA-EXTRAS: 68000 time: cmp.b, bne.s */
            if(data[0]==bucket)cpu_time(4);                                         /* TONGARA-EXTRAS: 68000 time: moveq */
            if(!data[0])break;
            if(data[0]==bucket){match=1;break;}}
        cpu_time(16,match?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: rts, beq.s */
        if(match)cpu_time(16,16,24,4,20);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, moveq, jsr Play_SFX */
        if(match){
            o[5]=18;put(m,a+46u,31);s3k_put32(o+52,0x7c12e);TRY(s3k_play_sfx(m,0x3c,bus,user));aim_player(m,a);
            cpu_time(8,12);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jmp Set_Raw_Animation */
            cpu_time(16,16,16,16);                                                  /* TONGARA-EXTRAS: 68000 time: Set_Raw_Animation: move.l, clr.b, clr.b, rts */
            anim(o,0x7d52a);return S3K_OK;}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7C0B6: jsr Random_Number */
        uint32_t seed=s3k_be32(R(0xfffff636u));uint32_t random=s3k_random_number(&seed);s3k_put32(R(0xfffff636u),seed);
        cpu_time(8,(random&3u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: andi.b, bne.s */
        if(!(random&3u))cpu_time(16,16,16,12,8,12,w(m,a+16u)>=w(m,0xfffffa88u)?10:8);/* TONGARA-EXTRAS: 68000 time: move.b, clr.w, clr.w, move.w, move.w, cmp.w, bhs.s */
        if(!(random&3u)&&w(m,a+16u)<w(m,0xfffffa88u))cpu_time(4);                   /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(!(random&3u))cpu_time(12,4,20);                                          /* TONGARA-EXTRAS: 68000 time: loc_7C0E0: move.w, moveq, jsr Play_SFX */
        if(!(random&3u)){
            o[5]=28;put(m,a+24u,0);put(m,a+26u,0);put(m,a+64u,w(m,a+16u)>=w(m,0xfffffa88u)?0xff80:0x80);TRY(s3k_play_sfx(m,0xa0,bus,user));
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jsr Set_Raw_Animation */
            cpu_time(16,16,16,16);                                                  /* TONGARA-EXTRAS: 68000 time: Set_Raw_Animation: move.l, clr.b, clr.b, rts */
            cpu_time(20,8,10);                                                      /* TONGARA-EXTRAS: 68000 time: bset, lea, jmp CreateChild1_Normal */
            anim(o,0x7d652);o[56]|=64;return child(m,a,0x7d49a);}
        cpu_time(16,16,16,8,12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_7C104: move.b, clr.w, clr.w, lea, jmp Set_Raw_Animation */
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: Set_Raw_Animation: move.l, clr.b, clr.b, rts */
        o[5]=40;put(m,a+24u,0);put(m,a+26u,0);anim(o,0x7d57c);return S3K_OK;
    }
    if(code==0x7c12eu)cpu_time(16,16,24,16);                                        /* TONGARA-EXTRAS: 68000 time: loc_7C12E: move.b, move.b, move.l, rts */
    if(code==0x7c12eu){o[5]=20;o[30]=0x13;s3k_put32(o+52,0x7c15c);return S3K_OK;}
    if(code==0x7c15cu){
        cpu_time(16,16,24,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_7C15C: move.b, move.w, move.l, moveq, jsr Play_SFX */
        o[5]=22;put(m,a+46u,63);s3k_put32(o+52,0x7c17a);TRY(s3k_play_sfx(m,0x5f,bus,user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;}
    if(code==0x7c17au)cpu_time(16,16,16,16);                                        /* TONGARA-EXTRAS: 68000 time: loc_7C17A: move.b, clr.w, move.w, rts */
    if(code==0x7c17au){o[5]=24;put(m,a+24u,0);put(m,a+26u,0xfc00);return S3K_OK;}
    if(code==0x7c1e4u)cpu_time(16,20,10);                                           /* TONGARA-EXTRAS: 68000 time: loc_7C1E4: clr.b, bclr, bra.w loc_7BEB0 */
    if(code==0x7c1e4u){o[57]=0;o[56]&=253;return s3k_ssz_super_mecha_step(m,0x7beb0,a,bus,user);}
    if(code==0x7c232u){
        cpu_time(16,16,24,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_7C232: move.b, move.b, move.l, moveq, jsr Play_SFX */
        o[5]=32;o[30]=31;s3k_put32(o+52,0x7c274);TRY(s3k_play_sfx(m,0x96,bus,user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;}
    if(code==0x7c274u){
        cpu_time(16,12,4,8,12,16,24,4,20);                                          /* TONGARA-EXTRAS: 68000 time: loc_7C274: move.b, move.w, neg.w, asr.w, move.w, clr.w, move.l, moveq, jsr Play_SFX */
        o[5]=34;uint16_t accel=(uint16_t)(0u-w(m,a+64u));accel=(uint16_t)((accel>>1)|(accel&0x8000u));put(m,a+64u,accel);put(m,a+26u,0);s3k_put32(o+52,0x7c2be);TRY(s3k_play_sfx(m,0x96,bus,user));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp Set_Raw_Animation */
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: Set_Raw_Animation: move.l, clr.b, clr.b, rts */
        anim(o,0x7d556);return S3K_OK;}
    if(code==0x7c2beu)cpu_time(16,20,24,8,12,16,16,16,16);                          /* TONGARA-EXTRAS: 68000 time: loc_7C2BE: move.b, bclr, move.l, lea, jmp Set_Raw_Animation; Set_Raw_Animation: move.l, clr.b, clr.b, rts */
    if(code==0x7c2beu){o[5]=36;o[56]&=191;s3k_put32(o+52,0x7c2e8);anim(o,0x7d561);return S3K_OK;}
    if(code==0x7c2e8u)cpu_time(16,16,16,8,12,16,16,16,16);                          /* TONGARA-EXTRAS: 68000 time: loc_7C2E8: move.b, clr.w, move.w, lea, jmp Set_Raw_Animation; Set_Raw_Animation: move.l, clr.b, clr.b, rts */
    if(code==0x7c2e8u){o[5]=38;put(m,a+24u,0);put(m,a+26u,0xfa00);anim(o,0x7d56c);return S3K_OK;}
    if(code==0x7c39eu){
        cpu_time(16,8,18);                                                          /* TONGARA-EXTRAS: 68000 time: loc_7C39E: move.w, lea, jsr CreateChild1_Normal */
        put(m,a+46u,47);uint32_t made;uint16_t cursor;int found;
        cpu_uncounted(1);                                                           /* TONGARA-EXTRAS: the port finding a1; the 68000 makes no such call */
        S3kResult e=s3k_allocate_object_after(m,a,&made,&cursor,&found);
        cpu_uncounted(0);                                                           /* TONGARA-EXTRAS: counted again */
        TRY(e);
        TRY(child(m,a,0x7d4ae));--o[57];
        cpu_time(16,(o[57]&0x80u)?12:10);                                           /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.w */
        if(!(o[57]&0x80u))cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,16,24,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.l, rts */
        if(!(o[57]&0x80u))return S3K_OK;
        *R(made+44u)=8;o[5]=44;s3k_put32(o+52,0x7c3ca);return S3K_OK;
    }
    if(code==0x7c3cau){                                                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,24,20,12,18);                                                /* TONGARA-EXTRAS: 68000 time: loc_7C3CA: move.b, move.b, move.l, bclr, lea, bsr.w sub_7C678 */
        cpu_time(8,20,20,12,16);                                                    /* TONGARA-EXTRAS: 68000 time: sub_7C678: lea, move.l, move.l, clr.w, rts */
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp Set_Raw_Animation */
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: Set_Raw_Animation: move.l, clr.b, clr.b, rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(code==0x7c3cau){o[5]=46;o[30]=31;s3k_put32(o+52,0x7c410);o[56]&=127;TRY(palette(m,0x7db66));anim(o,0x7d508);return S3K_OK;}
    if(code==0x7c410u){
        cpu_time(16,24,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_7C410: move.b, move.l, moveq, jsr Play_SFX */
        o[5]=48;s3k_put32(o+52,0x7c436);TRY(s3k_play_sfx(m,0x96,bus,user));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp Set_Raw_Animation */
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: Set_Raw_Animation: move.l, clr.b, clr.b, rts */
        anim(o,0x7d510);return S3K_OK;}
    if(code==0x7c436u)cpu_time(16,16,16,24,24,16);                                  /* TONGARA-EXTRAS: 68000 time: loc_7C436: move.b, clr.b, move.b, move.l, move.l, rts */
    if(code==0x7c436u){o[5]=50;o[26]=0;o[30]=0x13;s3k_put32(o+52,0x7c46a);s3k_put32(o+48,0x7d519);return S3K_OK;}
    if(code==0x7c46au){
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_7C46A: move.b, moveq, jsr Play_SFX */
        o[5]=52;TRY(s3k_play_sfx(m,0x96,bus,user));
        cpu_time(20,8,12,12,w(m,a+16u)<w(m,0xfffffab6u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: bset, move.w, move.w, cmp.w, blo.s */
        if(w(m,a+16u)>=w(m,0xfffffab6u))cpu_time(20,4);                             /* TONGARA-EXTRAS: 68000 time: bclr, neg.w */
        cpu_time(12,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_7C494: move.w, clr.w, rts */
        o[4]|=1;uint16_t speed=0x400;if(w(m,a+16u)>=w(m,0xfffffab6u)){o[4]&=254;speed=0xfc00;}put(m,a+24u,speed);put(m,a+26u,0);return S3K_OK;}
    if(code==0x7c522u){
        cpu_time(16,16,16,24,20,(o[4]&1u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_7C522: move.b, move.w, move.b, move.l, bclr, bne.s */
        if(!(o[4]&1u))cpu_time(24,16);                                              /* TONGARA-EXTRAS: 68000 time: move.l, rts */
        else cpu_time(16,24,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_7C54E: move.b, move.l, rts */
        o[5]=58;put(m,a+26u,0xfc00);o[30]=0x4b;s3k_put32(o+52,0x7c578);int facing=o[4]&1u;o[4]&=254;if(!facing)s3k_put32(o+48,0x7d61a);else{o[34]=12;s3k_put32(o+48,0x7d5d8);}return S3K_OK;}
    if(code==0x7c578u){
        cpu_time(16,24,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_7C578: move.b, move.l, moveq, jsr Play_SFX */
        o[5]=0;s3k_put32(o+52,0x7bdd8);TRY(s3k_play_sfx(m,0x96,bus,user));
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Set_Raw_Animation */
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: Set_Raw_Animation: move.l, clr.b, clr.b, rts */
        cpu_time(10,16,20,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: bra.w loc_7BB7C, clr.b, bset, moveq, jsr Play_SFX */
        anim(o,0x7d5b6);o[56]=128;TRY(s3k_play_sfx(m,0x96,bus,user));
        cpu_time(12,18);                                                            /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_7C678 */
        cpu_time(8,20,20,12,16);                                                    /* TONGARA-EXTRAS: 68000 time: sub_7C678: lea, move.l, move.l, clr.w, rts */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
        TRY(palette(m,0x7d9ea));uint32_t table=0x7d48c,last;unsigned count;TRY(s3k_create_child6_simple_last(m,a,&table,&count,&last));
        cpu_time(count?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(count)cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(count)*R(last+44u)=8;
        return S3K_OK;}
    if(code==0x7c646u)cpu_time(16,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_7C646: move.b, rts */
    if(code==0x7c646u){o[5]=60;return S3K_OK;}
    if(code==0x7c654u)cpu_time(16,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_7C654: move.b, rts */
    if(code==0x7c654u){o[5]=66;return S3K_OK;}
    if(code==0x7c718u)cpu_time(16,16,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_7C718: move.b, move.w, rts */
    if(code==0x7c718u){o[5]=60;put(m,a+46u,127);return S3K_OK;}
    if(code)return S3K_UNMAPPED;
    switch(o[5]){
    case 0:case 2:{
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7BDBE: moveq, jsr Play_SFX_Continuous */
        int quiet=*R(0xfffffe0fu)&15u;
        cpu_time(12,8,quiet?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.w */
        if(quiet)cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: jmp Play_SFX */
        if(!quiet)TRY(s3k_play_sfx(m,0xa4,bus,user));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(run_palette(m,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: bchg */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawMultiDelay */
        *R(0xfffffab8u)^=64;return raw(m,a,&h);}
    case 4:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(run_palette(m,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity */
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: MoveSprite_LightGravity: moveq */
        s3k_move_sprite_custom_gravity((S3kObject *)(void *)o,32);
        cpu_time(12,12,w(m,0xfffffab0u)<w(m,a+20u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhs.s */
        if(w(m,0xfffffab0u)<w(m,a+20u))cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: rts */
        if(w(m,0xfffffab0u)>=w(m,a+20u))cpu_time(12,16,24,8,12,16,16,16,16);        /* TONGARA-EXTRAS: 68000 time: loc_7BE26: move.w, move.b, move.l, lea, jmp Set_Raw_Animation; Set_Raw_Animation: move.l, clr.b, clr.b, rts */
        if(w(m,0xfffffab0u)<w(m,a+20u))return S3K_OK;
        put(m,a+20u,w(m,0xfffffab0u));o[5]=6;s3k_put32(o+52,0x7be4e);anim(o,0x7d645);return S3K_OK;
    case 6:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(run_palette(m,&h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawMultiDelay */
        return raw(m,a,&h);
    case 8:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(run_palette(m,&h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        uint16_t count=0;return s3k_object_wait(m,&a,&count,callback,&h);}
    case 10:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(run_palette(m,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(raw(m,a,&h));uint16_t speed=(uint16_t)(w(m,a+24u)+w(m,a+64u));put(m,a+24u,speed);int signed_speed=s3k_signed16(speed);
        cpu_time(12,12,12,8,signed_speed<=-0x800?10:8);                             /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, cmpi.w, ble.s */
        if(signed_speed>-0x800)cpu_time(8,signed_speed>=0x800?10:8);                /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
        if(signed_speed<=-0x800||signed_speed>=0x800)cpu_time(16,16);               /* TONGARA-EXTRAS: 68000 time: loc_7BF52: move.b, rts */
        if(signed_speed>-0x800&&signed_speed<0x800)cpu_time(12);                    /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
        if(signed_speed<=-0x800||signed_speed>=0x800){o[5]=12;return S3K_OK;}s3k_move_sprite2((S3kObject *)(void *)o);return S3K_OK;}
    case 12:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(run_palette(m,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);uint16_t delta=(w(m,a+24u)&0x8000u)?(uint16_t)(w(m,a+16u)-w(m,a+60u)):(uint16_t)(w(m,a+60u)-w(m,a+16u));
        cpu_time(12,(w(m,a+24u)&0x8000u)?10:8,12,12,8,delta<0x38?10:8);             /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s, move.w, sub.w, cmpi.w, blo.s */
        if(delta>=0x38)cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
        if(delta<0x38)cpu_time(16,16,8,12,16,16,16,16);                             /* TONGARA-EXTRAS: 68000 time: loc_7BF8C: move.b, neg.w, lea, jmp Set_Raw_Animation; Set_Raw_Animation: move.l, clr.b, clr.b, rts */
        if(delta<0x38){o[5]=14;put(m,a+64u,(uint16_t)(0u-w(m,a+64u)));anim(o,0x7d626);}return S3K_OK;}
    case 14:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(run_palette(m,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelayFlipX */
        TRY(flip(m,a,&h));
        cpu_time(12,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, add.w, jsr MoveSprite2 */
        put(m,a+24u,(uint16_t)(w(m,a+24u)+w(m,a+64u)));s3k_move_sprite2((S3kObject *)(void *)o);uint16_t target=w(m,a+60u),x=w(m,a+16u);
        int reached=(w(m,a+24u)&0x8000u)?target>=x:target<=x;
        cpu_time(12,12,(w(m,a+24u)&0x8000u)?10:8,12,reached?10:8);                  /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, bmi.s, cmp.w, bls.s or bhs.s */
        if(!reached)cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
        if(reached)return s3k_ssz_super_mecha_step(m,0x7bfd4,a,bus,user);
        return S3K_OK;}
    case 16:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(run_palette(m,&h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        uint16_t count=0;return s3k_object_wait(m,&a,&count,callback,&h);}
    case 18:case 22:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(run_palette(m,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(raw(m,a,&h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        uint16_t count=0;return s3k_object_wait(m,&a,&count,callback,&h);}
    case 20:case 30:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(run_palette(m,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(raw(m,a,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp ObjHitFloor_DoRoutine */
        return floor_callback(m,a,&h);
    case 24:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(run_palette(m,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(raw(m,a,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(12,12,w(m,0xfffffab0u)<w(m,a+20u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhs.s */
        if(w(m,0xfffffab0u)<w(m,a+20u))cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: rts */
        if(w(m,0xfffffab0u)>=w(m,a+20u))cpu_time(16,24,12,20,12,w(m,a+16u)>=w(m,0xfffffa88u)?10:8);/* TONGARA-EXTRAS: 68000 time: loc_7C1AA: move.b, move.l, move.w, bclr, cmp.w, bhs.s */
        if(w(m,0xfffffab0u)>=w(m,a+20u)&&w(m,a+16u)<w(m,0xfffffa88u))cpu_time(20);  /* TONGARA-EXTRAS: 68000 time: bset */
        if(w(m,0xfffffab0u)>=w(m,a+20u))cpu_time(8,12,16,16,16,16);                 /* TONGARA-EXTRAS: 68000 time: loc_7C1CE: lea, jmp Set_Raw_Animation; Set_Raw_Animation: move.l, clr.b, clr.b, rts */
        if(w(m,0xfffffab0u)<w(m,a+20u))return S3K_OK;
        o[5]=26;s3k_put32(o+52,0x7c1e4);o[4]&=254;if(w(m,a+16u)<w(m,0xfffffa88u))o[4]|=1;anim(o,0x7d538);return S3K_OK;
    case 26:case 36:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(run_palette(m,&h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawMultiDelay */
        return raw(m,a,&h);
    case 28:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(run_palette(m,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(raw(m,a,&h));put(m,a+24u,(uint16_t)(w(m,a+24u)+w(m,a+64u)));uint16_t speed=(uint16_t)(w(m,a+26u)+0x80u);put(m,a+26u,speed);
        cpu_time(12,16,12,8,12,8,speed>=0x800u?8:10);                               /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, addi.w, move.w, cmpi.w, blo.s */
        if(speed>=0x800u)cpu_time(16,16,24);                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.l */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7C22C: jmp MoveSprite2 */
        if(speed>=0x800u){o[5]=30;o[30]=0x57;s3k_put32(o+52,0x7c232);}s3k_move_sprite2((S3kObject *)(void *)o);return S3K_OK;}
    case 32:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(run_palette(m,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(raw(m,a,&h));
        cpu_time(12,8,12,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, move.w, jsr MoveSprite2 */
        put(m,a+26u,(uint16_t)(w(m,a+26u)-0x80u));s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp ObjHitFloor_DoRoutine */
        return floor_callback(m,a,&h);
    case 34:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(run_palette(m,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(raw(m,a,&h));
        cpu_time(12,16,12);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, add.w, jmp MoveSprite2 */
        put(m,a+24u,(uint16_t)(w(m,a+24u)+w(m,a+64u)));s3k_move_sprite2((S3kObject *)(void *)o);return S3K_OK;
    case 38:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(run_palette(m,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelayFlipX */
        TRY(flip(m,a,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity */
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: MoveSprite_LightGravity: moveq */
        s3k_move_sprite_custom_gravity((S3kObject *)(void *)o,32);
        cpu_time(12,12,w(m,0xfffffab0u)<w(m,a+20u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhs.s */
        if(w(m,0xfffffab0u)<w(m,a+20u))cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: rts */
        if(w(m,0xfffffab0u)>=w(m,a+20u))cpu_time(12,10);                            /* TONGARA-EXTRAS: 68000 time: loc_7C320: move.w, bra.w loc_7C1E4 */
        if(w(m,0xfffffab0u)<w(m,a+20u))return S3K_OK;
        put(m,a+20u,w(m,0xfffffab0u));return s3k_ssz_super_mecha_step(m,0x7c1e4,a,bus,user);
    case 40:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(run_palette(m,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelayFlipX */
        TRY(flip(m,a,&h));
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr MoveSprite_CustomGravity */
        light(m,a,16);
        cpu_time(16,w(m,a+26u)<0x100u?8:10);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(w(m,a+26u)<0x100u)cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if(w(m,a+26u)>=0x100u)cpu_time(16,8,12,12,16,20,16,16,24,16);               /* TONGARA-EXTRAS: 68000 time: loc_7C346: move.b, loc_7C34C: move.w to rts */
        if(w(m,a+26u)<0x100u)return S3K_OK;
        o[5]=42;put(m,a+62u,0x100);put(m,a+26u,0x100);put(m,a+64u,0x10);o[56]&=254;o[57]=3;put(m,a+46u,31);s3k_put32(o+52,0x7c39e);return S3K_OK;
    case 42:case 44:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(run_palette(m,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        int turned;TRY(s3k_swing(m,a,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Find_SonicTails */
        uint16_t d=direction(m,a);
        cpu_time(20,20,4,d?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: jsr Change_FlipX, bclr, tst.w, beq.s */
        if(d)cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        o[4]&=254;if(d)o[4]|=1;
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        uint16_t count=0;return s3k_object_wait(m,&a,&count,callback,&h);}
    case 46:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(run_palette(m,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(raw(m,a,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)(void *)o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp ObjHitFloor_DoRoutine */
        return floor_callback(m,a,&h);
    case 48:case 56:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawMultiDelay */
        return raw(m,a,&h);
    case 50:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(raw(m,a,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity */
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: MoveSprite_LightGravity: moveq */
        light(m,a,32);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp ObjHitFloor_DoRoutine */
        return floor_callback(m,a,&h);
    case 52:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(raw(m,a,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);uint16_t x=w(m,a+16u),target=w(m,0xfffffab6u);
        int short_of=(w(m,a+24u)&0x8000u)?target<x:target>x;
        cpu_time(12,12,(w(m,a+24u)&0x8000u)?10:8,12,short_of?8:10);                 /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, bmi.s, cmp.w, bls.s or bhs.s */
        if(short_of)cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(12,16,16,16,16,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_7C4C4: move.w, move.b, move.b, clr.w, move.w, rts */
        if(short_of)return S3K_OK;
        put(m,a+16u,target);o[5]=54;o[30]=31;put(m,a+24u,0);put(m,a+26u,0xfe00);return S3K_OK;}
    case 54:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(raw(m,a,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity */
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: MoveSprite_LightGravity: moveq */
        light(m,a,32);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        int16_t distance;uint8_t angle;TRY(s3k_object_floor_distance(m,a,0,0,&distance,&angle));
        cpu_time(4,distance<0?8:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if(distance<0)cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
        if(distance>=0)cpu_time(16,16,24,4,20);                                     /* TONGARA-EXTRAS: 68000 time: loc_7C4F8: add.w, move.b, move.l, moveq, jsr Play_SFX */
        if(distance<0)return S3K_OK;
        put(m,a+20u,(uint16_t)(w(m,a+20u)+distance));o[5]=56;s3k_put32(o+52,0x7c522);TRY(s3k_play_sfx(m,0x96,bus,user));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp Set_Raw_Animation */
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: Set_Raw_Animation: move.l, clr.b, clr.b, rts */
        anim(o,0x7d5c1);return S3K_OK;}
    case 58:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(raw(m,a,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity */
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: MoveSprite_LightGravity: moveq */
        light(m,a,32);
        if(!(w(m,a+26u)&0x8000u))cpu_time(12,12,12);                                /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w, jmp ObjHitFloor_DoRoutine */
        return floor_callback(m,a,&h);
    case 60:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(run_palette(m,&h));put(m,a+46u,(uint16_t)(w(m,a+46u)-1u));
        cpu_time(16,(w(m,a+46u)&0x8000u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
        if(w(m,a+46u)&0x8000u)cpu_time(16,24,8,10,16,16,16,16);                     /* TONGARA-EXTRAS: 68000 time: loc_7C61A: move.b, move.l, lea, jmp Set_Raw_Animation; Set_Raw_Animation: move.l, clr.b, clr.b, rts */
        if(w(m,a+46u)&0x8000u){o[5]=70;s3k_put32(o+52,0x7c718);anim(o,0x7d587);return S3K_OK;}
        cpu_time(20,18);                                                            /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown_Count, bsr.w Swing_UpAndDown */
        int turned;TRY(s3k_swing(m,a,0,&turned));int finished=0;
        cpu_time(4,turned?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if(turned)cpu_time(12,4,12,((uint8_t)(o[57]-1u)&0x80u)?10:8,4);             /* TONGARA-EXTRAS: 68000 time: move.b, subq.b, move.b, bmi.s; moveq */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(turned){--o[57];finished=!!(o[57]&0x80u);}
        cpu_time(finished?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(finished)cpu_time(16,20,8,16,(o[4]&1u)?10:8);                            /* TONGARA-EXTRAS: 68000 time: loc_7C5EA: move.b, bclr, move.w, btst, bne.s */
        if(finished&&!(o[4]&1u))cpu_time(4);                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(finished)cpu_time(12,24,12,10);                                          /* TONGARA-EXTRAS: 68000 time: loc_7C604: move.w, move.l, lea, bra.w sub_7C678 */
        if(finished){
            cpu_time(8,20,20,12,16);                                                /* TONGARA-EXTRAS: 68000 time: sub_7C678: lea, move.l, move.l, clr.w, rts */
            o[5]=64;o[56]&=127;put(m,a+24u,(o[4]&1u)?0x100:0xff00);s3k_put32(R(0xfffffadau),0x7c654);return palette(m,0x7dc7e);}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Find_SonicTails */
        uint16_t d=direction(m,a),speed=0xff00;
        cpu_time(8,16,(o[4]&1u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
        if(o[4]&1u)cpu_time(4,4);                                                   /* TONGARA-EXTRAS: 68000 time: subq.w, neg.w */
        if(o[4]&1u){d=(uint16_t)(d-2u);speed=0x100;}
        cpu_time(4,d?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: loc_7C5CA: tst.w, bne.s */
        if(!d)cpu_time(12,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        else cpu_time(16,24,8,10,16,16,16,16);                                      /* TONGARA-EXTRAS: 68000 time: loc_7C5D4: move.b, move.l, lea, jmp Set_Raw_Animation; Set_Raw_Animation: move.l, clr.b, clr.b, rts */
        if(!d){put(m,a+24u,speed);return S3K_OK;}o[5]=62;s3k_put32(o+52,0x7c646);anim(o,0x7d636);return S3K_OK;
    }
    case 62:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(run_palette(m,&h));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelayFlipX */
        TRY(flip(m,a,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        int turned;TRY(s3k_swing(m,a,0,&turned));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);return S3K_OK;}
    case 64:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7C64E: jmp Run_PalRotationScript */
        return run_palette(m,&h);
    case 66:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity */
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: MoveSprite_LightGravity: moveq */
        light(m,a,32);
        cpu_time(16,s3k_signed16(w(m,a+26u))<0x400?8:10);                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
        if(s3k_signed16(w(m,a+26u))<0x400)cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: rts */
        if(s3k_signed16(w(m,a+26u))>=0x400)cpu_time(16,12,8,20,20,12,16);           /* TONGARA-EXTRAS: 68000 time: loc_7C66C: move.b, lea; sub_7C678: lea, move.l, move.l, clr.w, rts */
        if(s3k_signed16(w(m,a+26u))<0x400)return S3K_OK;
        o[5]=68;return palette(m,0x7dc06);
    case 68:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(run_palette(m,&h));
        cpu_time(20,24,s3k_be32(R(0xfffffae2u))!=0x7dc10u?8:10);                    /* TONGARA-EXTRAS: 68000 time: bclr, cmpi.l, beq.s */
        if(s3k_be32(R(0xfffffae2u))!=0x7dc10u)cpu_time(20);                         /* TONGARA-EXTRAS: 68000 time: bset */
        o[56]&=127;if(s3k_be32(R(0xfffffae2u))!=0x7dc10u)o[56]|=128;uint16_t speed=(uint16_t)(w(m,a+26u)-64u);
        cpu_time(12,8,8,s3k_signed16(speed)>=-0x400?8:10);                          /* TONGARA-EXTRAS: 68000 time: loc_7C6A0: move.w, addi.w, cmpi.w, blt.s */
        if(s3k_signed16(speed)>=-0x400)cpu_time(12);                                /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7C6B2: jsr MoveSprite2 */
        if(s3k_signed16(speed)>=-0x400)put(m,a+26u,speed);
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(12,12,w(m,0xfffffab0u)<w(m,a+20u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhs.s */
        if(w(m,0xfffffab0u)<w(m,a+20u))cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: rts */
        if(w(m,0xfffffab0u)>=w(m,a+20u))cpu_time(12,16,16,8,12,4,12,16,20,16);      /* TONGARA-EXTRAS: 68000 time: loc_7C6C4: move.w to rts */
        if(w(m,0xfffffab0u)<w(m,a+20u))return S3K_OK;
        put(m,a+20u,w(m,0xfffffab0u));o[5]=60;o[57]=6;put(m,a+62u,0x100);put(m,a+26u,0xff00);put(m,a+64u,16);o[56]|=1;return S3K_OK;}
    case 70:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(run_palette(m,&h));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        uint16_t count=0;int changed;TRY(s3k_animate_raw_multi_delay(m,&a,0,1,&count,callback,&h,&changed));
        cpu_time(changed?12:10);                                                    /* TONGARA-EXTRAS: 68000 time: beq.w */
        if(changed)cpu_time(16,o[35]!=8?10:12);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.w */
        if(!changed||o[35]!=8)cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
        if(changed&&o[35]==8)cpu_time(4,20);                                        /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if(!changed||o[35]!=8)return S3K_OK;
        TRY(s3k_play_sfx(m,0x98,bus,user));
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild6_Simple */
        uint32_t table=0x7d4a8;unsigned made;return s3k_create_child6_simple(m,a,&table,&made);}
    default:return S3K_UNMAPPED;
    }
}
S3kResult s3k_ssz_super_mecha_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x7bd4cu||owns_callback(code);
    if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    if(code==0x7bd4cu)cpu_time(4,12,14,22);                                         /* TONGARA-EXTRAS: 68000 time: Obj_SSZ2_Boss: moveq, move.b, move.w, jsr SSZ2_Boss_Index */
    TRY(s3k_ssz_super_mecha_step(m,code==0x7bd4cu?0:code,a,bus,user));
    if(code!=0x7bd4cu)return S3K_OK;
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_7D312 */
    TRY(s3k_ssz_mecha_damage(m,0x7d312,a,0x7d39e,bus,user));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7D2D8 */
    TRY(s3k_ssz_mecha_geometry(m,0x7d2d8,a,NULL));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
    uint32_t table=0x7d4d6;TRY(s3k_perform_dplc(m,a,&table));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a);
}
