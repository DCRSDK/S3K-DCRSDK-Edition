/* Original freezer emission, frost sprites, capture volume and frozen players. */
#include "s3k_icz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(const uint8_t *o,unsigned off){return s3k_be16(o+off);}
static void put(uint8_t *o,unsigned off,uint16_t v){s3k_put16(o+off,v);}
static uint32_t ref(uint16_t v){return (uint32_t)s3k_signed16(v);}
static S3kResult touch(S3kMemory *m,uint32_t object){return s3k_sprite_check_delete(m,object,0,1,0);}
static S3kResult child(S3kMemory *m,uint32_t object,uint32_t table){unsigned created;return s3k_create_child1_normal(m,object,&table,&created);}
static uint32_t random_value(S3kMemory *m){uint32_t seed=s3k_be32(RAM(m,S3K_RAM_RNG_SEED)),v=s3k_random_number(&seed);s3k_put32(RAM(m,S3K_RAM_RNG_SEED),seed);return v;}
static S3kResult deleted(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){(void)user;(void)counter;if(code!=S3K_ROM_GO_DELETE_SPRITE)return S3K_UNMAPPED;return s3k_go_delete_sprite(m,*object);}
static S3kResult puff(S3kMemory *m,uint32_t object,int *gone){uint8_t *o=RAM(m,object);*gone=0;put(o,46,(uint16_t)(w(o,46)-1u));
    cpu_time(16,(w(o,46)&0x8000u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: sub_8A916: subq.w, bpl.s */
    if(!(w(o,46)&0x8000u)) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
    if(!(w(o,46)&0x8000u))return S3K_OK;
    put(o,46,2);uint8_t index=(uint8_t)(o[57]+4u);
    cpu_time(16,4,12,4,8,index>=0x48u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, moveq, move.b, addq.b, cmpi.b, bhs.s */
    if(index>=0x48u) cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_8A970: jsr Delete_Current_Sprite */
    if(index>=0x48u){*gone=1;S3kResult result=s3k_delete_sprite(m,object);
        cpu_time(8,16);                                                             /* TONGARA-EXTRAS: 68000 time: addq.w, rts */
        return result;}
    cpu_time(12,12,16,16,8,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, lea, move.b, move.b, move.b, jsr Random_Number */
    o[57]=index;const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x8a97au+index,3,&data));o[67]=data[0];o[34]=data[1];unsigned mask=data[2],mid=mask>>1;uint32_t value=random_value(m);o[66]=(uint8_t)((value&mask)-mid);uint8_t *parent=RAM(m,ref(w(o,70)));
    cpu_time(4,4,8,4,12,4,4,4,12,16,(parent[4]&2u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: and.b, move.w, lsr.b, sub.b, move.b, swap, and.b, sub.b, movea.w, btst, beq.s */
    if(parent[4]&2u) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: neg.b */
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_8A96A: add.b, rts */
    if(parent[4]&2u)o[67]=(uint8_t)(0u-o[67]);
    o[67]=(uint8_t)(o[67]+((value>>16)&mask)-mid);return S3K_OK;}
S3kResult s3k_icz_freeze_players(S3kMemory *m,uint32_t object,uint32_t range_table){uint32_t players;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_8A9C6: jsr Check_PlayerInRange */
    TRY(s3k_check_player_in_range(m,object,range_table,&players));
    cpu_time(4,players?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: tst.l, beq.s */
    if(!players) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if(players) cpu_time(4,(players&0xffffu)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    for(unsigned i=0;i<2;i++){uint16_t address=(uint16_t)(players>>(16u*i));
        if(i==1 && players){                                                        /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,4,address?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_8A9D8: swap, tst.w, beq.s */
            if(!address)cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(address){                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: movea.w */
            if(i==0)cpu_time(18);                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8A9E0 */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!address)continue;
        uint8_t *p=RAM(m,ref(address));
        cpu_time(12,p[46]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: sub_8A9E0: tst.b, bne.s */
        if(!p[46]){                                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,(p[43]&2u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
            if(!(p[43]&2u)){                                                        /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,p[52]?10:8);                                            /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
                if(!p[52])cpu_time(16,p[5]>=4u?10:8);                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(p[46] || (p[43]&2u) || p[52] || p[5]>=4u)cpu_time(16);                   /* TONGARA-EXTRAS: 68000 time: locret_8AA2E: rts */
        if(p[46] || (p[43]&2u) || p[52] || p[5]>=4u)continue;
        cpu_time(16,16,20,16,16,16,16,4,8,18);                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bset, clr.b, clr.w, clr.w, clr.w, move.l, lea, jsr CreateChild1_Normal */
        p[46]=0x81;p[32]=0x1a;p[42]|=2u;p[61]=0;put(p,24,0);put(p,26,0);put(p,28,0);uint32_t last=object;TRY(s3k_create_child1_normal_last(m,object,0x8aae2u,&last));
        cpu_time(4,12,16);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, rts */
        put(RAM(m,last),68,address);}return S3K_OK;}
static S3kResult rescued(S3kMemory *m,uint32_t object,int *yes){uint8_t *o=RAM(m,object);uint32_t other=S3K_RAM_PLAYER_1;
    cpu_time(8,14,(uint16_t)other==w(o,68)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: sub_8AA38: lea, cmpa.w, bne.s */
    if((uint16_t)other==w(o,68)) cpu_time(8);                                       /* TONGARA-EXTRAS: 68000 time: lea */
    if((uint16_t)other==w(o,68))other=S3K_RAM_PLAYER_2;
    uint8_t *p=RAM(m,other);*yes=0;
    cpu_time(12,(w(p,26)&0x8000u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_8AA46: tst.w, bmi.s */
    if(!(w(p,26)&0x8000u)){                                                         /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,p[32]==2u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if(p[32]!=2u)cpu_time(16,p[32]!=9u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if((w(p,26)&0x8000u) || (p[32]!=2u && p[32]!=9u))cpu_time(4,16);                /* TONGARA-EXTRAS: 68000 time: loc_8AA8A: moveq, rts */
    if((w(p,26)&0x8000u) || (p[32]!=2u && p[32]!=9u))return S3K_OK;
    uint32_t players;
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_8AA5C: lea, jsr Check_PlayerInRange */
    TRY(s3k_check_player_in_range(m,object,0x8aa8eu,&players));
    uint16_t low=(uint16_t)players,high=(uint16_t)(players>>16);int lowfree=low && !RAM(m,ref(low))[46],highfree=high && !RAM(m,ref(high))[46];
    cpu_time(4,players?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: tst.l, beq.s */
    if(!players)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(4,low?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(low)cpu_time(4,12,lowfree?10:8);                                             /* TONGARA-EXTRAS: 68000 time: movea.w, tst.b, beq.s */
    if(players && !lowfree){                                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,4,high?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_8AA74: swap, tst.w, beq.s */
        if(!high){                                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,12,highfree?8:10);                                           /* TONGARA-EXTRAS: 68000 time: movea.w, tst.b, bne.s */
            if(!highfree)cpu_time(4,16);                                            /* TONGARA-EXTRAS: 68000 time: loc_8AA8A: moveq, rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(lowfree || (!lowfree && highfree))cpu_time(16,4,16);                         /* TONGARA-EXTRAS: 68000 time: loc_8AA82: neg.w, moveq, rts */
    (void)lowfree;(void)highfree;for(unsigned i=0;i<2;i++){uint16_t address=(uint16_t)(players>>(16u*i));if(address && !RAM(m,ref(address))[46]){put(p,26,(uint16_t)(0u-w(p,26)));*yes=1;return S3K_OK;}}return S3K_OK;}
static S3kResult released(S3kMemory *m,uint32_t object,int damage,S3kZ80Bus bus,void *user){uint8_t *o=RAM(m,object),*p=RAM(m,ref(w(o,68)));
    if(damage) cpu_time(12,16,4,4,20);                                              /* TONGARA-EXTRAS: 68000 time: loc_8A88A: movea.w, btst, movea.l, movea.l, jsr HurtCharacter */
    if(damage){TRY(s3k_hurt_character(m,ref(w(o,68)),object,bus,user));
        cpu_time(16,p[32]==0x18u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if(p[32]!=0x18u){                                                           /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,16,(p[4]&1u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.w, btst, bne.s */
            if(!(p[4]&1u))cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: loc_8A8B8: movea.l */
        if(p[32]!=0x18u)put(p,24,(p[4]&1u)?0x200u:0xfe00u);}
    cpu_time(12,20,16,16,8,18);                                                     /* TONGARA-EXTRAS: 68000 time: loc_8A8BA: movea.w, bset, clr.b, move.b, lea, jsr CreateChild1_Normal */
    p[42]|=2u;p[46]=0;p[52]=120;TRY(child(m,object,0x8aaeau));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    return s3k_delete_sprite(m,object);}
S3kResult s3k_icz_freezer_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);*handled=1;
    if(code==0x8a640u){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: Obj_ICZFreezer: jsr Obj_WaitOffscreen */
        return s3k_obj_wait_offscreen(m,object,0x8a644u);}
    if(code==0x8a644u){
        cpu_time(20,8,18);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, lea, jsr SetUp_ObjAttributes */
        s3k_put32(o,0x8a656u);uint32_t table=0x8aa96u;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
        return touch(m,object);}
    if(code==0x8a656u || code==0x8a67eu){uint16_t dir,vertical,dx,dy;uint32_t player;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Find_SonicTails */
        s3k_find_sonic_tails(m,object,&dir,&vertical,&dx,&dy,&player);
        cpu_time(8,dx>=64u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(code==0x8a656u){
            if(dx<64u) cpu_time(20,16,16,16,4,20);                                  /* TONGARA-EXTRAS: 68000 time: move.l, clr.w, clr.w, clr.b, moveq, jsr Play_SFX */
            if(dx<64u){s3k_put32(o,0x8a67eu);put(o,46,0);put(o,48,0);o[57]=0;TRY(s3k_play_sfx(m,0x7f,bus,user));}
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
            return touch(m,object);}
        if(dx>=64u) cpu_time(20,20,4,20);                                           /* TONGARA-EXTRAS: 68000 time: loc_8A6C6: move.l, bclr, moveq, jsr Play_SFX */
        if(dx>=64u){s3k_put32(o,0x8a656u);o[56]&=253u;TRY(s3k_play_sfx(m,0xe4,bus,user));
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
            return touch(m,object);}
        put(o,48,(uint16_t)(w(o,48)-1u));
        cpu_time(16,(w(o,48)&0x8000u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if(w(o,48)&0x8000u){o[57]^=2u;
            cpu_time(4,12,10,12,22,14,22);                                          /* TONGARA-EXTRAS: 68000 time: moveq, move.b, bchg, move.b, move.w, move.w, jsr */
            if(!o[57]){                                                             /* TONGARA-EXTRAS: 68000 time */
                cpu_time(20,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_8A6E6: bclr, rts */
            }else{                                                                  /* TONGARA-EXTRAS: 68000 time */
                cpu_time(20,8,16,(o[4]&2u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_8A6EE: bset, lea, btst, beq.s */
                if(o[4]&2u)cpu_time(8);                                             /* TONGARA-EXTRAS: 68000 time: lea */
                cpu_time(10);                                                       /* TONGARA-EXTRAS: 68000 time: jmp CreateChild1_Normal */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x8a6deu+o[57],2,&data));put(o,48,s3k_be16(data));if(o[57]){o[56]|=2u;TRY(child(m,object,(o[4]&2u)?0x8aadau:0x8aad2u));}else o[56]&=253u;}
        cpu_time(16,(o[56]&2u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_8A6AA: btst, beq.s */
        if(o[56]&2u){put(o,46,(uint16_t)(w(o,46)-1u));
            cpu_time(16,(w(o,46)&0x8000u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
            if(w(o,46)&0x8000u){                                                    /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,18,8,16,(o[4]&2u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w sub_8A708: lea, btst, beq.s */
                if(o[4]&2u)cpu_time(8);                                             /* TONGARA-EXTRAS: 68000 time: lea */
                cpu_time(10);                                                       /* TONGARA-EXTRAS: 68000 time: jmp CreateChild1_Normal */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if(w(o,46)&0x8000u){put(o,46,1);TRY(child(m,object,(o[4]&2u)?0x8aacau:0x8aac2u));}}
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8A6C2: jmp Sprite_CheckDeleteTouch */
        return touch(m,object);}
    if(code==0x8a71cu) cpu_time(8,18);                                              /* TONGARA-EXTRAS: 68000 time: loc_8A71C: lea, jsr SetUp_ObjAttributes2 */
    if(code==0x8a71cu){uint32_t table=0x8aaa2u;TRY(s3k_set_up_obj_attributes(m,object,&table,2));
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, rts */
        s3k_put32(o,0x8a72cu);return S3K_OK;}
    if(code==0x8a72cu){int gone;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8A72C: bsr.w sub_8A916 */
        TRY(puff(m,object,&gone));if(gone)return S3K_OK;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
        TRY(s3k_refresh_child_position(m,object));o[58]--;
        cpu_time(16,(o[58]&128u)?12:10);                                            /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.w */
        if(!(o[58]&128u)) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
        if(o[58]&128u) cpu_time(16,12);                                             /* TONGARA-EXTRAS: 68000 time: move.b, jmp Draw_Sprite */
        if(!(o[58]&128u))return S3K_OK;
        o[58]=2;return s3k_draw_sprite(m,object);}
    if(code==0x8a748u) cpu_time(20,16,8,10);                                        /* TONGARA-EXTRAS: 68000 time: loc_8A748: move.l, move.w, lea, jmp SetUp_ObjAttributes */
    if(code==0x8a748u){s3k_put32(o,0x8a75cu);put(o,46,31);uint32_t table=0x8aa96u;return s3k_set_up_obj_attributes(m,object,&table,1);}
    if(code==0x8a75cu || code==0x8a778u){uint8_t *parent=RAM(m,ref(w(o,70)));
        cpu_time(12,16,(parent[56]&2u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_8A75C or loc_8A778: movea.w, btst, beq.s */
        if(!(parent[56]&2u)) cpu_time(20,16,24,16);                                 /* TONGARA-EXTRAS: 68000 time: loc_8A78C: move.l, move.w, move.l, rts */
        if(!(parent[56]&2u)){s3k_put32(o,0x8a7a2u);put(o,46,31);s3k_put32(o+52,S3K_ROM_GO_DELETE_SPRITE);return S3K_OK;}if(code==0x8a75cu){put(o,46,(uint16_t)(w(o,46)-1u));
            cpu_time(16,(w(o,46)&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
            if(w(o,46)&0x8000u) cpu_time(20);                                       /* TONGARA-EXTRAS: 68000 time: move.l */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            if(w(o,46)&0x8000u)s3k_put32(o,0x8a778u);
            return S3K_OK;}
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bra.w sub_8A9C6 */
        return s3k_icz_freeze_players(m,object,0x8aa30u);}
    if(code==0x8a7a2u){uint16_t counter=0;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8A7A2: jsr Obj_Wait */
        TRY(s3k_object_wait(m,&object,&counter,deleted,NULL));
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bra.w sub_8A9C6 */
        return s3k_icz_freeze_players(m,object,0x8aa30u);}
    if(code==0x8a7aeu){uint32_t table=0x8aaaau;
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8A7AE: lea, jsr SetUp_ObjAttributes */
        TRY(s3k_set_up_obj_attributes(m,object,&table,1));s3k_put32(o,0x8a80cu);o[30]=16;uint8_t *p=RAM(m,ref(w(o,68))),*parent=RAM(m,ref(w(o,70)));
        cpu_time(20,16,12,12,12,20,16,(p[4]&1u)?8:10);                              /* TONGARA-EXTRAS: 68000 time: move.l, move.b, movea.w, move.w, move.w, move.w, btst, beq.s */
        if(p[4]&1u) cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(12,8,12,w(p,16)>=w(parent,16)?10:8);                               /* TONGARA-EXTRAS: 68000 time: loc_8A7E2: movea.w, move.w, cmp.w, bhs.s */
        if(w(p,16)<w(parent,16)) cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_8A7F2: move.w, move.w, move.w, move.l, rts */
        put(o,16,w(p,16));put(o,20,w(p,20));if(p[4]&1u)o[4]|=1u;put(o,24,w(p,16)>=w(parent,16)?0x200u:0xfe00u);put(o,26,0xfc00);put(o,46,127);s3k_put32(o+52,0x8a88au);return S3K_OK;}
    if(code==0x8a80cu){uint16_t edge=s3k_be16(RAM(m,S3K_RAM_CAMERA_X));
        cpu_time(12,12,(w(o,24)&0x8000u)?10:8,8,12);                                /* TONGARA-EXTRAS: 68000 time: loc_8A80C: move.w, tst.w, bmi.s, addi.w, cmp.w */
        if(w(o,24)&0x8000u){                                                        /* TONGARA-EXTRAS: 68000 time */
            cpu_time((uint16_t)(edge+32u)<w(o,16)?10:8);                            /* TONGARA-EXTRAS: 68000 time: blo.s */
            if((uint16_t)(edge+32u)>=w(o,16))cpu_time(16);                          /* TONGARA-EXTRAS: 68000 time: loc_8A82E: clr.w */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time((uint16_t)(edge+0x128u)<w(o,16)?10:8);                         /* TONGARA-EXTRAS: 68000 time: blo.s */
            cpu_time((uint16_t)(edge+0x128u)<w(o,16)?16:10);                        /* TONGARA-EXTRAS: 68000 time: loc_8A82E: clr.w, or bra.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(w(o,24)&0x8000u){edge=(uint16_t)(edge+32u);if(edge>=w(o,16))put(o,24,0);}else{edge=(uint16_t)(edge+0x128u);if(edge<w(o,16))put(o,24,0);}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8A832: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)(void *)o);int16_t distance;uint8_t angle;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        TRY(s3k_object_floor_distance(m,object,0,0,&distance,&angle));
        cpu_time(4,distance<0?8:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if(distance<0) cpu_time(16,20);                                             /* TONGARA-EXTRAS: 68000 time: add.w, move.l */
        if(distance<0){put(o,20,(uint16_t)(w(o,20)+distance));s3k_put32(o,0x8a84cu);}code=0x8a84cu;}
    if(code==0x8a84cu){uint8_t *p=RAM(m,ref(w(o,68)));uint16_t x=w(o,16),y=w(o,20);
        cpu_time(12,12,12,16,p[56]!=2u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_8A84C: movea.w, move.w, move.w, cmpi.b, bne.s */
        if(p[56]==2u){                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,16,(p[4]&1u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: moveq, btst, beq.s */
            if(p[4]&1u)cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(4,4);                                                          /* TONGARA-EXTRAS: 68000 time: add.w, addq.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(p[56]==2u){x=(uint16_t)(x+((p[4]&1u)?4u:0xfffcu));y+=2u;}put(p,16,x);put(p,20,y);put(o,46,(uint16_t)(w(o,46)-1u));
        cpu_time(12,12,16,(w(o,46)&0x8000u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: loc_8A870: move.w, move.w, subq.w, bmi.s */
        if(w(o,46)&0x8000u)return released(m,object,1,bus,user);
        int yes;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8AA38 */
        TRY(rescued(m,object,&yes));
        cpu_time(yes?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(yes)return released(m,object,0,bus,user);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);}
    if(code==0x8a88au)return released(m,object,1,bus,user);
    if(code==0x8a8bau)return released(m,object,0,bus,user);
    *handled=0;return S3K_OK;
}
