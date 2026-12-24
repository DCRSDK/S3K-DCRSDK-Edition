/* Original snow drifts, speed gates, miniboss snowfall and snow fragments. */
#include "s3k_icz.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static S3kResult child(S3kMemory *m,uint32_t object,uint32_t table){unsigned created;return s3k_create_child1_normal(m,object,&table,&created);}
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){(void)user;(void)counter;if(code!=0x8b790u)return S3K_UNMAPPED;
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_8B790: move.l, rts */
    s3k_put32(RAM(m,*object),0x8b798u);return S3K_OK;}
static S3kResult snow_delete(S3kMemory *m,uint32_t object){uint8_t count=(uint8_t)(*RAM(m,0xfffffaadu)-1u);
    cpu_time(12,4,(count&128u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_8B756: move.b, subq.b, bmi.s */
    if(!(count&128u)) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_8B762: jmp Delete_Current_Sprite */
    if(!(count&128u))*RAM(m,0xfffffaadu)=count;
    return s3k_delete_sprite(m,object);}
S3kResult s3k_icz_snow_objects_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    (void)bus;(void)user;if(!m || !handled)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);*handled=1;
    if(code==0x8b550u) cpu_time(18);                                                /* TONGARA-EXTRAS: 68000 time: Obj_ICZSnowPile: jsr Obj_WaitOffscreen */
    if(code==0x8b550u)return s3k_obj_wait_offscreen(m,object,0x8b554u);
    if(code==0x8b554u) cpu_time(4,12,12,8,12,20,12,10);                             /* TONGARA-EXTRAS: 68000 time: moveq, move.b, bclr, lea, lea, move.l, movea.l, jmp SetUp_ObjAttributes */
    if(code==0x8b554u){const uint8_t *entry;TRY(s3k_rom_slice(&m->rom,0x8b7f4u+(o[44]&127u),8,&entry));s3k_put32(o,s3k_be32(entry));uint32_t table=s3k_be32(entry+4);return s3k_set_up_obj_attributes(m,object,&table,1);}
    if(code==0x8b56eu){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8B56E: lea, jsr Check_PlayerInRange */
        uint32_t players;TRY(s3k_check_player_in_range(m,object,0x8b590u,&players));
        cpu_time(4,players?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.l, beq.s */
        if(players) cpu_time(4,(players&0xffffu)?8:10);                             /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        for(unsigned i=0;i<2;i++){uint16_t player=(uint16_t)(players>>(16u*i));
            if(i==1 && players) cpu_time(4,4,player?8:10);                          /* TONGARA-EXTRAS: 68000 time: loc_8B582: swap, tst.w, beq.s */
            if(!player)continue;
            uint8_t *p=RAM(m,(uint32_t)s3k_signed16(player));s3k_put16(o+68,player);
            cpu_time(18,4,12,16,p[32]==9?10:8);                                     /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8B598: movea.w, move.w, cmpi.b, beq.s */
            if(p[32]!=9){                                                           /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,(p[42]&2)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
                if(!(p[42]&2))cpu_time(12,4,(s3k_be16(p+24)&0x8000u)?8:10);         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bpl.s */
                if(!(p[42]&2) && (s3k_be16(p+24)&0x8000u))cpu_time(4);              /* TONGARA-EXTRAS: 68000 time: neg.w */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            int smash=p[32]==9;if(!smash && !(p[42]&2)){uint16_t speed=s3k_be16(p+24);if(speed&128u<<8)speed=(uint16_t)(0u-speed);smash=speed>=0x600u;
                cpu_time(8,smash?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
                if(!smash) cpu_time(8,12);                                          /* TONGARA-EXTRAS: 68000 time: asr.w, move.w */
                if(!smash){int32_t velocity=s3k_signed16(s3k_be16(p+24));s3k_put16(p+28,(uint16_t)(velocity>=0?velocity/2:-((-velocity+1)/2)));}}
            if(smash) cpu_time(12,8,18);                                            /* TONGARA-EXTRAS: 68000 time: loc_8B5C6: move.w, lea, jsr CreateChild1_Normal */
            else cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
            if(smash){TRY(child(m,object,0x8b84cu));
                cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: jsr Go_Delete_Sprite */
                S3kResult result=s3k_go_delete_sprite(m,object);
                cpu_time(8,16);                                                     /* TONGARA-EXTRAS: 68000 time: addq.w, rts */
                return result;}
        }
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8B58C: jmp Sprite_CheckDeleteTouch */
        return s3k_sprite_check_delete(m,object,0,1,0);
    }
    if(code==0x8b5dcu || code==0x8b616u){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8B5DC or loc_8B616: lea, jsr Check_PlayerInRange */
        uint32_t players;TRY(s3k_check_player_in_range(m,object,code==0x8b5dcu?0x8b60eu:0x8b658u,&players));uint16_t player=(uint16_t)players;
        cpu_time(4,player?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if(!player) cpu_time(10);                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDelete or Sprite_CheckDeleteTouch */
        if(!player)return s3k_sprite_check_delete(m,object,0,code==0x8b616u,0);
        cpu_time(12,8,4,16,16,8,18);                                                /* TONGARA-EXTRAS: 68000 time: move.w, beq.s, movea.w, move.w, move.w, lea, jsr CreateChild1_Normal */
        s3k_put16(o+68,player);uint8_t *p=RAM(m,(uint32_t)s3k_signed16(player));s3k_put16(p+24,0x800);s3k_put16(p+28,0x800);
        TRY(child(m,object,code==0x8b5dcu?0x8b872u:0x8b880u));
        if(code==0x8b616u) cpu_time(16,(o[44]&128)?8:10);                           /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(code==0x8b616u && (o[44]&128)) cpu_time(8,18);                           /* TONGARA-EXTRAS: 68000 time: move.w, jsr StartNewLevel */
        if(code==0x8b616u && (o[44]&128))TRY(s3k_start_new_level(m,0x600));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
        return s3k_go_delete_sprite(m,object);
    }
    if(code==0x8b660u){
        cpu_time(12,16,(o[56]&32)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_8B660: move.w, btst, bne.s */
        if(o[56]&32) cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: loc_8B6A8: jmp Delete_Current_Sprite */
        s3k_put16(RAM(m,0xfffffaae),(uint16_t)object);if(o[56]&32)return s3k_delete_sprite(m,object);
        s3k_put16(o+16,s3k_be16(RAM(m,S3K_RAM_CAMERA_COPY)));s3k_put16(o+20,(uint16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_Y_COPY))-8));
        uint16_t timer=(uint16_t)(s3k_be16(o+46)-1u);
        cpu_time(20,20,16,16,(timer&0x8000u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, subq.w, subq.w, bpl.s */
        if(!(timer&0x8000u)) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
        s3k_put16(o+46,timer);if(!(timer&0x8000u))return S3K_OK;s3k_put16(o+46,8);
        uint8_t count=(uint8_t)(*RAM(m,0xfffffaadu)+1u);
        cpu_time(16,12,4,8,count>60?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.b, addq.b, cmpi.b, bhi.s */
        if(count>60) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if(count>60)return S3K_OK;
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, jsr AllocateObject */
        *RAM(m,0xfffffaadu)=count;uint32_t snow;uint16_t counter;int found;TRY(s3k_allocate_object(m,&snow,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(found)s3k_put32(RAM(m,snow),0x8b6aeu);
        return S3K_OK;
    }
    if(code==0x8b6aeu){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8B6AE: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x8b838u;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, jsr Random_Number */
        s3k_put32(o,0x8b720u);uint32_t seed=s3k_be32(RAM(m,S3K_RAM_RNG_SEED)),random=s3k_random_number(&seed);s3k_put32(RAM(m,S3K_RAM_RNG_SEED),seed);
        uint16_t x=(uint16_t)(random&0x1ffu);
        cpu_time(8,8,x<0x140u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: andi.w, cmpi.w, blo.s */
        if(x>=0x140u) cpu_time(8,10);                                               /* TONGARA-EXTRAS: 68000 time: andi.w, lsl.w */
        if(x>=0x140u)x=(uint16_t)((x&63u)<<2);
        x=(uint16_t)(x+s3k_be16(RAM(m,S3K_RAM_CAMERA_X)));
        cpu_time(12,8,x<0x380u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_8B6D2: add.w, cmpi.w, blo.s */
        if(x<0x380u)return snow_delete(m,object);
        cpu_time(12,12,4,12,4,4,8,22,4,22,8,8,12,16,16);                            /* TONGARA-EXTRAS: 68000 time: move.w to rts */
        s3k_put16(o+16,x);s3k_put16(o+20,(uint16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_Y))-4u));uint16_t upper=(uint16_t)(random>>16);unsigned phase=upper&3u;const uint8_t *frame,*priority;TRY(s3k_rom_slice(&m->rom,0x8b714u+phase,1,&frame));TRY(s3k_rom_slice(&m->rom,0x8b718u+2u*phase,2,&priority));o[34]=*frame;s3k_put16(o+8,s3k_be16(priority));s3k_put16(o+24,(uint16_t)((upper&0x3cu)-0x20u));s3k_put16(o+26,0x100);return S3K_OK;
    }
    if(code==0x8b720u || code==0x8b73au) cpu_time(20);                              /* TONGARA-EXTRAS: 68000 time: loc_8B720 or loc_8B73A: jsr MoveSprite2 */
    if(code==0x8b720u){s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(12,(o[4]&128)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
        if(o[4]&128) cpu_time(20,16);                                               /* TONGARA-EXTRAS: 68000 time: loc_8B732: move.l, rts */
        else cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        if(o[4]&128){s3k_put32(o,0x8b73au);return S3K_OK;}return s3k_draw_sprite(m,object);}
    if(code==0x8b73au){s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(12,(o[4]&128)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if(!(o[4]&128))return snow_delete(m,object);
        unsigned old=o[56]&1;
        cpu_time(20,old?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: bchg, bne.w */
        cpu_time(old?16:12);                                                        /* TONGARA-EXTRAS: 68000 time: locret_8B5DA: rts, or jmp Draw_Sprite */
        o[56]^=1;return old?S3K_OK:s3k_draw_sprite(m,object);}
    if(code==0x8b768u){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8B768: lea, jsr SetUp_ObjAttributes2 */
        uint32_t table=0x8b844u;TRY(s3k_set_up_obj_attributes(m,object,&table,2));s3k_put32(o,0x8b786u);s3k_put32(o+52,0x8b790u);uint8_t *parent=RAM(m,(uint32_t)s3k_signed16(s3k_be16(o+70)));uint16_t player=s3k_be16(parent+68);
        cpu_time(20,24,18,12,12,player?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.l, bsr.w sub_8B7A0: movea.w, move.w, beq.s */
        int facing=player && (RAM(m,(uint32_t)s3k_signed16(player))[4]&1);          /* TONGARA-EXTRAS: 68000 time */
        if(player) cpu_time(4,8,4,12,12,4,30,16,facing?8:10);                       /* TONGARA-EXTRAS: 68000 time: movea.w, lea, moveq, move.b, move.w, add.w, move.l, btst, beq.s */
        if(facing) cpu_time(20,20,16);                                              /* TONGARA-EXTRAS: 68000 time: bset, bset, neg.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(player){s3k_put16(o+46,o[44]);const uint8_t *velocity;TRY(s3k_rom_slice(&m->rom,0x8b7dcu+2u*o[44],4,&velocity));s3k_put32(o+24,s3k_be32(velocity));if(RAM(m,(uint32_t)s3k_signed16(player))[4]&1){o[4]|=1;parent[4]|=1;s3k_put16(o+24,(uint16_t)(0u-s3k_be16(o+24)));}}
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,object));code=0x8b786u;
    }
    if(code==0x8b786u){uint16_t counter=0;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8B786: jsr Obj_Wait */
        TRY(s3k_object_wait(m,&object,&counter,callback,NULL));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);}
    if(code==0x8b790u){uint16_t counter=0;return callback(NULL,m,code,&object,&counter);}
    if(code==0x8b798u){
        cpu_time(18,4);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8B798: jsr MoveSprite_LightGravity: moveq */
        s3k_move_sprite_custom_gravity((S3kObject *)(void *)o,32);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteXY */
        return s3k_sprite_check_delete(m,object,0,0,1);}
    *handled=0;return S3K_OK;
}
