/* LRZ miniboss's two linked stems, weapon balls, projectiles and defeat pieces. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
typedef struct{S3kZ80Bus bus;void *user;} Host;
static S3kResult state(S3kMemory *m,uint32_t a,uint32_t code,Host *h);
static S3kResult callback(void *u,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *n){(void)n;return state(m,*a,code,u);}
static S3kResult setup(S3kMemory *m,uint32_t a,uint32_t table){return s3k_set_up_obj_attributes(m,a,&table,3);}
static uint32_t owner(S3kMemory *m,uint32_t a){return 0xffff0000u|s3k_be16(R(a+68u));}
static uint32_t parent(S3kMemory *m,uint32_t a){return 0xffff0000u|s3k_be16(R(a+70u));}
static S3kResult wait(S3kMemory *m,uint32_t a,Host *h){uint16_t n=0;return s3k_object_wait(m,&a,&n,callback,h);}
static S3kResult raw(S3kMemory *m,uint32_t a,Host *h){uint16_t n=0;return s3k_animate_raw(m,&a,&n,callback,h);}
static S3kResult dying(S3kMemory *m,uint32_t a){
    uint8_t *o=R(a);unsigned bit=o[4]&1u?7:6;
    int gone=(*R(owner(m,a)+56u)&(1u<<bit))!=0;
    cpu_time(12,4,16,(o[4]&1u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: sub_78B46: movea.w, moveq, btst, beq.s */
    if(o[4]&1u)cpu_time(4);                                                         /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,gone?12:10);                                                        /* TONGARA-EXTRAS: 68000 time: btst, beq.w */
    if(!gone)cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(20,16,4,12,4,8,4,12,24,16);                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.w, moveq, move.b, add.w, move.w, sub.w, move.w, move.l, rts */
    if(!gone)return S3K_OK;
    s3k_put32(o,0x8565eu);s3k_put16(o+8,128);s3k_put16(o+46,(uint16_t)(44u-2u*o[44]));s3k_put32(o+52,0x78b86u);return S3K_OK;
}
static void delayed(uint8_t *o,uint32_t continuation){
    cpu_time(24,20,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: sub_78BD6: move.l, move.l, move.b, move.b, rts */
    s3k_put32(o+52,continuation);s3k_put32(o,0x8565eu);o[60]=128;o[64]=1;
}
static S3kResult hit(S3kMemory *m,uint32_t a,Host *h){
    uint8_t *o=R(a);
    cpu_time(12,o[40]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: sub_78CF4: tst.b, bne.s */
    if(o[40])cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if(o[40])return S3K_OK;
    cpu_time(12,o[41]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
    if(!o[41]){uint8_t *root=R(owner(m,a));root[56]|=(uint8_t)(o[4]&1u?128u:64u);
        int both=(root[56]&0xc0u)==0xc0u;
        cpu_time(12,8,16,(o[4]&1u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_78D2C: movea.w, move.w, btst, beq.s */
        if(o[4]&1u)cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16,12,8,8,both?8:10);                                              /* TONGARA-EXTRAS: 68000 time: bset, move.b, andi.b, cmpi.b, bne.s */
        if(both)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(both)s3k_put16(root+46,31);
        return S3K_OK;}
    cpu_time(12,o[32]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(!o[32])cpu_time(16,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
    if(!o[32]){
        o[32]=32;TRY(s3k_play_sfx(m,0x6e,h->bus,h->user));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
        uint32_t table=0x78d98u;unsigned count;TRY(s3k_create_child6_simple(m,a,&table,&count));}
    cpu_time(16,o[32]==1u?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_78D1E: subq.b, bne.s */
    if(o[32]==1u)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    o[32]--;if(!o[32])o[40]=o[37];return S3K_OK;
}
static S3kResult state(S3kMemory *m,uint32_t a,uint32_t code,Host *h){
    uint8_t *o=R(a);
    if(code==0x787feu)cpu_time(20,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_787FE: bset, move.w */
    if(code==0x787feu){o[4]|=1;s3k_put16(o+46,16);code=0x7880au;}
    if(code==0x7880au){
        uint8_t subtype=o[44];
        cpu_time(4,4,12,subtype?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_7880A: moveq, moveq, move.b, beq.s */
        if(subtype)cpu_time(8,subtype==22?8:10);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if(subtype==22)cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: addq.w */
        if(subtype)cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: addq.w */
        cpu_time(18,12,4,16,8);                                                     /* TONGARA-EXTRAS: 68000 time: movea.l, move.l, add.w, add.w, jmp */
        uint32_t next=!subtype?0x78838u:subtype==22?0x78922u:0x788deu;s3k_put32(o,next);s3k_put16(o+46,(uint16_t)(s3k_be16(o+46)+2u*subtype));return state(m,a,next,h);}
    if(code==0x78838u){
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: loc_78838: moveq, move.b, move.w, jsr off_78850 */
        if(o[5]==0)cpu_time(8,20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_7885A: lea, jsr SetUp_ObjAttributes3 */
        if(o[5]==0){
            TRY(setup(m,a,0x78d66u));
            cpu_time(18,8,16,(o[4]&1u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: bsr.w sub_78BEE, move.w, btst, beq.s */
            if(o[4]&1u)cpu_time(8);                                                 /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(12,12,12,8,12,16);                                             /* TONGARA-EXTRAS: 68000 time: add.w, move.w, move.w, addi.w, move.w, rts */
            s3k_put16(o+16,(uint16_t)(s3k_be16(R(S3K_RAM_CAMERA_X))+(o[4]&1u?0x120u:0x20u)));s3k_put16(o+20,(uint16_t)(s3k_be16(R(S3K_RAM_CAMERA_Y))+0x1b8u));}
        switch(o[5]){
        case 2:
            cpu_time(12,16,(*R(owner(m,a)+56u)&8u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: loc_78868: movea.w, btst, beq.s */
            if(*R(owner(m,a)+56u)&8u)cpu_time(16,16,16,24);                         /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.l */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            if(*R(owner(m,a)+56u)&8u){o[5]=4;s3k_put16(o+26,0xfe00);s3k_put16(o+46,111);s3k_put32(o+52,0x7889cu);}break;
        case 4:case 8:
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_78890: jsr MoveSprite2 */
            s3k_move_sprite2((S3kObject *)o);
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
            TRY(wait(m,a,h));break;
        case 6:
            cpu_time(12,16,(*R(owner(m,a)+56u)&8u)?10:8);                           /* TONGARA-EXTRAS: 68000 time: loc_788A4: movea.w, btst, bne.s */
            if(!(*R(owner(m,a)+56u)&8u))cpu_time(16,16,16,24);                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.l */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            if(!(*R(owner(m,a)+56u)&8u)){o[5]=8;s3k_put16(o+26,0x200);s3k_put16(o+46,111);s3k_put32(o+52,0x788ccu);}break;
        default:return S3K_UNMAPPED;
        }
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_78B46 */
        TRY(dying(m,a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);
    }
    if(code==0x7889cu)cpu_time(16,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_7889C: move.b, rts */
    if(code==0x7889cu){o[5]=6;return S3K_OK;}
    if(code==0x788ccu)cpu_time(16,12,20,16);                                        /* TONGARA-EXTRAS: 68000 time: loc_788CC: move.b, movea.w, bset, rts */
    if(code==0x788ccu){o[5]=2;*R(owner(m,a)+56u)|=4;return S3K_OK;}
    if(code==0x788deu)cpu_time(8,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_788DE: lea, jsr SetUp_ObjAttributes3 */
    if(code==0x788deu){
        TRY(setup(m,a,0x78d66u));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_78BD6 */
        delayed(o,0x788ecu);return S3K_OK;}
    if(code==0x788ecu)cpu_time(20,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_788EC: move.l, rts */
    if(code==0x788ecu){s3k_put32(o,0x788f4u);return S3K_OK;}
    if(code==0x788f4u){
        uint8_t angle=(uint8_t)(o[60]+o[64]);
        cpu_time(12,12,8,angle<0x70u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_788F4: move.b, add.b, cmpi.b, blo.s */
        if(angle>=0x70u)cpu_time(8,angle>0x90u?8:10);                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, bls.s */
        if(angle<0x70u||angle>0x90u)cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: neg.b */
        cpu_time(12,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr MoveSprite_CircularSimple */
        if(angle<0x70u||angle>0x90u)o[64]=(uint8_t)(0u-o[64]);
        o[60]=angle;TRY(s3k_move_sprite_circular_simple(m,a,4));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_78B46 */
        TRY(dying(m,a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    if(code==0x78922u)cpu_time(8,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_78922: lea, jsr SetUp_ObjAttributes3 */
    if(code==0x78922u){
        TRY(setup(m,a,0x78d6cu));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_78BD6 */
        delayed(o,0x78930u);return S3K_OK;}
    if(code==0x78930u)cpu_time(20,24,16,16);                                        /* TONGARA-EXTRAS: 68000 time: loc_78930: move.l, move.l, move.b, rts */
    if(code==0x78930u){s3k_put32(o,0x78946u);s3k_put32(o+48,0x78e05u);o[41]=4;return S3K_OK;}
    if(code==0x78946u){
        int go=(*R(owner(m,a)+56u)&8u)!=0;
        cpu_time(12,16,go?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_78946: movea.w, btst, beq.s */
        if(go)cpu_time(20,4,16,(o[4]&1u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: move.l, moveq, btst, beq.s */
        if(go&&(o[4]&1u))cpu_time(8);                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        if(go)cpu_time(12,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.l, clr.b */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w sub_78B46 */
        if(go){s3k_put32(o,0x7897au);s3k_put16(o+46,o[4]&1u?223u:127u);s3k_put32(o+52,0x789cau);o[57]=0;}return dying(m,a);}
    if(code==0x7897au){
        cpu_time(12,16,(*R(owner(m,a)+56u)&4u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_7897A: movea.w, btst, beq.s */
        if(*R(owner(m,a)+56u)&4u)cpu_time(20);                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
        if(*R(owner(m,a)+56u)&4u)s3k_put32(o,0x78946u);
        TRY(raw(m,a,h));
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr MoveSprite_AtAngleLookup */
        TRY(s3k_move_sprite_at_angle_lookup(m,a,0x184ddcu));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
        TRY(wait(m,a,h));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_78B46 */
        TRY(dying(m,a));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_78CF4 */
        TRY(hit(m,a,h));
        cpu_time(12,o[32]?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
        if(o[32])cpu_time(10,(o[32]&1u)?10:12);                                     /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
        if(o[32]&1u)cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
        if(o[32]&&!(o[32]&1u))cpu_time(10);                                         /* TONGARA-EXTRAS: 68000 time: bra.w */
        if(!o[32])cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
        if(o[32]){if(o[32]&1u)return S3K_OK;}else TRY(s3k_add_sprite_to_collision_list(m,a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    if(code==0x789cau){
        o[57]++;
        cpu_time(12,4,12,16,8,o[57]<3?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_789CA: move.b, addq.b, move.b, move.w, cmpi.b, blo.s */
        if(o[57]>=3)cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        s3k_put16(o+46,o[57]<3?19u:4095u);TRY(s3k_play_sfx(m,0x98,h->bus,h->user));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild10_NormalAdjusted */
        uint32_t child;int failed;TRY(s3k_create_child10_normal_adjusted(m,a,0x78d90u,&child,&failed));
        cpu_time(failed?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(!failed)cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(!failed)*R(child+44u)=o[57];
        return S3K_OK;}
    if(code==0x78a02u)cpu_time(8,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_78A02: lea, jsr SetUp_ObjAttributes3 */
    if(code==0x78a02u){TRY(setup(m,a,0x78d72u));
        int flip=(*R(parent(m,a)+4u)&1u)!=0;
        cpu_time(20,20,18,4,12,10,30,12,16,flip?8:10);                              /* TONGARA-EXTRAS: 68000 time: move.l, bset, bsr.w sub_78BAA, moveq, move.b, lsl.w, move.l, movea.w, btst, beq.s */
        if(flip)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        s3k_put32(o,0x78a1cu);o[43]|=8;const uint8_t *speed;TRY(s3k_rom_slice(&m->rom,0x78bc6u+4u*o[44],4,&speed));uint16_t vx=s3k_be16(speed);if(flip)vx=(uint16_t)(0u-vx);s3k_put16(o+24,vx);s3k_put16(o+26,s3k_be16(speed+2));code=0x78a1cu;}
    if(code==0x78a1cu){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_78A1C: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouchXY */
        return s3k_sprite_check_delete(m,a,0,1,1);}
    if(code==0x78a28u)cpu_time(8,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_78A28: lea, jsr SetUp_ObjAttributes3 */
    if(code==0x78a28u){
        TRY(setup(m,a,0x78d78u));
        cpu_time(20,16,24);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.l */
        s3k_put32(o,0x78a46u);s3k_put16(o+46,31);s3k_put32(o+52,0x852a0u);code=0x78a46u;}
    if(code==0x78a46u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_78A46: jsr Obj_Wait */
        TRY(wait(m,a,h));uint32_t p=parent(m,a);s3k_put16(o+16,s3k_be16(R(p+16u)));s3k_put16(o+20,s3k_be16(R(p+20u)));
        cpu_time(12,20,20,16,(*R(p+42u)&128u)?10:8,12);                             /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, move.w, btst, bne.s, jmp Draw_Sprite or Go_Delete_Sprite */
        if(*R(p+42u)&128u)return s3k_go_delete_sprite(m,a);
        return s3k_draw_sprite(m,a);}
    if(code==0x78a70u)cpu_time(8,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_78A70: lea, jsr SetUp_ObjAttributes3 */
    if(code==0x78a70u){
        TRY(setup(m,a,0x78d7eu));
        cpu_time(20,4,12,8,22,4,20);                                                /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, lsr.w, move.b, moveq, jsr Set_IndexedVelocity */
        s3k_put32(o,S3K_ROM_OBJ_FLICKERMOVE);const uint8_t *frame;TRY(s3k_rom_slice(&m->rom,0x78a9cu+(o[44]>>1),1,&frame));o[34]=*frame;TRY(s3k_set_indexed_velocity(m,a,0x5c));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    if(code==0x78b46u)return dying(m,a);
    if(code==0x78b86u){
        cpu_time(16,24,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_78B86: move.w, move.l, lea, jsr CreateChild1_Normal */
        s3k_put16(o+46,15);s3k_put32(o+52,0x852a0u);uint32_t table=0x83feeu;unsigned count;uint32_t first;uint16_t n;int found;
        cpu_uncounted(1);                                                           /* TONGARA-EXTRAS: the port finding a1; the 68000 makes no such call */
        S3kResult e=s3k_allocate_object_after(m,a,&first,&n,&found);
        cpu_uncounted(0);                                                           /* TONGARA-EXTRAS: counted again */
        TRY(e);
        TRY(s3k_create_child1_normal(m,a,&table,&count));
        cpu_time(count?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(count)cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(count)*R(first+44u)=6;
        return S3K_OK;}
    if(code==0x78cf4u)return hit(m,a,h);
    if(code==0x8565eu){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: Wait_Draw: jsr Obj_Wait */
        TRY(wait(m,a,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    if(code==0x852a0u)return s3k_go_delete_sprite(m,a);
    return S3K_UNMAPPED;
}
S3kResult s3k_lrz_miniboss_parts_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x787feu||code==0x7880au||code==0x78838u||code==0x7889cu||code==0x788ccu||code==0x788deu||code==0x788ecu||code==0x788f4u||code==0x78922u||code==0x78930u||code==0x78946u||code==0x7897au||code==0x789cau||code==0x78a02u||code==0x78a1cu||code==0x78a28u||code==0x78a46u||code==0x78a70u||code==0x78b46u||code==0x78b86u||code==0x78cf4u||(code==0x8565eu&&s3k_be32(R(a+12u))==0x186ec8u);
    if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    Host h={bus,user};return state(m,a,code,&h);
}
